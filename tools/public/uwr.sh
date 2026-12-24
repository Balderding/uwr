#!/bin/sh
# uwr.sh: uwr on Linux, started from the game's own folder (the one with uw.exe / UW.EXE). Everything it prints is
# shown here and added to uwr/logs/uwr.log (past 5 MB that becomes uwr.1.log). Start it with: sh uwr.sh
here=$(cd "$(dirname "$0")" && pwd)
cd "$here" || exit 1
chmod +x ./uwr-linux ./laigter/laigter-cli 2>/dev/null   # (a copy from a Windows disk may have lost the "may run" mark)
mkdir -p uwr/logs
if [ -f uwr/logs/uwr.log ] && [ "$(wc -c < uwr/logs/uwr.log)" -gt 5242880 ]; then
    mv -f uwr/logs/uwr.log uwr/logs/uwr.1.log
fi
LD_LIBRARY_PATH="$here${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}" ./uwr-linux "$@" 2>&1 | tee -a uwr/logs/uwr.log
