#!/bin/bash
set -eu

qrat="$PWD/../src/qrat"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
export PRISM_PATH="$PWD/checker bin" STORM_PATH="$PWD/checker bin" TMPDIR="$PWD/model files"
mkdir "$PRISM_PATH" "$TMPDIR"

# Validate the real argument boundaries, the completed model and the checker-specific result prefix.
cat > "$PRISM_PATH/prism" <<'CHECKER'
#!/bin/sh
set -eu
case "$0" in
    */prism)
        test "$#" = 7 && test "$6" = -pf || exit 20
        model=$5
        formula=$7
        prefix='Result:'
        ;;
    */storm)
        test "$#" = 4 && test "$1" = --prism && test "$3" = --prop || exit 21
        model=$2
        formula=$4
        prefix='Result (for initial states):'
        ;;
esac
test "$formula" = 'P=? [ F "ResultFlag" ]' || exit 22
grep -q '^label "ResultFlag" = s=1;' "$model" || exit 23
printf '%s\n' "$model" >> paths
printf 'Checking %s\nResultFlag: false\n' "$formula"
case "$MODE" in
    missing) echo "Result:   "; exit 0 ;;
    multiple) printf '%s 0\n' "$prefix" ;;
    failed) printf '%s 0\n' "$prefix"; exit 7 ;;
    signal) kill -TERM "$$" ;;
    verbose) awk 'BEGIN { for(i=0;i<20000;i++) print "progress" }' ;;
esac
printf '  %s 1  \r\n' "$prefix"
CHECKER
chmod +x "$PRISM_PATH/prism"
cp "$PRISM_PATH/prism" "$STORM_PATH/storm"

cat > check.qw <<'PROGRAM'
set show timing off .
prog CHECK is
var q : qubit;
prop ResultFlag := P(q, |1>);
begin
    X[q];
end
pcheck in CHECK with 'P=? [ F "ResultFlag" ]' --backend=PRISM .
pcheck in CHECK with 'P=? [ F "ResultFlag" ]' --backend=Storm --save-model=false .
quit .
PROGRAM
sed -e '/--backend=Storm/d' -e 's/--backend=PRISM/--backend=PRISM --save-model=true/' check.qw > save.qw

run() {
    MODE=$1 "$qrat" "$2" -no-banner < /dev/null > "$3" 2>&1
    grep -q '^Bye\.' "$3"
}

echo old > CHECK.pm
chmod 600 CHECK.pm
run success save.qw saved
grep -q '^Result: 1$' saved
grep -q '^label "ResultFlag" = s=1;' CHECK.pm
test -f "$(find CHECK.pm -perm 600 -print)"
# A marker also detects a silent rewrite with the same model.
echo '// user edit' >> CHECK.pm
cp CHECK.pm reference
run success check.qw first &
pid=$!
run verbose check.qw second
wait "$pid"
for output in first second; do
    grep -q '^Result: 1$' "$output"
    grep -q '^Result (for initial states): 1$' "$output"
done
cmp reference CHECK.pm
test "$(sort -u paths | wc -l)" -eq 5

for mode in failed signal missing multiple; do
    run "$mode" check.qw "$mode"
    if grep -q '^Result' "$mode"; then cat "$mode"; exit 1; fi
    test "$(grep -c 'Error: pcheck:' "$mode")" -eq 2
done
grep -q 'exited with status 7' failed
grep -q 'terminated by signal' signal
grep -q 'no result' missing
grep -q 'multiple results' multiple
cmp reference CHECK.pm

# A failed publication must preserve the destination and skip the checker.
mv CHECK.pm original
ln -s original CHECK.pm
run success save.qw rejected
grep -q 'Cannot replace non-regular model file' rejected
test -L CHECK.pm
cmp original reference
printf '#!/missing/qrat-test-interpreter\n' > "$PRISM_PATH/prism"
run success check.qw startup
grep -q 'Error: pcheck:' startup
grep -q '^Result (for initial states): 1$' startup
test "$(wc -l < paths)" -eq 14
while IFS= read -r model; do
    test ! -e "$model"
done < paths
test -z "$(find . -name '.qrat-*' -print)"
