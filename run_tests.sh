#!/bin/bash
# usage: ./run_tests.sh [opt_flags]
OPT="${1:--O2}"
FAIL=0
declare -A OUTFILE
OUTFILE[one]="1.out"
OUTFILE[two]="1.out"
OUTFILE[three]="testans_advance.out"
OUTFILE[four]=""
OUTFILE[five]=""
for t in one two three four five; do
    rm -rf "build/run_$t"; mkdir -p "build/run_$t"
    if ! g++-13 -std=c++17 $OPT -Isrc "data/$t/code.cpp" -o "build/run_$t/a.out" 2> "build/run_$t/compile.log"; then
        echo "[$t] COMPILE FAIL"; tail -20 "build/run_$t/compile.log"; FAIL=1; continue
    fi
    ( cd "build/run_$t" && timeout 120 ./a.out ) > "build/run_$t/stdout.txt" 2>&1
    rc=$?
    if [ $rc -ne 0 ]; then echo "[$t] RUNTIME ERROR rc=$rc"; tail -5 "build/run_$t/stdout.txt"; FAIL=1; continue; fi
    out="build/run_$t/${OUTFILE[$t]}"
    if [ -z "${OUTFILE[$t]}" ]; then out="build/run_$t/stdout.txt"; else
        if [ ! -f "$out" ]; then out="build/run_$t/stdout.txt"; fi
    fi
    tr -d '\r' < "$out" > /tmp/got.txt
    tr -d '\r' < "data/$t/answer.txt" > /tmp/exp.txt
    if cmp -s /tmp/got.txt /tmp/exp.txt; then
        echo "[$t] PASS"
    else
        echo "[$t] FAIL (output differs)"
        cmp /tmp/got.txt /tmp/exp.txt | head -2
        diff /tmp/got.txt /tmp/exp.txt | head -10
        FAIL=1
    fi
done
exit $FAIL
