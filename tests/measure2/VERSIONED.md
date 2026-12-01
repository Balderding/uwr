# tests\measure2: the sound harness's versioned copy (2026-11-30)

These are the sources and the pass/fail rules of the sound measuring harness "measure2" (README-measure2.md has
how it works). The copy that is built and run lives in work\steps\measure (git-ignored): it holds phonon.dll, the
step01.wav test step, the built measure2.exe and the outputs (out2\, results2-*.json, about 100 MB a run).

- Change the harness in work\steps\measure, then copy the changed files here and commit them, so the rules
  (rules2.py) and the scenes (measure2.c) stay versioned.
- results2-base.md and rules2-base.txt are the baseline on uwr af2859c: 71 PASS, 7 FAIL, 8 SKIP. The FAIL rules are
  kept as written (the plan, work\steps\PLAN-rays-paths.md): later steps must make them pass, never the other way.
- Not run by run-tests.cmd or tools\fxcheck.py (it needs Steam Audio's DLL beside it and takes minutes).
