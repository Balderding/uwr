/* volume_dials.h: every number the fog and smoke's shader is given, by name. One list, read by both sides: volume.hlsl
 * puts it in its constants, render.h makes it the struct VolDials, which volfog.inc fills from the Esc menu's rows.
 * D1 a number, D2, D3 and D4 two, three and four. Four numbers to a line: a group may not run over the end of one
 * (HLSL's packing; tools\vklayout.py checks at every build that both sides agree). */

/* what the ground gives the air: the height of the layer over it (tiles), its warmth (K over the room's air, below 0
   colder), the fog and the smoke it gives off */
D4(water_gives)
D4(lava_gives)

/* the air */
D1(air_drag)        /* coming to rest (1/s) */
D1(air_curl)        /* the small curls put back (vorticity confinement) */
D2(air_draught)     /* the draught's wind (tiles/s along x, z) */
D1(air_sharp)       /* 1: the MacCormack correction */
D1(air_room)        /* the room's air (K) */
D1(air_cools)       /* warm air losing its heat (1/s) */
D1(air_warms)       /* cold air losing its chill (1/s) */
D1(heat_lift)       /* the heat's lift, x the real one */
D1(smoke_weight)    /* the smoke's own */
D1(puff_depth)      /* what fires give off comes in puffs (0..1) */
D1(puff_by_size)    /* 1: at the rate of the flame's width */

D1(puff_beats)      /* 1: the heat comes in the same beats */
D1(fog_settle)      /* the droplets' fall (tiles/s) */
D1(fog_dry)         /* fog drying off in warm air (1/s a K) */
D1(fog_edge_dry)    /* its thin outer parts first (0..1) */
D1(fog_spread)
D1(smoke_spread)
D1(fog_decay)       /* thinning out (1/s) */
D1(smoke_decay)

D1(fog_wisps)       /* the water's haze comes off in wisps (0..1) */
D1(fog_stir)        /* moving air raises more of it (0..1) */
D1(fog_soft)        /* thin wisps hidden (0..1) */
D1(smoke_soft)

/* how they look */
D3(fog_colour)      /* the light it sends back (linear, its brightness in it) */
D1(fog_block)       /* what a tile of it hides; 0: none */
D3(smoke_colour)
D1(smoke_block)
D3(fog_own)         /* the haze's own faint light, seen in the dark */
D1(smoke_glow)      /* smoke brighter toward a light (Henyey-Greenstein's g) */
D4(fog_phase)       /* the droplets' phase function (Jendersie and d'Eon): g of HG, g of Draine, Draine's alpha, its weight */

/* the fine shapes, smaller than a cell */
D1(billow_size)     /* tiles */
D1(billow_core)     /* they spare the thick middle (0..1) */
D1(billow_stretch)  /* drawn out along the air's way (0..1) */
D1(billow_shear)    /* stronger where the air shears (0..1) */
D1(fog_billow)      /* how much of them (0..1) */
D1(smoke_billow)
D1(fog_veils)       /* fog in thin veils (0..1) */
D1(smoke_round)     /* smoke in round puffs (0..1) */

D1(smoke_fine)      /* the smoke's fine detail (0..1) */

/* the light in them */
D1(light_shadows)   /* 1: shadow rays */
D1(light_rays)      /* to each light at each cell */
D1(light_yours)     /* the player's light, x */
D1(light_placed)    /* the placed ones, x */
D1(light_self)      /* it shadows itself */
D1(light_multi)     /* light scattered many times (0..1) */
D1(light_room)      /* the walls' bounced light, x */
D1(light_keep)      /* of the pictures before (0..1) */
D3(spare)
