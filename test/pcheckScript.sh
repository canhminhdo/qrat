#!/bin/bash

# Runs a pcheck fixture with the stub checker in the fixture's directory standing in for PRISM, appends the
# models that QRAT saved (--save-model=true) to its output, and compares the result with the expected output.
DIR=$1
PROG=$(basename "$DIR")
export PRISM_PATH="$PWD/$DIR"
../src/qrat $DIR/${PROG}.qw -no-banner < /dev/null > $DIR/${PROG}.out 2>&1
for model in $(ls *.pm 2> /dev/null | sort); do
    echo "== $model" >> $DIR/${PROG}.out
    cat "$model" >> $DIR/${PROG}.out
    rm -f "$model"
done
diff $DIR/${PROG}.out $DIR/${PROG}.expected > /dev/null 2>&1
