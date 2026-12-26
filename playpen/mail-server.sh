#!/bin/sh
# Try the made-up mail server that the tests use.
#
#   sh playpen/mail-server.sh
#
# Builds it, starts it on free ports of 127.0.0.1 with three made-up
# messages, and shows its log until Ctrl+C. Then everything is removed. No
# real mail or account is touched.
set -eu

here=$(cd "$(dirname "$0")/.." && pwd)
make -C "$here" build/tests/mail-server >/dev/null

work=$(mktemp -d "${TMPDIR:-/tmp}/tam-clif-server.XXXXXX")
pids=
trap '[ -z "$pids" ] || kill $pids 2>/dev/null || :; rm -rf "$work"' EXIT
trap 'exit 0' INT TERM

mkdir -p "$work/imap/INBOX" "$work/imap/Work"
for n in 1 2 3; do
	printf 'From: Sender %s <sender%s@example.org>\nTo: you@example.org\nSubject: Made-up message %s\n\nHello %s.\n' \
		"$n" "$n" "$n" "$n" > "$work/imap/INBOX/$n.eml"
done

mkfifo "$work/ports"
: > "$work/log"
"$here/build/tests/mail-server" --log "$work/log" "$work" > "$work/ports" &
pids=$!
{ read -r _ _ imap; read -r _ _ smtp; } < "$work/ports"

cat <<TEXT
The store is $work (removed at the end).
Try these in another terminal:

  curl -u you@example.org:made-up-password imap://127.0.0.1:$imap/
  curl -u you@example.org:made-up-password 'imap://127.0.0.1:$imap/INBOX;UID=1'
  curl -u you@example.org:made-up-password --mail-from you@example.org \\
    --mail-rcpt friend@example.org -T $work/imap/INBOX/1.eml smtp://127.0.0.1:$smtp

Every command appears below. Ctrl+C ends it.

TEXT
tail -f "$work/log" &
pids="$pids $!"
wait
