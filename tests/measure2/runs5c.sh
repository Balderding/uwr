#!/bin/sh
# (step 5, the delay by the way made exact) as runs5.sh
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12,sweep
$PY -I run2.py s5c > run2-s5c.log 2>&1; echo "s5c $?"
MEASURE2_PATH_DELAY_OFF=1 $PY -I run2.py s5c_off --only $S > run2-s5c_off.log 2>&1; echo "s5c_off $?"
$PY -I rules2.py s5c_off --ref s4dE > rules2-s5c_off_vs_s4dE.txt 2>&1; echo "rules s5c_off vs s4dE $?"
$PY -I rules2.py s5c --ref s5c_off > rules2-s5c_vs_off.txt 2>&1; echo "rules s5c vs s5c_off $?"
$PY -I rules2.py s5c > rules2-s5c.txt 2>&1; echo "rules s5c $?"
echo all-done
