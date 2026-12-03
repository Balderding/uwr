#!/bin/sh
# (the review of step 4) the runs, one at a time, hidden (run2.py sets UWPORT_OFFSCREEN=1)
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
S=0,1,2,3,4,5,6,7,8,9,10,11,12,sweep
$PY -I run2.py step4b > run2-step4b.log 2>&1; echo "step4b $?"
MEASURE2_BEND_EACH_ON=1 $PY -I run2.py step4b_on --only $S > run2-step4b_on.log 2>&1; echo "step4b_on $?"
MEASURE2_BEND_EACH_ON=1 MEASURE2_DOOR_WAY_OFF=1 $PY -I run2.py step4b_noway --only $S > run2-step4b_noway.log 2>&1; echo "step4b_noway $?"
MEASURE2_BEND_EACH_ON=1 MEASURE2_DOOR_GAP_OFF=1 $PY -I run2.py step4b_nogap --only $S > run2-step4b_nogap.log 2>&1; echo "step4b_nogap $?"
MEASURE2_DOOR_WAY_OFF=1 MEASURE2_DOOR_GAP_OFF=1 $PY -I run2.py step4b_off --only $S > run2-step4b_off.log 2>&1; echo "step4b_off $?"
echo all-done
