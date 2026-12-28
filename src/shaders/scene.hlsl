// The level, lit only by the light sources. Built three times: with RT defined (hardware ray tracing: shadow
// rays against the scene + bounced light from the probes), with RT and RTHIGH (ray tracing High: a bounce ray
// from every pixel instead of the probes, and the guides DLSS Ray Reconstruction denoises it with), and
// without (shadow rays marched through the tile grid).
#include "common.hlsli"

#ifdef RT
RaytracingAccelerationStructure scene_as : register(t3);
StructuredBuffer<float4> probes : register(t4);
// the cards (objects, creatures, doors) in the ray tracing: their vertices, level.h's Vertex
struct SVtx { float3 pos; float3 prev; float2 uv; float4 rect; float3 nrm; float4 col; };
StructuredBuffer<SVtx> sverts : register(t10);
#include "cardshadow.hlsli"
#ifndef RTHIGH
#define PLAIN   // the picture with nothing in the light's way too, for clean.hlsl
#endif
#include "rthit.hlsli"   // (ray tracing Normal too: lit_by for reach_window_seen)
#endif

struct VI {
    float3 pos : POSITION0; float3 prev : POSITION1; float2 uv : TEXCOORD0; float4 rect : TEXCOORD1;
    float3 nrm : NORMAL; float4 col : COLOR;
};
struct VO {
    float4 pos : SV_Position; float2 uv : TEXCOORD0; nointerpolation float4 rect : TEXCOORD1;
    float3 nrm : NORMAL; float4 cur : TEXCOORD2; float4 prev : TEXCOORD3; float3 wpos : TEXCOORD4; float4 col : COLOR;
};

// colour alpha: 1 the level, 3 a picture card (an object), 4 a glowing card (a burning torch). A card's point
// is its bottom middle, nrm.xy the corner's offset (tiles, right and up); it stands upright facing the eye.
bool is_card(float a) { return a > 2.5 && a < 4.5; }

VO vs(VI i) {
    VO o;
    float3 P = i.pos, PP = i.prev, N = i.nrm;
    if (is_card(i.col.a)) {
        float3 d = eye.xyz - i.pos;
        d.y = 0;
        d = normalize(d + float3(1e-4, 0, 0));
        float3 right = float3(-d.z, 0, d.x), off = right * i.nrm.x + float3(0, i.nrm.y, 0);
        P = i.pos + off, PP = i.prev + off, N = d;
        if (traced_on(T_MOTION)) {   // where the corner was: the picture faced the eye of the frame before
            float2 was = traced.yw - i.prev.xz + float2(1e-4, 0);
            was *= rsqrt(max(dot(was, was), 1e-12));
            PP = i.prev + float3(-was.y * i.nrm.x, i.nrm.y, was.x * i.nrm.x);
        }
    }
    o.pos = mul(vp, float4(P, 1));
    o.cur = mul(vp_nojit, float4(P, 1));
    o.prev = mul(vp_prev, float4(PP, 1));
    o.uv = i.uv, o.rect = i.rect, o.nrm = N, o.wpos = P, o.col = i.col;
    return o;
}

// can the point a see the point b
// The light that gets from a to b: 0 behind a wall; through the cards (objects, creatures, doors: not opaque in the
// ray tracing) only where their pictures are clear; glass (kind 3.3: bottles, potions, flasks) lets it through tinted
// by the glass's colour; what glows (kind 4) and grass (kind 3.22) cast no shadow
// own: a is on a picture
float3 shadow(float3 a, float3 b, bool own) {
#ifdef RT
    float3 d = b - a;
    float len = length(d);
    if (len < 0.08) return 1;
    RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER> q;
    RayDesc r;
    r.Origin = a, r.Direction = d / len, r.TMin = 0.03, r.TMax = len - 0.06;   // (0.03: not the card being lit itself)
    q.TraceRayInline(scene_as, RAY_FLAG_NONE, shadow_mask(), r);
    float3 T = 1;
    while (q.Proceed()) {
        const bool box = q.CandidateType() == CANDIDATE_PROCEDURAL_PRIMITIVE;
        uint p = q.CandidatePrimitiveIndex();
        SVtx v0 = sverts[p * 3];
        float k = v0.col.a, bt = 0;
        if ((k > 3.5 && k < 4.5) || (k > 3.2 && k < 3.24)) continue;   // a flame, a spark, grass: no shadow
        float2 uv;
        if (box) {
            if (!card_across(p, a, r.Direction, r.TMin, r.TMax, own, bt, uv)) continue;
        } else {
            if (turned_card(k)) continue;
            float2 bc = q.CandidateTriangleBarycentrics();
            uv = v0.uv * (1 - bc.x - bc.y) + sverts[p * 3 + 1].uv * bc.x + sverts[p * 3 + 2].uv * bc.y;
        }
        float4 c = v0.rect.z > 0 ? atlas_at(v0.rect, uv) : float4(1, 1, 1, 1);
        if (c.a < 0.5) continue;                               // the picture clear here
        if (k > 3.25 && k < 3.35) {                            // glass: its colour, as thin coloured glass passes it
            float3 g = lin(c.rgb);
            float m = max(max(g.r, g.g), max(g.b, 1e-3));
            T *= lerp(g / m, 1, 0.15) * 0.8;
            if (max(T.r, max(T.g, T.b)) >= 0.02) continue;
        }
        if (box) q.CommitProceduralPrimitiveHit(bt); else q.CommitNonOpaqueTriangleHit();   // opaque: the light stops
    }
    return q.CommittedStatus() != COMMITTED_NOTHING ? 0 : T;
#else
    return visible_grid(a, b);
#endif
}

