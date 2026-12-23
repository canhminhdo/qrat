#!/bin/bash
set -eu

# Collect only the models written by this invocation. Never delete *.pm from the caller's directory.
dir="$PWD/$1"
prog=$(basename "$dir")
qrat="$PWD/../src/qrat"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export PRISM_PATH="$dir"
export LC_ALL=C
(
    cd "$work"
    "$qrat" "$dir/$prog.qw" -no-banner < /dev/null
    for model in *.pm; do
        [[ -f "$model" ]] || continue
        echo "== $model"
        cat "$model"
    done
) > "$dir/$prog.out" 2>&1
diff -u "$dir/$prog.expected" "$dir/$prog.out"
