#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Runs examples/mbsyncrc with the real mbsync against the made-up server and
# a fake tam-ring. Only the server address is replaced. Skips without mbsync.
# Usage: sh tests/sync.sh build/tests/mail-server [mbsync [tam-clif-fetch
#        libtam-xoauth2.so]]
set -eu

server=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
mbsync=${2:-mbsync}
fetch=
[ -z "${3:-}" ] || fetch=$(cd "$(dirname "$3")" && pwd)/$(basename "$3")
if ! command -v "$mbsync" >/dev/null 2>&1; then
	echo "sync test SKIPPED: no mbsync (set MBSYNC=/path/to/mbsync)"
	exit 0
fi
example=$(cd "$(dirname "$0")/.." && pwd)/examples/mbsyncrc
work=$(mktemp -d "${TMPDIR:-/tmp}/tam-clif-sync.XXXXXX")
trap 'rm -rf "$work"' EXIT
usual=/usr/lib/sasl2
[ ! -e /usr/lib64/sasl2 ] || usual=/usr/lib64/sasl2
unset SASL_PATH
if [ -n "$fetch" ]; then
	# As "make install" lays them out.
	mkdir -p "$work/prefix/bin" "$work/prefix/lib/tam-clif/sasl2"
	cp "$fetch" "$work/prefix/bin/tam-clif-fetch"
	cp "$4" "$work/prefix/lib/tam-clif/sasl2/"
	fetch="$work/prefix/bin/tam-clif-fetch"
fi
export HOME="$work/home" PATH="$work/bin:$PATH" SECRET_FILE="$work/secret"
mkdir -p "$HOME/Mail" "$work/bin"
cat > "$work/bin/tam-ring" <<'FAKE'
#!/bin/sh
[ "$#" = 2 ] && [ "$1" = access ] || exit 2
cat "$SECRET_FILE"
FAKE
chmod +x "$work/bin/tam-ring"

fail() {
	echo "sync test FAILED: $1" >&2
	cat "$work/out" >&2 2>/dev/null || :
	exit 1
}

message() { # store mailbox uid subject
	mkdir -p "$1/imap/$2"
	printf 'From: a@example.org\nSubject: %s\n\nBody %s\n' "$4" "$4" \
		> "$1/imap/$2/$3.eml"
}

fresh() { # account
	store="$work/store" log="$work/log" near="$HOME/Mail/$1" account=$1
	rm -rf "$store" "$log" "$near"
	printf 'you@%s.com made-up-password\n' "$1" > "$work/accounts"
	echo made-up-password > "$SECRET_FILE"
	mkdir -p "$store"
	cp "$work/accounts" "$store/accounts"
	message "$store" INBOX 1 one
	message "$store" INBOX 2 two
	message "$store" INBOX 3 three
	message "$store" Work 1 work
}

sync_mail() { # extra mail-server options
	awk -v tunnel="Tunnel \"'$server' --stdio imap --log '$log' $* '$store'\"" '
		/^Host / { print tunnel; next }
		/^Port / { next }
		/^TLSType / { print "TLSType None"; next }
		{ print }' "$example" > "$work/mbsyncrc"
	SASL_PATH="$usual:$work/prefix/lib/tam-clif/sasl2" \
		"$mbsync" -c "$work/mbsyncrc" "$account" > "$work/out" 2>&1
}

unchanged() {
	grep -q ' read ' "$log" || fail "$1: the server was not asked"
	if grep -E '^(imap|smtp) [0-9]+ (change|unknown) ' "$log" >&2; then
		fail "$1: the server was told to change something"
	fi
}

count() { # Maildir folder
	find "$1/cur" "$1/new" -type f | wc -l
}

same() { # what expected got
	[ "$2" -eq "$3" ] || fail "$1: expected $2 messages, found $3"
}

subjects_once() {
	for s in one two three; do
		same "$1: subject $s" 1 \
			"$(grep -rlx "Subject: $s" "$near/cur" "$near/new" | wc -l)"
	done
}

# What a refused token looks like as sent.
sent_as() { # secret
	printf 'user=you@gmail.com\001auth=Bearer %s\001\001' "$1" | base64 -w 0
}

