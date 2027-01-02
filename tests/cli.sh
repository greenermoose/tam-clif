#!/bin/sh
# tam-clif CLI checks: version, arguments, config loading, and libc-only link.
set -eu

bin=$1
version=$2
sanitized=${3:-0}

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT INT TERM
export XDG_CONFIG_HOME="$work/config"
mkdir -p "$XDG_CONFIG_HOME/tamlinux/tam-clif"
cfg="$XDG_CONFIG_HOME/tamlinux/tam-clif/tam-clif.ini"

out=$("$bin" --version)
expected="tam-clif $version (libtam "
case "$out" in
	"$expected"*) ;;
	*) echo "FAIL: unexpected --version: $out" >&2; exit 1 ;;
esac

# No args starts on built-in defaults when no config file exists.
"$bin" >/dev/null

# --binds prints effective bindings as four tab-separated fields.
"$bin" --binds >"$work/binds"
grep -Fq "$(printf 'default\tCtrl+Q\tquit\tQuit')" "$work/binds"
grep -Fq "$(printf 'messages\tj\tline-down\tMove down')" "$work/binds"

# Invalid shared actions file fails both --binds and startup with file and line.
act="$XDG_CONFIG_HOME/tamlinux/actions"
cat > "$act" <<'ACT'
version 1.0
bind tam-clif.messages Meta+x archive-message
ACT
if "$bin" --binds >/dev/null 2>"$work/err"; then
	echo "FAIL: Meta chord in actions should fail --binds" >&2
	exit 1
fi
grep -Fq "$act" "$work/err"
grep -Fq "line 2" "$work/err"
if "$bin" >/dev/null 2>"$work/err"; then
	echo "FAIL: Meta chord in actions should fail startup" >&2
	exit 1
fi
rm -f "$act"

# Bad argument is a usage error.
if "$bin" --bogus >/dev/null 2>"$work/err"; then
	echo "FAIL: bad argument should fail" >&2
	exit 1
fi
grep -q '^usage: tam-clif' "$work/err"

# Bad config reports file and line.
cat > "$cfg" <<'INI'
[ui]
unknown_key = yes
INI
if "$bin" >/dev/null 2>"$work/err"; then
	echo "FAIL: unknown key should fail" >&2
	exit 1
fi
grep -q "$cfg" "$work/err"
grep -q "line 2" "$work/err"
grep -q "unknown key 'unknown_key'" "$work/err"

# Built-in defaults after removing bad config.
rm -f "$cfg"
"$bin" >/dev/null

# Discovery is driven by the normal startup path and synthetic stores.
accounts="${cfg%/*}/accounts.ini"
export HOME="$work/home"
for box in "$HOME/one" "$HOME/two" "$HOME/one/.Projects.Linux" \
           "$HOME/one/.Café" "$HOME/two/.SecondOnly"; do
	mkdir -p "$box/cur" "$box/new" "$box/tmp"
done
unsafe="$HOME/one/$(printf '.Bad\033Name')"
mkdir -p "$unsafe/cur" "$unsafe/new" "$unsafe/tmp"
mkdir -p "$HOME/one/.Projects" "$HOME/one/metadata" "$HOME/one/cur/ignored"
ln -s "$HOME/two" "$HOME/one/cur/ignored/.outside"
printf '%s\n' 'From: Fixture Sender <f@example.org>' \
	'Subject: =?utf-8?q?Fixture_subject?=' \
	'Date: Thu, 1 Jan 2026 12:00:00 +0000' '' 'synthetic' \
	> "$HOME/one/new/fixture-message"
printf 'other\n' > "$HOME/two/new/second-account-message"
ln -s "$HOME/two/new/second-account-message" "$HOME/one/cur/linked-message"
cat > "$accounts" <<INI
[account.fixture-one]
maildir = ~/one/
[account.fixture-two]
maildir = $HOME/two
INI
"$bin" >/dev/null
"${bin%/*}/tests/test_session" --accounts "$bin"

reject_account() {
	line=$1
	printf '%s' "$2" > "$accounts"
	if "$bin" >/dev/null 2>"$work/err"; then
		echo "FAIL: invalid accounts.ini succeeded" >&2
		exit 1
	fi
	grep -Fq "$accounts: line $line:" "$work/err"
	if grep -Fq LEAKME "$work/err"; then
		echo "FAIL: diagnostic printed an account value" >&2
		exit 1
	fi
}

: > "$accounts"
"$bin" >/dev/null
header='[account.fixture]'
reject_account 1 '[account.fixture]'
reject_account 1 '[wrong]'
reject_account 1 '[account.bad name]'
reject_account 1 'maildir = LEAKME'
reject_account 2 "$header
copy_to_sent = LEAKME"
reject_account 2 "$header
maildir = LEAKME"
reject_account 2 "$header
maildir = $HOME/one/../two"
reject_account 2 "$header
maildir = $HOME/LEAKME"
reject_account 2 "$header
maildir = $HOME/one/.Projects"
reject_account 3 "$header
maildir = ~/one
maildir = LEAKME"
reject_account 3 "$header
maildir = ~/one
$header"
ln -s "$HOME/one" "$HOME/link"
reject_account 2 "$header
maildir = ~/link"
reject_account 2 "$header
maildir = ~/link/.Projects.Linux"
ln -s "$HOME/two" "$HOME/one/.Linked"
reject_account 2 "$header
maildir = ~/one"
rm "$HOME/one/.Linked"
mkdir "$HOME/one/.Broken"
ln -s "$HOME/two/new" "$HOME/one/.Broken/new"
reject_account 2 "$header
maildir = ~/one"
printf '%s\nmaildir = ~/one\000LEAKME\n' "$header" > "$accounts"
if "$bin" >/dev/null 2>"$work/err"; then
	echo "FAIL: NUL in accounts.ini succeeded" >&2
	exit 1
fi
grep -Fq "$accounts: line 2: contains a NUL byte" "$work/err"
"$bin" --version >/dev/null

if [ "$sanitized" -eq 1 ]; then
	exit 0
fi

rc=0
LC_ALL=C readelf -d "$bin" >"$work/dynamic" || rc=$?
if [ "$rc" -ne 0 ]; then
	echo "FAIL: readelf -d exited $rc" >&2
	exit 1
fi
deps=$(sed -n 's/.*(NEEDED)[^[]*\[\([^]]*\)\].*/\1/p' "$work/dynamic")
[ -n "$deps" ] || {
	echo "FAIL: readelf found no dynamic dependencies" >&2
	exit 1
}
[ "$(printf '%s\n' "$deps" | wc -l)" -eq 1 ] || {
	echo "FAIL: binary links more than one library: $deps" >&2
	exit 1
}
if ! printf '%s\n' "$deps" |
	LC_ALL=C grep -Eq '^(libc\.so|libc\.so\.[0-9]+|libc\.musl-[A-Za-z0-9_-]+\.so\.[0-9]+)$'; then
	echo "FAIL: unexpected dynamic deps: $deps" >&2
	exit 1
fi
