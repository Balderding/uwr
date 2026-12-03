#!/bin/sh
# (2026-12-01, Distance fall Physics + rule 16 against the edge twin) one at a time, hidden: s8 (Real, as it comes: must
# equal s6 in every scene), s8_phys (MEASURE2_HEAR_CURVE=2: the way made exact for the level), then the rules
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12
sh build2.sh > build2-s8.log 2>&1; echo "build $?"
$PY -I run2.py s8 --only $S,cpu > run2-s8.log 2>&1; echo "s8 $?"
MEASURE2_HEAR_CURVE=2 $PY -I run2.py s8_phys --only $S > run2-s8_phys.log 2>&1; echo "s8_phys $?"
$PY -I rules2.py s8 --ref s6 > rules2-s8_vs_s6.txt 2>&1; echo "rules s8 vs s6 $?"
$PY -I rules2.py s8 > rules2-s8.txt 2>&1; echo "rules s8 $?"
$PY -I rules2.py s8_phys > rules2-s8_phys.txt 2>&1; echo "rules s8_phys $?"
echo all-done