// how damp the water near by makes this place, 0..1 (the grid's w, level.c grid_damp), smooth from tile to tile; rock has no say
float damp_at(float3 p, float3 Ng) {
    float2 q = p.xz + Ng.xz * 0.25 - 0.5, f = frac(q);   // (a wall: the tile before it)
    float sum = 0, all = 1e-4;
    [unroll] for (int k = 0; k < 4; k++) {
        int2 o = int2(k & 1, k >> 1);
        uint4 t = tile(int2(floor(q)) + o);
        float w = t.x == 0 ? 0 : (o.x ? f.x : 1 - f.x) * (o.y ? f.y : 1 - f.y);
        sum += w * t.w / 255.0, all += w;
    }
    return smoothstep(0, 1, sum / all);
}
// Wet stone (gfx.y): how wet the stone is here, 0..1: by the water wet nearly all over, elsewhere only a faint polish. Damp in broad patches, wettest in the joints and hollows (the
// height map's low places) and on what faces up; walls streaked from above.
float wet_noise(float2 p) {
    float2 i = floor(p), f = p - i;
    f = f * f * (3 - 2 * f);
    int2 c = int2(i);   // (whole numbers: a sine hash rounds apart at the cells' edges and shows them)
    #define WH(o) ((pcg(pcg((uint)(c.x + int(o.x)) + 40503u) + (uint)(c.y + int(o.y))) & 0xFFFF) / 65535.0)
    return lerp(lerp(WH(float2(0, 0)), WH(float2(1, 0)), f.x), lerp(WH(float2(0, 1)), WH(float2(1, 1)), f.x), f.y);
    #undef WH
}
float wetness(float3 p, float3 Ng, float height) {
    float up = saturate(Ng.y);
    float2 q = abs(Ng.y) > 0.5 ? p.xz * 1.3 : float2((p.x + p.z) * 3.0, p.y * 0.7);
    float n = 0.65 * wet_noise(q) + 0.35 * wet_noise(q * 2.7 + 11.3);
    float damp = damp_at(p, Ng);
    float patchy = lerp(0.15, 1.5, damp) * smoothstep(lerp(0.42, 0.1, damp), lerp(0.68, 0.5, damp), n);
    return saturate(patchy * (0.45 + 0.55 * up) * (1.25 - 0.8 * height)) * (Ng.y < -0.5 ? 0.3 : 1);
}
#ifdef RT
// Contact shadows (gfx.w): is an object (never the level itself: the pictures' mask) close by along dir
bool object_near(float3 a, float3 dir, float len) {
    RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER> q;
    RayDesc r;
    r.Origin = a, r.Direction = dir, r.TMin = 0.0, r.TMax = len;
    q.TraceRayInline(scene_as, RAY_FLAG_NONE, SHADOW_CARDS, r);
    while (q.Proceed()) {
        if (q.CandidateType() != CANDIDATE_NON_OPAQUE_TRIANGLE) continue;
        uint p = q.CandidatePrimitiveIndex();
        SVtx v0 = sverts[p * 3], v1 = sverts[p * 3 + 1], v2 = sverts[p * 3 + 2];
        if (v0.col.a > 3.2 && v0.col.a < 4.5) continue;   // grass, glass, flames
        float2 bc = q.CandidateTriangleBarycentrics();
        float2 uv = v0.uv * (1 - bc.x - bc.y) + v1.uv * bc.x + v2.uv * bc.y;
        if (v0.rect.z > 0 && atlas_at(v0.rect, uv).a < 0.5) continue;
        q.CommitNonOpaqueTriangleHit();
    }
    return q.CommittedStatus() == COMMITTED_TRIANGLE_HIT;
}
#endif

// The relief's own shadow on a wall or a floor (the user, 2026-11-14): how much of a light reaches the texel at uv
// past the texture's relief, by its height map (the normal atlas's alpha, NNN_p.png: 1 the stones' faces, low the
// joints). Lt: the way to the light in the texture's axes (x along u, y along v, z out of the face); depth: how far
// the map's white stands proud of its black, in texels. The ray toward the light climbs out of the relief; where the
// height map stands above it, the light is cut (softly: 1/6 of the map's range from clear to dark). Six texels far.
float relief_shadow(float4 rect, float2 uv, float3 Lt, float depth) {
    float len = length(Lt.xy);
    if (Lt.z <= 0 || len < 1e-3 || depth <= 0) return 1;
    float2 d = Lt.xy / len;
    float rise = Lt.z / len / depth;   // the ray's climb a texel, in the height map's units
    if (rise * 0.75 >= 1) return 1;    // too steep for anything to stand in its way
    float h0 = natlas_at(rect, uv).a, lit = 1;
    [unroll] for (int k = 1; k <= 8; k++) {
        float t = k * 0.75;
        lit = min(lit, 1 - saturate((natlas_at(rect, uv + d * t).a - h0 - rise * t) * 6));
    }
    return lit;
}

