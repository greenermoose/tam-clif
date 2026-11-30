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
[ -x "$bin" ] || make -C "$here" >/dev/null

work=$(mktemp -d "${TMPDIR:-/tmp}/tam-clif-try.XXXXXX")
trap 'rm -rf "$work"' EXIT INT TERM

mailbox() {
	mkdir -p "$1/cur" "$1/new" "$1/tmp"
}

# message DIR NUMBER SUBJECT [FLAGS]: one synthetic message. Without
# FLAGS it goes in new/, otherwise in cur/ with ":2,FLAGS".
message() {
	name="$((1764400000 + $2 * 3600)).M$2P4242.playpen"
	if [ $# -ge 4 ]; then
		file="$1/cur/$name:2,$4"
	else
		file="$1/new/$name"
	fi
	{
		printf 'From: Sender %s <sender%s@example.org>\n' "$2" "$2"
		printf 'To: you@example.org\n'
		printf 'Subject: %s\n' "$3"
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
mailbox "$two"
mailbox "$two/.Projects"

i=1
while [ "$i" -le 34 ]; do
	case $((i % 5)) in
		0) message "$one" "$i" "Flagged and read, number $i" FS ;;
		1) message "$one" "$i" "Read but not replied, number $i" S ;;
		2) message "$one" "$i" "Replied to, number $i" RS ;;
		3) message "$one" "$i" "In cur but unread, number $i" "" ;;
		*) message "$one" "$i" "Read message number $i" S ;;
	esac
	i=$((i + 1))
done
while [ "$i" -le 40 ]; do
	message "$one" "$i" "Just arrived, number $i"
	i=$((i + 1))
done
message "$one/.Lists.Tamlinux" 1 "Only INBOX is listed until 0.2.5"
message "$two" 1 "Only the first account is listed until 0.2.5"

export XDG_CONFIG_HOME="$work/config"
mkdir -p "$XDG_CONFIG_HOME/tamlinux/tam-clif"
cat > "$XDG_CONFIG_HOME/tamlinux/tam-clif/accounts.ini" <<INI
[account.personal]
maildir = $one

[account.work]
maildir = $two
INI

echo "Made-up store in $work (removed when tam-clif quits)."
echo "Tab twice to reach Messages, then Up/Down, j/k, Home/End,"
echo "PageUp/PageDown. Ctrl+Q quits."
echo "Press Enter to start."
read -r _
"$bin"
