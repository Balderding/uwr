// What a ray finds: the level's triangles (their vertices and vertex numbers), the light reaching the
// surface a ray hit. Shared by the light probes and the scene's per-pixel bounced light (ray tracing High).
// Needs common.hlsli and scene_as (t3) declared first.
struct Vtx { float3 pos; float3 prev; float2 uv; float4 rect; float3 nrm; float4 col; };
StructuredBuffer<Vtx> verts : register(t5);
StructuredBuffer<uint> tri_index : register(t8); // three vertex numbers a triangle

bool lit_by(float3 a, float3 b) {
    float3 d = b - a;
    float len = length(d);
    if (len < 0.08) return true;
    RayQuery<RAY_FLAG_ACCEPT_FIRST_HIT_AND_END_SEARCH | RAY_FLAG_SKIP_CLOSEST_HIT_SHADER | RAY_FLAG_FORCE_OPAQUE> q;
    RayDesc r;
    r.Origin = a, r.Direction = d / len, r.TMin = 0.0, r.TMax = len - 0.06;
    q.TraceRayInline(scene_as, RAY_FLAG_NONE, 0x01, r);
    q.Proceed();
    return q.CommittedStatus() != COMMITTED_TRIANGLE_HIT;
}

// reach_window, but a light's reach counts only where the light itself sees the point (the user: past the torch's
// 3 tiles nothing is seen; a campfire round the corner let bounced torchlight light the far end of a hall), fading
// over the outer 40% of its range as the torch's does
float reach_window_seen(float3 p) {
    float r = 0;
    [loop] for (uint m = 0; m <= 8; m++) {
        uint k = light_at(p, m);
        if (k == NO_LIGHT) break;
        if (k == NO_LIGHT - 1) continue;
        if (k == 0 && lights[0].col.w > 1.5 && rtlim.w < 0) { r = 1; continue; }
        if (length(p.xz - (k == 0 && lights[0].col.w > 1.5 ? lights[0].col.xz : lights[k].pr.xz)) >= LIGHT_CUT) continue;
        if (k == 0 && lights[0].col.w > 1.5) {
            float R = SHADES[(uint)(lights[0].col.w - 2) & 7].w * LIGHT_REACH;   // its level's reach (the original's), as it lights
            if (hdrout.w > 0.5) r = max(r, fade_window(length(p.xz - lights[0].col.xz) * 3.0 * LIGHT_REACH / R));
            else r = max(r, 1 - smoothstep(R - 0.75, R, length(p.xz - lights[0].col.xz)));
            continue;
        }
        float d = length(lights[k].pr.xyz - p) / max(lights[k].pr.w, 1e-3);
        const bool fade = hdrout.w > 0.5;   // (the user's fade, falloff.hlsli: over at 4/3 of the range)
        if ((fade ? d * LIGHT_REACH >= FADE_END : d >= 1) || r >= 1) continue;
        float w = fade ? fade_window(d * 3.0 * LIGHT_REACH) : 1 - smoothstep(0.6, 1.0, d);
        if (w > r && lit_by(p, lights[k].pr.xyz)) r = w;
    }
    return r;
}

// one of the placed lights that reach hp, standing for all of them, through one shadow ray. T_PICK: picked as often as it
// gives light there, so that the strong ones carry the picture (less grain); else each as often as another
float3 one_placed(float3 hp, float3 hl, float3 n, inout uint seed) {
    float3 Ld, src, best = 0, from = 0;
    float d, all = 0, w = 0;
    uint count = 0;
    [branch] if (traced_on(T_PICK)) {
        [loop] for (uint m = 1; m <= 8; m++) {
            uint k = light_at(hl, m);
            if (k == NO_LIGHT) break;
            float3 e = light_term(k, hp, n, n, Ld, d, seed, src);
            float g = lum(e);
            if (g < 1e-5) continue;
            all += g;
            if (rnd(seed) * all < g) best = e, from = src, w = g;
        }
        return w > 0 && lit_by(hl, from) ? best * (all / w) : 0;
    }
    [loop] for (uint c = 1; c <= 8; c++) { if (light_at(hl, c) == NO_LIGHT) break; count++; }
    if (count == 0) return 0;
    best = light_term(light_at(hl, 1 + min(count - 1, (uint)(rnd(seed) * count))), hp, n, n, Ld, d, seed, src);
    return lum(best) > 1e-5 && lit_by(hl, src) ? best * count : 0;
}

// the light reaching the surface at hp (facing n): the lights through shadow rays, and what has bounced there already
float3 light_in(float3 hp, float3 n, StructuredBuffer<float4> pr, float bounce, bool one_light, inout uint seed) {
    float3 inc = 0;
    float3 hl = hp + n * 0.01;
    if (one_light) {
        float3 Ld;
        float d;
        if (light_at(hl, 0) == 0) {
            float3 src;
            float3 e = light_term(0, hp, n, n, Ld, d, seed, src);
            if (lum(e) > 1e-5 && lit_by(hl, src)) inc += e;
        }
        inc += one_placed(hp, hl, n, seed);
    } else {
        [loop] for (uint m = 0; m <= 8; m++) {
            uint k = light_at(hl, m);
            if (k == NO_LIGHT) break;
            if (k == NO_LIGHT - 1) continue;
            float3 Ld;
            float d;
            float3 src;
            float3 e = light_term(k, hp, n, n, Ld, d, seed, src);
            if (lum(e) > 1e-5 && lit_by(hl, src)) inc += e;
        }
    }
    // the light that had already bounced there (the probes): a second bounce and on, unless one is the limit
    if (rtlim.y > 1.5) inc += bounce_at(pr, hp + n * 0.05, n) * bounce * reach_window_seen(hl);
    return inc;
}

