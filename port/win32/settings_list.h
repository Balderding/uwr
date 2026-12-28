/* settings_list.h: every row of the Esc menu, once, in the order shown. The renderer (src/uwview.c), the front end
 * (uwfront.c), the sound (uwaudio.c) and the guide (tools/menuguide.py, docs/ESC_MENU.md) all read this list, so a
 * setting's key, range, default, names and help are written here and nowhere else.
 *
 * Included with the SL_ macros defined as the reader wants them (those it leaves out are nothing); settings_kinds.h has
 * the kinds and turns a value into its words.
 *
 *   SL_TAB(name)                      a tab begins
 *   SL_PAGE(id)                       a tab whose rows are made elsewhere (Sprites, Fog and smoke: volfog.inc, Keys)
 *   SL_OWN(id, preset, want, label, help)       a row of the front end with code of its own
 *   SL_VIEWOWN(id, preset, want, label, help)   a row of the renderer with code of its own (uwview.c opt_own)
 *   SL_VIEW(id, key, kind, lo, hi, step, default, shown, times, names, kept, preset, get, set, then, when, label, help)
 *                                     a setting of the renderer: get reads it, set takes v, then runs after a change
 *                                     in the menu, when says whether the row is shown
 *   SL_DIAL(name, key, kind, lo, hi, step, default, shown, times, names, preset, need, then, when, label, help)
 *                                     a setting of the front end and the sound (whole numbers): need is the part of
 *                                     the sound it belongs to, then what a change does (uwfront.c dial_changed)
 *
 * kind: SK_SWITCH, SK_CHOICE (goes round), SK_LADDER (a choice that stops at its ends), SK_NUM; | SK_RESTART: from the
 * next start. shown: a number's format, given value x times. names: a switch's or a choice's words, "Off|On", in the
 * order of kept (what settings.txt holds, "0|1" or words); for a number or a dial the values that have a word, "0=Off".
 * preset: PRESET_ALL in every preset of its tab, at its default unless the preset says otherwise; PRESET_LAST the same, set after
 * the others; PRESET_DEFAULT put back by Default settings alone; PRESET_NO left alone (needs a restart, or is the machine's).
 * want: the text of an own row's default (a * at its end: only the start counts; at its start: anywhere). */
#ifndef SL_TAB
#define SL_TAB(name)
#endif
#ifndef SL_PAGE
#define SL_PAGE(id)
#endif
#ifndef SL_OWN
#define SL_OWN(id, preset, want, label, help)
#endif
#ifndef SL_VIEWOWN
#define SL_VIEWOWN(id, preset, want, label, help)
#endif
#ifndef SL_VIEW
#define SL_VIEW(id, key, kind, lo, hi, step, dflt, shown, times, names, kept, preset, get, set, then, when, label, help)
#endif
#ifndef SL_DIAL
#define SL_DIAL(name, key, kind, lo, hi, step, dflt, shown, times, names, preset, need, then, when, label, help)
#endif

SL_TAB("Game")
SL_OWN(MO_RESUME, PRESET_NO, "", "Resume", "Close this menu and go on playing. Esc does the same.")
SL_OWN(MO_SAVE, PRESET_NO, "", "Save game (F5)", "Opens the save page: pick one of four slots. A slot already used is overwritten.")
SL_OWN(MO_LOAD, PRESET_NO, "", "Load game (F9)", "Opens the load page: pick one of your four saved games. Anything not saved is lost.")
SL_DIAL(D_QUICKSAVE_KEYS, "quicksave_keys", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "Quick save keys", "On: Shift+F5 saves to the slot you last saved to or loaded from, Shift+F9 loads that slot (the keys can be changed on the Keys tab). Until you have saved or loaded once from the menu they do nothing but say so: a quick save never picks a slot itself. Not in a conversation, a cutscene or while falling. Off: Shift+F5 and Shift+F9 open the save and load pages, as before. Default On.")
SL_DIAL(D_KEYCARD, "keycard", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "Key card", "On: F12 shows or hides a card of the most useful keys (moving, fighting and magic, looking and using, the screens, saving, the menu), made from your own keys on the Keys tab, so it is right after any change there. It also shows by itself once, the very first time you play, for 8 seconds or until you press a key. It hides when this menu, the inventory, the map or a conversation opens. Off: no card, and F12 does what it did before. Default On.")
SL_DIAL(D_AUTORUN, "autorun", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "Auto-run key", "On: Num Lock (change it on the Keys tab) walks you forward by itself, exactly as holding W does (hold Shift to run); Num Lock again stops. It also stops when you press a movement key (forward, back or a step to the side), open this menu, the map, the inventory or a conversation, the window loses the focus, you go to another level, die, or a game is loaded. \"Auto-run\" shows in the top-left corner while it is on. Off: Num Lock does what it did before. Default On.")
SL_OWN(MO_NEW, PRESET_NO, "", "New game (title screen)", "Back to the title screen to start a new character. Anything not saved is lost.")
SL_OWN(MO_SETSCREEN, PRESET_NO, "", "Start-up settings (F11)", "Opens the settings screen the game has at its start: mouse capture, mouse-look speed, master volume, the window and its scaling, the folders, recording sessions. F11 closes it.")
SL_OWN(MO_QFADES, PRESET_NO, "", "Quick fades", "On: the map and the game's screens fade in at once. Off: the original's half-second fades. Default On.")
SL_OWN(MO_SEENMAP, PRESET_NO, "", "Map what I saw", "On: the map shows every place you have seen in the 3D view, kept with your saves. Off: the original's map alone, which only marks what its own narrow, short view saw. Default On.")
SL_OWN(MO_MAPARROWS, PRESET_NO, "", "Map level arrows", "Levels 1 to 8: the map's arrows stop at the last level that has a map. Original: they go on to level 99, every page past 8 blank.")
SL_DIAL(D_JOURNAL, "journal", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "Conversation journal", "On: every conversation's text (what was said to you, and the answers you chose) is kept with your saved games, with who, the level and the day. T opens the journal: the people you talked to, newest first; choose one to read every talk with them. Off: nothing is kept, as the original. Default On.")
SL_OWN(MO_MAPNOTES, PRESET_NO, "", "Map notes kept right", "On: notes you erase stay erased and every note you keep is kept. Off: the original's faults (an erased last note comes back, of two erased notes in a row one stays). Default On.")
SL_OWN(MO_LOGDETAIL, PRESET_NO, "", "Log detail", "How much the game writes to uwr.log. Normal is enough unless you are chasing a problem.")
SL_OWN(MO_QUICKQUIT, PRESET_NO, "", "Quick quit", "On: when you quit, the game closes at once and leaves the graphics card's clean-up to Windows; since the November 2026 Windows and NVIDIA update the full clean-up crashes inside NVIDIA's DLSS. Off: the full clean-up, as before. Default On.")
SL_DIAL(D_FIRST_START_PROGRESS, "first_start_progress", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "First-start progress", "On: the very first start, while the relief maps are made from your game's pictures (once, a few seconds to a few minutes), shows how far it has got in the window's title. Off: the window waits blank until they are made, as before. Default On.")
SL_OWN(MO_QUIT, PRESET_NO, "", "Quit the game", "Closes the game at once, without asking. Anything not saved is lost.")

SL_TAB("Display")
SL_OWN(MO_DISPLAY, PRESET_NO, "", "Display", "Ours: the new 3D view with everything we added. The original's: the 1992 game as it was, all our changes off, its own keys.")
SL_OWN(MO_FULL, PRESET_NO, "", "Full screen", "On: the game fills the whole screen. Off: it runs in a window.")
SL_VIEW(MO_FOV, "fov", SK_NUM, 50, 120, 5, 85, "%d", 1, "", "", PRESET_ALL, S.fov, S.fov = v, (void)0, 1,
        "Field of view", "How wide an angle you see: 50 to 120 degrees, in steps of 5. Higher shows more at the sides. Default 85.")
SL_VIEW(MO_SMOOTH, "smooth_motion", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, smooth_on, smooth_on = v != 0, (void)0, 1,
        "Smooth motion", "On: the camera glides between the game's movement steps. Off: it jumps from step to step. Default On.")
SL_VIEW(MO_RVSYNC, "vsync", SK_SWITCH | SK_RESTART, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_NO, S.vsync, S.vsync = v != 0, (void)0, 1,
        "Vertical sync", "On: each picture waits for the screen's refresh, so there is no tearing. Off: pictures go out as soon as they are made. From the next start. Default On.")
SL_OWN(MO_FADE, PRESET_ALL, "5 s", "Message fade", "Seconds the message box stays on screen after the newest message: 2 to 30, or Never (it stays). Default 5.")
SL_OWN(MO_DOORSTEP, PRESET_ALL, "On", "Shut doors from close up", "On: a door you shut while standing just inside its swing still shuts. Off: as the original, it swings open again.")
SL_OWN(MO_DOORPICK, PRESET_ALL, "On", "Easier door targeting", "On: point at a door's frame, or its open leaf from any side, to use it. Off: as the original, the leaf only.")
SL_OWN(MO_DOORCUE, PRESET_ALL, "On", "Door blocked message", "On: a message tells you when a door swings open again because you stand in its way. Step back and it shuts.")
SL_VIEWOWN(MO_FONT, PRESET_NO, "", "Font", "The letters of the whole interface: an easy-to-read font of your choice, or The game's own. Default Calibri (when the system has it).")
SL_VIEWOWN(MO_FONTSIZE, PRESET_ALL, "*(80%)", "Font size", "Size of the interface's letters, in steps of 5%. 100% is the size picked for your screen resolution. Default 80%.")
SL_VIEW(MO_MENUFONT, "menu_font", SK_SWITCH, 0, 1, 1, 0, "", 1, "Smooth|The original's", "smooth|original", PRESET_ALL, menu_font_original, menu_font_original = v != 0, (void)0, 1,
        "Menu text", "This menu's letters: Smooth (easy to read, the default) or the original game's small capitals.")
SL_VIEW(MO_MENUBG, "menu_background", SK_SWITCH, 0, 1, 1, 0, "", 1, "Solid colour|Leather", "solid|leather", PRESET_ALL, menu_leather, (menu_leather = v != 0, md_set_solid(!menu_leather)), (void)0, 1,
        "Menu background", "What lies behind this menu's rows and text: Solid colour (dark, easiest to read, the default) or Leather, the game's own.")
SL_DIAL(D_MENU_ORDER, "menu_order", SK_SWITCH, 0, 1, 1, 0, "", 1, "0=Tabs|1=A-Z", PRESET_NO, DN_ALWAYS, DT_OWN, 1,
        "Menu order", "Tabs: the rows sorted into tabs, as always. A-Z: one list of every row in alphabetical order, its tab after it; type letters to find a row. Default Tabs.")
SL_VIEW(MO_MENUFAST, "menu_quick", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, md_get_fast(), md_set_fast(v != 0), (void)0, 1,
        "Quick menu drawing", "On: this menu is drawn again only when something in it changes, and the pointer moves at the game's full speed. Off: the whole menu is drawn again every frame, which can make the pointer jerky. Default On.")
SL_VIEW(MO_CONVFAST, "conv_fast", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, uwv_conv_fast_on(), uwv_conv_fast(v != 0), (void)0, 1,
        "Quick conversation drawing", "On: the conversation screen's pieces of the original's picture are laid down without the slow pixel-by-pixel loops (the picture is the same, pixel for pixel). Off: drawn as before. Default On.")
