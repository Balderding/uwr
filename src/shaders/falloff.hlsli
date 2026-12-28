// How every light fades and where it ends: the player's, the placed and burning ones, on surfaces, smoke and particles
// (the user, 2026-12-27: "make all lights uniform").
// No light goes past six tiles across the floor from it, a hard edge, whatever its reach and fade on or off, the bounced
// light with it (the user, 2026-12-27: "a hard cut off for the lights at six tiles like the original"). lights.h's
// LIGHT_CUT is the same number.
static const float LIGHT_CUT = 6.0;
float light_fade(float x) { return x < 2 ? 1 - 0.25 * x : x < 3 ? 0.5 - 0.2 * (x - 2) : saturate(0.3 * (4 - x)); }
// dist and reach in tiles; the share is the screen's, so raised to the output's exponent ex
float falloff(float dist, float reach, float ex) { return pow(light_fade(dist * 3.0 / max(reach, 1e-3)), ex); }
