// The traced light cleaned (2026-12-24, the Esc menu's Light cleaning row): shadows, contact shadows, bounced light and
// reflections come from a few random rays a pixel, which show as grain. scene.hlsl (-D RT) draws the picture twice: as the
// rays found it (scene) and with the same light and nothing in its way (plain, free of grain). Only their ratio is cleaned:
// gathered over the frames where the surface was (ps_gather), then smoothed over the same surface (ps_smooth, twice), and
// laid over the plain picture again. So textures and normal maps are never blurred, whatever the effect that made the grain.
// Ray Reconstruction does this itself, better: with it these passes are not drawn.
#include "cbuf.hlsli"
Texture2D<float4> scene : register(t0);   // ps_gather; in ps_smooth the ratio so far
Texture2D<float4> plain : register(t1);   // a: 1 where there is something to clean
Texture2D<float2> motion : register(t2);  // pixels, to where the surface was
Texture2D<float> depth : register(t3);
Texture2D<float4> hist : register(t4);    // last frame's ratio; a: the frames in it x 256 + how far the surface was (tiles)
static const float EPS = 0.002, MAXN = 32;

float lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float far_of(float d) { return NEAR_Z * FAR_Z / (FAR_Z - d * (FAR_Z - NEAR_Z)); }
bool in_view(int2 p) { return all(p >= 0) && all(p < int2(size.xy)); }
float3 ratio(int2 p) {
    float4 pl = plain.Load(int3(p, 0));
    return pl.a > 0.5 ? min(scene.Load(int3(p, 0)).rgb / (pl.rgb + EPS), 64) : 1;
}
// the surface at a pixel as a plane on the screen: 1 / distance changes evenly over a flat one
struct Flat { float w; float2 g; };
float near_of(int2 p) { return 1 / far_of(depth.Load(int3(p, 0))); }
Flat flat_at(int2 p) {
    Flat f;
    f.w = near_of(p);
    float l = f.w - near_of(p - int2(1, 0)), r = near_of(p + int2(1, 0)) - f.w, u = f.w - near_of(p - int2(0, 1)), d = near_of(p + int2(0, 1)) - f.w;
    f.g = float2(abs(l) < abs(r) ? l : r, abs(u) < abs(d) ? u : d);
    return f;
}
// 1: q is on p's surface, 0: on another
float same(Flat f, int2 p, int2 q) {
    if (!in_view(q) || plain.Load(int3(q, 0)).a < 0.5) return 0;
    return saturate(2 - abs(near_of(q) - f.w - dot(f.g, float2(q - p))) / (0.006 * f.w));
}

float4 ps_gather(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy);
    float z = far_of(depth.Load(int3(p, 0)));
    if (plain.Load(int3(p, 0)).a < 0.5) return float4(1, 1, 1, 256 + min(z, 255));
    Flat f = flat_at(p);
    float3 now = ratio(p), m = 0, m2 = 0;
    float ws = 0;
    [loop] for (int y = -2; y <= 2; y++) [loop] for (int x = -2; x <= 2; x++) {
        int2 q = p + int2(x, y);
        float w = x == 0 && y == 0 ? 1 : same(f, p, q);
        if (w <= 0) continue;
        float3 r = ratio(q);
        m += r * w, m2 += r * r * w, ws += w;
    }
    m /= ws;
    float3 sd = sqrt(max(m2 / ws - m * m, 0));
    // the same surface in the last frame, between its four pixels; those of another surface left out
    float2 at = pos.xy + motion.Load(int3(p, 0)) - 0.5;
    int2 b = int2(floor(at));
    float2 t = at - b;
    float4 old = 0;   // a: the frames
    float os = 0;
    [unroll] for (int k = 0; k < 4; k++) {
        int2 o = int2(k & 1, k >> 1), q = b + o;
        if (!in_view(q)) continue;
        float4 h = hist.Load(int3(q, 0));
        float n = floor(h.a / 256), w = (o.x ? t.x : 1 - t.x) * (o.y ? t.y : 1 - t.y);
        if (n < 1 || abs(h.a - n * 256 - z) > 0.05 * z + 0.08) continue;
        old += float4(h.rgb, n) * w, os += w;
    }
    float n = 1;
    float3 was = m;
    if (os > 0.05) {
        old /= os;
        n = min(old.a + 1, MAXN);
        // light that has changed: no further from what the rays say round here now than their own spread
        float3 give = 1.5 * sd + 0.1 * m + 0.05;
        was = clamp(old.rgb, m - give, m + give);
        if (any(abs(was - old.rgb) > give)) n = min(n, 6);
    }
    // the first frames have little behind them: their neighbours stand in
    float3 c = lerp(was, lerp(m, now, saturate(n / 8)), 1 / n);
    return float4(c, floor(n) * 256 + min(z, 255));
}

float3 smooth_at(int2 p, int gap) {
    float4 c = scene.Load(int3(p, 0));
    Flat f = flat_at(p);
    float n = floor(c.a / 256), l = lum(c.rgb), give = (0.8 / sqrt(n) + 0.04) * (l + 0.1);   // (gathered long enough: shadows keep their edges)
    float3 sum = c.rgb;
    float ws = 1;
    [loop] for (int y = -2; y <= 2; y++) [loop] for (int x = -2; x <= 2; x++) {
        if (x == 0 && y == 0) continue;
        int2 q = p + int2(x, y) * gap;
        float w = same(f, p, q);
        if (w <= 0) continue;
        float3 r = scene.Load(int3(q, 0)).rgb;
        w *= exp(-(x * x + y * y) / 3.0) * exp(-abs(lum(r) - l) / give);
        sum += r * w, ws += w;
    }
    return sum / ws;
}
float4 ps_smooth(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy);
    float4 c = scene.Load(int3(p, 0));
    return plain.Load(int3(p, 0)).a < 0.5 ? c : float4(smooth_at(p, 1), c.a);
}
float4 ps_last(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy);
    float4 pl = plain.Load(int3(p, 0));
    return float4(pl.a < 0.5 ? pl.rgb : smooth_at(p, 3) * (pl.rgb + EPS), 1);
}
