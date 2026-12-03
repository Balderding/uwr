#!/bin/sh
# (step 4) our gains across the sweep, uwacoustic.c alone (no Steam Audio): dB per band, plank and iron
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel)   # the repository
cd "$R/work/steps/measure"
for door in planks iron; do
  MEASURE_DOOR=$door ./measure2.exe . geom 2>/dev/null | grep -E "^W sweep" | awk -v d=$door '{ printf "%s %s %.1f %.1f %.1f flag %s el %s\n", d, $2, 20*log($6+1e-9)/log(10), 20*log($7+1e-9)/log(10), 20*log($8+1e-9)/log(10), $4, $NF }'
done
