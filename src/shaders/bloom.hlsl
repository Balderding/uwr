// The glow round what is bright (2026-12-23, the Esc menu's Glow row): the shown picture's bright part at an eighth of the
// size (ps_down), blurred there narrow and wide together (ps_blur); present.hlsl lays it over the picture.
#include "cbuf.hlsli"
Texture2D<float4> src : register(t0);
float lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float4 ps_down(float4 pos : SV_Position) : SV_Target {
    int2 b = int2(pos.xy) * 8;
    int2 hi = int2(size.w > 0 ? size.xy : outp.xy) - 1;
    float k = size.w > 0 ? size.x / outp.x : 1;
    float3 sum = 0;
    float ws = 0;
    [unroll] for (int y = 0; y < 4; y++) [unroll] for (int x = 0; x < 4; x++) {
        float3 c = max(src.Load(int3(clamp(int2((b + int2(x, y) * 2 + 1) * k), int2(0, 0), hi), 0)).rgb * post.x, 0);
        float l = max(c.r, max(c.g, c.b)), w = 1 / (1 + l);          // (one very bright dot does not flicker the whole glow)
        c *= smoothstep(0.55, 1.3, l);              // only what is near the brightest or past it, by its strongest colour (lava's orange too)
        sum += c * w, ws += w;
    }
    return float4(sum / ws, 1);
}
float4 ps_blur(float4 pos : SV_Position) : SV_Target {
    int2 p = int2(pos.xy), hi = int2(ceil(outp.xy / 8)) - 1;
    float3 a = 0, b = 0;
    float wa = 0, wb = 0;
    [loop] for (int y = -6; y <= 6; y++) [loop] for (int x = -6; x <= 6; x++) {
        float r2 = x * x + y * y;
        float w = exp(-r2 / 8.0), v = exp(-r2 / 14.0);
        a += src.Load(int3(clamp(p + int2(x, y), int2(0, 0), hi), 0)).rgb * w, wa += w;
        b += src.Load(int3(clamp(p + int2(x, y) * 3, int2(0, 0), hi), 0)).rgb * v, wb += v;
    }
    return float4(a / wa * 0.6 + b / wb * 0.4, 1);
}
