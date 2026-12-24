// The final picture: the scene (or DLSS's) back from linear light, bright parts rolled off
// toward white instead of clipped, then the light sources' orbs drawn on top at the output size, so
// DLSS never sees them (a tiny very bright dot made them ring and invent colour).
#include "cbuf.hlsli"

Texture2D<float4> src : register(t0);
Texture2D<float> depth : register(t1); // the scene's depth, at the render size
Texture2D<float4> ui : register(t2);   // the interface, post.w window pixels a pixel
#ifdef VKPANEL
Texture2D<float4> pan : register(t3);  // our panel's overlay (the inventory: ui.c's), panel.y window pixels a pixel
Texture2D<float4> ptx : register(t4);  // its smooth text at the window's pixels, premultiplied (ui.c's text layer)
#endif

#ifdef VKPANEL
Texture2D<float4> glowt : register(t5);
#else
Texture2D<float4> glowt : register(t13);   // (t5 is a buffer)
#endif
// glowt: the glow (bloom.hlsl), an eighth of the size

// the glow at a window pixel, smooth between its texels (a cubic B-spline's weights)
float3 glow_at(float2 px) {
    float2 q = px / 8 - 0.5, b = floor(q), f = q - b;
    int2 hi = int2(ceil(outp.xy / 8)) - 1;
    float2 w[4] = {(1 - f) * (1 - f) * (1 - f) / 6, (4 - 6 * f * f + 3 * f * f * f) / 6, (1 + 3 * f + 3 * f * f - 3 * f * f * f) / 6, f * f * f / 6};
    float3 s = 0;
    [unroll] for (int y = 0; y < 4; y++) [unroll] for (int x = 0; x < 4; x++)
        s += glowt.Load(int3(clamp(int2(b) + int2(x - 1, y - 1), int2(0, 0), hi), 0)).rgb * w[x].x * w[y].y;
    return s;
}

float4 vs(uint id : SV_VertexID) : SV_Position {
    float2 p = float2((id << 1) & 2, id & 2);
    return float4(p * float2(2, -2) + float2(-1, 1), 0, 1);
}

uint hash_u(uint v) {
    uint s = v * 747796405u + 2891336453u, w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u;
    return (w >> 22u) ^ w;
}
float lum(float3 c) { return dot(c, float3(0.2126, 0.7152, 0.0722)); }
float depth_of(float w) { return FAR_Z / (FAR_Z - NEAR_Z) - NEAR_Z * FAR_Z / (FAR_Z - NEAR_Z) / w; }
float scene_depth(float2 px) {
    float2 q = clamp(px, 0, outp.xy - 1) * outp.w;
    return depth.Load(int3(int2(q), 0));
}

// the picture at a window pixel. size.w > 0: DLSS was on and failed, so src is the scene at the render size, in the
// top left of its texture: scaled up here, bilinear (before, it was shown 1:1, small in the corner)
float3 picture(float2 px) {
    if (size.w <= 0) return src.Load(int3(px, 0)).rgb;
    float2 q = clamp(px * size.xy / outp.xy - 0.5, 0, size.xy - 1);
    int2 a = int2(q), b = min(a + 1, int2(size.xy) - 1);
    float2 f = q - a;
    return lerp(lerp(src.Load(int3(a, 0)).rgb, src.Load(int3(b.x, a.y, 0)).rgb, f.x),
                lerp(src.Load(int3(a.x, b.y, 0)).rgb, src.Load(int3(b, 0)).rgb, f.x), f.y);
}

// Heat shimmer (gfx2.x): how far the hot air over fires and lava moves what is seen through it, window pixels
float2 shimmer(float2 px) {
    float2 off = 0;
    float A = FAR_Z / (FAR_Z - NEAR_Z), B = NEAR_Z * FAR_Z / (FAR_Z - NEAR_Z);
    float zs = B / max(A - scene_depth(px), 1e-6), t = gfx2.z;
    int n = (int)gfx2.y;
    [loop] for (int k = 0; k < n && k < 16; k++) {
        float4 cc = mul(vp_nojit, float4(heat[k].xyz, 1));
        if (cc.w < 0.3 || zs < cc.w - heat[k].w * 0.5) continue;   // behind the eye; or something stands before the hot air
        float2 sp = float2((cc.x / cc.w * 0.5 + 0.5) * outp.x, (0.5 - cc.y / cc.w * 0.5) * outp.y);
        float unit = outp.z * outp.y * 0.5 / cc.w;                 // window pixels a tile there
        float2 d = (px - sp) / unit;                               // tiles; y down
        float up = -d.y, wide = heat[k].w * (1 + 0.5 * saturate(up)), top = min(1.1, heat[k].w * 4);   // (a small fire: a low, narrow column)
        float in_ = exp(-d.x * d.x / (wide * wide)) * smoothstep(-0.1, 0.12, up) * (1 - smoothstep(top * 0.3, top, up));
        if (in_ < 0.01) continue;
        float2 w = float2(sin(d.y * 34 + t * 9 + k) + 0.6 * sin(d.y * 61 + t * 14 + d.x * 17), 0.5 * sin(d.x * 41 + d.y * 23 + t * 11));
        off += w * in_ * unit * 0.004;
    }
    return off * gfx2.x;
}

