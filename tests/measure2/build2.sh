#!/bin/sh
# MEASURE harness 2 build (Git Bash): uwsteam_m2.c made fresh from the game's uwsteam.c (make_m2.py: the hooks and
# the sources' hashes), then measure2.exe from measure2.c + uwsteam_m2.c + the game's own uwnear/uwacoustic/uwacmat/rlog
# (read only). measure2.exe refuses to run once any of those sources changes: run this again then.
R=$(git -C "$(dirname "$0")" rev-parse --show-toplevel); T=${UWR_TOOLS:-$R/../tools}   # the repository; the compilers (UWR_TOOLS)
P=$R/port/win32; D=$R/work/steps/measure
python -I $D/make_m2.py $P/uwsteam.c || exit 1
$T/llvm/23.1.4/bin/clang.exe --target=x86_64-w64-windows-gnu --sysroot=$T/gcc/mingw64 -fuse-ld=lld -O2 -I$P -o $D/measure2.exe $D/measure2.c $D/uwsteam_m2.c $P/uwnear.c $P/uwacoustic.c $P/uwacmat.c $P/rlog.c -lm
