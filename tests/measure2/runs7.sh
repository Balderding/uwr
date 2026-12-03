#!/bin/sh
# (2026-12-01, Corner echoes Off as it comes) one at a time, hidden: s7 (the new default: scenes, glide, cpu), s7_on
# (the boost On: must equal s6 exactly), then the rules (rule 15's reference: s7 itself, the boost Off)
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12
sh build2.sh > build2-s7.log 2>&1; echo "build $?"
$PY -I run2.py s7 --only $S,glide,cpu > run2-s7.log 2>&1; echo "s7 $?"
MEASURE2_CORNER_ECHO_ON=1 $PY -I run2.py s7_on --only $S > run2-s7_on.log 2>&1; echo "s7_on $?"
$PY -I rules2.py s7_on --ref s6 > rules2-s7_on_vs_s6.txt 2>&1; echo "rules on vs s6 $?"
$PY -I rules2.py s7 --echoref s7 > rules2-s7.txt 2>&1; echo "rules s7 $?"
echo all-done
