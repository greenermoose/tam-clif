#!/bin/sh
# Regression check: tests/cli.sh must reject a non-zero readelf exit status
# even when stdout contains a valid (NEEDED) libc entry.
set -eu

bin=$1
version=$2
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

mkdir -p "$tmp/bin"
cat >"$tmp/bin/readelf" <<'EOF'
#!/bin/sh
printf ' 0x0000000000000001 (NEEDED)                     Shared library: [libc.so.6]\n'
exit 1
EOF
chmod 755 "$tmp/bin/readelf"

rc=0
PATH="$tmp/bin:$PATH" sh "$script_dir/cli.sh" "$bin" "$version" 0 \
	>"$tmp/out" 2>"$tmp/err" || rc=$?
if [ "$rc" -eq 0 ]; then
	echo "FAIL: cli.sh accepted valid libc line with readelf exit 1" >&2
	exit 1
fi
if ! grep -Fq 'readelf -d exited 1' "$tmp/err"; then
	echo "FAIL: cli.sh failed without reporting readelf exit 1:" >&2
	cat "$tmp/err" >&2
	exit 1
fi