#ifdef RT
// What a reflection sees along dir (gfx3.y): the level, and the creatures, objects, doors and flames standing in it, their
// clear parts let through; glass is not seen. Pictures nearer than near_ are the mirroring thing itself. hit_t: how far
float3 mirror_light(float3 P, float3 dir, float near_, inout uint seed, out float hit_t) {
    if (gfx3.y > 0.5) {
        RayQuery<RAY_FLAG_SKIP_CLOSEST_HIT_SHADER> q;
        RayDesc r;
        r.Origin = P, r.Direction = dir, r.TMin = 0.005, r.TMax = rtlim.x;
        q.TraceRayInline(scene_as, RAY_FLAG_NONE, 0x03, r);
        while (q.Proceed()) {
            if (q.CandidateType() != CANDIDATE_NON_OPAQUE_TRIANGLE || q.CandidateTriangleRayT() < near_) continue;
            uint p = q.CandidatePrimitiveIndex();
            SVtx v0 = sverts[p * 3], v1 = sverts[p * 3 + 1], v2 = sverts[p * 3 + 2];
            if (v0.col.a > 3.25 && v0.col.a < 3.35) continue;   // glass
            float2 bc = q.CandidateTriangleBarycentrics();
            if (v0.rect.z > 0 && atlas_at(v0.rect, v0.uv * (1 - bc.x - bc.y) + v1.uv * bc.x + v2.uv * bc.y).a < 0.5) continue;
            q.CommitNonOpaqueTriangleHit();
        }
        if (q.CommittedStatus() == COMMITTED_TRIANGLE_HIT && q.CommittedInstanceID() == 1) {
            uint p = q.CommittedPrimitiveIndex();
            SVtx v0 = sverts[p * 3], v1 = sverts[p * 3 + 1], v2 = sverts[p * 3 + 2];
            float2 bc = q.CommittedTriangleBarycentrics();
            float2 uv = v0.uv * (1 - bc.x - bc.y) + v1.uv * bc.x + v2.uv * bc.y;
            float3 c = lin((v0.rect.z > 0 ? atlas_at(v0.rect, uv).rgb : float3(1, 1, 1)) * v0.col.rgb);
            hit_t = q.CommittedRayT();
            if (v0.col.a > 3.5 && v0.col.a < 4.5) return c * 1.3;   // a flame: as it glows itself (ps)
            float3 hp = P + dir * hit_t, n = v0.nrm;
            if (is_card(v0.col.a)) n = eye.xyz - v0.pos, n.y = 0, n += float3(1e-4, 0, 0);   // lit as it is drawn, facing the eye
            n = normalize(n);
            if (!is_card(v0.col.a) && dot(n, dir) > 0) n = -n;
            return c * light_in(hp, n, probes, look.y, false, seed);
        }
    }
    return ray_light(P, dir, probes, look.y, false, seed, hit_t);
}
#endif

struct PO {
    float4 color : SV_Target0; float2 motion : SV_Target1;
#ifdef RTHIGH
    // Ray Reconstruction's guides: diffuse albedo, specular albedo (none: nothing here shines), world normal + roughness
    float4 albedo : SV_Target2; float4 spec : SV_Target3; float4 nrough : SV_Target4;
    float hitd : SV_Target5;   // how far what the surface mirrors is, tiles (0: it mirrors nothing)
#endif
#ifdef PLAIN
    float4 plain : SV_Target2;   // the same light, nothing in its way and nothing mirrored: free of grain; a 0: the picture as it is
#endif
};

// the pond's bed: the texture seen through the water, softer the deeper (four taps r texels apart, in linear light)
float4 bed_at(float4 rect, float2 q, float r) {
    float4 a = atlas_at(rect, q + float2(-r, -r * 0.4)), b = atlas_at(rect, q + float2(r * 0.4, -r));
    float4 c = atlas_at(rect, q + float2(r, r * 0.4)), d = atlas_at(rect, q + float2(-r * 0.4, r));
    return float4(sqrt((a.rgb * a.rgb + b.rgb * b.rgb + c.rgb * c.rgb + d.rgb * d.rgb) * 0.25), a.a);
}

