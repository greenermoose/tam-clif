#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Runs tam-clif-fetch against a fake mbsync. The fake reports each start on a
# pipe and can be held, so the test waits for events and not for guessed times.
# Usage: sh tests/fetch.sh build/tam-clif-fetch build/tests/fetch-fast
# The second program has a "minute" of 200 ms.
set -eu

real=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
fast=$(cd "$(dirname "$2")" && pwd)/$(basename "$2")
work=$(mktemp -d "${TMPDIR:-/tmp}/tam-clif-fetch.XXXXXX")
timer=
cleanup() {
	[ -z "$timer" ] || kill "$timer" 2>/dev/null || :
	rm -rf "$work"
}
trap cleanup EXIT
export HOME="$work/home" PATH="$work/bin:$PATH" WORK="$work"
unset XDG_CONFIG_HOME XDG_STATE_HOME
mkdir -p "$HOME" "$work/bin"
mkfifo "$work/events" "$work/gate"
# Kept open so that neither side blocks on opening, and reads never see EOF.
exec 8<>"$work/events" 9<>"$work/gate"

cat > "$work/bin/mbsync" <<'FAKE'
#!/bin/sh
if [ "$1" = --list ]; then
	shift
	printf 'INBOX\nodd\033name\n'
fi
[ "$#" = 1 ] || exit 2
echo "$1" > "$WORK/channel"
if [ -s "$WORK/cuts" ]; then # one line per connection: saved, message
	echo start >> "$WORK/starts"
	read -r saved message < "$WORK/cuts"
	sed -i 1d "$WORK/cuts"
	echo "Channels: 1    Boxes: 1    Far: +0 *0 #0 -0    Near: +$saved *0 #0 -0"
	[ -n "$message" ] || exit 0
	echo "$message" >&2
	exit 1
fi
echo "start $$" > "$WORK/events"
[ ! -e "$WORK/hold" ] || read -r _ < "$WORK/gate"
if [ -e "$WORK/leak" ]; then
	echo "IMAP command 'AUTHENTICATE XOAUTH2 c2VjcmV0dG9rZW4=' returned an error: no" >&2
	exit 1
fi
if [ -e "$WORK/refuse" ]; then
	printf 'refused\033[31m\nmore\n' >&2
	exit 1
fi
FAKE
chmod +x "$work/bin/mbsync"

fail() {
	echo "fetch test FAILED: $1" >&2
	exit 1
}

started() { # sets fake to the fake's process id
	line=
	# A missing start fails the test instead of hanging it.
	line=$(timeout 30 head -n 1 <&8) || fail "$1: no download started"
	fake=${line#start }
}

expect() { # what, wanted text, command...
	what=$1 want=$2
	shift 2
	out=$("$@" 2>&1) || :
	case $out in
	*"$want"*) ;;
	*) fail "$what: wanted '$want', got '$out'" ;;
	esac
}

quiet() { # what: no download has started
	if timeout 1 head -n 1 <&8 >/dev/null; then
		fail "$1: a download started"
	fi
}

# Off until turned on.
expect "new" "off" "$real" status
"$real" run || fail "run while off should end quietly"
quiet "off"

expect "bad interval" "usage" "$real" on 0
expect "default" "every 15 minutes" "$real" on
expect "not started" "not running" "$real" status
quiet "on alone"

# The timer downloads at once, then again after the interval.
"$fast" on 1 >/dev/null
"$fast" run 2>"$work/err" &
timer=$!
started "first"
started "second"
expect "one timer" "already running" "$real" run

# A download that takes long is never joined by another.
: > "$work/hold"
started "held"
expect "status" "running (process $timer)" "$real" status
expect "manual while busy" "already running" "$real" once
quiet "overlap"
rm "$work/hold"
echo go >&9
started "after the held one"

# A failure is reported as one harmless line and the timer goes on.
: > "$work/refuse"
started "refused"
started "after a refusal"
expect "record" "failed (1): refused?[31m" "$real" status
rm "$work/refuse"

# Turning it off stops the timer and a download in progress.
: > "$work/hold"
started "last"
"$real" off >/dev/null
wait "$timer" || fail "the timer ended with an error"
timer=
if kill -0 "$fake" 2>/dev/null; then
	fail "mbsync was left running"
fi
rm "$work/hold"
quiet "after off"

# A stop signal does the same, and the next start works.
"$real" on 1440 >/dev/null
: > "$work/hold"
"$real" run &
timer=$!
started "restart"
kill -TERM "$timer"
wait "$timer" || fail "SIGTERM: the timer ended with an error"
timer=
rm "$work/hold"

# A manual download.
"$real" once || fail "once failed"
started "manual"
expect "manual record" " ok" "$real" status

# One account, and nothing that mbsync could read as an option.
"$real" once you@example.org || fail "once for one account failed"
started "one account"
[ "$(cat "$work/channel")" = you@example.org ] ||
	fail "mbsync got $(cat "$work/channel")"
