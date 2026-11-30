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

if [ "$sanitized" -eq 1 ]; then
	exit 0
fi

deps=$(readelf -d "$bin" | awk '/NEEDED/ { gsub(/[][]/, "", $NF); print $NF }')
case "$deps" in
	libc.so.*) ;;
	*) echo "FAIL: unexpected dynamic deps: $deps" >&2; exit 1 ;;
esac
[ "$(printf '%s\n' "$deps" | wc -l)" -eq 1 ] || {
	echo "FAIL: more than libc linked: $deps" >&2
	exit 1
}
