#!/bin/sh
# (step 4.D(a)) one at a time, hidden (run2.py sets UWPORT_OFFSCREEN=1): the default (Soft shadow edge On), and the row
# Off alone, which must equal step4b in every scene (rules2.py --ref step4b)
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12,sweep
$PY -I run2.py s4dB > run2-s4dB.log 2>&1; echo "s4dB $?"
MEASURE2_SOFT_EDGE_OFF=1 $PY -I run2.py s4dB_off --only $S > run2-s4dB_off.log 2>&1; echo "s4dB_off $?"
$PY -I rules2.py s4dB > rules2-s4dB.txt 2>&1; echo "rules s4dB $?"
$PY -I rules2.py s4dB_off --ref step4b > rules2-s4dB_off.txt 2>&1; echo "rules s4dB_off vs step4b $?"
$PY -I rules2.py s4dB --ref s4dB_off > rules2-s4dB_vs_off.txt 2>&1; echo "rules s4dB vs off $?"
echo all-done