for name in gmail yahoo; do
	[ "$name" != gmail ] || [ -n "$fetch" ] || continue
	fresh "$name"
	if [ "$name" = gmail ]; then
		mkdir -p "$store/imap/[Gmail]"
		: > "$store/imap/[Gmail]/noselect"
		message "$store" "[Gmail]/All Mail" 1 everything
		message "$store" "[Gmail]/Sent Mail" 1 sent
	fi
	sync_mail || fail "$name: first download"
	unchanged "$name: first download"
	same "$name: INBOX" 3 "$(count "$near")"
	same "$name: Work" 1 "$(count "$near/.Work")"
	subjects_once "$name"
	if [ "$name" = gmail ]; then
		same "gmail: Sent Mail" 1 "$(count "$near/.[Gmail].Sent Mail")"
		if grep -rq 'Subject: everything' "$near"; then
			fail "gmail: All Mail was downloaded"
		fi
	fi

	# Read, trash and delete local copies; delete one on the server.
	one=$(grep -rlx 'Subject: one' "$near/new" "$near/cur")
	two=$(grep -rlx 'Subject: two' "$near/new" "$near/cur")
	base=${one##*/}
	mv "$one" "$near/cur/${base%%:*}:2,ST"
	rm "$two"
	rm "$store/imap/INBOX/3.eml"
	message "$store" INBOX 4 four
	sync_mail || fail "$name: second download"
	unchanged "$name: after local changes"
	same "$name: INBOX after changes" 3 "$(count "$near")"
	grep -rqx 'Subject: three' "$near/new" "$near/cur" ||
		fail "$name: a server deletion erased local mail"
	three=$(grep -rlx 'Subject: three' "$near/new" "$near/cur")
	case ${three##*:2,} in
	*T*) fail "$name: a server deletion marked local mail deleted" ;;
	esac
	grep -rqx 'Subject: four' "$near/new" "$near/cur" ||
		fail "$name: new mail did not arrive"
	[ -f "$store/imap/INBOX/1.eml" ] && [ -f "$store/imap/INBOX/2.eml" ] ||
		fail "$name: a local change reached the server"

	# A removed server folder and lost server numbering erase nothing.
	rm -rf "$store/imap/Work"
	sync_mail || :
	unchanged "$name: removed folder"
	same "$name: Work after its removal" 1 "$(count "$near/.Work")"
	echo 99 > "$store/imap/INBOX/uidvalidity"
	sync_mail || :
	unchanged "$name: new numbering"
	for s in one three four; do
		grep -rqx "Subject: $s" "$near/new" "$near/cur" ||
			fail "$name: new numbering lost $s"
	done

	# A connection lost part way, then a good run.
	fresh "$name"
	if sync_mail --fault drop:FETCH:3; then
		fail "$name: a dropped connection was not reported"
	fi
	unchanged "$name: dropped connection"
	got=$(count "$near")
	[ "$got" -lt 3 ] || fail "$name: the drop came too late to test"
	sync_mail || fail "$name: run after the drop"
	unchanged "$name: run after the drop"
	same "$name: INBOX after the drop" 3 "$(count "$near")"
	subjects_once "$name: after the drop"

	# One message refused in a run that reaches its end, then a good run.
	fresh "$name"
	if sync_mail --fault refuse:FETCH:3; then
		fail "$name: a refused message was not reported"
	fi
	unchanged "$name: refused message"
	same "$name: INBOX with one refused" 2 "$(count "$near")"
	same "$name: Work after a refusal" 1 "$(count "$near/.Work")"
	sync_mail || fail "$name: run after the refused message"
	unchanged "$name: run after the refused message"
	same "$name: INBOX after the refused message" 3 "$(count "$near")"
	subjects_once "$name: after the refused message"

	# A refused sign-in, then a good one.
	fresh "$name"
	echo wrong-password > "$SECRET_FILE"
	if sync_mail; then
		fail "$name: a refused sign-in was not reported"
	fi
	if grep -E '^imap [0-9]+ (read SELECT|change) ' "$log" >&2; then
		fail "$name: mail was opened without a sign-in"
	fi
	if grep -rqF -e wrong-password -e "$(sent_as wrong-password)" \
		"$log" "$work/out"; then
		fail "$name: the password was written out"
	fi
	if [ "$name" = gmail ]; then
		grep -q ' auth AUTHENTICATE XOAUTH2' "$log" ||
			fail "gmail: the token was not used as one"
	fi
	echo made-up-password > "$SECRET_FILE"
	sync_mail || fail "$name: run after the refusal"
	unchanged "$name: run after the refusal"
	same "$name: INBOX after the refusal" 3 "$(count "$near")"
done

# The timer's own download, which runs "mbsync -a" on ~/.mbsyncrc.
if [ -n "$fetch" ]; then
	unset XDG_CONFIG_HOME XDG_STATE_HOME
	fresh gmail
	sync_mail || fail "timer setup"
	rm -rf "$HOME/Mail" "$log"
	mkdir -p "$HOME/Mail"
	# Keep only the Gmail account: the made-up server has one sign-in.
	awk '/^# ---- Yahoo/ { exit } { print }' "$work/mbsyncrc" > "$HOME/.mbsyncrc"
	ln -s "$(command -v "$mbsync")" "$work/bin/mbsync"
	"$fetch" once > "$work/out" 2>&1 || fail "timer download"
	unchanged "timer download"
	same "timer download: INBOX" 3 "$(count "$HOME/Mail/gmail")"
	"$fetch" status | grep -q '^last download: .* ok$' ||
		fail "timer download was not recorded"

	# Every connection is cut after two messages: one command gets it all.
	rm -rf "$HOME/Mail" "$log"
	mkdir -p "$HOME/Mail"
	cp "$HOME/.mbsyncrc" "$work/good"
	awk '/^Tunnel / { sub(" --log ", " --fault drop:FETCH:4 --log ") }
		{ print }' "$work/good" > "$HOME/.mbsyncrc"
	"$fetch" once gmail > "$work/out" 2>&1 || fail "cut connections"
	unchanged "cut connections"
	grep -q 'carrying on' "$work/out" || fail "no connection was cut"
	same "cut connections: INBOX" 3 "$(count "$HOME/Mail/gmail")"
	same "cut connections: Work" 1 "$(count "$HOME/Mail/gmail/.Work")"
	near="$HOME/Mail/gmail"
	subjects_once "cut connections"
	cp "$work/good" "$HOME/.mbsyncrc"

	# "check" signs in, lists the folders, and leaves everything as it was.
	rm -rf "$HOME/Mail" "$log"
	mkdir -p "$HOME/Mail"
	before=$("$fetch" status)
	"$fetch" check gmail > "$work/out" 2>&1 || fail "check"
	grep -qx INBOX "$work/out" && grep -qx Work "$work/out" ||
		fail "check did not list the folders"
	unchanged "check"
	[ -z "$(ls -A "$HOME/Mail")" ] || fail "check stored something"
	[ "$before" = "$("$fetch" status)" ] || fail "check was recorded"

	# An ended sign-in: said in one line, without the token.
	echo ended-token > "$SECRET_FILE"
	for what in check once; do
		if "$fetch" "$what" gmail > "$work/out" 2>&1; then
			fail "$what: an ended sign-in was not reported"
		fi
		grep -q 'AUTHENTICATE XOAUTH2' "$work/out" ||
			fail "$what: the sign-in was not named"
		"$fetch" status >> "$work/out"
		if grep -rqF -e ended-token -e "$(sent_as ended-token)" \
			"$work/out" "$log" "$HOME/.local/state"; then
			fail "$what: the token was written out"
		fi
	done
	echo made-up-password > "$SECRET_FILE"

	# Cancelled part way, as Ctrl+\ in tam-clif does: the server holds
	# one answer, the download is stopped, and the next run finishes it.
	rm -rf "$HOME/Mail" "$log"
	mkdir -p "$HOME/Mail"
	awk '/^Tunnel / { sub(" --log ", " --fault hold:FETCH:2 --log ") }
		{ print }' "$HOME/.mbsyncrc" > "$work/held"
	cp "$HOME/.mbsyncrc" "$work/good"
	cp "$work/held" "$HOME/.mbsyncrc"
	"$fetch" once gmail > "$work/out" 2>&1 &
	pid=$!
	tries=0
	until grep -q ' fault ' "$log" 2>/dev/null; do
		tries=$((tries + 1))
		[ "$tries" -lt 200 ] || { kill "$pid"; fail "cancel: no hold"; }
		sleep 0.1
	done
	kill -TERM "$pid"
	code=0
	wait "$pid" || code=$?
	[ "$code" = 143 ] || fail "cancelled download ended with $code"
	got=$(count "$HOME/Mail/gmail")
	[ "$got" -lt 3 ] || fail "cancel came too late to test"
	cp "$work/good" "$HOME/.mbsyncrc"
	"$fetch" once gmail > "$work/out" 2>&1 || fail "run after the cancel"
	unchanged "run after the cancel"
	same "INBOX after the cancel" 3 "$(count "$HOME/Mail/gmail")"
	near="$HOME/Mail/gmail"
	subjects_once "after the cancel"
fi
echo "sync test passed"
