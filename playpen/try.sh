#!/bin/sh
# Try tam-clif on a made-up mail store.
#
#   sh playpen/try.sh
#
# Builds tam-clif if needed, makes two synthetic accounts with Maildir++
# folders in a temporary directory, opens tam-clif on them, and removes
# everything when tam-clif quits. No real mail or account is touched.
set -eu

here=$(cd "$(dirname "$0")/.." && pwd)
bin="$here/build/tam-clif"
make -C "$here" >/dev/null

work=$(mktemp -d "${TMPDIR:-/tmp}/tam-clif-try.XXXXXX")
trap 'rm -rf "$work"' EXIT INT TERM

mailbox() {
	mkdir -p "$1/cur" "$1/new" "$1/tmp"
}

# message DIR NUMBER SUBJECT [FLAGS]: one synthetic message, sent the
# day before it was delivered. Without FLAGS it goes in new/, otherwise
# in cur/ with ":2,FLAGS".
message() {
	when=$((1764400000 + $2 * 3600))
	name="$when.M$2P4242.playpen"
	if [ $# -ge 4 ]; then
		file="$1/cur/$name:2,$4"
	else
		file="$1/new/$name"
	fi
	{
		printf 'From: Sender %s <sender%s@example.org>\n' "$2" "$2"
		printf 'To: you@example.org\n'
		printf 'Subject: %s\n' "$3"
		printf 'Date: %s\n' "$(LC_ALL=C date -u -d "@$((when - 86400))" -R)"
		printf 'Message-ID: <%s.playpen@example.org>\n' "$2"
		printf '\n'
		printf 'Synthetic message %s for trying tam-clif.\n' "$2"
		n=0
		while [ "$n" -lt "$2" ]; do
			printf 'Line %s of padding so sizes differ.\n' "$n"
			n=$((n + 1))
		done
	} > "$file"
}

one="$work/mail/personal"
two="$work/mail/work"
mailbox "$one"
mailbox "$one/.Lists.Tamlinux"
mailbox "$one/.Receipts"
mailbox "$one/.Archive"
mailbox "$one/.Trash"
mailbox "$one/.Drafts"
mailbox "$two"
mailbox "$two/.Projects"
mailbox "$two/.Archive"
mailbox "$two/.Trash"

i=1
while [ "$i" -le 80 ]; do
	case $((i % 5)) in
		0) message "$one" "$i" "Flagged and read, number $i" FS ;;
		1) message "$one" "$i" "Read but not replied, number $i" S ;;
		2) message "$one" "$i" "Replied to, number $i" RS ;;
		3) message "$one" "$i" "In cur but unread, number $i" "" ;;
		*) message "$one" "$i" "Read message number $i" S ;;
	esac
	i=$((i + 1))
done
while [ "$i" -le 90 ]; do
	message "$one" "$i" "Just arrived, number $i"
	i=$((i + 1))
done
# headers NUMBER LINE...: a new message with exactly these header lines,
# for encoded words and odd cases.
headers() {
	file="$one/new/$((1764400000 + $1 * 3600)).M$1P4242.playpen"
	shift
	{ printf '%s\n' "$@"; printf '\nSynthetic.\n'; } > "$file"
}
headers 91 'From: =?utf-8?b?Wm/DqyDDhW5nc3Ryw7Zt?= <zoe@example.org>' \
	'Subject: =?utf-8?q?Caf=C3=A9_menu_=E2=98=95?=' \
	'Date: Sun, 30 Nov 2025 08:30:00 +0100'
headers 92 'From: =?iso-8859-1?q?Fran=E7ois?= <francois@example.org>' \
	'Subject: =?iso-8859-1?q?R=E9union?= =?iso-8859-1?q?_demain?=' \
	'Date: 30 Nov 25 09:00 EST'
headers 93 'From: "Koi, Eight" <koi@example.org>' \
	'Subject: =?koi8-r?B?8NLJ18XU?= (an unknown charset stays as written)' \
	'Date: Sun, 30 Nov 2025 15:00:00 +0000'
headers 94 'From: nobody@example.org' \
	'X-Note: no Subject and no Date, so the delivery date shows'
headers 95 'From: Escape Artist <esc@example.org>' \
	'Subject: =?utf-8?q?=1B[31mnot_red=1B[0m?= (escapes become marks)' \
	'Date: Sun, 30 Nov 2025 16:00:00 +0000'

# One multipart/alternative so Enter can exercise the pager.
multipart_alt() {
	file="$one/new/$((1764400000 + 96 * 3600)).M96P4242.playpen"
	{
		printf 'From: Mime Demo <mime@example.org>\n'
		printf 'To: you@example.org\n'
		printf 'Subject: Multipart alternative for the pager\n'
		printf 'Date: Sun, 30 Nov 2025 17:00:00 +0000\n'
		printf 'MIME-Version: 1.0\n'
		printf 'Content-Type: multipart/alternative; boundary="bnd"\n'
		printf '\n'
		printf '%s\n' '--bnd'
		printf 'Content-Type: text/plain; charset=utf-8\n'
		printf '\n'
		printf 'Plain part: open with Enter, cycle with ] and [.\n'
		printf '%s\n' '--bnd'
		printf 'Content-Type: text/html; charset=utf-8\n'
		printf '\n'
		printf '<p>HTML part (filtered by cat in playpen)</p>\n'
		printf '%s\n' '--bnd--'
	} > "$file"
}
multipart_alt

