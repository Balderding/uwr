// A picture's shadow as if it faced the light (gfx3.z, the Esc row Steady shadows). The pictures stand facing the eye, so
// a light at their side met them edge on and their shadow turned as the eye moved. With it on, a shadow ray leaves the
// pictures' own triangles and meets a box round each (render_vk_rt.h, mask 4) in which the picture is stood across the ray.
// Needs common.hlsli and sverts (t10) first.
static const uint SHADOW_LEVEL = 0x01, SHADOW_CARDS = 0x02, SHADOW_BOXES = 0x04;
uint shadow_mask() { return SHADOW_LEVEL | SHADOW_CARDS | (gfx3.z > 0.5 ? SHADOW_BOXES : 0); }
bool turned_card(float kind) { return gfx3.z > 0.5 && kind > 2.5 && kind < 4.5; }   // its triangles are left to its box

// the box of the picture whose first triangle is p, met by the ray from o along dir (unit): where (t), the picture's place
// there. own: o is on a picture, whose own box (o stands in it) casts nothing on it
bool card_across(uint p, float3 o, float3 dir, float tmin, float tmax, bool own, out float t, out float2 uv) {
    SVtx a = sverts[p * 3], b = sverts[p * 3 + 2];   // its bottom left and top right corners
    t = 0, uv = 0;
    float2 h = dir.xz;
    float hl = length(h);
    if (hl < 1e-3) return false;                     // straight up or down: edge on
    h /= hl;
    float2 rel = a.pos.xz - o.xz;
    float r = max(abs(a.nrm.x), abs(b.nrm.x));
    if (own && dot(rel, rel) < r * r * 1.05 && o.y > a.pos.y + a.nrm.y - 0.02 && o.y < a.pos.y + b.nrm.y + 0.02) return false;
    t = dot(rel, h) / hl;
    if (t <= tmin || t >= tmax) return false;
    float3 at = o + dir * t - a.pos;
    float2 f = float2(dot(at.xz, float2(-h.y, h.x)) - a.nrm.x, at.y - a.nrm.y) / max(float2(b.nrm.x - a.nrm.x, b.nrm.y - a.nrm.y), 1e-5);
    if (any(f < 0) || any(f > 1)) return false;
    uv = lerp(a.uv, b.uv, f);
    return true;
}