SL_VIEW(MO_INVFAST, "inv_gpu", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, inv_gpu, inv_gpu = v != 0, (void)0, 1,
        "Quick inventory drawing", "On: the graphics card lays the inventory panel over the picture, so the game keeps its full frame rate with the inventory open. Off: the panel is laid over the whole picture by the processor every frame, as before (about 11 ms a frame at 2560x1440). Default On.")
SL_VIEW(MO_SYSPTR, "sys_pointer", SK_SWITCH, 0, 1, 1, 1, "", 1, "Drawn|System", "0|1", PRESET_ALL, ui_sys_pointer_on(), ui_sys_pointer_set(v != 0), (void)0, 1,
        "Pointer in menus", "System: in this menu and the inventory the pointer is the system's own, which moves as smoothly as your mouse whatever the game's frame rate (it looks the same: the game's cross, or the thing you carry). Drawn: the game draws it into its picture, as before, so it moves only as often as a frame is drawn. Default System.")
SL_VIEW(MO_CONVFONT, "conv_font", SK_SWITCH, 0, 1, 1, 0, "", 1, "Smooth|Original", "smooth|original", PRESET_ALL, uwv_conv_font_original, uwv_conv_font_original = v != 0, (void)0, 1,
        "Conversation text", "The letters in conversations: Smooth (easy to read, the default) or the original game's font.")
SL_VIEW(MO_LOGFONT, "log_font", SK_SWITCH, 0, 1, 1, 0, "", 1, "Smooth|The original's", "smooth|original", PRESET_ALL, log_font_original, log_font_original = v != 0, (void)0, 1,
        "Message text", "The message box's letters: Smooth (smaller and easier to read, the default) or the original game's font.")
SL_DIAL(D_MINIMAP, "minimap", SK_SWITCH, 0, 1, 1, 0, "", 1, "0=Off|1=On", PRESET_ALL, DN_ALWAYS, DT_OWN, 1,
        "Mini-map", "On: a small map of the places you have seen round you, in the top-right corner of the view, north up, with your arrow in the middle pointing the way you face. It shows only what the full map shows, at a fixed size (no zoom), and hides while the map, a conversation, this menu or the inventory is open. Off: no mini-map. Default Off.")
SL_VIEW(MO_CHARSHEET, "char_sheet", SK_SWITCH, 0, 1, 1, 1, "", 1, "The game's page|Full", "original|full", PRESET_ALL, uwv_sheet_full, uwv_sheet_full = v != 0, (void)0, 1,
        "Character sheet", "The sheet in the inventory (Tab). Full: every number the rules use (the default). Or the game's own statistics page.")

SL_TAB("Graphics")
SL_VIEWOWN(MO_RES, PRESET_NO, "", "Resolution", "Information only: the size the 3D view is drawn at -> the size shown on screen. The DLSS rows below set it.")
SL_VIEWOWN(MO_DLSS, PRESET_ALL, "On", "DLSS Super Resolution", "NVIDIA DLSS makes the picture sharp and steady, and can enlarge a smaller one for speed. Off: plain full size.")
SL_VIEWOWN(MO_DLSSMODE, PRESET_ALL, "DLAA", "DLSS mode", "The size drawn before DLSS enlarges it. DLAA: full size, the best picture. The others: smaller and faster.")
SL_VIEW(MO_OVERLAP, "frame_overlap", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, render_overlap(), render_set_overlap(v != 0), (void)0, 1,
        "Frame overlap", "On: while the graphics card draws one picture the game already prepares the next, so every screen runs faster. Off: the game waits for each picture to be finished before it starts the next, as before. Default On.")
SL_VIEW(MO_TEXRES, "texture_res", SK_CHOICE, 0, 0, 0, 0, "", 1, "Original|Upscaled 256|Upscaled 512", "0|256|512", PRESET_ALL, tex_res, tex_res = v, hires_apply(), 1,
        "Textures", "The pictures on walls and floors: Original, or sharper copies enlarged to 256 or 512 pixels in the same colours.")
SL_VIEW(MO_GXSOFT, "gfx_texture_smooth", SK_NUM, 0, 2, 0.25f, 1, "%.2f", 1, "0=Off", "", PRESET_ALL, GX.texsoft, GX.texsoft = v, (void)0, 1,
        "Texture smoothing", "Walls, floors and pictures, averaged over the screen pixel they are seen through: their squares stay sharp up close, and slanted or far stone stops crawling. Off, or 0.25 to 2.00: higher is softer. Default 1.00.")
SL_VIEW(MO_MAPNORMAL, "normal_map_res", SK_CHOICE, 0, 0, 0, -1, "", 1, "As the textures|Original|256|512", "-1|0|256|512", PRESET_ALL, map_res[0], map_res[0] = v, hires_apply(), 1,
        "Normal map detail", "Detail of the maps that give the stone its bumps: As the textures, Original (64 pixels), 256 or 512.")
SL_VIEW(MO_MAPAO, "ao_map_res", SK_CHOICE, 0, 0, 0, -1, "", 1, "As the textures|Original|256|512", "-1|0|256|512", PRESET_ALL, map_res[1], map_res[1] = v, hires_apply(), 1,
        "Joint shadow map detail", "Detail of the maps that darken the joints between stones: As the textures, Original, 256 or 512.")
SL_VIEW(MO_MAPHEIGHT, "height_map_res", SK_CHOICE, 0, 0, 0, -1, "", 1, "As the textures|Original|256|512", "-1|0|256|512", PRESET_ALL, map_res[2], map_res[2] = v, hires_apply(), 1,
        "Relief height map detail", "Detail of the height maps the stones' own small shadows come from: As the textures, Original, 256 or 512.")
SL_VIEW(MO_RELIEF, "normal_maps", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, S.normal_maps, S.normal_maps = v != 0, (void)0, 1,
        "Normal maps (F6)", "On: light picks out the bumps and grooves of the stone, so walls and floors look less flat. F6 switches it too.")
SL_VIEW(MO_NSTR, "port_normal_strength", SK_NUM, 0.25f, 4, 0.25f, 0.75f, "%.2f", 1, "", "", PRESET_ALL, S.normal_strength, S.normal_strength = v, (void)0, 1,
        "Normal map strength", "How deep the stone's bumps look: 0.25 (faint) to 4.00 (strong), in steps of 0.25. Used by Normal maps. Default 0.75.")
SL_VIEW(MO_GXRAISED, "gfx_raised", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GX.raised, GX.raised = v != 0, lv_number = 0, 1,
        "Raised stone", "On: the stones of walls and floors stand out as real shapes. Off: flat walls and floors, as the original's, with only the light picking out the bumps. The level is built again. Default On.")
SL_VIEW(MO_GXWET, "gfx_wet", SK_NUM, 0, 1, 0.1f, 0.5f, "%.2f", 1, "", "", PRESET_ALL, GX.wet, GX.wet = v, (void)0, 1,
        "Wet stone and metal", "Stone near water is wet, and metal things on the ground shine: both mirror the light round them. Away from water stone is dry, with a faint polish (the reflections need Ray tracing): 0.00 (none) to 1.00. Default 0.50.")
SL_VIEW(MO_RSHEEN, "sheen", SK_NUM, 0, 1, 0.05f, 0, "%.2f", 1, "", "", PRESET_DEFAULT, S.sheen, S.sheen = v, (void)0, 1,
        "Stone sheen", "A shine on the stone walls and floors: 0.00 (none, the default) to 1.00.")
SL_VIEW(MO_TEXAO, "texture_ao_strength", SK_NUM, 0, 2, 0.25f, 1, "%d%%", 100, "0=Off", "", PRESET_ALL, S.texture_ao, S.texture_ao = v, (void)0, 1,
        "Joint shadows (AO)", "Darkens the joints between the stones of walls and floors: Off, or 25% to 200%. Higher is darker.")
SL_VIEW(MO_TEXSHADOW, "texture_shadow", SK_NUM, 0, 8, 1, 8, "Depth %d", 1, "0=Off", "", PRESET_ALL, S.texture_shadow, S.texture_shadow = v, (void)0, 1,
        "Relief shadows", "Stones cast small shadows of their own from each light: Off, or Depth 1 to 8. Higher: deeper relief, more shadow. Default Depth 8.")
SL_VIEW(MO_RSPRN, "sprite_normal_strength", SK_NUM, 0, 1, 0.05f, 0.5f, "%.2f", 1, "", "", PRESET_DEFAULT, S.sprite_strength, S.sprite_strength = v, (void)0, 1,
        "Sprite normal strength", "How strongly the objects' and creatures' pictures are lit by their normal maps: 0.00 (flat) to 1.00. Default 0.50.")
SL_VIEW(MO_RSPRAO, "sprite_ao_strength", SK_NUM, 0, 1, 0.05f, 0.5f, "%.2f", 1, "", "", PRESET_DEFAULT, S.sprite_ao, S.sprite_ao = v, (void)0, 1,
        "Sprite joint shadows", "How dark the objects' and creatures' occlusion maps make their creases: 0.00 (none) to 1.00. Default 0.50.")
SL_VIEW(MO_RSPRH, "sprite_height", SK_NUM, 0, 4, 0.25f, 0, "%.2f texels", 1, "", "", PRESET_DEFAULT, S.sprite_height, S.sprite_height = v, (void)0, 1,
        "Sprite relief depth", "How deep the objects' and creatures' height maps look, 0 to 4 texels. Default 0 (off).")
SL_VIEW(MO_LIGHTCOL, "light_colour", SK_SWITCH, 0, 1, 1, 0, "", 1, "CAT16|Bradford", "cat16|bradford", PRESET_ALL, render_light_cat(), render_set_light_cat(v != 0), (void)0, 1,
        "Light colour", "The colour maths for how your eye adapts to firelight: CAT16 (the newer standard, the default) or Bradford.")
SL_VIEW(MO_LIGHTFADE, "light_fade", SK_SWITCH, 0, 1, 1, 1, "", 1, "Original|2 / 3 / 4 tiles", "0|1", PRESET_ALL, render_light_fade(), render_set_light_fade(v != 0), (void)0, 1,
        "Light fade", "How light dims with distance. 2 / 3 / 4 tiles: half at 2 tiles, 30% at 3, dark at 4. Original: the game's shading.")
SL_VIEW(MO_RHAND, "torch_in_hand", SK_SWITCH, 0, 1, 1, 1, "", 1, "At the eye|Over the head", "0|1", PRESET_DEFAULT, S.hand, S.hand = v != 0, (void)0, 1,
        "Your light", "Where your torch or lantern is held: Over the head (the default) or At the eye.")
SL_VIEW(MO_BREATH, "flame_breath", SK_NUM, 0, 0.4f, 0.1f, 0.2f, "%d%%", 100, "0=Off", "", PRESET_ALL, render_breath_depth(), render_set_breath_depth(v), (void)0, 1,
        "Fire breathing", "Now and then a fire sags or flares for a few seconds, like real flames. Off, or 10% to 40%: how strongly.")
SL_VIEWOWN(MO_ADAPT, PRESET_ALL, "Automatic", "Light adaptation", "How far your eye gets used to firelight: 0% leaves it orange, 100% makes it white. Automatic works it out.")
SL_VIEW(MO_REXPOSE, "exposure", SK_NUM | SK_RESTART, 0.5f, 4, 0.25f, 2, "%.2f", 1, "", "", PRESET_NO, S.exposure, S.exposure = v, (void)0, 1,
        "Exposure", "The picture's overall brightness before tone mapping: 0.50 to 4.00 in steps of 0.25. From the next start. Default 2.00.")