# message with a base64 attachment, so S can save a real file.
multipart_mixed() {
	file="$one/new/$((1764400000 + 97 * 3600)).M97P4242.playpen"
	{
		printf 'From: Mime Demo <mime@example.org>\n'
		printf 'To: you@example.org\n'
		printf 'Subject: Mixed with an attachment to save\n'
		printf 'Date: Sun, 30 Nov 2025 18:00:00 +0000\n'
		printf 'MIME-Version: 1.0\n'
		printf 'Content-Type: multipart/mixed; boundary="mix"\n'
		printf '\n'
		printf -- '--mix\n'
		printf 'Content-Type: text/plain; charset=utf-8\n'
		printf '\n'
		printf 'Press S to save hello.txt into this directory.\n'
		printf -- '--mix\n'
		printf 'Content-Type: text/plain\n'
		printf 'Content-Transfer-Encoding: base64\n'
		printf 'Content-Disposition: attachment; filename="hello.txt"\n'
		printf '\n'
		printf 'aGVsbG8gZnJvbSB0YW0tY2xpZg==\n'
		printf -- '--mix--\n'
	} > "$file"
}
multipart_mixed

# A 4-message nested thread and a 2-message subject-fallback thread so 't'
# can exercise collapsing and expanding.
headers 98 'From: Alice <alice@example.org>' \
	'To: you@example.org' \
	'Subject: Threading demo discussion' \
	'Date: Sun, 30 Nov 2025 19:00:00 +0000' \
	'Message-ID: <thread-root@example.org>'
headers 99 'From: Bob <bob@example.org>' \
	'To: you@example.org' \
	'Subject: Re: Threading demo discussion' \
	'Date: Sun, 30 Nov 2025 19:05:00 +0000' \
	'Message-ID: <thread-r1@example.org>' \
	'References: <thread-root@example.org>'
headers 100 'From: Carol <carol@example.org>' \
	'To: you@example.org' \
	'Subject: Re: Threading demo discussion' \
	'Date: Sun, 30 Nov 2025 19:10:00 +0000' \
	'Message-ID: <thread-r1a@example.org>' \
	'References: <thread-root@example.org> <thread-r1@example.org>'
headers 101 'From: Dave <dave@example.org>' \
	'To: you@example.org' \
	'Subject: Re: Threading demo discussion' \
	'Date: Sun, 30 Nov 2025 19:15:00 +0000' \
	'Message-ID: <thread-r2@example.org>' \
	'In-Reply-To: <thread-root@example.org>'
headers 102 'From: Eve <eve@example.org>' \
	'To: you@example.org' \
	'Subject: Subject fallback demo' \
	'Date: Sun, 30 Nov 2025 19:20:00 +0000' \
	'Message-ID: <subj-1@example.org>'
headers 103 'From: Frank <frank@example.org>' \
	'To: you@example.org' \
	'Subject: Re: Subject fallback demo' \
	'Date: Sun, 30 Nov 2025 19:25:00 +0000' \
	'Message-ID: <subj-2@example.org>'

message "$one/.Lists.Tamlinux" 1 "List traffic about Tamlinux"
message "$one/.Lists.Tamlinux" 2 "Another list post" S
message "$one/.Lists.Tamlinux" 3 "Unread on the list"
message "$one/.Receipts" 1 "Order confirmation" S
message "$one/.Receipts" 2 "Shipping notice" FS
message "$two" 1 "Work inbox message" S
message "$two/.Projects" 1 "Project update" S
message "$two/.Projects" 2 "Fresh project note"

export XDG_CONFIG_HOME="$work/config"
mkdir -p "$XDG_CONFIG_HOME/tamlinux/tam-clif"
cat > "$XDG_CONFIG_HOME/tamlinux/tam-clif/accounts.ini" <<INI
[account.personal]
maildir = $one

[account.work]
maildir = $two
INI
cat > "$XDG_CONFIG_HOME/tamlinux/tam-clif/tam-clif.ini" <<INI
[filters]
timeout = 5s
max_output = 1M
text/html = cat
INI

echo "Made-up store in $work (removed when tam-clif quits)."
echo "Tab to Folders, j/k to move, Enter to open a folder."
echo "In Folders, / searches folders by name (Escape clears the filter)."
echo "In Messages: Up/Down, j/k, Home/End, PageUp/PageDown, u/*, t (thread)."
echo "v marks, Ctrl+A marks all, u/* flag the marked set, a archives,"
echo "d trashes, Ctrl+Z undoes and Ctrl+Y redoes the last bulk action."
echo "V cycles the virtual views: all, unread, flagged (select-all and"
echo ":filter stay inside the current view)."
echo "/ searches forward, \\ searches backward, n/N step through matches,"
echo ":filter <text> shows only matches (Escape clears, :filter alone too)."
echo "Enter or Ctrl+O opens the pager; j/k scroll, ]/[ parts, H headers,"
echo "J/K next/prev message, q closes. ] on the multipart message runs"
echo "the playpen text/html = cat filter. S saves the current part as a"
echo "file in this directory (try it on Mixed with an attachment)."
echo "c starts a blank draft, r replies, R replies all, f forwards;"
echo "e edits the open draft in \$EDITOR (or tam-edit), p saves it to"
echo "Drafts, and e with no open draft resumes the Drafts message under"
echo "the cursor. a attaches a file by path (try /etc/hostname), d peels"
echo "the newest attachment and names it, and both work from the pager"
echo "while the draft is open. Ctrl+D discards the draft, and quitting"
echo "with an open draft is refused until it is discarded. Sending"
echo "arrives in 0.5.3."
echo "Ctrl+Q quits."
echo "Press Enter to start."
read -r _
"$bin"
