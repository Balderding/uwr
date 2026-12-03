#!/bin/sh
# (2026-12-01, Echoes wait for the sound) one at a time, hidden: s6 (all on: scenes, glide dry + echo, cpu), s6_off (the
# new row alone Off: must equal s6pre), s6_ce (Corner echoes Off: rule 15's reference), then the rules
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12
sh build2.sh > build2-s6.log 2>&1; echo "build $?"
$PY -I run2.py s6 --only $S,glide,cpu > run2-s6.log 2>&1; echo "s6 $?"
MEASURE2_ECHO_DELAY_OFF=1 $PY -I run2.py s6_off --only $S > run2-s6_off.log 2>&1; echo "s6_off $?"
MEASURE2_CORNER_ECHO_OFF=1 $PY -I run2.py s6_ce --only $S > run2-s6_ce.log 2>&1; echo "s6_ce $?"
$PY -I rules2.py s6_off --ref s6pre > rules2-s6_off_vs_s6pre.txt 2>&1; echo "rules off vs s6pre $?"
$PY -I rules2.py s6 --echoref s6_ce > rules2-s6.txt 2>&1; echo "rules s6 $?"
echo all-done