// A ray from P along dir: the light it brings back (the surface's colour x the light reaching that surface:
// the lights through shadow rays, and bounce x the probes' bounced light there). one_light: only the torch
// and one of the tile's lights picked at random (counted as all of them), for a ray per pixel.
float3 ray_light(float3 P, float3 dir, StructuredBuffer<float4> pr, float bounce, bool one_light, inout uint seed, out float hit_t) {
    RayQuery<RAY_FLAG_FORCE_OPAQUE> rq;
    RayDesc rd;
    rd.Origin = P, rd.Direction = dir, rd.TMin = 0.005, rd.TMax = rtlim.x; // the bounce rays' reach (rt_ray_length)
    rq.TraceRayInline(scene_as, RAY_FLAG_NONE, 0x01, rd);
    rq.Proceed();
    hit_t = 48;
    if (rq.CommittedStatus() != COMMITTED_TRIANGLE_HIT) return 0;
    hit_t = rq.CommittedRayT();
    uint prim = rq.CommittedPrimitiveIndex();
    float2 b = rq.CommittedTriangleBarycentrics();
    Vtx v0 = verts[tri_index[prim * 3]], v1 = verts[tri_index[prim * 3 + 1]], v2 = verts[tri_index[prim * 3 + 2]];
    float3 w = float3(1 - b.x - b.y, b.x, b.y);
    float3 n = normalize(v0.nrm);
    if (dot(n, dir) >= 0) return 0; // the back of a surface: the ray left the open space
    float3 hp = P + dir * hit_t;
    float2 uv = v0.uv * w.x + v1.uv * w.y + v2.uv * w.z;
    float3 alb = lin((v0.rect.z > 0 ? atlas_at(v0.rect, uv).rgb : float3(1, 1, 1)) * v0.col.rgb);
    return alb * light_in(hp, n, pr, bounce, one_light, seed);
}

// Path tracing (the Esc menu's row, gfx.z bounces): the light followed on from a first ray through that many bounces, each
// surface lit by the lights it sees (one_light's pick) and coloured by its own texture, the next way picked by the cosine.
// What is left after the last one is the probes' (as ray_light's), unless one bounce is the limit.
float3 path_light(float3 P, float3 dir, StructuredBuffer<float4> pr, float bounce, int n, inout uint seed) {
    float3 sum = 0, thr = 1;
    [loop] for (int b = 0; b < n; b++) {
        RayQuery<RAY_FLAG_FORCE_OPAQUE> rq;
        RayDesc rd;
        rd.Origin = P, rd.Direction = dir, rd.TMin = 0.005, rd.TMax = rtlim.x;
        rq.TraceRayInline(scene_as, RAY_FLAG_NONE, 0x01, rd);
        rq.Proceed();
        if (rq.CommittedStatus() != COMMITTED_TRIANGLE_HIT) break;
        uint prim = rq.CommittedPrimitiveIndex();
        float2 bc = rq.CommittedTriangleBarycentrics();
        Vtx v0 = verts[tri_index[prim * 3]], v1 = verts[tri_index[prim * 3 + 1]], v2 = verts[tri_index[prim * 3 + 2]];
        float3 n0 = normalize(v0.nrm);
        if (dot(n0, dir) >= 0) break;
        float3 hp = P + dir * rq.CommittedRayT(), hl = hp + n0 * 0.01;
        float2 uv = v0.uv * (1 - bc.x - bc.y) + v1.uv * bc.x + v2.uv * bc.y;
        float3 alb = lin((v0.rect.z > 0 ? atlas_at(v0.rect, uv).rgb : float3(1, 1, 1)) * v0.col.rgb);
        thr *= alb;
        float3 inc = 0, Ld, src;
        float d;
        if (light_at(hl, 0) == 0) {
            float3 e = light_term(0, hp, n0, n0, Ld, d, seed, src);
            if (lum(e) > 1e-5 && lit_by(hl, src)) inc += e;
        }
        inc += one_placed(hp, hl, n0, seed);
        if (v0.col.a > 1.25 && v0.col.a < 1.35) inc += 2.0;   // lava: its own light
        if (b == n - 1) inc += bounce_at(pr, hp + n0 * 0.05, n0) * bounce * reach_window_seen(hl);
        sum += thr * min(inc, 8.0);   // (a cap: a lone bright path is a speck the cleaner smears)
        float u1 = rnd(seed), u2 = rnd(seed) * 6.2831853, r = sqrt(u1);
        float3 t1 = normalize(cross(n0, abs(n0.y) < 0.99 ? float3(0, 1, 0) : float3(1, 0, 0))), t2 = cross(n0, t1);
        dir = normalize(t1 * (r * cos(u2)) + t2 * (r * sin(u2)) + n0 * sqrt(saturate(1 - u1)));
        P = hl;
    }
    return sum;
}
