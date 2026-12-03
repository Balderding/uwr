#!/bin/sh
# (step 1 of PLAN-steam-pathing.md) the baseline of rules 14-16 on today's code (32bcfe5): all as it comes, and the
# Corner echoes row alone Off (rule 15's reference). One at a time, hidden.
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12
sh build2.sh > build2-s6pre.log 2>&1; echo "build $?"
$PY -I run2.py s6pre --only $S > run2-s6pre.log 2>&1; echo "s6pre $?"
MEASURE2_CORNER_ECHO_OFF=1 $PY -I run2.py s6pre_ce --only $S > run2-s6pre_ce.log 2>&1; echo "s6pre_ce $?"
$PY -I rules2.py s6pre --echoref s6pre_ce > rules2-s6pre.txt 2>&1; echo "rules $?"
echo all-done
