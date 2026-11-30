#!/bin/sh
# Command-line checks for the P1 build skeleton.
# usage: sh tests/cli.sh BINARY VERSION [SANITIZED]
set -u

bin=$1
version=$2
sanitized=${3:-0}
failures=0

fail() {
	echo "cli.sh: $*" >&2
	failures=$((failures + 1))
}

out=$("$bin" --version 2>&1) || fail "--version exited $?"
case $out in
"tam-clif $version (libtam "*) ;;
*) fail "unexpected --version output: $out" ;;
esac

if "$bin" --bogus >/dev/null 2>&1; then
	fail "unknown option succeeded"
fi

if "$bin" >/dev/null 2>&1; then
	fail "no argument succeeded"
fi

# Only libc is linked dynamically. Sanitizers add their own runtime.
if [ "$sanitized" != 1 ] && command -v readelf >/dev/null 2>&1; then
	needed=$(readelf -d "$bin" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p')
	case $needed in
	libc.so.*) ;;
	*) fail "linked libraries: $needed" ;;
	esac
fi

if [ "$failures" -ne 0 ]; then
	echo "cli.sh: $failures failure(s)" >&2
	exit 1
fi
echo "cli.sh: all passed"