SL_VIEW(MO_RGAMMA, "gamma", SK_NUM, 0.5f, 2, 0.05f, 1, "%.2f", 1, "", "", PRESET_DEFAULT, S.gamma, S.gamma = v, (void)0, 1,
        "Light gamma", "The lights' falloff curve: 0.50 to 2.00 in steps of 0.05. Higher keeps rooms brighter away from the lights. Default 1.00.")
SL_VIEW(MO_GXDITHER, "gfx_dither", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GX.dither, GX.dither = v != 0, (void)0, 1,
        "Smooth gradients", "On: very fine noise hides the rings where light fades to black. Only on a screen without HDR. Default On.")
SL_VIEWOWN(MO_HDR, PRESET_ALL, "On", "HDR output", "On an HDR monitor (HDR on in Windows): fire and bright light go brighter than white. Other monitors: no change.")
SL_VIEWOWN(MO_HDRPEAK, PRESET_NO, "", "HDR peak brightness", "The brightest that HDR highlights go: The monitor's (what it reports), or 400 to 4000 nits in steps of 100.")
SL_VIEWOWN(MO_HDRPAPER, PRESET_NO, "", "HDR paper white", "How bright plain white and the interface are in HDR: 80 to 500 nits, in steps of 10. Default 200.")

SL_TAB("Raytracing")
SL_VIEWOWN(MO_RT, PRESET_ALL, "On", "Ray tracing", "On: light and shadows are worked out by tracing rays of light, on graphics cards that can do it.")
SL_VIEWOWN(MO_RR, PRESET_ALL, "On", "DLSS Ray Reconstruction", "NVIDIA's cleaner for the grain in ray-traced light; it also enlarges the picture. Needs DLSS and Ray tracing.")
SL_VIEW(MO_BOUNCE, "bounce", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, S.bounce > 0, S.bounce = v > 0 ? 1.0f : 0, (void)0, 1,
        "Bounced light", "On: light bounces off walls and floors into the shadows, so they are less dark. Off: no bounced light.")
SL_VIEW(MO_GXPATHS, "gfx_paths", SK_CHOICE, 0, 0, 0, 2, "", 1, "Off|2 bounces|4 bounces|8 bounces", "0|2|4|8", PRESET_ALL, GX.paths, GX.paths = v, (void)0, 1,
        "Path tracing", "Every pixel's light is followed through 2, 4 or 8 bounces, each lit for real, in place of one bounce and an estimate. The most lifelike light, and the slowest. Needs Ray tracing and DLSS Ray Reconstruction. Default 2 bounces.")
SL_VIEW(MO_RBOUNCES, "rt_bounces", SK_CHOICE, 0, 0, 0, 2, "", 1, "As many as build up|1|2|3|4", "0|1|2|3|4", PRESET_DEFAULT, S.bounces, S.bounces = v, (void)0, 1,
        "Light bounces", "How many times bounced light bounces again: 1 to 4, or As many as build up (the light probes feed back). Default 2.")
SL_VIEW(MO_RRAYLEN, "rt_ray_length", SK_NUM, 2, 32, 1, 8, "%.2f tiles", 1, "", "", PRESET_DEFAULT, S.ray_length, S.ray_length = v, (void)0, 1,
        "Bounce ray reach", "How far a bounced light ray goes: 2 to 32 tiles. Longer finds more light, a little slower. Default 8.")
SL_VIEW(MO_SHADOWS, "object_shadows", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, render_object_shadows(), render_set_object_shadows(v != 0), (void)0, 1,
        "Object shadows (.)", "On: objects and creatures cast shadows (needs Ray tracing). The . key switches it too.")
SL_VIEW(MO_GXSTEADY, "gfx_steady_shadows", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GX.steady, GX.steady = v != 0, (void)0, 1,
        "Steady shadows", "On: creatures and objects cast their shadow as if they faced the light, so it stays full and still while you walk round them. Off: a shadow turns with you. Needs Ray tracing and Object shadows. Default On.")
SL_VIEW(MO_GXCONTACT, "gfx_contact", SK_NUM, 0, 1, 0.1f, 0.6f, "%.2f", 1, "", "", PRESET_ALL, GX.contact, GX.contact = v, (void)0, 1,
        "Contact shadows", "The floor and walls darken where an object or a creature stands close to them: 0.00 (none) to 1.00. Needs Ray tracing and Object shadows. Default 0.60.")
SL_VIEW(MO_GXMIRROR, "gfx_mirror_things", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GX.mirror, GX.mirror = v != 0, (void)0, 1,
        "Things in reflections", "On: creatures, objects, doors and fires are seen in water, wet stone and shining metal. Off: only the bare walls are. Needs Ray tracing and Object shadows. Default On.")
SL_VIEW(MO_GXCLEAN, "gfx_clean", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GX.clean, GX.clean = v != 0, (void)0, 1,
        "Light cleaning", "On: the grain of traced shadows, bounced light and reflections is smoothed away; textures stay sharp. Off: the grain shows. With Ray Reconstruction on, that does it instead. Needs Ray tracing. Default On.")
SL_VIEW(MO_TRPICK, "rt_sampling", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, (GX.traced & TRACED_PICK) != 0, GX.traced = v != 0 ? GX.traced | TRACED_PICK : GX.traced & ~(unsigned)TRACED_PICK, cam_reset = true, 1,
        "Strong lights first", "On: bounced light is looked for at the lights that give most, so there is less grain where several fires burn. Off: every light has the same chance. Needs Ray tracing. Default On.")
SL_VIEW(MO_TRLAVA, "rt_emission", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, (GX.traced & TRACED_LAVA) != 0, GX.traced = v != 0 ? GX.traced | TRACED_LAVA : GX.traced & ~(unsigned)TRACED_LAVA, cam_reset = true, 1,
        "Lava light and walls", "On: walls, creatures and objects stand in the way of the light of lava. Off: it shines through them. Needs Ray tracing. Default On.")
SL_VIEW(MO_TRSMOKE, "rt_volumes", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, (GX.traced & TRACED_SMOKE) != 0, GX.traced = v != 0 ? GX.traced | TRACED_SMOKE : GX.traced & ~(unsigned)TRACED_SMOKE, cam_reset = true, 1,
        "Light through smoke", "On: light is dimmed by all the fog and smoke on its way. Off: by the nearest three tiles of it. Needs Fog and smoke. Default On.")
SL_VIEW(MO_TRPROBES, "rt_indirect", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, (GX.traced & TRACED_PROBES) != 0, GX.traced = v != 0 ? GX.traced | TRACED_PROBES : GX.traced & ~(unsigned)TRACED_PROBES, cam_reset = true, 1,
        "Bounced light and corners", "On: bounced light does not leak round corners, pillars and steps. Off: a little of it does. Needs Ray tracing and Bounced light. Default On.")
SL_VIEW(MO_TRMOTION, "rt_motion", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, (GX.traced & TRACED_MOTION) != 0, GX.traced = v != 0 ? GX.traced | TRACED_MOTION : GX.traced & ~(unsigned)TRACED_MOTION, cam_reset = true, 1,
        "Steady pictures when turning", "On: DLSS is told how creatures and objects turned with you, so their edges smear less while you move. Off: only how they moved. Default On.")

SL_TAB("Sprites")
SL_VIEWOWN(MO_SPRALL, PRESET_NO, "", "All redrawn pictures", "Every item at once, in turn: all original, all redrawn (New), all made from 3D models (3D, where there is one). Each item also has its own row below.")
SL_VIEW(MO_ITEMS3D, "world_items_3d", SK_CHOICE, 0, 0, 0, 0, "", 1, "Sprites|128px sprites|Blender weapons|3D mesh|Voxels", "0|3|4|1|2", PRESET_NO, item_style_get(), item_style_set((int)v), item_style_changed(), 1,
        "Item style", "Sprites uses your sprite settings. 128px sprites upgrades world and pack pictures. Blender weapons: the same, with weapons on the ground in 3D. 3D mesh and Voxels change world items only. Missing art uses the usual sprite.")
SL_VIEW(MO_ITEMS3DSIZE, "world_items_3d_size", SK_NUM, 1, 2.5f, 0.1f, 1.7f, "%.1fx", 1, "", "", PRESET_NO, world_items_3d_size, world_items_3d_size = v, (void)0, world_item_mesh_any(),
        "World items 3D size", "How large the 3D items lying on the floor are drawn: 1.0x to 2.5x, in steps of 0.1. Default 1.7x, about as long as the pictures.")
SL_VIEW(MO_ITEMS3DPHYS, "world_items_3d_phys", SK_SWITCH, 0, 1, 1, 0, "", 1, "Off|On", "0|1", PRESET_NO, world_items_3d_phys, world_items_3d_phys = v != 0, world_items_reset(), world_item_mesh_any(),
        "World items 3D physics", "On (with World items 3D): the 3D items fall, tumble, bounce and settle on the floor, slopes and steps, and a thrown one turns in the air. Only how they look: where the game has them stays the same. Default Off.")
SL_VIEW(MO_DOLLNEW, "doll_new", SK_SWITCH, 0, 1, 1, 0, "", 1, "Original|New", "0|1", PRESET_NO, uwv_doll_new, uwv_doll_new = v != 0, (void)0, 1,
        "Doll armour", "The armour worn on the figure in the inventory (Tab). New: our redrawn pictures, with more detail, where there are some (the rest stay the original's). Original: the game's own. Default Original.")
SL_VIEW(MO_DOLLBODY, "doll_body", SK_SWITCH, 0, 1, 1, 0, "", 1, "Original|New", "0|1", PRESET_NO, uwv_doll_body, uwv_doll_body = v != 0, (void)0, 1,
        "Doll bodies & faces", "The figure in the inventory (Tab) and the face on the character sheet. New: our redrawn bodies and faces, with much more detail, where there are some. Original: the game's own. Default Original.")
SL_VIEW(MO_WALLART, "wall_art", SK_SWITCH, 0, 1, 1, 0, "", 1, "Original|New", "0|1", PRESET_NO, level_wall_art, level_wall_art = v != 0, lv_number = 0, 1,
        "Wall art", "The buttons, levers, pull rings, writings and gravestones on the walls. New: our redrawn pictures, with more detail, where there are some. Original: the game's own. Default Original.")
SL_VIEW(MO_DOORART, "door_art", SK_SWITCH, 0, 1, 1, 0, "", 1, "Original|New", "0|1", PRESET_NO, level_door_art, level_door_art = v != 0, lv_number = 0, 1,
        "Door art", "The doors. New: our redrawn pictures, with much more detail; a door's size, its hinges and how it opens stay the same. Original: the game's own. Default Original.")
SL_VIEW(MO_EFFECTART, "effect_art", SK_SWITCH, 0, 1, 1, 0, "", 1, "Original|New", "0|1", PRESET_NO, level_effect_art, level_effect_art = v != 0, lv_number = 0, 1,
        "Effect art", "Blood, splashes, fountains, explosions and spells. New: our redrawn pictures, with more detail, where there are some. Original: the game's own. Default Original.")
SL_VIEW(MO_ITEMSTEX, "world_items_tex", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_NO, world_items_tex, world_items_tex = v != 0, world_items_reset(), world_item_tex_any(),
        "Textured plate set", "On (with World items 3D): plate armour lying on the floor is drawn as its textured 3D model, looking like the armour on the inventory figure: worn or new as the item is, for your character's sex. Off: the plain 3D models. Default On.")
SL_VIEW(MO_NEWART, "newart", SK_CHOICE, 0, 0, 0, 0, "", 1, "Off|2x|3x|4x", "0|2|3|4", PRESET_NO, level_newart, level_newart = ui_newart = (int)v, lv_number = 0, 1,
        "New sprites", "The new item and creature pictures, at 2, 3 or 4 times the original's detail (the same size in the game). Anything without a new picture keeps its own; a creature too big for the room left keeps the original's. Off: the pictures as before. Default Off.")
