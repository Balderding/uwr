# Bench notes (tests/measure2)

- 2026-12-01, s6 (f16eb8e's run): rule 9 "16 by a door" worst tick 1.087 ms (mean 0.288) once, against 0.52-0.69 ms
  before. Re-timed alone: 0.93 and 1.01 ms, then 0.54 ms in s6g. The tick's code (uwacoustic.c) is unchanged since
  538bb0d; taken as machine load (other sessions running). If it shows again under load it becomes a finding (MCP).
