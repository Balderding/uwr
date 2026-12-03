#!/bin/sh
# (rule 9, 2026-12-01) the pull at rest stops early: every scene must equal s4dB (rules2.py --ref s4dB), and the CPU
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
PY=${UWR_PYTHON:-${UWR_TOOLS:-$R/../tools}/python315/python.exe}
$PY -I run2.py s4dE > run2-s4dE.log 2>&1; echo "s4dE $?"
$PY -I rules2.py s4dE --ref s4dB > rules2-s4dE_vs_s4dB.txt 2>&1; echo "rules s4dE vs s4dB $?"
$PY -I rules2.py s4dE > rules2-s4dE.txt 2>&1; echo "rules s4dE $?"
echo all-done