SL_VIEW(MO_ITEMSPTEX, "world_items_ptex", SK_SWITCH, 0, 1, 1, 0, "", 1, "Off|On", "0|1", PRESET_NO, world_items_ptex, world_items_ptex = v != 0, lv_number = 0, world_item_mesh_any(),
        "3D item textures", "On (with World items 3D): items whose 3D model comes with its own texture picture are drawn with it. Off: every 3D model in its plain colours. The plate set has its own row. Default Off.")
SL_PAGE(MO_SPRPAGE)

SL_TAB("Effects")
SL_VIEW(MO_GXGLOW, "gfx_glow", SK_NUM, 0, 2, 0.1f, 0.5f, "%.2f", 1, "", "", PRESET_ALL, GX.glow, GX.glow = v, (void)0, 1,
        "Glow", "A soft glow round fires, lava, lights and other bright things: 0.00 (none) to 2.00. Default 0.50.")
SL_VIEW(MO_GXSHIMMER, "gfx_shimmer", SK_NUM, 0, 2, 0.1f, 1, "%.2f", 1, "", "", PRESET_ALL, GX.shimmer, GX.shimmer = v, (void)0, 1,
        "Heat shimmer", "The hot air over fires and lava bends what you see through it: 0.00 (none) to 2.00. Default 1.00.")
SL_VIEW(MO_PARTICLES, "fx_particles", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, FX.particles, FX.particles = v != 0, (render_set_fx(FX.particles, FX.decals, FX.water, FX.fog), FX.particles ? (void)0 : render_particles_clear()), 1,
        "Particles", "On: sparks, smoke and dust in the air. Off: none. Default On.")
SL_VIEW(MO_PARTPICS, "fx_particle_pics", SK_SWITCH, 0, 1, 1, 1, "", 1, "Dots|Pictures", "0|1", PRESET_NO, render_particle_pics, render_particle_pics = v != 0, (void)0, FX.particles,
        "Particle style", "How sparks, mist and puffs of smoke are drawn (with Particles On). Pictures: wisps and sparkles with detail. Dots: plain soft dots, as before. Default Pictures.")
SL_VIEW(MO_DECALS, "fx_decals", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, FX.decals, FX.decals = v != 0, (render_set_fx(FX.particles, FX.decals, FX.water, FX.fog), FX.decals ? (void)0 : render_decals_clear()), 1,
        "Decals", "On: marks such as blood are left on floors and walls. Off: none. Default On.")
SL_VIEW(MO_WATER, "fx_water", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, FX.water, FX.water = v != 0, render_set_fx(FX.particles, FX.decals, FX.water, FX.fog), 1,
        "Water", "On: water moves and bends the view of what is under it. Off: plain water. Default On.")
SL_VIEW(MO_FOG, "fx_fog", SK_CHOICE, 0, 0, 0, 3, "", 1, "Off|Low|Medium|High", "0|1|2|3", PRESET_ALL, FX.fog, FX.fog = v, render_set_fx(FX.particles, FX.decals, FX.water, FX.fog), 1,
        "Fog and light shafts", "Fog, and shafts of light through it. Default High.")
SL_VIEW(MO_CAMPSMOKE, "fx_campfire_smoke", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GL.camp_smoke, GL.camp_smoke = v != 0, (void)0, 1,
        "Campfire smoke", "On: grey smoke rises from every campfire, spreads and thins out over a few seconds. Needs Particles. Off: none.")
SL_VIEW(MO_WATERMIST, "fx_water_mist", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GL.water_mist, GL.water_mist = v != 0, (void)0, 1,
        "Water fog", "On: a thin pale fog lies over the water near you and drifts slowly. Needs Particles. Off: none.")
SL_VIEW(MO_GLOWSTONES, "light_glowing_things", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, GL.glow_things, world_glow_things = GL.glow_things = v != 0, (void)0, 1,
        "Glowing stones", "On: glowing rocks, orbs and orb rocks shine and light the floor about a foot round them. Off: as plain objects.")
SL_VIEW(MO_MOONLIGHT, "light_moonstone", SK_NUM, 0, 0.5f, 0.05f, 0.1f, "%d%% of a candle", 100, "0=Off", "", PRESET_ALL, GL.moonstone, GL.moonstone = v, (void)0, 1,
        "Moonstone light", "The moonstone fills the room it lies in with a deep blue light. Off, or 5% to 50% of a candle. Default 10%.")
SL_VIEW(MO_ELEMLIGHT, "light_fire_elemental", SK_NUM, 0, 1, 0.1f, 0.3f, "%d%% of a candle", 100, "0=Off", "", PRESET_ALL, GL.elemental, GL.elemental = v, (void)0, 1,
        "Fire elemental light", "Fire elementals cast a smouldering orange light as they move. Off, or 10% to 100% of a candle. Default 30%.")
SL_VIEW(MO_RCAMPSW, "campfire_swell", SK_NUM, 0, 0.6f, 0.05f, 0.15f, "%.2f", 1, "", "", PRESET_DEFAULT, camp_swell, render_set_campfire_depth(camp_swell = v), (void)0, 1,
        "Campfire swell", "How much the campfires swell and shrink as they burn: 0.00 (steady) to 0.60. Default 0.15.")
SL_VIEW(MO_RFLAMESW, "flame_swell", SK_NUM, 0, 0.5f, 0.05f, 0.05f, "%.2f", 1, "", "", PRESET_DEFAULT, flame_swell, render_set_puff_depth(flame_swell = v), (void)0, 1,
        "Flame swell", "How much the other fires (torches, braziers, burning things) swell and shrink: 0.00 (steady) to 0.50. Default 0.05.")

SL_TAB("Fog and smoke")
SL_PAGE(MO_VOLPAGE)

SL_TAB("Sound")
SL_OWN(MO_MUSIC, PRESET_NO, "", "Music on / off", "Turns the game's music on or off.")
SL_OWN(MO_MUSVOL, PRESET_DEFAULT, "100%", "Music volume", "How loud the music is: 0% to 100%, in steps of 5.")
SL_OWN(MO_SOUND, PRESET_NO, "", "Sound on / off", "Turns the game's sound effects on or off.")
SL_OWN(MO_FXVOL, PRESET_DEFAULT, "100%", "Sound volume", "How loud the sound effects are: 0% to 100%, in steps of 5.")
SL_OWN(MO_CARDMUSIC, PRESET_NO, "", "Music and effects device", "What plays music and effects. Only the Roland MT-32 (needs its ROM files) gives positional sound. From the next start.")
SL_OWN(MO_CARDSPEECH, PRESET_NO, "", "Speech device", "The device that plays the game's recorded speech, or None. Takes hold at the next start.")
SL_VIEW(MO_FXAUDIO, "fx_audio", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_LAST, FX.audio, FX.audio = v != 0, (void)0, 1,
        "Positional sound", "On: each sound comes from the place where it happens. The sound rows below need it. Off: the game's plain sound. Default On.")
SL_VIEW(MO_HRTF, "fx_hrtf", SK_CHOICE, 0, 0, 0, 1, "", 1, "On|Off|Automatic", "1|0|2", PRESET_ALL, fx_hrtf_set, fx_hrtf_set = v, (void)0, 1,
        "Headphone 3D sound", "For headphones: each sound is made for your two ears, so it comes from where it is, ahead, behind, above or below. Automatic: on when Windows sees headphones. The value says whether it is working now. Default On.")
SL_VIEW(MO_PANFIX, "fx_pan_fix", SK_SWITCH, 0, 1, 1, 1, "", 1, "As the MT-32 plays them|Corrected", "0|1", PRESET_ALL, fx_panfix_set, fx_panfix_set = v != 0, (void)0, 1,
        "Effects' sides", "The Roland MT-32 swaps left and right. Corrected (the default) puts each sound on its true side.")
SL_VIEW(MO_HEARRANGE, "fx_hear_range", SK_LADDER, 0, 0, 0, 6, "", 1, "Original (6 tiles)|9 tiles|12 tiles|16 tiles|24 tiles", "6|9|12|16|24", PRESET_ALL, fx_range_set, fx_range_set = v, (void)0, FX.audio,
        "Hearing range", "How far away a sound can be heard: Original (6 tiles), or 9, 12, 16 or 24 tiles for a longer fade-out.")
SL_DIAL(D_FX_HEAR_CURVE, "fx_hear_curve", SK_NUM, 0, 2, 1, 2, "%d", 1, "0=Original|1=Real|2=Physics", PRESET_DEFAULT, DN_AUDIO, DT_TUNE, 1,
        "Distance fall", "Real: a sound fades with distance as in a stone corridor, gently, then softly to silence at the hearing range. Physics: as sound fades in the open, a little quieter than Real at a distance (6 dB each time the distance doubles, against Real's 4.5). Original: the game's own steep fade. Default Physics (since 2026-12-03). A creature's sound is always as loud as its distance in metres says, from the 1 m it was recorded at.")
SL_DIAL(D_FX_SOUND_HEIGHTS, "fx_sound_heights", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_AUDIO, DT_TUNE, 1,
        "Sound heights", "On: a creature's footsteps come from its feet and its cries and blows from its head, so a step beside you sounds from the floor, below you, and as far as it really is. A creature's voice never counts as nearer than half a metre. Off: every sound at the height of your ears, as before. Not with Distance fall Original. Default On.")
SL_DIAL(D_FX_CREATURE_SIZE, "fx_creature_size", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_AUDIO, DT_TUNE, 1,
        "Creature size loudness", "On: a creature is as loud as its size: anyone of a person's size exactly as loud as a person's steps, a rat much quieter (-10 dB), a troll a little louder, a golem twice as loud (+6 dB). Off: every creature as loud as a person, as before. Not with Distance fall Original. Default On.")
SL_VIEW(MO_ACOUSTICS, "fx_acoustics", SK_CHOICE, 0, 0, 0, 2, "", 1, "Off|On|High", "0|1|2", PRESET_LAST, FX.acoustics, FX.acoustics = v, (void)0, 1,
        "Acoustics", "On: walls and shut doors muffle sounds, rooms echo by their size. High: lifelike echoes traced for every sound. Default High.")
SL_VIEW(MO_ECHOQ, "acoustics_quality", SK_LADDER, 0, 0, 0, 2, "", 1, "Low (1,024 rays)|Medium (2,048 rays)|High (4,096 rays)|Very high (8,192 rays)", "0|1|2|3", PRESET_ALL, ac_quality_set, ac_quality_set = v, (void)0, FX.acoustics == 2,
        "Echo detail", "Sound rays traced for the echoes: Low (1,024) to Very high (8,192). More is smoother but works the processor harder. Default High.")
SL_VIEW(MO_ACWET, "acoustics_wet", SK_NUM, 0, 200, 10, 80, "%d%%", 1, "0=Off", "", PRESET_ALL, ac_wet_set, ac_wet_set = v, (void)0, FX.acoustics,
        "Reverb level", "How loud the rooms' echo is: Off, or 10% to 200%. Off leaves only the muffling. Default 80%.")
SL_VIEW(MO_ACSIZE, "acoustics_tile_m", SK_NUM, 1.5f, 4, 0.1f, 2.4f, "%.1f m a tile", 1, "", "", PRESET_ALL, ac_tile_set, ac_tile_set = v, (void)0, FX.acoustics,
        "Map square size", "Metres to a map square: 1.5 to 4.0. Bigger makes every room sound bigger, with longer echoes. The game's own: 2.4.")
