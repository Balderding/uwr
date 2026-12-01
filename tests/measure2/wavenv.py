"""wavenv.py (harness 2 helper): a float stereo WAV's energy envelope, 10 ms a line, in dB against its peak.
Usage: python -I wavenv.py file.wav [ms per line]"""
import struct, sys, math

f = open(sys.argv[1], 'rb').read()
step = int(sys.argv[2]) if len(sys.argv) > 2 else 10
n = struct.unpack('<I', f[40:44])[0] // 8
x = struct.unpack('<%df' % (2 * n), f[44:44 + 8 * n])
w = 48 * step
rows = []
for i in range(0, n, w):
    e = sum(v * v for v in x[2 * i:2 * (i + w)])
    rows.append((i / 48.0, e))
pk = max(e for _, e in rows) or 1e-30
for t, e in rows:
    print('%7.1f ms %7.1f dB' % (t, 10 * math.log10(e / pk) if e > 0 else -300))