PO shade(VO i) {
    PO o;
#ifdef PLAIN
    o.plain = 0;
#endif
    float2 ma = i.cur.xy / i.cur.w, mb = i.prev.xy / i.prev.w;
    o.motion = (mb - ma) * float2(0.5, -0.5) * size.xy;

    // the surface: its texture coordinates change across the world by T (u) and B (v), in texels per tile
    float3 Ng = normalize(i.nrm), N = Ng;
    float3 dp1 = ddx(i.wpos), dp2 = ddy(i.wpos);
    float2 du1 = ddx(i.uv), du2 = ddy(i.uv);
    float3 p2 = cross(dp2, Ng), p1 = cross(Ng, dp1);
    float3 T = p2 * du1.x + p1 * du2.x, B = p2 * du1.y + p1 * du2.y;
    float det = dot(dp1, p2);
    det = abs(det) > 1e-20 ? det : 1e-20;
    T /= det, B /= det;
    // the relief is geometry now (the textures' relief meshes): no parallax; the normal map adds the fine detail
    float2 uv = i.uv;
    bool card = is_card(i.col.a), wquad = i.col.a > 4.5 && i.col.a < 5.5; // a door, a door frame
    // a door frame (and a secret door) is drawn with the wall's own texture rectangle (atlas rows below 896): it takes the
    // WALL normal map like the stones round it, not the pictures' atlas (which has nothing at those places)
    bool wallpic = wquad && i.rect.y < 896;
    bool relief = linfo.y > 0 && i.rect.z > 0 && !card && (!wquad || wallpic);
    // a wall, a floor, a ceiling (not water, below): its occlusion map and its relief's shadows, with or without its
    // normal map (each its own Esc row)
    bool texrelief = i.rect.z > 0 && !card && (!wquad || wallpic);
    if (wquad && dot(Ng, eye.xyz - i.wpos) < 0) Ng = -Ng, N = -N; // seen from either side
    const bool soft = gfx3.x > 0 && i.rect.z > 0;   // (outp.w: DLSS shows more pixels than are drawn, so finer)
    const float2 sdx = du1 * gfx3.x * outp.w, sdy = du2 * gfx3.x * outp.w;
    float4 c = (soft ? atlas_soft(i.rect, uv, sdx, sdy, !card && (!wquad || wallpic)) : i.rect.z > 0 ? atlas_at(i.rect, uv) : float4(1, 1, 1, 1)) * float4(i.col.rgb, 1);
    if ((card || wquad) && c.a < 0.5) discard;
    // the floors' terrain (level.c: the vertex colour's alpha 1.2 water, 1.3 lava)
    bool water = i.col.a > 1.15 && i.col.a < 1.25, lava = i.col.a > 1.25 && i.col.a < 1.35;
    float tsec = eye.w / 60.0;   // the frame count as time
    // what glows of itself: lava (the original's texture, pulsing slowly, uneven across it) and the glowing pictures
    // (alpha 4: a burning torch, lantern, candle, campfire, an ankh, a spark; doors, frames and wall pictures, alpha 5,
    // are lit like the walls). Both go through the lighting with their normal maps (the user: everything normal-mapped)
    // and their glow is added on top, so their relief shows; they used to return here flat
    bool glowcard = i.col.a > 3.5 && i.col.a < 4.5;
    float3 emit = 0;
    if (lava) {
        float pulse = 0.8 + 0.2 * sin(tsec * 1.7 + i.wpos.x * 2.9 + i.wpos.z * 2.3) + 0.1 * sin(tsec * 3.1 - i.wpos.z * 5.0);
        emit = lin(c.rgb) * 2.0 * pulse;
    } else if (glowcard) emit = lin(c.rgb) * 1.3;
#ifdef RTHIGH
    o.hitd = 0;
    o.albedo = float4(lin(c.rgb), 1), o.nrough = float4(Ng, 1);
    o.spec = lava || glowcard ? float4(0, 0, 0, 1) : float4(look.w * 0.5, look.w * 0.5, look.w * 0.5, 1);
#endif
    float4 nm = natlas_at(i.rect, uv);
    float tao = sprite.z > 0 && texrelief ? texao_at(i.rect, uv) : 1;
    if (soft && texrelief) {   // the bumps and the joints' darkness, averaged along the pixel as the colours
        float2 major;
        int n = soft_taps(sdx, sdy, major);
        if (n > 1) {
            nm = 0, tao = 0;
            [loop] for (int j = 0; j < n; j++) {
                float2 q = uv + major * ((j + 0.5) / n - 0.5);
                nm += natlas_at(i.rect, q) / n, tao += texao_at(i.rect, q) / n;
            }
        }
    }
    float shine = look.w, shine_pow = 24;   // the sheen: the stone's, or the water's (tight, strong)
    // (the user, 2026-11-16: the water is the original texture, flat and still, and only the rings of what touches
    // it move on it: no normal map on it, no swell, no travelling waves bending the bed, no caustics; its sheen and
    // its reflection only on the rings. false: the water as it was before)
    // (the user, 2026-11-17: "we need those water effects and the water needs to be opaque but seem like we are looking
    // into it, not the surface but below it": with the Water row on (fxw.x) the travelling waves and the caustics are
    // back, on the pond below: the waves bend the view of the bed, more the deeper it lies, the caustics play on the
    // bed, and the surface itself shows little (a faint glint, the Fresnel reflection). Water off: still, as above)
    static const bool WATER_PLAIN = true;
    float wdeep = 0;         // the bed's depth under the surface here, tiles
    float wring = 0;   // how much of a ring is here (0: still water)
    // (the user, 2026-11-16: "like looking at a pond: the surface reflects but you are seeing into the water too"):
    // the texture is the pond's BED, a quarter of a tile under a flat surface: seen by the view ray bent into the
    // water (so it slides under the surface as the eye moves), dimmed by the water it is seen through (red first,
    // Beer-Lambert), and the surface takes the reflection by Fresnel (little straight down, much at a low angle)
    // (later that day: "a tiny brown tint layer", and the bed further under: the water itself a little murky, a
    // brown that gathers with the water looked through, lit like the bed; the bed 0.4 of a tile down, was 0.25)
    static const float WATER_DEPTH = 0.5;
    static const float3 WATER_MURK = float3(0.34, 0.22, 0.10);
    float wsoft = 0;         // the bed's softness, texels
    float wmurk = 0;         // how much of the water's own brown lies over the bed here
    float2 wbed = 0;         // the bed's shift under the surface, texels
    float3 wdim = 0.6;       // what of the bed's colour comes through
    float wfr = 0;           // the surface's Fresnel reflectance
    if (water) {
        // water: dark and opaque (the original's texture, darkened), its surface waved by three moving sines (the
        // normal from their slopes), the lights' highlights tight on it, a reflection traced in the ray-traced builds
        relief = false;
        if (WATER_PLAIN) {
            float3 Vw = normalize(eye.xyz - i.wpos);
            float3 Rr = refract(-Vw, Ng, 0.75);
            // (the user: "the texture doesn't look like it is sitting below the surface"): a pond's bed slopes: at
            // the shore (the nearest tile that is not water, the grid's z) it meets the surface, and sinks to
            // WATER_DEPTH 0.7 of a tile out; and what lies deeper is seen softer (four taps, wider with the depth)
            float2 pw = i.wpos.xz;
            int2 c0w = int2(floor(pw));
            float sd = 1;
            [unroll] for (int sz = -1; sz <= 1; sz++)
                [unroll] for (int sx = -1; sx <= 1; sx++) {
                    int2 cw = c0w + int2(sx, sz);
                    if (tile(cw).z != 1) sd = min(sd, length(max(abs(pw - (float2(cw) + 0.5)) - 0.5, 0)));
                }
            float shore = smoothstep(0.0, 0.7, sd);
            float wd = WATER_DEPTH * (0.06 + 0.94 * shore);
            wdeep = wd;
            float down = max(-dot(Rr, Ng), 0.3), path = wd / down;
            float3 s = (Rr - Ng * dot(Rr, Ng)) * path;
            wbed = float2(dot(s, T) / max(dot(T, T), 1e-12), dot(s, B) / max(dot(B, B), 1e-12));
            wfr = 0.02 + 0.98 * pow(1 - saturate(dot(Ng, Vw)), 5);
            wdim = 0.9 * exp(-path * float3(1.2, 0.55, 0.38)) * (1 - wfr);
            wmurk = 1 - exp(-path * 0.32);
            wsoft = 0.12 + 0.3 * shore;
            if (i.rect.z > 0) c = bed_at(i.rect, uv + wbed, wsoft) * float4(i.col.rgb, 1);
            c.rgb *= wdim / 0.6;   // (the 0.6 below)
        }
        // (the user: "too glassy ... I'd rather it be incorporated into the water texture"): the normal is the
        // texture's own (its Laigter normal map, as the floors'), so the highlights and the reflection follow the
        // texture's ripples; only a gentle slow swell from the sines on top of it, and the highlight brighter on the
        // texture's light pixels (their crests), dimmer in its dark ones
        c.rgb *= 0.6;
        float2 w = i.wpos.xz;
        float dxw = 6.0 * cos(w.x * 6.0 + tsec * 1.3) + 4.5 * cos((w.x + w.y) * 9.0 + tsec * 2.1);
        float dzw = 5.0 * cos(w.y * 5.0 - tsec * 1.1) + 4.5 * cos((w.x + w.y) * 9.0 + tsec * 2.1);
        float3 Nw = Ng;
        if (!WATER_PLAIN && linfo.y > 0 && i.rect.z > 0) {
            // (2026-11-16: the original textures' normal maps are smooth at 4x now; the water keeps its ripples by
            // whole texels, as it had them: smooth, its sparkles and the bed seen through it smeared into blobs)
            if (texres.y <= 0) nm = natlas_at(i.rect, floor(uv) + 0.5);
            float3 tn = nm.xyz * 2 - 1;
            tn.xy *= max(linfo.y, 1.0) * 2.5;   /* its Laigter map is faint (half a floor's): made stronger */
            Nw = normalize(normalize(T) * tn.x - normalize(B) * tn.y + Ng * tn.z);
        }
        N = WATER_PLAIN ? Ng : normalize(Nw + float3(-dxw * 0.01, 0, -dzw * 0.01));
        shine = WATER_PLAIN ? 0 : 0.3 * saturate(0.3 + 1.4 * lum(c.rgb) / 0.35), shine_pow = 28;
        if (fxw.x > 0.5) {
            // the effects' water (fx_water): waves travelling across it (four, each its own way and length) and the
            // rings of the splashes (FX_SPLASH: up to 16, two seconds each) bend the surface; what lies under it (the
            // original's texture, its colour cycling kept as the base) is seen through it displaced by that bend
            // (refraction, with or without ray tracing); the caustics are the ray-traced builds' (below)
            float t = fxw.z;
            float2 g = 0;
            static const float4 WV[4] = {float4(0.8, 0.6, 7.0, 1.1), float4(-0.5, 0.86, 11.0, 1.7), float4(0.2, -0.98, 17.0, 2.3), float4(-0.95, -0.3, 23.0, 2.9)};
            [unroll] for (int k = 0; k < 4; k++) g += WV[k].xy * cos(dot(WV[k].xy, w) * WV[k].z + t * WV[k].w) * (0.9 / (k + 1));
            int nr = (int)fxw.y;
            float crest = 0;   // the rings' crests, lighter (the light caught on their slopes)
            for (int j = 0; j < nr && j < 16; j++) {
                float2 dv = w - ripple[j].xy;
                float d = length(dv) + 1e-4, R = 0.7 * ripple[j].z, x = (d - R) / 0.14;
                float env = exp(-ripple[j].z * 1.4) * exp(-x * x) * ripple[j].w;
                g += dv / d * env * cos((d - R) * 45.0) * 5.0;
                crest += env * max(sin((d - R) * 45.0), 0);
            }
            N = normalize(N + float3(-g.x, 0, -g.y) * 0.2);
            // the bed seen through the bent surface: the texture displaced (refraction), a little lighter where the
            // waves face the eye and on the rings' crests
            c = (i.rect.z > 0 ? bed_at(i.rect, uv + wbed + N.xz * (WATER_PLAIN ? 28.0 * wdeep : 14.0), wsoft) : float4(1, 1, 1, 1)) * float4(i.col.rgb, 1);
            c.rgb *= wdim * (1.0 + 0.35 * dot(g, normalize(eye.xz - w + 1e-4)) / 2.0) + 0.0;
            c.rgb *= 1.0 + 1.5 * saturate(crest);
            wring = saturate(crest * 2 + length(g) * 0.3);
            if (WATER_PLAIN) shine = 0.08 + 0.5 * wring; else shine *= 1.6;
        }
    }
    if (water && WATER_PLAIN) c.rgb = lerp(c.rgb, WATER_MURK * i.col.rgb * (1 - wfr), wmurk);
    if (water) texrelief = false;
    if (relief) {
        float3 tn = nm.xyz * 2 - 1;
        tn.xy *= linfo.y;
        N = normalize(normalize(T) * tn.x - normalize(B) * tn.y + Ng * tn.z);
    } else if (linfo.y > 0 && (card || wquad) && i.rect.z > 0) {
        // a picture (an object, a creature, a door): its own normal map, at the same place as its colours
        float2 nuv = uv;
        if (sprite.y > 0) {
            // its height map (the normal atlas's alpha, NAME_p.png): the normal looked up where the view ray meets the
            // relief below the card, (1 - height) x sprite.y texels deep (a small parallax offset; the colours stay)
            float3 Vs = normalize(eye.xyz - i.wpos);
            float3 Vt = float3(dot(Vs, normalize(T)), dot(Vs, normalize(B)), dot(Vs, Ng));
            float depth = 1 - snatlas_at(i.rect, uv).a;
            nuv = uv - Vt.xy / max(abs(Vt.z), 0.3) * depth * sprite.y;
        }
        float3 tn = snatlas_at(i.rect, nuv).xyz * 2 - 1;
        tn.xy *= rtlim.z > 0 ? rtlim.z : linfo.y;
        N = normalize(normalize(T) * tn.x - normalize(B) * tn.y + Ng * tn.z);
        relief = true; // its sheen, as the walls'
    }
    // the checks (render_set_debug 1): the shading normal as a colour, and how far it leans off the surface's
    if (linfo.w > 0.5 && linfo.w < 1.5) { o.color = float4(lin(N * 0.5 + 0.5) * size.z, 1); return o; }
    if (linfo.w > 1.5 && linfo.w < 2.5) { o.color = float4((water ? 1.0 : 0.0).xxx * size.z * 4, 1); return o; }   // the checks: the water's mask

    // wet stone: darker, and a tight highlight and a reflection on it (below), smoother than the dry stone's normals
    float wet = gfx.y > 0 && texrelief && !lava ? gfx.y * wetness(i.wpos, Ng, nm.a) : 0;
    if (wet > 0) {
        c.rgb *= 1 - 0.3 * wet;
        N = normalize(lerp(N, Ng, saturate(1.5 * wet)));   // (water lies level over the stone's grain)
        shine = max(shine, 0.28 * wet), shine_pow = lerp(24, 70, wet), relief = true;
    }

    // a metal thing on the ground (kind 3.15: world.c world_item_metal): its highlights and, traced, what it mirrors
    bool metal = gfx.y > 0 && i.col.a > 3.1 && i.col.a < 3.2;
    if (metal) shine = max(shine, 1.2 * gfx.y), shine_pow = 32;

    // the lights, each seen through a shadow ray (aimed at a random point of the light, so the edges of
    // shadows are soft once DLSS has gathered a few frames); on relief, a stone edge toward the light shades
    uint seed = pcg((uint)i.pos.x * 1973u + (uint)i.pos.y * 9277u + (uint)eye.w * 26699u);
    float3 acc = 0, sheen = 0, acc0 = 0, sheen0 = 0;   // (0: nothing in the way)
    float3 V = normalize(eye.xyz - i.wpos);
    // raised stones (gfx2.w): the rays start above the relief (0.035 of a tile), so that its coarse triangles do not shade
    // themselves in slashes; the stones' own shadows are relief_shadow's, by the finer height map
    float3 pl = i.wpos + Ng * (gfx2.w > 0.5 && texrelief ? 0.04 : 0.01);
    [loop] for (uint m = 0; m <= 8; m++) {
        uint k = light_at(pl, m);
        if (k == NO_LIGHT) break;
        if (k == NO_LIGHT - 1) continue;
        float3 L;
        float d;
        float3 src;
        float3 e = light_term(k, i.wpos, Ng, N, L, d, seed, src);
        if (lum(e) < 1e-5) continue;
        float3 j = float3(rnd(seed), rnd(seed), rnd(seed)) * 2 - 1;
        float3 target = src + normalize(j + 1e-4) * look.x * (lights[k].info.x > 0.5 ? 0.3 : 1) * rnd(seed);   // a flame: its puff
        bool flood = k != 0 && lights[k].info.z > 0.5;   // a flooding light (the moonstone): no shadow, no relief shadow
        float3 vis = (k == 0 && rtlim.w < 0) || flood ? 1 : shadow(pl, target, card);   // full bright: no shadow from the torch
        float edges = 1;   // the relief's own shadow (no rays: no grain)
        // the texture's relief in the light's way (sprite.w: its depth for a 64 texel texture; a floor's 32 half that)
        if (sprite.w > 0 && texrelief && !(k == 0 && rtlim.w < 0) && !flood)
            edges = relief_shadow(i.rect, uv, float3(dot(L, normalize(T)), dot(L, normalize(B)), dot(L, Ng)), sprite.w * i.rect.z / 64.0);
        vis *= edges;
        acc += e * vis, acc0 += e * edges;
        // the sheen: a soft highlight (Blinn-Phong) of the light that reaches here, by the mapped normal; it moves
        // with every bevel and crack, where the diffuse light only dims them a little
        if (shine > 0 && (relief || water)) {
            float3 H = normalize(L + V);
            // (a placed light's highlight is gone before its tiles end: no straight edge on the wet floor)
            float edge = wet > 0 && k != 0 ? 1 - smoothstep(0.55, 1.0, d / max(lights[k].pr.w, 1e-3)) : 1;
            float3 glint = e / max(saturate(dot(N, L)), 0.2) * pow(saturate(dot(N, H)), shine_pow) * shine * edge;
            sheen += glint * vis, sheen0 += glint * edges;
        }
    }
    {   // the lava round the point, within two tiles
        int2 c0 = int2(floor(i.wpos.xz));
        float3 lg = 0;
#ifdef RT
        float4 near3[3] = {(float4)0, (float4)0, (float4)0};   // T_LAVA: the three lava tiles that give most, each through a shadow ray
#endif
        [loop] for (int dz = -2; dz <= 2; dz++)
            [loop] for (int dx = -2; dx <= 2; dx++) {
                float3 Ld;
                float dd;
                if (!lava_near(c0 + int2(dx, dz), i.wpos, Ld, dd)) continue;
#ifdef RT
                if (traced_on(T_LAVA)) {
                    float4 one = float4(Ld * sqrt(dd), saturate(dot(N, Ld) * 0.7 + 0.3) / dd * 0.24);
                    if (one.w > near3[0].w) near3[2] = near3[1], near3[1] = near3[0], near3[0] = one;
                    else if (one.w > near3[1].w) near3[2] = near3[1], near3[1] = one;
                    else if (one.w > near3[2].w) near3[2] = one;
                }
#endif
                lg += LAVA_GLOW * saturate(dot(N, Ld) * 0.7 + 0.3) / dd * 0.24;   // (0.3 until 2026-11-15: the user, "less light, say 20%")
            }
#ifdef RT
        float whole = near3[0].w + near3[1].w + near3[2].w;
        if (traced_on(T_LAVA) && whole > 1e-4) {   // (the lava further off is taken as seen as those three are)
            float got = 0;
            [unroll] for (int q = 0; q < 3; q++) if (near3[q].w > 1e-4) got += near3[q].w * shadow(pl, i.wpos + near3[q].xyz, card).r;
            acc += lg * (got / whole);
        } else
#endif
        acc += lg;
        acc0 += lg;
    }
    float3 refl = 0;
#ifdef RT
    if (wet > 0.02) {   // what the wet stone mirrors, by its Fresnel; a little scattered (the cleaner gathers it)
        float3 Rw = normalize(reflect(-V, N) + (float3(rnd(seed), rnd(seed), rnd(seed)) * 2 - 1) * lerp(0.3, 0.05, wet));
        if (dot(Rw, Ng) < 0.02) Rw = normalize(Rw + Ng * (0.02 - dot(Rw, Ng)));
        float fw = (0.04 + 0.96 * pow(1 - saturate(dot(N, V)), 5)) * wet, hw;
        refl += mirror_light(i.wpos + Ng * 0.02, Rw, 0, seed, hw) * fw;
#ifdef RTHIGH
        o.spec = float4(fw.xxx, 1), o.hitd = hw;
#endif
    }
    if (metal) {
        float3 Rm = reflect(-V, N);
        float hm;
        refl += mirror_light(i.wpos + V * 0.05, Rm, 0.25, seed, hm) * lin(c.rgb) * gfx.y * 1.5;
#ifdef RTHIGH
        if (gfx3.y > 0.5) o.spec = float4(saturate(lin(c.rgb) * gfx.y * 1.5), 1), o.hitd = hm;
#endif
    }
    float touch = 1;   // (on the direct light and, below, the bounced)
    if (gfx.w > 0 && !card && !wquad && !water && !lava) {   // contact shadows: objects close over this point
        float near = 0;
        [unroll] for (int cs = 0; cs < 2; cs++) {
            float a1 = rnd(seed), a2 = rnd(seed) * 6.2831853, ar = sqrt(a1);
            float3 q1 = normalize(cross(Ng, abs(Ng.y) < 0.99 ? float3(0, 1, 0) : float3(1, 0, 0))), q2 = cross(Ng, q1);
            float3 cd = q1 * (ar * cos(a2)) + q2 * (ar * sin(a2)) + Ng * sqrt(saturate(1 - a1));
            near += object_near(pl, cd, 0.32) ? 0.5 : 0;
        }
        touch = max(0, 1 - 1.5 * gfx.w * near);
    }
    if (water) {   // the reflection: what the mirrored view ray sees, lit as it is, by the water's Fresnel
        // a rough surface: the mirrored ray scattered a little each frame (DLSS gathers it into a blur), and weak
        float3 Rd = normalize(reflect(-V, N) + (float3(rnd(seed), rnd(seed), rnd(seed)) * 2 - 1) * (WATER_PLAIN ? 0.07 : 0.18));
        if (Rd.y < 0.02) Rd = normalize(Rd - float3(0, Rd.y - 0.02, 0));
        float fr = WATER_PLAIN ? 0.02 + 0.98 * pow(1 - saturate(dot(N, V)), 5) : 0.04 + 0.96 * pow(1 - saturate(dot(N, V)), 5);
        float ht;
        refl += mirror_light(i.wpos + Ng * 0.02, Rd, 0, seed, ht) * fr * (WATER_PLAIN ? 1.0 : 0.35);
#ifdef RTHIGH
        if (gfx3.y > 0.5) o.spec = float4(fr.xxx, 1), o.hitd = ht;
#endif
    }
#endif
#if defined(RTHIGH)
    // one bounce ray, cosine-distributed about the normal: what it brings back is this point's bounced light
    // (the probes give the bounces after that); Ray Reconstruction takes the noise out
    {
        float u1 = rnd(seed), u2 = rnd(seed) * 6.2831853, r = sqrt(u1);
        float3 t1 = normalize(cross(N, abs(N.y) < 0.99 ? float3(0, 1, 0) : float3(1, 0, 0))), t2 = cross(N, t1);
        float3 dir = normalize(t1 * (r * cos(u2)) + t2 * (r * sin(u2)) + N * sqrt(saturate(1 - u1)));
        if (dot(dir, Ng) < 0.01) dir = normalize(dir - Ng * (2 * dot(dir, Ng) - 0.02));
        float ht;
        float3 back = gfx.z > 0.5 ? path_light(i.wpos + Ng * 0.02, dir, probes, look.y, (int)gfx.z, seed)
                                  : ray_light(i.wpos + Ng * 0.02, dir, probes, look.y, true, seed, ht);
        acc += back * look.y * reach_window_seen(pl);
    }
    o.nrough = float4(N, gfx3.y > 0.5 && (water || metal) ? 0.15 : lerp(1, 0.25, wet));
#elif defined(RT)
    {
        float3 back = bounce_at(probes, i.wpos + Ng * 0.05, N) * look.y * reach_window_seen(pl);
        acc += back, acc0 += back;
    }
#endif
#ifdef RT
    acc *= touch;
    // the effects' water: the caustics, the lights that reach it focused by its waves into bright threads on what lies
    // under (the ray-traced builds only: the light arriving is the traced light)
    if (water && fxw.x > 0.5) {
        float2 q = (i.wpos.xz + N.xz * wdeep) * 3.1 + float2(fxw.z * 0.35, fxw.z * 0.27);
        float k = abs(sin(q.x + sin(q.y * 1.3 + fxw.z * 0.8))) * abs(sin(q.y * 1.1 + sin(q.x * 0.9 - fxw.z * 0.6)));
        float focus = WATER_PLAIN ? lerp(1.0, 0.8 + 1.1 * pow(1 - k, 6), saturate(wdeep * 4)) : 0.75 + 1.1 * pow(1 - k, 6);   // (none at the shore's edge)
        acc *= focus, acc0 *= focus;
    }
#endif
    // (water had a faint light of its own here, 0.03, "never black": taken out 2026-11-13 at the user's word: it must
    // darken with distance like every other texture, not be seen far down a dark passage)
    // the glow of what glows: lava a little brighter where its relief faces up (the crust's tops cooler, the cracks
    // hotter would need the map's height; the facing is the normal map's), the glowing pictures by their own colour
    if (lava) emit *= 0.7 + 0.3 * saturate(N.y);
    // a picture's occlusion map (NAME_o.png): on all the light it takes, the lights' and the bounced (not its glow
    // nor its sheen); sprite.x its strength (0: none, the pictures as before)
    if (sprite.x > 0 && (card || wquad) && !wallpic && i.rect.z > 0) acc *= lerp(1.0, saoatlas_at(i.rect, uv), sprite.x);
    // a wall's or a floor's occlusion map (NNN_o.png: its joints, at the texture's own place in the pictures' AO atlas):
    // on all the light it takes, as the pictures'; sprite.z its strength
    if (sprite.z > 0 && texrelief) acc *= lerp(1.0, tao, sprite.z);
    o.color = float4((lin(c.rgb) * acc + sheen + refl + emit) * size.z, 1);
#ifdef PLAIN
    if (sprite.x > 0 && (card || wquad) && !wallpic && i.rect.z > 0) acc0 *= lerp(1.0, saoatlas_at(i.rect, uv), sprite.x);
    if (sprite.z > 0 && texrelief) acc0 *= lerp(1.0, tao, sprite.z);
    o.plain = float4((lin(c.rgb) * acc0 + sheen0 + emit) * size.z, 1);
#endif
    return o;
}
PO ps(VO i) {
    PO o = shade(i);
#ifdef PLAIN
    if (o.plain.a < 0.5) o.plain = float4(o.color.rgb, 0);
#endif
    return o;
}