SL_VIEW(MO_ACOCCL, "acoustics_occlusion", SK_NUM, 0, 100, 10, 100, "%d%%", 1, "0=Off", "", PRESET_ALL, ac_occl_set, ac_occl_set = v, (void)0, FX.acoustics,
        "Muffling by walls", "How much rock and shut doors quieten and dull a sound: Off, or 10% to 100%. Default 100%.")
SL_VIEW(MO_ACDETOUR, "acoustics_detour", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, ac_detour_set, ac_detour_set = v != 0, (void)0, FX.acoustics,
        "Sound round corners", "On: a sound round a corner seems to come from the opening it passes through, not through the rock. Default On.")
SL_DIAL(D_ACOUSTICS_RAYS, "acoustics_rays", SK_NUM, 0, 1, 1, 1, "%d", 1, "0=Set levels|1=Rays", PRESET_DEFAULT, DN_AC, DT_TUNE, 1,
        "How sound gets through", "Rays: rays from your head to the sound decide how much arrives; each wall, door or bar they cross lets through what its material does (acoustics.txt), sound bends round corners and door frames by the shape of the place. Set levels: fixed muffling levels for walls and each kind of door (the rows that then show). Default Rays.")
SL_DIAL(D_ACOUSTICS_CORNER_OPENING, "acoustics_corner_opening", SK_NUM, 0, 2, 1, 2, "%d", 1, "0=Off|1=Tile middle|2=Edge", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Corner sound from the opening", "Edge: a sound round a corner is heard from the corner's edge it bends round, where the first of it reaches you, quieter and duller the further round it bends. Tile middle: from the middle of the opening's square (2026-11-30). Off: Steam Audio's own routes round corners, as before (heard from the sound's own place, as if through the wall). Needs Acoustics High and Rays. Default Edge.")
SL_DIAL(D_ACOUSTICS_NO_WAY, "acoustics_no_way", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS) && DV(D_ACOUSTICS_CORNER_OPENING),
        "Silent with no way", "On: a sound the rays find no way to at all (solid rock between, and no way round within reach) is not heard; Steam Audio's own routes played it from the sound's own place, as if through the wall. Off: they play it, as before. Needs Corner sound from the opening. Default On.")
SL_DIAL(D_ACOUSTICS_CORNER_TAUT, "acoustics_corner_taut", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_AC, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Corner bend by the edge", "On: how much a sound round a corner is quietened and dulled follows how far it really bends, grazing the corner's edge. Off: as if it went through the middle of every square on the way, so it bends much further and comes out quieter and duller, as before. Needs Rays. Default On.")
SL_DIAL(D_ACOUSTICS_CORNER_ECHO, "acoustics_corner_echo", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Corner echoes", "On: a sound round a corner rings more than one in plain sight, as the passage's walls carry it round to you (its echoes lose half as much as the sound itself). Off: its echoes as quiet as the sound itself, so a far sound round a corner does not ring louder than it sounds (try it if a far sound round a corner seems loud or inside your head). Needs Acoustics High and Rays. Default On.")
SL_DIAL(D_ACOUSTICS_DOOR_GAP, "acoustics_door_gap", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Sound under doors", "On: a sound behind a shut door comes from the gap under it, low down at the foot of the door, as the gap is where it gets through; never louder than before. Off: from the sound's own place, as if the door were not there. Needs Acoustics High and Rays. Default On.")
SL_DIAL(D_ACOUSTICS_DOOR_GAP_LEVEL, "acoustics_door_gap_level", SK_NUM, 0, 2, 1, 0, "%d", 1, "0=Today|1=-4 dB|2=Physics", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS) && DV(D_ACOUSTICS_DOOR_GAP),
        "Sound under doors level", "How loud a sound under a shut door is: Today (as the door's material lets it through), -4 dB (a little quieter), or Physics (a 1 cm gap under the door worked out by Gomperts' formula, -21 / -19 / -24 dB, used only where that is quieter than Today: a plank door 1 dB quieter in the lows, an iron door unchanged). Needs Sound under doors. Default Today.")
SL_DIAL(D_ACOUSTICS_DOOR_WAY, "acoustics_door_way", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS) && uwaudio_detour_on(),
        "Ways through doors", "On: a sound behind a shut door but to its side is still heard through the door, fading as it moves aside, quieter by every corner on its way. Off: it is silent a step to the side, as before. Never louder than the sound straight through the door itself, so iron and stone doors stay very quiet. With a way round as well, the louder of the two. Needs Acoustics High, Rays and Sound round corners. Default On.")
SL_DIAL(D_ACOUSTICS_BEND_EACH, "acoustics_bend_each", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS) && DV(D_ACOUSTICS_CORNER_TAUT),
        "Each bend counts", "On: a sound coming round two corners or more is quietened and dulled by each corner on its way, so the longer winding way is quieter than one corner. Off: by the whole way's length at once, as before. Never louder than Off; a way round one corner sounds as before either way. Needs Acoustics High, Rays and Corner bend by the edge. Default On.")
SL_DIAL(D_ACOUSTICS_PATH_DELAY, "acoustics_path_delay", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Sound takes its time", "On: a sound that comes round a corner or through a door's way reaches you a little later than one in plain sight, by how much longer its way is (sound covers about 343 metres a second: a few hundredths of a second round a corner). When its way changes, the delay slides over a second or two with no click. Off: every sound arrives at once, as before. Needs Acoustics High and Rays. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_THREADS, "acoustics_echo_threads", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, 1,
        "Echoes on more cores", "On: the echoes' sums are worked out on two more of the processor's cores at once, beside the one that feeds the sound, so a crowd of echoing sounds no longer overloads it (the sound would crackle). The echoes sound the same. If a helper is ever late, only that hundredth of a second of its echoes is left out; the sound itself never waits. Off: all the echoes on one core, as before. Changing it starts the echoes again (sounds ringing lose their echoes). Needs Acoustics High. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_FIT, "acoustics_echo_fit", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, 1,
        "Echoes fit the machine", "On: when many sounds echo at once and the computer cannot keep up (the sound would crackle), new sounds get no echoes for a while, until it can; sounds already echoing ring on. It only acts then, and the echo-voice count shows the measured load. Off: every sound up to the count gets echoes, as before, even if it crackles. Needs Acoustics High. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_DELAY, "acoustics_echo_delay", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS) && DV(D_ACOUSTICS_PATH_DELAY),
        "Echoes wait for the sound", "On: when a sound comes the long way round, its echoes are held back as much as the sound itself, so you hear the sound first and its echoes after it, and it comes from its own direction. Off: the echoes come at once and can arrive before the sound, pulling it into the middle of your head, as before. Needs Sound takes its time. Default On.")
SL_DIAL(D_ACOUSTICS_REACH_FADE, "acoustics_reach_fade", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_AC, DT_TUNE, uwaudio_detour_on(),
        "Fade at the edge of hearing", "On: a sound heard round corners that goes too far away along its way fades out over a quarter of a second instead of stopping at once, and one pacing at that edge does not flicker in and out: once gone it comes back only a step closer. Off: it stops the moment it is out of reach, as before. Needs Sound round corners. Default On.")
SL_DIAL(D_ACOUSTICS_SOFT_EDGE, "acoustics_soft_edge", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_HIGH, DT_TUNE, DV(D_ACOUSTICS_RAYS),
        "Soft shadow edge", "On: a sound behind a shut door that moves aside, behind the door's edge, fades and dulls smoothly as it goes, as a body the size of a rat goes out of sight bit by bit. Off: it drops in one step once its middle is behind the edge, as before. Never louder than Off. Needs Acoustics High and Rays. Default On.")
