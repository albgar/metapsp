#!/bin/sh
# Run the reference test suite (tests/data/*.dat with a reference output in
# tests/refs and tests/refs_sr) in non-relativistic and scalar-relativistic
# mode, and check for each run that:
#   - the executable exits normally and prints no ERROR
#   - the output is complete (same last line as the reference)
#   - the all-electron total energy agrees with the reference to TOL
#
# Usage: sh scripts/run_tests.sh   (from any directory; needs src/oncvpspm.x)
# Outputs are left in tests/run/nonrel and tests/run/scalarrel.

TOL=1.0e-7
TESTDIR=$(cd "$(dirname "$0")/../tests" && pwd)
EXE=$TESTDIR/../src/oncvpspm.x

nfail=0
for mode in nonrel scalarrel; do
  # NB: do not name a directory "sr": on case-insensitive file systems it
  # matches the "SR" flag file that switches on the scalar-relativistic mode.
  rundir=$TESTDIR/run/$mode
  refdir=$TESTDIR/refs
  mkdir -p "$rundir" || exit 1
  rm -f "$rundir/SR"
  if [ $mode = scalarrel ]; then refdir=$TESTDIR/refs_sr; echo SR > "$rundir/SR"; fi

  for ref in "$refdir"/*_m.out; do
    name=$(basename "$ref" _m.out)
    out=$rundir/${name}_m.out
    cp "$TESTDIR/data/$name.dat" "$rundir/"
    # stderr kept apart: gfortran may print notes there at STOP (e.g. about
    # IEEE_DENORMAL on x86) that are not part of the output being checked
    (cd "$rundir" && "$EXE" < $name.dat > ${name}_m.out 2> ${name}_m.err)
    status=$?

    msg=""
    [ $status -ne 0 ] && msg="$msg exit-status=$status"
    grep -q ERROR "$out" && msg="$msg ERROR-in-output"
    last_out=$(awk 'NF{l=$0} END{print l}' "$out")
    last_ref=$(awk 'NF{l=$0} END{print l}' "$ref")
    [ "$last_out" != "$last_ref" ] && msg="$msg incomplete-output"
    e_out=$(awk '/all-electron total energy/{print $NF; exit}' "$out" | tr D E)
    e_ref=$(awk '/all-electron total energy/{print $NF; exit}' "$ref" | tr D E)
    awk -v a="$e_out" -v b="$e_ref" -v t=$TOL \
        'BEGIN{d=a-b; if(d<0)d=-d; s=(b<0?-b:b); exit !(a!="" && d<=t*s)}' \
      || msg="$msg Etot($e_out vs ref $e_ref)"

    if [ -z "$msg" ]; then
      printf "ok    %-9s %-12s Etot=%s\n" $mode $name "$e_out"
    else
      printf "FAIL  %-9s %-12s%s\n" $mode $name "$msg"
      grep ERROR "$out" | head -3
      head -20 "$rundir/${name}_m.err"
      nfail=$((nfail+1))
    fi
  done
  rm -f "$rundir/SR"
done

echo "==================="
if [ $nfail -eq 0 ]; then echo "ALL REFERENCE TESTS PASSED"; else echo "$nfail FAILURE(S)"; fi
exit $nfail