float4 ps(float4 pos : SV_Position) : SV_Target {
    float2 ppx = pos.xy;
    if (gfx2.x > 0 && gfx2.y > 0) ppx = clamp(ppx + shimmer(ppx), 0.5, outp.xy - 0.5);
    float3 c = max(picture(ppx) * post.x, 0);
    if (gfx.x > 0) c += glow_at(ppx) * gfx.x;
    // a shoulder: up to 0.6 as it is, above it eased toward the brightest the screen shows: white (1) in SDR; in HDR
    // the monitor's peak (hdrout.z times paper white, as the scene's linear light: the screen shows c^(1/gamma), so
    // its limit is that to the gamma, 1 / (2.2 post.z))
    const bool hdr = hdrout.x > 0.5;
    float top = hdr ? pow(hdrout.z, 1.0 / (2.2 * post.z)) : 1.0;
    float l = lum(c);
    if (l > 0.6) c *= (0.6 + (top - 0.6) * (1 - exp(-(l - 0.6) / (top - 0.6)))) / l;
    c = hdr ? max(pow(c, post.z), 0) : saturate(pow(c, post.z));   // (HDR: past 1, brighter than paper white)
    if (tint.w > 0) c *= tint.rgb; // the original's palette, faded or flashed (uwview.c)
    // the orbs
    int nl = (int)linfo.x;
    for (int k = 0; k < nl; k++) {
        float4 cc = mul(vp_nojit, float4(lpos[k].xyz, 1));
        if (cc.w < 0.05) continue;
        float2 sp = float2((cc.x / cc.w * 0.5 + 0.5) * outp.x, (0.5 - cc.y / cc.w * 0.5) * outp.y);
        float R = 0.05, rpx = R / cc.w * outp.z * outp.y * 0.5;
        float d = distance(pos.xy, sp);
        if (d > rpx * 10 + 6) continue;
        float zf = depth_of(max(cc.w - R, NEAR_Z * 1.5));
        float seen = zf <= scene_depth(sp) + 1e-6 ? 1 : 0;      // its middle, for the glow
        float here = zf <= scene_depth(pos.xy) + 1e-6 ? 1 : 0;  // this pixel, for its disc
        float3 col = lcol[k].rgb / max(max(lcol[k].r, lcol[k].g), max(lcol[k].b, 1e-4));
        float core = saturate(rpx + 0.75 - d) * here;
        float glow = exp(-max(d - rpx, 0) / (rpx * 1.2 + 1.5)) * 0.5 * seen;
        c = lerp(c, lerp(col, 1, 0.7), core);
        c = c + col * glow * (1 - core);
        c = hdr ? max(c, 0) : saturate(c);
    }
    // fine noise, a triangle's shape two steps wide, before the picture is cut to 8 bits: dark light fades without bands
    // (black stays black; the interface, over it, has none)
    if (!hdr && gfx3.w > 0.5) {
        uint s = hash_u((uint)pos.x + hash_u((uint)pos.y + hash_u((uint)eye.w)));
        uint3 a = uint3(s, hash_u(s + 1), hash_u(s + 2));
        float3 r = (a & 0xFFFF) / 65536.0 + (a >> 16) / 65536.0 - 1;
        c = saturate(c + r * saturate(c * 510) / 255);
    }
    // the interface over everything
    float4 u = ui.Load(int3(int2(pos.xy / max(post.w, 1)), 0));
    c = lerp(c, u.rgb, u.a);
#ifdef VKPANEL
    // our panel over it, as uwview.c's ui_blend_overlay and ui.c's ui_text_apply did on the CPU (the fast-UI plan B)
    if (panel.x > 0.5) {
        int2 wp = int2(pos.xy / max(post.w, 1));
        int2 q = wp / max((int)panel.y, 1);
        if (q.x < (int)panel.z && q.y < (int)panel.w) { float4 p = pan.Load(int3(q, 0)); c = lerp(c, p.rgb, p.a); }
        float4 t = ptx.Load(int3(wp, 0));
        c = t.rgb + c * (1 - t.a);
    }
#endif
    // HDR: the picture as the SDR screen would show it (its 2.2 gamma undone: linear light, 1 = paper white), in
    // scRGB (1.0 = 80 nits): paper white's nits / 80; the interface's white lands on paper white
    if (hdr) c = pow(max(c, 0), 2.2) * hdrout.y;
    return float4(c, 1);
}
