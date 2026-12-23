#!/bin/bash
set -eu

work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT

# Compare complete deterministic output including exact values and state counts.
compare() {
    for solver in baseline scc; do
        ../src/qrat -no-banner "-exact-solver=$solver" "$1" </dev/null >"$work/$solver" 2>&1
    done
    diff -u "$work/baseline" "$work/scc"
}

for fixture in mix/interval mix/positive-return classical/unbounded classical/rus-counter; do
    compare "$fixture/${fixture##*/}.qw"
    diff -u "$fixture/${fixture##*/}.expected" "$work/scc"
done

# One attempt fails with probability 1/2, succeeds with 1/4 and retries
# with 1/4. Padding the loop exercises both local elimination methods.
for padding in 0 80; do
    {
        echo 'set show timing off .'
        echo 'set backend dw .'
        echo 'prog RETRY is var a, b : qubit; begin'
        echo 'while M[a] = 0 do'
        for ((i = 0; i < padding; ++i)); do echo 'skip;'; done
        echo 'H[b]; if M[b] = 1 then break; fi; H[a]; od;'
        echo 'end'
        echo 'psearch in RETRY with =>! such that P(a, |1>) .'
        echo 'quit .'
    } > "$work/retry.qw"
    compare "$work/retry.qw"
    grep -Fq 'Result: (1 + 0*w + 0*w^2 + 0*w^3) / (sqrt(2)^0 * 3)' "$work/scc"
done