SL_DIAL(D_ACOUSTICS_SOLID_WALLS, "acoustics_solid_walls", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_DEFAULT, DN_AC, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Solid walls block sound", "On: no sound comes through solid rock; a sound behind it is heard only if there is a way round. Off: a faint muffled sound gets through. Default On.")
SL_DIAL(D_ACOUSTICS_SHUT_DOOR_DB, "acoustics_shut_door_db", SK_NUM, 0, 80, 2, 46, "-%d dB", 1, "0=None", PRESET_DEFAULT, DN_AC, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Solid door muffling", "How much a shut iron or stone door quietens a sound behind it (and every shut door whose own row says As solid doors): None (as before: heard fairly clearly), or down to -80 dB. Default -46 dB, a dull thud.")
SL_DIAL(D_ACOUSTICS_PLANK_DOOR_DB, "acoustics_plank_door_db", SK_NUM, 0, 80, 1, 11, "-%d dB", 1, "0=As solid doors", PRESET_DEFAULT, DN_AC, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Plank door muffling", "How much a shut wooden plank door quietens a sound behind it; its gaps let the highs through: As solid doors (as before), or -1 to -80 dB. Default -11 dB, heard but duller.")
SL_DIAL(D_ACOUSTICS_BARS_DB, "acoustics_bars_db", SK_NUM, 0, 40, 1, 3, "-%d dB", 1, "0=As solid doors", PRESET_DEFAULT, DN_AC, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Portcullis muffling", "How much a shut portcullis quietens a sound behind it; sound passes its bars, and a way round goes through it: As solid doors (as before), or -1 to -40 dB. Default -3 dB.")
SL_DIAL(D_ACOUSTICS_OPEN_DOOR_DB, "acoustics_open_door_db", SK_NUM, 0, 30, 1, 8, "-%d dB", 1, "0=None", PRESET_DEFAULT, DN_AC, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Open door muffling", "How much a sound coming through an open doorway, or a short way round a corner, is quietened and dulled: None (as before: an open doorway is clear air), or down to -30 dB. Default -8 dB.")

SL_TAB("Footsteps")
SL_VIEW(MO_FOOTSTEPS, "fx_footsteps", SK_SWITCH, 0, 1, 1, 1, "", 1, "Off|On", "0|1", PRESET_ALL, fx_footsteps_set, fx_footsteps_set = v != 0, (void)0, FX.audio,
        "Footsteps by floor", "On: steps sound like the floor under them (wood, water, earth, metal). Off: the original's two step sounds.")
SL_DIAL(D_FX_STEP_RECORDED, "fx_step_recorded", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Original|1=Recorded", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Footstep sounds", "Recorded: footsteps recorded on real floors (stone, rough rock, marble, dirt, water, the straw bed), a different take at each step and never the same twice running, a little higher or lower each time. Original: the game's own step, its note moved for the floor. Needs Footsteps by floor. The sounds' makers: THIRD-PARTY-NOTICES.md. Default Recorded.")
SL_DIAL(D_FX_STEPS_STONE, "fx_steps_stone", SK_NUM, 0, 3, 1, 1, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Stone floor steps", "The recorded steps on stone floors (dressed blocks, the glowing pathways): a set from a free pack (congusbongus, Kenney or Fantozzi), or Original: the game's own step there. Needs Footstep sounds Recorded. Default: the first set.")
SL_DIAL(D_FX_STEPS_ROCK, "fx_steps_rock", SK_NUM, 0, 2, 1, 1, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Rough rock steps", "The recorded steps on rough rock floors: congusbongus's gravel, or Corsica_S's gravel under snow, or Original: the game's own step there. Needs Footstep sounds Recorded. Default: the first set.")
SL_DIAL(D_FX_STEPS_MARBLE, "fx_steps_marble", SK_NUM, 0, 2, 1, 1, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Marble steps", "The recorded steps on marble floors: congusbongus's tiles, or Fantozzi's stone, or Original: the game's own step there. Needs Footstep sounds Recorded. Default: the first set.")
SL_DIAL(D_FX_STEPS_DIRT, "fx_steps_dirt", SK_NUM, 0, 3, 1, 1, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Dirt steps", "The recorded steps on dirt floors (the start of the game): congusbongus, Kenney's grass or Fantozzi's sand, or Original: the game's own step there. Needs Footstep sounds Recorded. Default: the first set.")
SL_DIAL(D_FX_STEPS_WATER, "fx_steps_water", SK_NUM, 0, 1, 1, 1, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Water steps", "The recorded steps in water and puddles (and on lava): congusbongus, or Original: the game's own step there. Needs Footstep sounds Recorded. Default: the first set.")
SL_DIAL(D_FX_STEPS_CARPET, "fx_steps_carpet", SK_NUM, 0, 3, 1, 2, "%d", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Straw bed steps", "The recorded steps on the straw bed (straw on a dirt floor): Kenney's grass, Kenney's carpet or Kenney's snow, or Original: the game's own step there. Needs Footstep sounds Recorded. Default Kenney's carpet.")
SL_DIAL(D_FX_SOFT_CREATURE_STEPS, "fx_soft_creature_steps", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Small creatures step softly", "On: a small, light creature (a rat) steps softly: a quieter, lighter recorded step for the floor it walks on, the softest of that floor's sets, in place of the original's hard tapping. Needs Footstep sounds Recorded. Off: its step as before. Default On.")
SL_DIAL(D_FX_SOFT_SAME_SET, "fx_soft_same_set", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Small creatures: your floor sounds", "On: a small creature's soft step uses the same recordings as your own feet on that floor (the floor's row above), only lighter and quieter. Off: the softest recordings of that floor, which can differ from yours. Needs Small creatures step softly. Default On.")
SL_DIAL(D_FX_SOFT_FLOOR_ECHO, "fx_soft_floor_echo", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_ALL, DN_HIGH, DT_TUNE, 1,
        "Soft floors echo less", "On: a step on dirt, the straw bed or water sends little of itself into the room's echo, as on a real soft floor: a dull step does not set the rock ringing. Off: steps on every floor echo as on stone. Acoustics High only. Default On.")
SL_VIEW(MO_STEPVOL, "fx_step_volume", SK_NUM, 0, 200, 10, 50, "%d%%", 1, "0=Off", "", PRESET_ALL, fx_stepvol_set, fx_stepvol_set = v, (void)0, FX.audio,
        "Footstep volume", "How loud all footsteps are, yours and the creatures', next to other sounds: Off, or 10% to 200%. Default 50%.")
SL_DIAL(D_FX_OWN_STEP_VOLUME, "fx_own_step_volume", SK_NUM, 0, 200, 10, 60, "%d%%", 1, "", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Your own footsteps", "How loud your own footsteps are, on top of Footstep volume; the creatures' steps stay as they are: 0% (silent) to 200%. Default 60%.")
SL_VIEW(MO_STEPECHO, "fx_step_echo", SK_NUM, 0, 200, 10, 40, "%d%%", 1, "0=Off", "", PRESET_ALL, fx_stepecho_set, fx_stepecho_set = v, (void)0, FX.audio && FX.acoustics == 2,
        "Footstep echo", "How strongly footsteps echo, next to other sounds' echoes: Off, or 10% to 200%. Default 40%. Acoustics High only.")
SL_VIEW(MO_FEETSPREAD, "fx_feet_spread", SK_NUM, 0, 800, 50, 0, "%d%%", 1, "0=Middle|100=Original", "", PRESET_ALL, fx_feet_set, fx_feet_set = v, (void)0, FX.audio,
        "Footstep width", "How far apart your two feet sound: Middle (both centred), Original (barely apart), up to 800% (wide apart). Default Middle.")
SL_DIAL(D_FX_FEET_HEAD, "fx_feet_head", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Head for your feet", "On: your own footsteps are made for the KEMAR head (it has a body), whatever Head shape says, so they sound below you. Headphones, Acoustics High. Default On.")
SL_DIAL(D_FX_FEET_LOWER, "fx_feet_lower", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Feet sound lower", "On: your own footsteps lose a little treble (4 dB above 3 kHz), as your body shades them, so they sound lower. Headphones, Acoustics High. Default On.")
SL_DIAL(D_FX_FEET_BELOW, "fx_feet_below", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Footsteps at your feet", "On: your own footsteps come from below you, where your feet are, as they would. Off: from just in front of you at ear height, as before. Best heard with Headphone 3D sound. Default On.")
SL_DIAL(D_FX_STEP_PLAIN, "fx_step_plain", SK_SWITCH, 0, 1, 1, 0, "", 1, "0=Off|1=On", PRESET_ALL, DN_AUDIO, DT_TUNE, 1,
        "Own footsteps plain", "On: your own footsteps play untouched: no echo, floor sound, 3D or muffling. For comparing by ear. Default Off.")

SL_TAB("Sound tuning")
SL_OWN(MO_ROOMINFO, PRESET_NO, "", "Room measured here", "Information only: how long this room echoes (low / middle / high notes) and how far sound travels between its walls.")
SL_DIAL(D_ACOUSTICS_EMBREE, "acoustics_embree", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_RESTART, 1,
        "Fast echo rays", "On: the echoes' sound rays are traced by Intel's Embree on several threads, about six times quicker. Off: Steam Audio's own, on two. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_VOICES, "acoustics_echo_voices", SK_NUM, 1, 32, 1, 20, "%d sounds", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sounds with echoes", "How many sounds at once have their own echoes: 1 to 32. Up to 64 sounds play at once, every one shaped by Steam Audio; the newest this many also echo. More costs processor time, and many echoes at once sound strong. Default 20.")
SL_DIAL(D_ACOUSTICS_DIRECT_THREAD, "acoustics_direct_thread", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Muffling on its own thread", "On: Steam Audio's muffling and sound paths are worked out on a thread of their own, so the sound is never late waiting for them. Off: worked out while the sound is mixed, as before. Default On.")
SL_DIAL(D_ACOUSTICS_STEAM_SPEAKERS, "acoustics_steam_speakers", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Steam Audio on speakers", "On: with speakers (no Headphone 3D) Steam Audio still shapes each sound, with its muffling and its paths round corners, panned between the speakers. Off: speakers get OpenAL's sound, as before. Default On.")
SL_DIAL(D_ACOUSTICS_SURROUND, "acoustics_surround", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_RESTART, 1,
        "Surround speakers", "On: with 4, 5.1 or 7.1 speakers, Steam Audio's sound and echoes come from every speaker around you. Off: from the front two only. Headphones are not changed. Starts the sound again. Default On.")
SL_DIAL(D_FX_HEADPHONES, "fx_headphones", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AUDIO, DT_RESTART, 1,
        "Always headphones", "On: the sound is made for headphones (the 3D head) even when the device says it is surround speakers, as many headsets do (turn the headset's own virtual surround off in its app, or it changes the sound a second time). On real 5.1 or 7.1 speakers only the front two play: choose Off. Off: the device's own speaker layout, as before. Needs Headphone 3D sound On. Starts the sound again. Default On.")
SL_DIAL(D_ACOUSTICS_HEAD, "acoustics_head", SK_NUM, 0, 31, 1, 2, "%d", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Head shape", "The head your headphone sound is made for: Steam Audio's own, or a measured head (.sofa file) in uwr\\hrtf. Pick the one where sounds behind and above you sound most real. Starts the echoes again. Default KU100 head (SADIE II).")
SL_DIAL(D_FX_CLOSE_LOUDER, "fx_close_louder", SK_SWITCH, 0, 1, 1, 0, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Close sounds louder", "On: a sound within one square of you gets louder still the closer it is (up to 3 times more), its echo staying the same. Not your own sounds. Default Off since 2026-12-03: every creature's sound already follows its exact distance in metres (1 m: as recorded; nearer louder, farther quieter).")
SL_DIAL(D_FX_CLOSE_BY, "fx_close_by", SK_NUM, 0, 9, 1, 3, "%d", 1, "0=Off", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Close-by effect", "A sound less than a metre from your head gets more bass and more in the nearer ear, as a real one does: Off, or 1 to 9. Headphones only. Default 3.")
SL_DIAL(D_ACOUSTICS_ECHO_ORDER, "acoustics_echo_order", SK_NUM, 1, 2, 1, 2, "%d", 1, "1=Plain (1st order, 4 channels)|2=Fine (2nd order, 9 channels)", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echo direction detail", "Plain: echoes come from 4 broad directions. Fine: 9, so each echo comes more clearly from its wall; about twice the work. Starts the echoes again. Default Fine.")
SL_DIAL(D_ACOUSTICS_STEAM_DIRECT, "acoustics_steam_direct", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sound by Steam Audio", "On: Steam Audio shapes each sound for your two ears. Off: OpenAL does. Needs Headphone 3D sound. Default On.")
SL_DIAL(D_ACOUSTICS_STEAM_OCCLUSION, "acoustics_steam_occlusion", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Muffling by Steam Audio", "On: Steam Audio works out what walls, doors and floors let through, by their material. Off: the game's own rays.")
SL_DIAL(D_ACOUSTICS_DIRECT_LEVEL, "acoustics_direct_level", SK_NUM, 0, 100, 2, 80, "%d%%", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sound level (Steam Audio)", "How loud the sounds played by Steam Audio are, next to the game's own mix: 0% to 100%. Default 80%.")
SL_DIAL(D_ACOUSTICS_STEAM_PATHING, "acoustics_steam_pathing", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sound paths by Steam Audio", "On: a sound you cannot see reaches you along real routes, round corners and through open doors. A shut door blocks it.")
SL_DIAL(D_ACOUSTICS_PATH_LEVEL, "acoustics_path_level", SK_NUM, 0, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sound paths level", "How loud a sound is when it reaches you along a route round corners: 0% to 400%. Default 100%.")
SL_DIAL(D_ACOUSTICS_PATH_WALLS, "acoustics_path_walls", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, !DV(D_ACOUSTICS_RAYS),
        "Paths muffled by walls", "On: a sound behind rock or a door is never clearer than the walls and doors between say, whether it comes straight through or round corners. Off: Steam Audio's own levels, much clearer. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_MUFFLED, "acoustics_echo_muffled", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echoes muffled too", "On: a sound's echo is muffled the same as the sound, so a sound behind a wall does not ring in your room. Off: echoes are made from the unmuffled sound. Default On.")
SL_DIAL(D_ACOUSTICS_SOURCE_CM, "acoustics_source_cm", SK_NUM, 5, 300, 5, 5, "%d cm", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Sound source size", "How big a sound's source counts as: 5 to 300 cm. Bigger: it fades more gently behind a corner. Default 5 cm.")
SL_DIAL(D_MUSIC_BUFFER_MS, "music_buffer_ms", SK_NUM, 50, 600, 25, 150, "%d ms", 1, "", PRESET_NO, DN_ALWAYS, DT_TUNE, 1,
        "Music buffer", "Music kept ready ahead: 50 to 600 ms. More: fewer gaps when the PC is busy, but the music answers later. Default 150.")
SL_DIAL(D_MUSIC_THREAD_HIGH, "music_thread_high", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_TUNE, 1,
        "Music thread first", "On: making the music comes before the game's other work, so a busy moment leaves no gap in the tune. Default On.")
SL_DIAL(D_MUSIC_CLEAN_VOLUME, "music_clean_volume", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_TUNE, 1,
        "Music volume, clean", "On: the Roland plays the music at its own full level and the Music volume turns the sound down afterwards, so the Roland itself (its reverb too) always works at full precision; as loud as the old way at every step. Off: the volume is turned down inside the Roland (the old way). Default On.")
SL_DIAL(D_MUSIC_ROLAND_VOICES, "music_roland_voices", SK_NUM, 32, 256, 32, 256, "%d voices", 1, "32=32 voices (original)", PRESET_NO, DN_ALWAYS, DT_TUNE, 1,
        "Roland voices", "Notes the Roland can sound at once for the music: the real unit has 32, and a busy passage cuts notes short. More: none cut. From the next start. Default 256.")
SL_DIAL(D_MENU_MUSIC, "menu_music", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_ALWAYS, DT_TUNE, 1,
        "Music in the menu", "On: the music plays on while this menu is open and while a new level is being built. Off: it stops with the paused game. Default On.")
SL_DIAL(D_FX_HEAT_SHIMMER, "fx_heat_shimmer", SK_NUM, 0, 300, 10, 100, "%d%%", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Heat shimmer", "A sound heard through the hot air over a fire, lava or a blast flickers a little, the high notes most, as real hot air bends sound. 0% off, 100% as real, up to 300%. Default 100%.")
SL_DIAL(D_FX_LIMITER, "fx_limiter", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AUDIO, DT_RESTART, 1,
        "Loudness limiter", "On: when many loud sounds land at once, the effects are turned down for that moment instead of crackling. Quieter moments are untouched. Off: the sound can crackle at its loudest. Default On.")
SL_DIAL(D_FX_ROLAND_REVERB, "fx_roland_reverb", SK_CHOICE, 0, 2, 1, 2, "", 1, "0=Off|1=On|2=Automatic", PRESET_NO, DN_AUDIO, DT_RESTART, 1,
        "Roland's own reverb", "The Roland adds a small room echo to every effect. Automatic: off while Acoustics adds the real room's. On: always.")
SL_DIAL(D_FX_MUSIC_INTERRUPT, "fx_music_interrupt", SK_SWITCH, 0, 1, 1, 0, "", 1, "0=Off|1=On", PRESET_NO, DN_AUDIO, DT_TUNE, 1,
        "Effects interrupt music", "On: as the original, each sound effect cuts notes out of the music. Off (the default): the music plays whole.")
SL_DIAL(D_ACOUSTICS_THINGS, "acoustics_things", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Furniture in the sound", "On: tables, barrels, chests, pillars and boulders block and reflect sound, each by its material. Off: empty rooms.")
SL_DIAL(D_ACOUSTICS_DOOR_FRAMES, "acoustics_door_frames", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Doorways their real size", "On: for sound, a doorway is a narrow opening in a wall. Off: an open door leaves its whole square open. Default On.")
SL_DIAL(D_ACOUSTICS_ECHO_FIRST, "acoustics_echo_first", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echoes at once", "On: a new sound echoes at once, with the echo of where you stand until its own is ready. Off: echoes can come late.")
SL_DIAL(D_ACOUSTICS_ECHO_LEVEL, "acoustics_echo_level", SK_NUM, 0, 60, 1, 10, "%d%%", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echo strength", "How loud echoes are next to the sound itself: 0% to 60%. Reverb level then scales them. Default 10%.")
SL_DIAL(D_ACOUSTICS_ECHO_MS, "acoustics_echo_ms", SK_NUM, 500, 6000, 250, 1500, "%.2f s", 0.001f, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Longest echo", "The longest an echo may ring: 0.5 to 6 seconds. A change starts the echoes again. Default 1.5 s.")
SL_DIAL(D_ACOUSTICS_BOUNCES, "acoustics_bounces", SK_NUM, 0, 64, 4, 0, "%d", 1, "0=As Echo detail", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echo bounces", "How often a sound ray bounces before it is dropped: 4 to 64. Too few cuts echoes short. Default: As Echo detail.")
SL_DIAL(D_ACOUSTICS_SCATTER, "acoustics_scatter", SK_NUM, 0, 100, 5, 80, "%d%%", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Wall roughness", "How much of each bounce scatters every way instead of reflecting as off a mirror: 0% to 100%. Default 80%.")
SL_DIAL(D_ACOUSTICS_SCATTER_BY_MAT, "acoustics_scatter_by_mat", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Roughness by material", "On: each material scatters as it would (rough rock and cloth a lot, marble, metal and water hardly), as acoustics.txt says; Wall roughness for any it does not. Off: Wall roughness for all. Default On.")
SL_DIAL(D_ACOUSTICS_MATERIALS, "acoustics_materials", SK_NUM, 0, 1, 1, 0, "%d", 1, "0=Researched (2026-11-19)|1=Earlier (2026-11-14)", PRESET_NO, DN_AC, DT_RESTART, 1,
        "Material table", "Researched: stone, rock, brick, marble, plaster, wood and the rest from published measurements (marble halls ring longer). Earlier: every stone surface rough rock, as until 2026-11-19. Starts the sound again.")
SL_DIAL(D_ACOUSTICS_ECHO_AHEAD, "acoustics_echo_ahead", SK_NUM, 2, 6, 1, 4, "%d blocks", 1, "", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echo buffer", "Blocks of echo (11 ms each) kept ready ahead: 2 to 6. Too few: crackling. More: echoes come later. Default 4.")
SL_DIAL(D_ACOUSTICS_ECHO_DIRECT, "acoustics_echo_direct", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "Echoes straight to the ears", "On: echoes go to your headphones as made. Off: placed again by Headphone 3D sound, duller. Default On.")
SL_DIAL(D_ACOUSTICS_EAX_HIGH, "acoustics_eax_high", SK_NUM, 0, 200, 10, 100, "%d%%", 1, "0=Off", PRESET_NO, DN_HIGH, DT_TUNE, 1,
        "EAX reverb on High", "Old-style EAX reverb (as Sound Blaster cards had) under the traced echoes: the room's ring, warm and full. Off: High as before. 100%: as loud as Acoustics On's reverb. Walls muffle it as they muffle the sound. Acoustics High only. Default 100%.")
SL_DIAL(D_ACOUSTICS_REVERB_STYLE, "acoustics_reverb_style", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Measured|1=Classic EAX rooms", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Reverb style", "Measured: the reverb follows what the sound rays measure in the room. Classic EAX rooms: each place gets one of the classic EAX rooms (Cave, Stone room, Castle hall, Chapel, Small water room...) chosen from what the rays measure, as late-90s games sounded. Default Classic EAX rooms.")
SL_DIAL(D_FX_SOUND_LOG, "fx_sound_log", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AUDIO, DT_TUNE, 1,
        "Sound lines in the AI log", "On: while the AI log is on (Ctrl+L), each sound you can hear gets a line in the message box: what it is, how far and which way, how loud and how muffled, whether it comes round a corner, and what plays it (Steam Audio, the EAX layer, OpenAL); also each Classic EAX room change. Your own sounds are left out. Also in home\\logs\\uwr.log. Off: the AI's lines only. Default On.")
SL_DIAL(D_ACOUSTICS_EAX_SHAPE, "acoustics_eax_shape", SK_SWITCH, 0, 1, 1, 1, "", 1, "0=Off|1=On", PRESET_NO, DN_AC, DT_TUNE, DV(D_ACOUSTICS_REVERB_STYLE),
        "Classic rooms read the shape", "On: the sound rays also measure the place's shape, so a long narrow corridor gets a corridor's or long passage's sound (a sewer pipe's by water) and a tall hall a bigger room's. Off: rooms are chosen by their size and material alone. Needs Reverb style Classic EAX rooms. Default On.")
SL_DIAL(D_ACOUSTICS_DECAY, "acoustics_decay", SK_NUM, 10, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, !DV(D_ACOUSTICS_REVERB_STYLE),
        "Ring time", "How long rooms echo, against what the sound rays measure: 10% to 400%. 100% (the default): as measured.")
SL_DIAL(D_ACOUSTICS_DECAY_HF, "acoustics_decay_hf", SK_NUM, 10, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, !DV(D_ACOUSTICS_REVERB_STYLE),
        "Ring time, high notes", "How long high notes echo, against what the sound rays measure: 10% to 400%. 100% (the default): as measured.")
SL_DIAL(D_ACOUSTICS_DECAY_LF, "acoustics_decay_lf", SK_NUM, 10, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, !DV(D_ACOUSTICS_REVERB_STYLE),
        "Ring time, low notes", "How long low notes echo, against what the sound rays measure: 10% to 400%. 100% (the default): as measured.")
SL_DIAL(D_ACOUSTICS_REFL_DELAY, "acoustics_refl_delay", SK_NUM, 0, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, !DV(D_ACOUSTICS_REVERB_STYLE),
        "First echo delay", "The wait before the first echoes, against the measured distance to the nearest surfaces: 0% to 400%. Default 100%.")
SL_DIAL(D_ACOUSTICS_LATE_DELAY, "acoustics_late_delay", SK_NUM, 0, 400, 10, 100, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, !DV(D_ACOUSTICS_REVERB_STYLE),
        "Late ring delay", "The wait before the room's long echo follows the first echoes, against what is measured: 0% to 400%. Default 100%.")
SL_DIAL(D_ACOUSTICS_REVERB_GAIN, "acoustics_reverb_gain", SK_NUM, 0, 100, 2, 32, "%d%%", 1, "", PRESET_NO, DN_EFX, DT_TUNE, 1,
        "Reverb strength", "The reverb's own loudness: 0% to 100%. Reverb level then scales it. Default 32%.")
SL_DIAL(D_ACOUSTICS_EASE_MS, "acoustics_ease_ms", SK_NUM, 0, 2000, 10, 170, "%d ms", 1, "", PRESET_NO, DN_EFX, DT_TUNE, 1,
        "Room change time", "How fast the echo changes as you enter another room: 0 to 2000 ms; all but done after 3 times this. Default 170.")
SL_DIAL(D_ACOUSTICS_FILTER_MS, "acoustics_filter_ms", SK_NUM, 0, 2000, 20, 300, "%d ms", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Muffling change time", "How fast a sound turns muffled or clear when a wall or door comes between: 0 to 2000 ms. Default 300.")
SL_DIAL(D_ACOUSTICS_ROOM_RAYS, "acoustics_room_rays", SK_NUM, 16, 512, 16, 112, "%d rays", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Room rays", "How many sound rays measure the room round you: 16 to 512. Default 112.")
SL_DIAL(D_ACOUSTICS_ROOM_LEGS, "acoustics_room_legs", SK_NUM, 3, 48, 1, 8, "%d bounces", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Room ray bounces", "How many bounces each room ray is followed for: 3 to 48. Default 8.")
SL_DIAL(D_ACOUSTICS_ROOM_REACH, "acoustics_room_reach", SK_NUM, 4, 64, 2, 10, "%d squares", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Room ray reach", "How far a room ray may go before its sound counts as gone: 4 to 64 map squares. Default 10.")
SL_DIAL(D_ACOUSTICS_WAY_REACH, "acoustics_way_reach", SK_NUM, 4, 32, 1, 10, "%d squares", 1, "", PRESET_NO, DN_AC, DT_TUNE, 1,
        "Corner reach", "How far round corners a sound is followed: 4 to 32 map squares walked. Default 10.")
SL_DIAL(D_FX_MAKEUP_STEREO, "fx_makeup_stereo", SK_NUM, 25, 1000, 5, 215, "%d%%", 1, "", PRESET_NO, DN_AUDIO, DT_TUNE, 1,
        "Loudness, speakers", "Loudness of positional sound against the game's own mix, Headphone 3D sound off: 25% to 1000%. Default 215%.")
SL_DIAL(D_FX_MAKEUP_HRTF, "fx_makeup_hrtf", SK_NUM, 25, 2000, 10, 520, "%d%%", 1, "", PRESET_NO, DN_AUDIO, DT_TUNE, 1,
        "Loudness, headphone 3D", "Loudness of positional sound against the game's own mix, Headphone 3D sound on: 25% to 2000%. Default 520%.")

SL_TAB("Controls")
SL_VIEW(MO_MOUSE, "mouse_sensitivity", SK_NUM, 0.1f, 4, 0.1f, 1, "%.1f", 1, "", "", PRESET_ALL, S.mouse, S.mouse = v, (void)0, 1,
        "Mouse sensitivity", "How fast the mouse turns the view: 0.1 (slow) to 4.0 (fast), in steps of 0.1. Default 1.0.")
SL_VIEW(MO_RINVERT, "invert_mouse", SK_SWITCH, 0, 1, 1, 0, "", 1, "Off|On", "0|1", PRESET_DEFAULT, S.invert_mouse, S.invert_mouse = v != 0, (void)0, 1,
        "Invert mouse", "On: moving the mouse forward looks down, as a flight stick. Off: forward looks up. Default Off.")

SL_TAB("Keys")
SL_PAGE(MO_KEYPAGE)

SL_TAB("AI")
SL_OWN(MO_AILEVEL, PRESET_ALL, "Devious", "Creature AI", "Original: as shipped. Devious: each creature is cunning on its own. Monstrous: they also work together, as packs.")
SL_OWN(MO_FEUD, PRESET_NO, "", "Rival creatures fight", "Now and then two creatures of rival kinds (the two goblin tribes; trolls and mountain folk against goblins; spiders hunting rats) that have not noticed you fight each other. Rare: about once in a long while. Off: as the original, where they never do.")
SL_OWN(MO_AIFRIENDS, PRESET_ALL, "On*", "Friendly creatures", "Friendly creatures nod to you, follow a while if your weapon is drawn, back away, or point out a foe. Off: as the original.")
SL_OWN(MO_AIP0, PRESET_ALL, "On*", "Hit and run", "Creatures that shoot or cast wait up to 20 s for you to come in range, strike, then back off. At Monstrous they fall back to kin.")
SL_OWN(MO_AIX0, PRESET_ALL, "On*", "Hears you run", "Creatures near you hear you run and come for you. Walking is silent to them: walk when you want to pass unheard.")
SL_OWN(MO_AIX1, PRESET_ALL, "On*", "Searches the ways out", "A creature that loses you also checks the nearest door you may have left by, before it gives up the hunt.")
SL_OWN(MO_AIX2, PRESET_ALL, "On*", "More ambushers", "Any clever creature may lie in ambush, not only goblins, mountainmen, lizardmen, outcasts and giant spiders.")
SL_OWN(MO_AIX3, PRESET_ALL, "On*", "Wary after a fight", "A creature that lost you or ran from you in the last 5 minutes lies in wait for you the next time, and does not charge.")
SL_OWN(MO_AIX10, PRESET_ALL, "On*", "Takes cover", "A creature you hurt from where it cannot get to you (across water, up a ledge) goes out of your sight and waits there.")
SL_OWN(MO_AIX11, PRESET_ALL, "On*", "Picks its ground", "A clever creature holds a doorway or narrow passage and lets you come to it. Shooters put water or a drop between you.")
SL_OWN(MO_AIX12, PRESET_ALL, "On*", "Runs out of sight", "A creature that flees runs for the nearest corner you cannot see round, not straight away from you, and hides there.")
SL_OWN(MO_AIX13, PRESET_ALL, "On*", "Learns how you fight", "Shot from afar, a creature stops walking into it and waits out of sight. Shooters that felt your blade back off sooner.")
SL_OWN(MO_AIX4, PRESET_ALL, "On*", "Fetches kin", "Monstrous only. A clever creature that loses you or hears you fetches the kin in its earshot and goes after you with them.")
SL_OWN(MO_AIP1, PRESET_ALL, "On*", "Calls for help", "Monstrous only. A creature that meets you with kin in earshot but none fighting calls them to you. Once a minute at most.")
SL_OWN(MO_AIP5, PRESET_ALL, "On*", "Calls passed on", "Monstrous only. A clever creature that is called repeats the call to its own neighbours, twice at most, so word spreads.")
SL_OWN(MO_AIP4, PRESET_ALL, "On*", "Strike together", "Monstrous only. Kin called to a fight gather three squares short of it, then come at you together, after 10 s at most.")
SL_OWN(MO_AIX6, PRESET_ALL, "On*", "Cut off the retreat", "Monstrous only. When two or more kin are called, one goes to the door behind you, so that your way back is closed.")
SL_OWN(MO_AIX5, PRESET_ALL, "On*", "The lure", "Monstrous only. A clever creature shows itself, then falls back to kin who lie in wait, to lead you in among them.")
SL_OWN(MO_AIP2, PRESET_ALL, "On*", "Pack courage", "Monstrous only. Spiders, bats and other dim creatures fall back to kin in earshot and attack together. Alone, they attack.")
SL_OWN(MO_AIP3, PRESET_ALL, "On*", "Fall back when hurt", "Monstrous only. A clever creature under about half its health runs to its kin, once a fight, and comes back with them.")
SL_OWN(MO_AIX16, PRESET_ALL, "On*", "Surround", "Monstrous only. When two kin already fight you hand to hand, the next one goes round to your side or back.")
SL_OWN(MO_AIX14, PRESET_ALL, "On*", "Won't be drawn out", "Monstrous only. A creature does not follow you more than 8 squares from where its kin were: it goes back and waits.")
SL_OWN(MO_AIX15, PRESET_ALL, "On*", "Death cry", "Monstrous only. Kin in earshot of a creature that dies are roused and wary. They go to the body, not to you.")
SL_OWN(MO_AIX7, PRESET_ALL, "On*", "Fighting roles", "Monstrous only. Shooters and casters keep behind kin who fight you hand to hand, and back off when you come near them.")
SL_OWN(MO_AIX8, PRESET_ALL, "On*", "Alarm", "Monstrous only. Kin called to a fight stay roused for 3 minutes: they watch the doors and corners near it and hunt again.")
SL_OWN(MO_AIX9, PRESET_ALL, "On*", "Hunters bring the pack", "Monstrous only. A level hunter fetches its kin first, every time it goes after you. Off: hunters come alone.")
SL_OWN(MO_AIP6, PRESET_ALL, "On", "AI messages", "Lines in the message box: a creature shrieks for help, runs to its kin or backs away; a friendly one nods, follows or warns.")
SL_OWN(MO_HUNTERS, PRESET_ALL, "2 a level*", "Level hunters", "One or two clever creatures a level track you across the whole level by a plan: your last place, doors, light, kin.")
SL_OWN(MO_AILOG, PRESET_NO, "", "AI log (Ctrl+L)", "Each creature's decision and its reason, in the message box as it is made. Not kept: off again at the next start.")
SL_OWN(MO_AILOGFILE, PRESET_NO, "", "AI log in the log file", "Every decision is also written to home\\logs\\uwr.log with the game time, Ctrl+L or not. Each part's row counts its uses.")
SL_OWN(MO_AIBY, PRESET_ALL, "Rules", "Decisions by", "Who picks among a creature's choices. Rules: the built-in rulebook, at once. Language model: an AI model file, slower.")
SL_OWN(MO_LLM, PRESET_NO, "", "Language model", "The AI model file creatures decide with when Decisions by is Language model. Left and Right pick another file.")
SL_OWN(MO_LLMGPU, PRESET_NO, "", "Model runs on", "Graphics card: fast, uses its memory. Processor: slower, leaves the card alone. Takes hold when the model next loads.")
SL_OWN(MO_LLMMODE, PRESET_ALL, "Scoring", "Model answers by", "Scoring: every choice rated in one pass, eight questions at once; fast. Grammar: the model writes its answer out; slower.")
SL_OWN(MO_LLMRATE, PRESET_ALL, "20 a second", "Model questions", "The most questions creatures may put to the model each second: 1 to 60. Any beyond that are not asked. Default 20.")
SL_OWN(MO_LLMSTALE, PRESET_ALL, "3.0 s", "Model answer too old", "An answer that comes later than this is dropped, as the moment has passed: 1 to 12 s, or Never. Default 3 s.")
SL_OWN(MO_LLMIDLE, PRESET_ALL, "10 min", "Model unloaded after", "Minutes without a question before the model's memory is freed; it loads again when needed: 1 to 60, or Never. Default 10.")

SL_TAB("Enhancements")
SL_OWN(MO_ENH + ENH_SKIP_INTRO, PRESET_NO, "", "Skip the introduction", "On: the game starts at its main menu, without the title and the introduction. From the next start. Default On.")
SL_OWN(MO_ENH + ENH_WRAP_MENU, PRESET_NO, "", "Menus wrap around", "On: the start menu and the saved games wrap from the last item to the first. Default On.")
SL_OWN(MO_ENH + ENH_FAST_PANELS, PRESET_NO, "", "Fast panels", "On: the right-hand panel slides twice as fast. Default On.")
SL_OWN(MO_ENH + ENH_FREE_HEADING, PRESET_NO, "", "Free heading", "On: sliding along a wall no longer turns your view. Default On.")
SL_OWN(MO_ENH + ENH_SUBTITLES, PRESET_NO, "", "Cutscene subtitles", "On: cutscenes show their text while the speech plays. Default On.")
SL_OWN(MO_ENH + ENH_SKILL_MESSAGES, PRESET_NO, "", "Skill messages", "On: says which skill a skill point or a trainer raised, and to what. Default On.")
SL_OWN(MO_ENH + ENH_PERSPECTIVE, PRESET_NO, "", "Straight walls when looking up", "On: in the original's 3D picture, floors, ceilings and walls stay straight when the view pitches. Default On.")
SL_OWN(MO_ENH + ENH_FULL_SPRITES, PRESET_NO, "", "Full-size sprites when looking up", "On: in the original's 3D picture, creatures and objects keep their size when the view pitches. Default On.")
SL_OWN(MO_ENH + ENH_KEY_RING, PRESET_NO, "", "Key ring", "On: a key that does not fit tries the other keys you carry, bags included, and uses the one that fits. Default On.")
SL_OWN(MO_ENH + ENH_TIDY_OBJECTS, PRESET_NO, "", "Fix: lost object slots", "On: a stack too heavy to take part of no longer loses an object slot, and lost slots are freed. Changes play. Default On.")
SL_OWN(MO_ENH + ENH_RESTORE_AT_REST, PRESET_NO, "", "Fix: restore at rest", "On: a restored game starts at rest, without the motion or fall it was saved in. Changes play. Default On.")
SL_OWN(MO_ENH + ENH_PLAIN_DEBRIS, PRESET_NO, "", "Fix: broken enchanted things", "On: an enchanted object that breaks loses its spell, so its debris casts nothing. Changes play. Default On.")
SL_OWN(MO_ENH + ENH_ARMOUR_SPELLS, PRESET_NO, "", "Fix: armour spells", "On: Resist Blows, Thick Skin and Iron Flesh add to your armour, as they were meant to. Changes play. Default On.")
SL_OWN(MO_ENH + ENH_TRUE_ENCHANTS, PRESET_NO, "", "Fix: enchantment names", "On: a melee weapon's enchantment is named for what it does (Damage or Accuracy); the original names them the other way. Default On.")

#undef SL_TAB
#undef SL_PAGE
#undef SL_OWN
#undef SL_VIEWOWN
#undef SL_VIEW
#undef SL_DIAL