for bad in -a --all .hidden 'a b' 'a:INBOX' ''; do
	code=0
	"$real" once "$bad" >/dev/null 2>&1 || code=$?
	[ "$code" = 2 ] || fail "once '$bad' ended with $code"
done
quiet "refused account names"
"$real" once || fail "once for all failed"
started "all accounts"
[ "$(cat "$work/channel")" = -a ] || fail "once did not ask for all"

# Listing folders: one account, harmless text, and nothing recorded.
before=$("$real" status)
expect "check" "odd?name" "$real" check gmail
started "check"
[ "$(cat "$work/channel")" = gmail ] || fail "check asked for another account"
[ "$before" = "$("$real" status)" ] || fail "check was recorded"
expect "check needs an account" usage "$real" check
expect "check refuses options" usage "$real" check -a
quiet "refused checks"

# Another plug-in's token in mbsync's message is not shown or kept.
: > "$work/leak"
for what in check once; do
	expect "$what: hidden token" "XOAUTH2 ***' returned an error: no" \
		"$real" "$what" gmail
	started "$what with a leak"
done
expect "recorded without the token" "XOAUTH2 ***' returned" "$real" status
rm "$work/leak"

# A cut connection: carry on while each one brings mail.
cuts() { # what, exit status, starts, wanted text; connections on stdin
	cat > "$work/cuts"
	: > "$work/starts"
	code=0
	out=$("$real" once yahoo 2>&1) || code=$?
	[ "$code" = "$2" ] || fail "$1: ended with $code: $out"
	n=$(wc -l < "$work/starts")
	[ "$n" -eq "$3" ] || fail "$1: $n connections instead of $3"
	case $out in
	*"$4"*) ;;
	*) fail "$1: wanted '$4', got '$out'" ;;
	esac
	: > "$work/cuts"
}
cuts "carry on" 0 3 "420 messages downloaded" <<'END'
408 IMAP error: unexpected tag p143--
10 Socket error: secure read from imap.example.org: unexpected EOF
2
END
expect "carry on, record" " ok" "$real" status
cuts "nothing saved" 1 2 "failed (1): IMAP error: unexpected EOF" <<'END'
7 IMAP error: unexpected EOF from server
0 IMAP error: unexpected EOF from server
9
END
cuts "refused" 1 1 "returned an error: [UNAVAILABLE]" <<'END'
84 IMAP command 'UID FETCH 1' returned an error: [UNAVAILABLE] later
9
END
cuts "over a limit" 1 1 "[LIMIT]" <<'END'
84 IMAP error: unexpected BYE response: [LIMIT] Rate limit hit.
9
END
cuts "another fault" 1 1 "cannot be opened" <<'END'
84 Error: channel yahoo: near side box a.b cannot be opened.
9
END

# Stopping it after it carried on stops it for good.
echo "5 IMAP error: unexpected EOF from server" > "$work/cuts"
: > "$work/hold"
"$real" once yahoo > "$work/out" &
timer=$!
started "after the cut" # the second connection, held
grep -q '^5 messages so far' "$work/out" || fail "the count was not shown"
kill -TERM "$timer"
code=0
wait "$timer" || code=$?
timer=
[ "$code" = 143 ] || fail "stopped after carrying on, ended with $code"
if kill -0 "$fake" 2>/dev/null; then
	fail "mbsync outlived a download that had carried on"
fi
rm "$work/hold"
quiet "stopped after carrying on"

# Interrupting a manual download stops mbsync too.
: > "$work/hold"
"$real" once &
timer=$!
started "interrupted manual"
kill -TERM "$timer"
code=0
wait "$timer" || code=$?
timer=
[ "$code" = 143 ] || fail "interrupted once ended with $code"
if kill -0 "$fake" 2>/dev/null; then
	fail "mbsync outlived an interrupted download"
fi
rm "$work/hold"

# A failed manual download says so in its exit status.
: > "$work/refuse"
code=0
"$real" once 2>/dev/null || code=$?
[ "$code" = 1 ] || fail "a refused manual download ended with $code"
started "refused manual"
rm "$work/refuse"

# Idle means asleep: no wakeups between downloads.
"$real" run &
timer=$!
started "idle"
if [ -r "/proc/$timer/status" ]; then
	wakeups() {
		awk '/^voluntary_ctxt_switches/ { print $2 }' "/proc/$timer/status"
	}
	sleep 1 # lets the finished download be collected
	before=$(wakeups)
	sleep 2 # short of the stall limit in make
	after=$(wakeups)
	echo "fetch test: wakeups in 2 idle seconds: $((after - before))"
	[ "$after" = "$before" ] || fail "the idle timer woke up"
fi
kill -TERM "$timer"
wait "$timer" || :
timer=

mode=$(stat -c %a "$HOME/.config/tamlinux/tam-clif/fetch.ini")
[ "$mode" = 600 ] || fail "settings mode is $mode"
echo "fetch test passed"
