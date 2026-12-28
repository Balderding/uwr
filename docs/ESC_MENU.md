# The Esc menu

Everything you can change in uwr while you play is in one menu, opened with **Esc**. This page explains every row
of it: what it does, which values it takes, and what it needs in order to work.

## Using the menu

| Do this | To |
| --- | --- |
| Esc | Open the menu while you are in the 3D view; close it again. On the Save and Load pages Esc goes back to the options. |
| Tab or Page Down | Open the next tab. |
| Shift+Tab or Page Up | Open the tab before. |
| A left click on a tab's name | Open that tab. |
| Up / Down | Move from row to row (headings are skipped). |
| Right, or a left click | Change the row's value: the next one, or more. |
| Left, or a right click | Change the row's value: the one before, or less. |
| Enter or Space | Choose the row (the same as Right). |
| Mouse wheel, or the scrollbar on the right | Scroll the list. |

The game is paused while the menu is open. At the foot of the menu the row you are on is described: its
value in full, and under it what the row does (up to three lines).

**Tabs.** The rows are sorted into tabs, one for each section of this page: Game, Display, Graphics, Sprites, Effects,
Fog and smoke, Sound, Footsteps, Sound tuning, Controls, Keys, AI and Enhancements. Their names stand in a strip under the title, on one or two lines;
the open tab is the one in gold with a gold bar under it, and only its rows are listed. A tab that has nothing to
show at the moment is left out of the strip. The menu opens on the tab you were on last, until you close the game.

**Preset and Default settings.** Every tab except Game begins with the same two rows:

| Row | What it does |
| --- | --- |
| **Preset** | A ready-made set of the tab's settings. Left, Right, Enter or a click go to the next one (or the one before) and apply it at once. The row always shows the preset that the tab's rows match right now. As soon as you change a row so that no preset matches, it reads **Custom**: your own mix. Nothing is lost by that; pick a preset again whenever you like. |
| **Default settings** | Puts every row of the tab back to its default, the value the game uses when your settings file says nothing. It acts on Enter, Space or a left click only, so Left, Right and a right click cannot set it off by accident. It is the same as choosing the preset called Default. |

Some rows are never touched by a preset or by Default settings, because they need a restart or depend on your
machine: Display, Full screen, Vertical sync, Exposure, Font, Menu order, Music on / off and Sound on / off, the two sound device rows, HDR
peak brightness and HDR paper white, Language model and Model runs on, the AI log rows, and the rows that only
give information. Music volume and Sound volume are put back to 100% by Default only; the other Sound presets
leave them as they are. A row that is not shown at the moment, or that your graphics card does not offer, is
passed over.

| Tab | Presets | What each one sets |
| --- | --- | --- |
| Display | Default | Field of view 85, Smooth motion On, Message fade 5 s, the three door rows On, Font size 80%, Menu text, Conversation text and Message text Smooth, Menu background Solid colour, Quick menu drawing On, Quick inventory drawing On, Quick conversation drawing On, Pointer in menus System, Character sheet Full, Mini-map Off. |
| Graphics | Default | DLSS Super Resolution On in DLAA mode, Textures Original, the three map detail rows As the textures, Normal maps On at strength 0.75, Joint shadows 100%, Relief shadows Depth 8, Light colour CAT16, Light fade 2 / 3 / 4 tiles, Fire breathing 20%, Light adaptation Automatic, HDR output On, Frame overlap On, Raised stone On, Wet stone and metal 0.50, Texture smoothing 1.00, Smooth gradients On. |
| | Fastest | As Default, but DLSS mode Performance, Relief shadows Off, Wet stone and metal 0.00, Texture smoothing Off. |
| | Balanced | As Default, but DLSS mode Quality and Textures Upscaled 256. |
| | Best picture | As Default (DLAA), but Textures Upscaled 512 and Relief shadows Depth 8. |
| Raytracing | Default | Ray tracing, Ray Reconstruction, Bounced light, Object shadows, Steady shadows, Things in reflections, Light cleaning and the tab's five last rows On; Path tracing 2 bounces, Contact shadows 0.60. |
| | Fastest | As Default, but Bounced light, Path tracing, Object shadows, Things in reflections, Lava light and walls and Light through smoke Off, Contact shadows 0.00. |
| | Best picture | As Default, but Path tracing 8 bounces. |
| Sprites | (no presets) | Each row is switched on its own. |
| Effects | Default | Particles, Decals and Water On, Fog and light shafts High; Campfire smoke, Water fog and Glowing stones On; Moonstone light 10%, Fire elemental light 30%, Glow 0.50, Heat shimmer 1.00. |
| | All off | Every row of the tab Off. |
| | All on | As Default (Particles, Decals and Water On). |
| Fog and smoke | Default | Every row of the tab at its default (the main Fog and smoke switch is left as it is). |
| | Light | Fog and smoke half as thick, and less of both given off. |
| | Heavy | Fog and smoke twice as thick, and more of both given off. |
| | Faster | Coarser, smaller and cheaper: fewer cells, a shorter reach, fewer pressure passes and view steps, light refreshed a quarter at a time, no self-shadowing, no fine smoke detail. |
| | Finest | Finer and wider: more cells, a longer reach, more pressure passes and view steps, two light rays a cell. |
| Sound | Default | Music and Sound volume 100%, Positional sound On, Acoustics High (as the game comes), and every other row of the tab at its default (Headphone 3D sound On, Effects' sides Corrected, Hearing range Original, Distance fall Real, Echo detail High, Reverb level 80%, Map square size 2.4 m, Muffling by walls 100%, Sound round corners On, How sound gets through Rays, Solid walls block sound On, Solid door muffling -46 dB, Plank door muffling -11 dB, Portcullis muffling -3 dB, Open door muffling -8 dB, Sound heights On, Creature size loudness On). |
| | Original | Positional sound Off: the game's own plain sound. |
| | Positional | Positional sound On and Acoustics On. |
| | Full | Positional sound On, Acoustics High, Headphone 3D sound On. |
| Footsteps | Default | Footsteps by floor On, Footstep sounds Recorded, each floor's steps its first set (the straw bed Kenney (carpet)), Small creatures step softly On, Small creatures: your floor sounds On, Soft floors echo less On, Footstep volume 50%, Your own footsteps 60%, Footstep echo 40%, Footstep width Middle, Head for your feet On, Feet sound lower On, Footsteps at your feet On, Own footsteps plain Off. |
| | Original | As Default, with Footsteps by floor Off, Footstep sounds Original and Soft floors echo less Off: the 1992 game's two step sounds on every floor. |
| Sound tuning | Default | Every dial of the tab that is shown back at the default its row names. |
| Controls | Default | Mouse sensitivity 1.0. |
| Keys | (no presets) | Its own **Default keys** row puts every command back on the key it came with. |
| AI | Default | Creature AI Devious, every part's row On, AI messages On, Level hunters 2 a level, Decisions by Rules, Model answers by Scoring, Model questions 20 a second, Model answer too old 3 s, Model unloaded after 10 min. |
| | Original | Creature AI Original. |
| | Devious | Creature AI Devious, with every part of that level On. |
| | Monstrous | Creature AI Monstrous, with every part On. |

The Sound presets other than Default, and the AI presets, also put the tab's other rows at their defaults, as
"As Default, but" says for the Graphics ones. The public download's settings file differs from Default in a few
rows (see Defaults below), so a fresh copy may show Custom on some tabs.

**A-Z and find.** With the Display row **Menu order** set to A-Z (added 2026-12-04), the menu shows one list
instead of tabs: every row that any tab shows at the moment, in alphabetical order by its name, each followed by
its tab in grey, for example "Echo detail [Sound tuning]". The tab strip then holds a single name, A-Z. Every row
works exactly as on its tab: the same values, steps, help text and conditions for being shown.

- **Type to find.** Typing letters or digits keeps only the rows whose name contains them (capitals do not matter;
  the grey tab names are not searched). What you typed stands in the title, "Find: ech_". Backspace takes the last
  letter back; Space adds a space once something is typed (with nothing typed it chooses the row, as always).
  Ctrl or Alt with a letter is not typed. No letter reaches the game while the menu is open.
- **Esc** first goes back from a tab opened from the list (below), then clears what you typed, and only then closes
  the menu.
- **Tabs that are pages of their own** (Keys, Fog and smoke, Sprites) are one entry each, marked [tab]. The
  **Preset** and **Default settings** rows of each tab are left out of the list; instead each tab that has presets
  has one entry "<tab> presets", marked [tab]. Choosing such an entry (Enter, Right or a click) opens that tab just
  as the menu in tabs shows it, its Preset row chosen; the strip then reads "A-Z" and the tab's name. Esc, Tab or a
  click on "A-Z" goes back to the list, with the entry you came from chosen again.
- In the original's display the menu always uses tabs.

**Changes take hold at once**, and you hear or see them behind the menu, unless the row says "from the next
start". Every change is kept: the game writes it to its settings file (`settings.txt`) or to its own config
file, and reads it back the next time you start.

**Rows come and go.** A row is shown only when its feature can run. A graphics card without ray tracing has no
ray-tracing rows; the sound-tuning rows for Steam Audio appear only while Acoustics is set to High; the AI
rows marked Monstrous appear only at that level, and the model tuning rows only while a language model decides. Each table below says what a row needs.

**Defaults.** "Default" below is the value the game uses when your settings file says nothing; since 2026-12-01
every on/off feature is On (Ray Reconstruction, the
Enhancements tab for a new player) and the rest are the author's own choices (Particles, Decals, Water and Fog on, Positional sound and Acoustics High,
Normal map strength 0.75, Relief shadows at Depth 8, and the sound and footstep levels below). The public
download also comes with a settings file that turns ray tracing with DLSS Ray Reconstruction and HDR on from the
first start, with Echo detail High. What your machine cannot do is left out by the game
itself.

A "tile" or "map square" is one square of the game's map: 8 feet, about 2.4 metres.

## Game

| Row | What it does |
| --- | --- |
| **Resume** | Closes the menu and goes on with the game. Esc does the same. |
| **Save game (F5)** | Opens the Save page (below). F5 opens it straight from the game. |
| **Load game (F9)** | Opens the Load page (below). F9 opens it straight from the game. |
| **Quick save keys** | On (default) / Off | On: two commands on the Keys tab, Quick save (Shift+F5) and Quick load (Shift+F9). Quick save saves to the slot you last saved to or loaded from in this run, with the game's own save, exactly as choosing that slot on the Save page does (the same description: the level and the time); Quick load loads that slot as the Load page does. Until you have saved or loaded a slot once (from this menu's pages, F5 / F9, or the original's own panel) they save and load nothing and say so: a quick save never picks a slot itself. They work only where F5 would open the Save page (in play, the 3D view up, no menu open), never in a conversation, the map, a cutscene or on the death screen; a quick save is also refused while you fall or jump (the save keeps no motion). Each outcome is a line in the message box, such as "Quick saved: Slot II - Level 3, 12-04 18:22" (the game's own "Saving Game ..." lines come first). Off: the two commands do nothing, and Shift+F5 and Shift+F9 open the Save and Load pages as F5 and F9 do, as before. Kept in settings.txt (quicksave_keys). (Added 2026-12-04.) |
| **Key card** | On (default) / Off | On: a command on the Keys tab, Key card (F12), shows or hides a card of the most useful keys in the middle of the view, in six groups: Moving, Fighting and magic, Looking and using, Screens, Saving, Menu. The card is made from your keys as they are at that moment (the Keys tab's own table), so it is right after any change there; a command with no key reads "none", and the quick save keys and the auto-run key are left out while their rows are Off. It is drawn in the menu's smooth letters on a dark card with a thin gold frame (headings in gold, the keys in gold, never red), smaller only when it would not fit the window. It shows by itself once, the very first time you play (a second after the 3D view is up), for 8 seconds or until you press any key; settings.txt then gets "keycard_seen 1" and it never shows by itself again. It hides when this menu, the inventory, the map or a conversation opens. F1 was not free (it is the Esc menu's second key), so the card has F12, which had no command and no meaning in the 1992 game. Off: no card, it never shows by itself, and F12 reaches the game as before. Kept in settings.txt (keycard). (Added 2026-12-04.) Default On. |
| **Auto-run key** | On (default) / Off | On: a command on the Keys tab, Auto-run on / off (Num Lock), makes you walk forward by itself. It sends the game exactly what holding the forward key sends, through the same code, so the walk is the original's own: hold Shift and you run, let go and you walk. Num Lock again stops it, and so does any movement key (forward, back or a step to the side; forward takes over as if you had held it all along), opening this menu, the settings screen, the map, the inventory or a conversation, the window losing the focus, going to another level, dying, or a game being loaded. While it is on, a small "Auto-run" stands in the top-left corner of the view (light letters with a dark edge). Num Lock was chosen because no command had it and the 1992 game gives it no meaning; give it another key on the Keys tab if your keyboard has none. Off: the command does nothing and Num Lock reaches the game as before. Kept in settings.txt (autorun). (Added 2026-12-04.) Default On. |
| **New game (title screen)** | Goes back to the title screen so you can start a new character. Anything you have not saved is lost. |
| **Start-up settings (F11)** | Opens the settings screen the game has at its start, over the game: mouse capture (Follow / Lock), mouse-look speed, the master volume, the window (full screen, its scale, 4:3, whole-number scaling), the game's and the Roland ROMs' folders, recording sessions, and whether that screen shows at each start. F11 closes it again (or opens it straight from the game). |
| **Quick fades** | On (default): the map and the game's screens come up at once. Off: the original's half-second fades. Kept in uw1port.cfg (quick_fades). |
| **Map what I saw** | On (default): the map marks every place you have seen in the 3D view: in your field of view, in plain sight (rock and shut doors block it, a portcullis does not), and lit by your light, a light of the level or glowing lava. A door stays on the map once seen. Kept with your saves (SAVE0\UWRMAP.DAT, copied into each save slot with the rest). Off: the original's map alone; it only marks what its own narrow view (16 tiles deep, about 90 degrees, well lit) saw. The original's map is still kept underneath and saved as before either way, and the experience for exploring is the original's. Kept in uw1port.cfg (map_seen). (Added 2026-11-21.) |
| **Map level arrows** | Levels 1 to 8 (default): the map's up and down arrows (and the modern keys' S and W) stop at level 8, the last level with a map. Original (to 99): they go on to level 99, as the original's do, every page past 8 blank. Kept in uw1port.cfg (map_arrows8). (Added 2026-11-21.) |
| **Conversation journal** | On (default): every conversation's text is kept: what the other said, the answers you chose (and anything you typed), and narration, with who it was, the dungeon level and the in-game day it began on. **T** opens the journal (below). The journal belongs to the game you are playing: saving writes it with the save (SAVE0\UWRJRNL.DAT, copied into the save slot with the rest), loading a slot brings back that slot's journal (a slot without one, or one that cannot be read, gives an empty journal), and a new game starts empty. At most 2 MB of text is kept; past that the oldest talks go. It only records: the conversations and the game are the original's. Off: nothing is kept, no file is written, and T does nothing, as the original. Not shown in the original's display. Kept in settings.txt (journal 0 or 1). (Added 2026-12-04.) |
| **Map notes kept right** | On (default): the notes you write on the map are saved as you leave them. Off: the original's faults: when you erase the last note left, it comes back the next time you open the map; of two erased notes next to each other in the list, the second stays. Kept in uw1port.cfg (map_notes_fixed). (Added 2026-11-21.) |
| **Log detail** | How much the game writes to uwr.log. Normal is enough unless you are chasing a problem. Errors only: just what went wrong. Warnings: also what the game worked round. Normal (default): also what it is doing. Everything: also the fine detail. Takes hold at once, for the game and for the renderer. Kept in uw1port.cfg (log_detail). If UWR_LOGLEVEL is set when the game starts, it wins at the start. |
| **Quick quit** | On (default) / Off | On: when you quit, the game closes at once after saving what it keeps (its settings, the log, the recording) and leaves the graphics card's clean-up to Windows. Since the November 2026 Windows and NVIDIA driver update the full clean-up crashes inside NVIDIA's DLSS when the game quits. Off: the full clean-up, as before. Windows only. (Added 2026-11-22.) |
| **First-start progress** | On (default) / Off | On: the very first start, while the relief maps are made from your game's pictures (once, a few seconds to a few minutes), shows how far it has got in the window's title ("First start: making relief maps (once)... 40%"). Off: the window waits blank until they are made, as before. Takes hold at the next start (it only matters on a start that makes the maps). Kept in settings.txt (first_start_progress). Windows only. (Added 2026-12-04.) |
| **Quit the game** | Closes the game at once, without asking. Anything you have not saved is lost. |

### The Save and Load pages

Both pages show the same five rows.

| Row | What it does |
| --- | --- |
| **Slot I** to **Slot IV** | The four save slots. A used slot shows its description (the dungeon level and the date and time it was saved); a free one shows "(empty)". On the Save page, choosing a slot saves the game there at once and closes the menu; a game already in that slot is overwritten. On the Load page, choosing a used slot loads it and closes the menu; an empty slot does nothing. |
| **Back** | Back to the options. Esc does the same. |

### The Conversation journal (T)

T (the Keys tab's **Conversation journal** row; the key is free in the original, while J is its jump) opens the
menu on the journal, with the game paused, when the row **Conversation journal** is On.

- **The list**: everyone you have talked to, the newest talk first, each with how many talks and where the last one
  was ("2 talks, last on level 3, day 4"). Up and Down, the wheel or the pointer choose; Enter or a click opens them.
- **The reader**: every talk with them, oldest first, each under its heading (level and day), opened at the newest
  talk. Their words are in light grey, your answers in light blue, narration in pale green, headings in gold. The
  wheel, Up and Down, PgUp and PgDn, Home and End, and the scrollbar scroll it. Esc (or Backspace, or a right click)
  goes back to the list.
- Esc on the list, or T on either page, closes the journal.

## Display

| Row | Values | What it does |
| --- | --- | --- |
| **Display** | Ours / The original's | The one switch between the two games. **Ours** is the new full-screen 3D view with its own interface and everything this menu offers, each row as you last set it. **The original's** is the 1992 game as it was: its own screen and its own 3D picture, its own keys and mouse, its own sound (no positional sound or acoustics), its own creatures (Creature AI Original, no hunters), its own door rules and half-second fades, and every enhancement off. While it is chosen the menu shows only the rows that still do something: the Game rows, Display, Full screen, Menu text, Menu background, Quick menu drawing, and the music and sound rows the original had. Nothing you set is lost: choose Ours again and it all comes back. |
| **Full screen** | On / Off | On fills the whole screen; Off plays in a window. |
| **Field of view** | 50 to 120, steps of 5. Default 85 | How wide an angle you see. A higher number shows more at the sides. |
| **Smooth motion** | On (default) / Off | The game's rules move you in small steps. On, the camera glides between those steps; Off, it jumps from one to the next. The rules themselves do not change. |
| **Vertical sync** | On (default) / Off | On, each picture waits for the screen's refresh, so there is no tearing. Off, pictures go out as soon as they are made. Takes hold at the next start (the row says so until then). |
| **Message fade** | 2, 3, 5, 8, 10, 15 or 30 s, or Never. Default 5 s | How long the message box stays on screen after its newest message. Never keeps it there. |
| **Shut doors from close up** | On (default) / Off | In the original, a door you shut while standing just inside its swing hits you and swings open again. On, such a door (up to a quarter of a square inside its space) shuts all the same, and you are not moved. Off is the original's rule. |
| **Easier door targeting** | On (default) / Off | On, you can point at a door by its frame and by its open leaf from either side, when nothing else is under the crosshair. Off, as the original, only the leaf itself counts. What using the door does is unchanged. |
| **Door blocked message** | On (default) / Off | On, a line in the message box tells you when a door you shut swings open again because you stand in its way. Step back and shut it again. |
| **Font** | The game's own, or one of the fonts found. Default Calibri (when the system has it) | The letters of the whole interface. The list holds the readable fonts your system has, plus any font files placed in the game's fonts folder. |
| **Font size** | Steps of 5% (shown in pixels and percent). Default 80% | The size of the interface's letters. 100% is the size the game picks for your screen resolution. The smallest is 6 pixels, the largest 60. |
| **Menu text** | Smooth (default) / The original's | This menu's letters: a smooth font at your screen's full sharpness, or the original game's small capitals. |
| **Menu background** | Solid colour (default) / Leather | What lies behind this menu's rows and text: one dark colour, the easiest to read, or the game's own leather. |
| **Menu order** | Tabs (default) / A-Z | Tabs: the rows sorted into tabs, the menu as it always was. A-Z: one list of every row in alphabetical order, each with its tab after it in grey, and typing letters finds a row (see A-Z and find, above). Changing it keeps this row chosen. Not touched by the Display presets; not shown in the original's display. Kept in settings.txt (menu_order 0 or 1). (Added 2026-12-04.) |
| **Quick menu drawing** | On (default) / Off | On: with Pointer in menus set to System, the graphics card lays this menu over the picture and is sent it again only when something in it changes, so the game keeps nearly its full frame rate with the menu open (at 2560x1440 about 9 ms a frame, against 7.4 with it shut). With the drawn pointer: the menu's picture is kept and drawn again only when something in it changes, and the pointer is laid over its own small box. Off: the whole menu is drawn again every frame, as before (at 1920x1080 that took about 19 ms a frame, and more on a bigger screen). (Added 2026-11-22.) |
| **Quick conversation drawing** | On (default) / Off | On: the conversation screen's pieces of the original's picture and their dark edges are laid down without the slow pixel-by-pixel loops, and the text's lines and letters are kept while they stay the same (at 2560x1440 the screen went from about 19.5 to 2.2 ms a frame); the picture is the same, pixel for pixel (checked against the old drawing). Off: drawn as before. (Added 2026-11-22.) |
| **Quick inventory drawing** | On (default) / Off | On: the graphics card lays the inventory panel and its text over the picture, so the frame rate stays as with the panel shut (with our Esc menu open over it the panel is drawn the old way, under the menu). Off: the processor lays the panel over the whole picture every frame, as before (about 11 ms a frame at 2560x1440). (Added 2026-11-22.) |
| **Pointer in menus** | Drawn / System (default) | System: in this menu and the inventory the pointer is the system's own cursor (made from the game's own cross, or from the thing you carry and its count), so it moves at the monitor's refresh whatever the game's frame rate. Drawn: the game draws the pointer into its picture as before, so it moves only as often as a frame is drawn. The world's pointer and conversations keep the original's own. (Added 2026-11-22.) |
| **Conversation text** | Smooth (default) / Original | The letters in conversations. |
| **Message text** | Smooth (default) / The original's | The letters in the message box. Smooth is smaller and easier to read. |
| **Mini-map** | On / Off (default) | On: a small square map in the top-right corner of the 3D view, about a fifth of the view's height, of the places you have seen round you (15 squares a side), north up, with your arrow in the middle pointing the way you face. It shows exactly what the full map shows (with Map what I saw, ours and the original's together; without it, the original's alone), never a square you have not seen, in the full map's colours (lava amber), on a slightly see-through parchment with a thin frame. Fixed size: no zoom and no pan, as the full map. Hidden while the map, a conversation, this menu or the inventory is open. It only reads the map: the game's map, its saves and its rules are untouched. Off: no mini-map and none of its work done. Kept in settings.txt (minimap). (Added 2026-12-04.) |
| **Character sheet** | The game's page / Full (default) | The sheet in the inventory (Tab). Full shows every number the rules use; the other choice is the game's own statistics page. |

## Graphics

Rows marked "card" are shown only when the graphics card and its driver can do what the row needs.

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Resolution** | Information only | Two sizes: the size the 3D view is drawn at, then the size it is shown at. The DLSS rows decide the first. | |
| **DLSS Super Resolution** | On (default) / Off | NVIDIA DLSS makes the picture sharp and steady. It can also draw the view smaller and enlarge it, which is faster (see DLSS mode). Off draws plainly at full size. | Card; otherwise the row reads "Not on this card". |
| **DLSS mode** | DLAA (default), Quality, Balanced, Performance, Ultra Performance | The size the view is drawn at before DLSS enlarges it; the row shows that size in pixels. DLAA draws at full size and only cleans the picture: the best picture. Each mode after it draws smaller and runs faster. | DLSS on. |
| **Frame overlap** | On (default) / Off | On: while the graphics card draws one picture, the game already prepares the next (its interface, the inventory, this menu), so every screen gets the time back. Off: the game waits for each picture to be finished before it starts on the next, as before. (Added 2026-11-22.) |
| **Textures** | Original (default) / Upscaled 256 / Upscaled 512 | The pictures on walls and floors: the game's own, or sharper copies enlarged to 256 or 512 pixels a side, in the same colours. | |
| **Texture smoothing** | Off, or 0.25 to 2.00, steps of 0.25. Default 1.00 | Walls, floors and pictures are averaged over the screen pixel they are seen through. Their squares stay sharp up close, and slanted or far stone stops crawling. Higher is softer. | |
| **Normal map detail** | As the textures (default) / Original / 256 / 512 | A normal map tells the light which way each point of a surface faces, which gives flat stone its bumps. This row picks how detailed those maps are: the same as the Textures row, the 64-pixel ones, or those made from the 256 or 512 pixel textures. | |
| **Joint shadow map detail** | As the textures (default) / Original / 256 / 512 | The same choice for the maps that darken the joints between stones (see Joint shadows). | |
| **Relief height map detail** | As the textures (default) / Original / 256 / 512 | The same choice for the height maps that the stones' own small shadows are cast from (see Relief shadows). | |
| **Normal maps (F6)** | On (default) / Off | On, light picks out the bumps and grooves of the stone, so walls and floors look less flat. F6 switches it in the game too. | |
| **Normal map strength** | 0.25 to 4.00, steps of 0.25. Default 0.75 | How deep the stone's bumps look. | Normal maps on. |
| **Stone sheen** | 0.00 to 1.00, steps of 0.05. Default 0.00 | A shine on the stone walls and floors. 0 is none. | |
| **Joint shadows (AO)** | Off, or 25% to 200%, steps of 25. Default 100% | Darkens the joints and hollows between the stones of walls and floors, where little light would reach ("ambient occlusion", AO). Higher is darker. | |
| **Raised stone** | On (default) / Off | On, the stones of walls and floors stand out as real shapes. Off, walls and floors are flat, as in the original, and only the light picks out the bumps. The level is built again when you switch it. | |
| **Wet stone and metal** | 0.00 to 1.00, steps of 0.1. Default 0.50 | Stone near water is wet, and metal things on the ground shine: both mirror the light round them. Away from water stone is dry, with a faint polish. | Ray tracing for the reflections. |
| **Relief shadows** | Off, or Depth 1 to Depth 8, steps of 1. Default Depth 8 | The stones cast small shadows of their own across walls and floors, away from each light. A higher depth treats the stone's relief as deeper, so the shadows are stronger. | |
| **Sprite normal strength** | 0.00 to 1.00, steps of 0.05. Default 0.50 | How strongly the objects' and creatures' pictures are lit by their normal maps. 0 is flat. | |
| **Sprite joint shadows** | 0.00 to 1.00, steps of 0.05. Default 0.50 | How dark the objects' and creatures' occlusion maps make their creases. 0 is none. | |
| **Sprite relief depth** | 0.00 to 4.00 texels, steps of 0.25. Default 0.00 texels | How deep the objects' and creatures' height maps look. 0 is off. | |
| **Light colour** | CAT16 (default) / Bradford | Firelight is orange, but an eye that has got used to it sees it as nearly white. These are two standard formulas for working out that shift; CAT16 is the newer one. The difference is subtle. | |
| **Light fade** | Original / 2 / 3 / 4 tiles (default) | How light dims with distance. With 2 / 3 / 4 tiles a light is at half strength 2 tiles away, 30% at 3 and gone at 4 (a brighter light reaches further in the same proportion). Original uses the game's own shading by distance. | |
| **Your light** | At the eye / Over the head (default) | Where your torch or lantern is held. | |
| **Fire breathing** | Off, or 10% to 40%, steps of 10. Default 20% | Now and then a fire sags or flares for a few seconds, as real flames do. The value is how deep that swing goes. | |
| **Light adaptation** | Automatic (default), or 0% to 100% in steps of 10 | How far the eye gets used to firelight. 0% leaves the fire's raw orange on everything; 100% makes it white. Automatic works out the amount for a torch-lit dungeon and shows it in brackets. | |
| **Exposure** | 0.50 to 4.00, steps of 0.25. Default 2.00 | The picture's overall brightness before tone mapping. Takes hold at the next start. | |
| **Light gamma** | 0.50 to 2.00, steps of 0.05. Default 1.00 | The lights' falloff curve. Higher keeps rooms brighter away from the lights. | |
| **Smooth gradients** | On (default) / Off | Very fine noise hides the rings where light fades to black. | A screen without HDR. |
| **HDR output** | On (default) / Off | On an HDR monitor, with HDR switched on in Windows, fire and bright light go brighter than white, up to the monitor's peak. On a monitor that is not in HDR the row reads "On (this monitor: SDR)" and the picture is unchanged. | An HDR monitor. |
| **HDR peak brightness** | The monitor's (default), or 400 to 4000 nits in steps of 100 | The brightest the highlights go. "The monitor's" uses the figure the monitor reports. (A nit is the unit of screen brightness.) | HDR. |
| **HDR paper white** | 80 to 500 nits, steps of 10. Default 200 | How bright plain white is in HDR: the picture's normal range and the interface. | HDR. |

## Raytracing

How light is traced through the dungeon (a tab of its own since 2026-12-28). It needs a graphics card with ray tracing.

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Ray tracing** | On (default) / Off | Light and shadows are worked out by tracing rays of light through the dungeon on the graphics card. | Card; otherwise "Not on this card". |
| **DLSS Ray Reconstruction** | On (default) / Off | Ray-traced light is grainy before it is cleaned. This is NVIDIA's cleaner (a "denoiser") for it; it cleans and enlarges the picture in one go, in place of Super Resolution. | Ray tracing and DLSS both on; the row tells you which one is missing. |
| **Bounced light** | On (default) / Off | Light that hits a wall or floor bounces on into the shadows, so they are less dark. | |
| **Path tracing** | Off / 2 bounces (default) / 4 bounces / 8 bounces | Follows every pixel's light through that many bounces, each one lit for real, in place of one bounce and an estimate. The most lifelike light, and the slowest. | Ray tracing and DLSS Ray Reconstruction. |
| **Light bounces** | As many as build up / 1 / 2 (default) / 3 / 4 | How many times bounced light bounces again. Above 1 the light probes feed their light back. | Card with ray tracing |
| **Bounce ray reach** | 2.00 to 32.00 tiles, steps of 1. Default 8.00 tiles | How far a bounced light ray goes. Longer finds more light and costs a little more. | Card with ray tracing |
| **Object shadows (.)** | On (default) / Off | Objects and creatures cast shadows. The `.` key switches it in the game too. | Ray tracing. |
| **Steady shadows** | On (default) / Off | Creatures and objects cast their shadow as if they faced the light, so it stays full and still while you walk round them. Off: a shadow turns with you. | Ray tracing and Object shadows. |
| **Contact shadows** | 0.00 to 1.00, steps of 0.1. Default 0.60 | The floor and walls darken where an object or a creature stands close to them. | Ray tracing and Object shadows. |
| **Things in reflections** | On (default) / Off | Creatures, objects, doors and fires are seen in water, wet stone and shining metal. Off: only the bare walls are. | Ray tracing and Object shadows. |
| **Light cleaning** | On (default) / Off | The grain of traced shadows, bounced light and reflections is smoothed away; textures stay sharp. Off: the grain shows. With Ray Reconstruction on, that does it instead. | Ray tracing. |
| **Strong lights first** | On (default) / Off | Bounced light is looked for at the lights that give most, so there is less grain where several fires burn. Off: every light has the same chance. | Ray tracing |
| **Lava light and walls** | On (default) / Off | Walls, creatures and objects stand in the way of the light of lava. Off: it shines through them. | Ray tracing |
| **Light through smoke** | On (default) / Off | Light is dimmed by all the fog and smoke on its way. Off: by the nearest three tiles of it. | Fog and smoke |
| **Bounced light and corners** | On (default) / Off | Bounced light does not leak round corners, pillars and steps. Off: a little of it does. | Ray tracing and Bounced light |
| **Steady pictures when turning** | On (default) / Off | DLSS is told how creatures and objects turned with you, so their edges smear less while you move. Off: only how they moved. | DLSS |

## Sprites

Items whose picture has been redrawn have a row here, named after the item (Hand axe, Battle axe ...). The tab is
only there when at least one redrawn picture is installed (the 128px pictures count; the download has none), and an item without one has no row.

| Row | Values | What it does |
| --- | --- | --- |
| **All redrawn pictures** | All original / All new / All 3D / a mix | Steps every item at once: all original, then all redrawn (New), then all made from 3D models (3D) where there is one, the rest New. From a mix it goes to all New. Without any 3D pictures it is New and Original only. (Added 2026-11-20; 3D 2026-12-06.) |
| **Item style** | Sprites (default) / 128px sprites / Blender weapons / 3D mesh / Voxels | How items look. Sprites: pictures, as the rows below choose them. 128px sprites: pictures of 128 x 128 (`uwr\newart\8x\objects\NNN.png`, for items whose original is 16 x 16; for another shape, the original's size times a whole number from 2 to 8), in the world and in your pack. 3D mesh: an item lying on the floor that has a 3D model (`uwr\models3d\objects\NNN.obj`) is drawn as that model, lying flat and lit as the room. Voxels: the same with its block model (`NNN_vox.obj`). 3D mesh and Voxels change only items lying in the world; your pack, the character panel and the crosshair keep the pictures. An item without the art for the style, and things that glow, keep their usual picture. (Until 2026-12-18 this row was World items 3D, Off / On.) |
| **World items 3D size** | 1.0 to 2.5x, steps of 0.1. Default 1.7x | How large those 3D items are drawn; at 1.7x one is about as long as the item's picture. (Added 2026-12-06.) |
| **World items 3D physics** | On / Off (default) | On (with Item style 3D mesh or Voxels): those 3D items fall, tumble, bounce and settle on the floor, slopes and steps; one thrown turns in the air while the game moves it, then drops and comes to rest. Only how they look: where the game has an item, what you can reach and pick up, stays the original's. A level is entered with its items already at rest. (Added 2026-12-06.) |
| **Doll armour** | Original (default) / New | The armour worn on the figure in the inventory (Tab). New: our redrawn pictures, with more detail, where there are some (the rest stay the original's). Original: the game's own. Default Original. |
| **Doll bodies & faces** | Original (default) / New | The figure in the inventory (Tab) and the face on the character sheet. New: our redrawn bodies and faces, with much more detail, where there are some. Original: the game's own. Default Original. |
| **Wall art** | Original (default) / New | The buttons, levers, pull rings, writings and gravestones on the walls. New: our redrawn pictures, with more detail, where there are some. Original: the game's own. Default Original. |
| **Door art** | Original (default) / New | The doors. New: our redrawn pictures, with much more detail; a door's size, its hinges and how it opens stay the same. Original: the game's own. Default Original. |
| **Effect art** | Original (default) / New | Blood, splashes, fountains, explosions and spells. New: our redrawn pictures, with more detail, where there are some. Original: the game's own. Default Original. |
| **Textured plate set** | On (default) / Off | On (with World items 3D): plate armour lying on the floor is drawn as its textured 3D model, looking like the armour on the inventory figure: worn or new as the item is, for your character's sex. Off: the plain 3D models. Default On. |
| **3D item textures** | On / Off (default) | On (with Item style 3D mesh): an item whose model `NNN.obj` has a texture coordinate on every corner and its own picture (`NNN.png` beside it, or the `map_Kd` its `.mtl` names; at most 256 a side) is drawn with that picture. Off, or without either: the model's plain colours as before. The plate armour has its own row (Textured plate set). Prototype, not shipped yet. (Added 2026-12-13.) |
| **New sprites** | Off (default) / 2x / 3x / 4x | The new item and creature pictures (`data/newart/<k>x/objects/NNN.png`, `data/newart/<k>x/creatures/NN/pP_FFF.png`), each exactly k times its original both ways, drawn at the original's size with k times the detail, in the world and in the inventory. Anything without a new picture keeps its own; a creature kind is new only when every frame has one, and keeps the original's when it does not fit in the atlas (3x and 4x on a level with many kinds). Over the per-item rows below. Prototype, not shipped yet. (Added 2026-12-15.) |
| **(the item's name)** | Original (default since 2026-12-28) / New / 3D | The item's picture where it lies in the world, in your pack, in the hand, shoulder and ring holes of the character panel, and when you hold it on the crosshair. Original is the game's own 16 x 16 picture. New is the redrawn one, drawn at twice the detail in the same space. 3D is one made from a 3D model of the item, offered only for items that have one. It changes at once. |

The redrawn pictures are PNG files in the folder `uwr\newsprites\objects`, named by the item's number (`000.png` is
the hand axe); the 3D-made ones are in `uwr\newsprites3d\objects`, named the same way. A picture may be up to 32 x 32 pixels; one larger than 16 x 16 is shown at half size, so it takes the
same room as the original. The game looks for them when it starts. The original game's own inventory panel
(Character sheet: the game's page, or Display: The original's) always shows the original pictures.

## Effects

| Row | Values | What it does |
| --- | --- | --- |
| **Particles** | On (default) / Off | Sparks, smoke and dust in the air. |
| **Particle style** | Dots / Pictures (default) | How sparks, mist and puffs of smoke are drawn (with Particles On). Pictures: wisps and sparkles with detail. Dots: plain soft dots, as before. Default Pictures. |
| **Particle style** | Dots / Pictures (default) | How sparks, mist and puffs of smoke are drawn (with Particles On). Pictures: wisps and sparkles with detail, from Kenney's Particle Pack. Dots: plain soft dots, as before. |
| **Decals** | On (default) / Off | Marks left on floors and walls, such as blood. |
| **Water** | On (default) / Off | Water that moves and bends the view of what lies under it. |
| **Fog and light shafts** | Off / Low / Medium / High (default) | Fog in the air, and shafts of light through it. (Its row did not show until 2026-11-18.) |
| **Glow** | 0.00 to 2.00, steps of 0.1. Default 0.50 | A soft glow round fires, lava, lights and other bright things. |
| **Heat shimmer** | 0.00 to 2.00, steps of 0.1. Default 1.00 | The hot air over fires and lava bends what you see through it. |
| **Campfire smoke** | On (default) / Off | Grey smoke rises from every campfire, spreads under the ceiling and thins out over a few seconds. Needs Particles. |
| **Water fog** | On (default) / Off | A thin pale fog lies over the water near you and drifts slowly. Needs Particles. |
| **Glowing stones** | On (default) / Off | Glowing rocks, orbs and orb rocks shine and light the floor about a foot round them. Off, they are plain objects, as in the original. |
| **Moonstone light** | Off, or 5% to 50% of a candle, steps of 5. Default 10% of a candle | The moonstone fills the room it lies in with a deep blue light, the same everywhere in the room, round corners too. It only shines while it lies on the floor, not in your pack. |
| **Fire elemental light** | Off, or 10% to 100% of a candle, steps of 10. Default 30% of a candle | Fire elementals cast a smouldering orange light that moves with them. |
| **Campfire swell** | 0.00 to 0.60, steps of 0.05. Default 0.15 | How much the campfires swell and shrink as they burn. 0 is steady. |
| **Flame swell** | 0.00 to 0.50, steps of 0.05. Default 0.05 | How much the other fires (torches, braziers, burning things) swell and shrink. 0 is steady. |

Particles, Decals and Water are off unless your settings file turns them on (the public download's does).

## Fog and smoke

Fog and smoke have a tab of their own, next to Effects (shown when the renderer has them). It works like the
other tabs: Up and Down move, the wheel and the scrollbar scroll, and the foot describes the row you are on.

Most of its rows are **sliders**: a number on the right, and a bar in the middle of the row with a knob that
shows where the number lies between its lowest and its highest value. There are three ways to set one:

| Do this | To |
| --- | --- |
| Left / Right (or a right click / a left click on the row) | Move the slider one step down or up. |
| Press the left mouse button on the bar and drag | Put the knob where you press; it follows the pointer until you let go. |
| Type a number, then Enter | Set the value exactly. Digits, `.` and `-` work, on the main keys and the number pad. What you type is shown in place of the value, with a `_` after it. Backspace takes the last character away; Esc drops what you typed and keeps the old value (it does not close the menu); Up or Down drop it and move on. A number outside the slider's range becomes the nearest value it allows. |

The other rows are switches (On / Off) and choices, which change as everywhere else in the menu. The tab's
**Preset** row offers Default, Light, Heavy, Faster and Finest, and **Default settings** puts every row of the tab
back to its default (see Using the menu); change any slider afterwards and Preset reads Custom.

Every change is kept in `settings.txt`, as the other rows' are.

### What the tab does

Fog and smoke are simulated as real clouds: the air round you is divided into small cells, and many times a second
the game works out how the air in each cell moves, what it carries, and how much light reaches it. Water gives off a
low haze, lava gives off steam and glowing fumes, fires give off smoke that rises and gathers under the ceiling. You, the creatures,
doors, missiles and explosions push the air, so the fog parts and curls. With Ray tracing on, walls, pillars and
creatures cast shadows into it.

Limits to know about:

- Only the air in a box round you is simulated (the **Reach** row). Beyond it the older particle fog and smoke stand in, or nothing (the **Beyond the reach** row).
- A shut door does not hold fog or smoke back; walls, floors and ceilings do.
- Fog and smoke do not change what creatures can see.

### The rows

**Fog and smoke**

| Row | Values | What it does |
|---|---|---|
| **Fog and smoke** | On / Off (default On) | On: fog and smoke are real clouds in the air. They drift, rise, sink, thin out, catch the light, and you push them aside. |
| **Each level's own fog** | On / Off (default On) | On: a level can have its own fog and smoke, made in the Underworld Editor (Level, Fog and smoke): more or less haze and smoke, a draught, its air's temperature, and fog and smoke placed on the map. Kept in DATA\UWRFOG.TXT. Off: every level by these rows alone. |

**Fog (haze over water)**

| Row | Values | What it does |
|---|---|---|
| **Fog** | On / Off (default On) | On: a haze lies over water and steam rises over lava. Off: no fog; smoke is not changed. |
| **Fog thickness** | Slider: 0.00 to 4.00 x, steps of 0.05 (default 1.00) | How thick the fog looks for the same amount of it in the air: 0 (unseen) to 4. Default 1. |
| **Fog given off** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | How much haze water and lava give off: 0 (none) to 3. Default 1. |
| **Haze over water** | On / Off (default On) | On: every water square gives off haze. Off: water gives none. |
| **Steam over lava** | On / Off (default On) | On: lava gives off hot steam that rises. Off: none. |
| **Water chills the air** | Slider: 0.0 to 10.0 K, steps of 0.5 (default 3.0) | How much colder than the room the air just over water is: 0 to 10 degrees. Cold air is heavy, so the fog lies low and creeps out across the floor. Default 3. |
| **Fog dries off in warm air** | Slider: 0.00 to 1.00 /s K, steps of 0.01 (default 0.20) | How fast fog vanishes for each degree the air is warmer than the room: real droplets are gone within a second in air a few degrees warmer. 0 (never) to 1. Default 0.2. |
| **Fog droplets settle** | Slider: 0.0 to 5.0 cm/s, steps of 0.1 (default 1.0) | How fast the fog's droplets fall through still air: 0 to 5 cm a second. Real fog droplets of 20 thousandths of a millimetre fall about 1. Default 1. |
| **Lava heats the air** | Slider: 0 to 400 K, steps of 10 (default 120) | How much hotter than the room the air just over lava is: 0 to 400 degrees. Hot air rises and takes the steam up with it. Default 120. |
| **Fog spreads** | Slider: 0.00 to 0.50, steps of 0.01 (default 0.05) | How fast fog seeps sideways into clear air by itself: 0 (holds its shape) to 0.5. Default 0.05. |
| **Fog thins out** | Slider: 0.00 to 2.00 /s, steps of 0.01 (default 0.10) | How fast fog fades away: the share lost each second, 0 (never) to 2. Default 0.10. |
| **Fog layer height** | Slider: 0.10 to 2.00 sq, steps of 0.05 (default 0.45) | How high above the water the haze forms: 0.1 to 2 map squares. Default 0.45. |
| **Fog colour: warm** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.97) | The fog's colour, first of three sliders (the warm part of the light it sends back): 0 to 1. Default 0.97. |
| **Fog colour: green** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.98) | The fog's colour, second of three sliders: 0 to 1. Default 0.98. |
| **Fog colour: blue** | Slider: 0.00 to 1.00, steps of 0.01 (default 1.00) | The fog's colour, third of three sliders: 0 to 1. Default 1.00. |
| **Fog brightness** | Slider: 0.00 to 4.00 x, steps of 0.05 (default 1.00) | How brightly fog shows in light: 0 (it only dims what is behind it) to 4. Default 1. |
| **Haze shows in the dark** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | A faint pale light of its own in the haze over water, so that it is seen in dark caves too: 0 (only where a light falls on it) to 3. Default 1. |
| **Fog blocks light** | Slider: 0.0 to 8.0, steps of 0.1 (default 1.6) | How much a square's depth of full fog hides what is behind it: 0 (clear) to 8. Default 1.6. |
| **Fog droplet size** | Slider: 5 to 50 um, steps of 1 (default 15) | The size of the fog's water droplets: 5 to 50 thousandths of a millimetre. It sets how fog scatters light: a bright glow round lights seen through it. Default 15. |
| **Fog billows** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.70) | Fine cloud shapes in the fog, smaller than the simulation can hold: wisps at the edges and uneven clumps that drift with the air. 0 (smooth, even haze) to 1. Default 0.7. |
| **Mist rises in wisps** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.60) | 0: water gives off its haze evenly. Higher: it comes off in separate, shifting wisps that climb a little before they sink back, as mist does over a real pond. The same amount of haze overall. 0 to 1. Default 0.6. |
| **Cold air warms up** | Slider: 0.02 to 3.00 /s, steps of 0.01 (default 0.05) | How fast the cold air over water warms to the room's temperature: 0.02 (it stays cold and heavy, so the fog runs far across the floor and down steps) to 3 (it warms at once and the fog stays by the water). Default 0.05. |
| **Fog in veils** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.40) | The form of the fog's fine shapes: 0 (soft round clumps) to 1 (thin drifting veils and threads, as mist has). Needs the Fog billows row above 0. Default 0.4. |
| **Moving air raises more mist** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.50) | Air that moves across water takes up more haze than still air, as a light breeze does over a pond: your own passing and any draught thicken the mist. 0 (the same in still and moving air) to 1. Default 0.5. |
| **Fog dries from its edges** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.50) | 0: thin and thick fog fade at the same rate. Higher: the thin outer parts, mixed with drier air, vanish sooner and the thick middle lasts longer, so a bank of fog keeps a clearer shape. 0 to 1. Default 0.5. |
| **Fog edge softness** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.20) | 0: thin fog shows as it is. Higher: thin wisps at the edges are hidden, so the fog has a softer, later start. 0 to 1. Default 0.2. |

**Smoke**

| Row | Values | What it does |
|---|---|---|
| **Smoke** | On / Off (default On) | On: fires give off smoke that rises, gathers under the ceiling and thins out. Off: no smoke; fog is not changed. |
| **Smoke thickness** | Slider: 0.00 to 4.00 x, steps of 0.05 (default 1.00) | How thick the smoke looks for the same amount of it in the air: 0 (unseen) to 4. Default 1. |
| **Smoke given off** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | How much smoke the fires give off: 0 (none) to 3. Default 1. |
| **Campfires smoke** | On / Off (default On) | On: campfires give off smoke. Off: they give none. |
| **Torches and lanterns smoke** | On / Off (default On) | On: wall torches, lanterns and other small flames give off a thin smoke. Off: none. |
| **Blasts smoke** | On / Off (default On) | On: an explosion leaves a puff of hot smoke. Off: none. |
| **Lava fumes** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | How much smoky fume lava gives off: it rises in curls, glows with the lava's light and gathers under the ceiling. 0 (none) to 3. Default 1. |
| **Campfire smoke speed** | Slider: 0.20 to 1.50 x, steps of 0.05 (default 0.50) | How fast a campfire's smoke climbs and puffs: 0.2 (slow and lazy) to 1.5. 1 is as fast as the fire's real heat drives it. Slower smoke is also thicker. Default 0.5. |
| **Campfire heat** | Slider: 50 to 800 K, steps of 10 (default 400) | How much hotter than the room the air over a campfire is: 50 to 800 degrees. Hotter: the smoke climbs faster and thinner. A real campfire (about 30 kW): 400 just over the flames, 140 a metre up. Default 400. |
| **Torch heat** | Slider: 20 to 500 K, steps of 10 (default 120) | How much hotter than the room the air over a torch or lantern flame is: 20 to 500 degrees. Default 120. |
| **Smoke's own weight** | Slider: -1.00 to 1.00, steps of 0.01 (default 0.00) | Real smoke weighs next to nothing and goes where the warm air goes: 0. Below 0 it sinks by itself, above 0 it floats up. -1 to 1. Default 0. |
| **Heat lifts the air** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | How strongly warm air rises and cold air sinks, against the real force (gravity x the difference in temperature): 0 to 3. Default 1 (real). |
| **Smoke spreads** | Slider: 0.00 to 0.50, steps of 0.01 (default 0.03) | How fast smoke seeps sideways into clear air by itself: 0 (holds its shape) to 0.5. Default 0.03. |
| **Smoke thins out** | Slider: 0.00 to 2.00 /s, steps of 0.01 (default 0.14) | How fast smoke fades away: the share lost each second, 0 (never) to 2. Default 0.14. |
| **Air loses its heat** | Slider: 0.02 to 3.00 /s, steps of 0.01 (default 0.25) | How fast warm air cools to the room's temperature (faster still beside rock): 0.02 (stays hot, climbs far) to 3 (cools at once). Default 0.25. |
| **Smoke colour: warm** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.80) | The smoke's colour, first of three sliders (the warm part of the light it sends back): 0 to 1. Default 0.80. |
| **Smoke colour: green** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.79) | The smoke's colour, second of three sliders: 0 to 1. Default 0.79. |
| **Smoke colour: blue** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.77) | The smoke's colour, third of three sliders: 0 to 1. Default 0.77. |
| **Smoke brightness** | Slider: 0.00 to 4.00 x, steps of 0.05 (default 1.00) | How brightly smoke shows in light: 0 (black smoke that only hides) to 4. Default 1. |
| **Smoke blocks light** | Slider: 0.0 to 16.0, steps of 0.1 (default 9.0) | How much a square's depth of full smoke hides what is behind it: 0 (clear) to 16. Default 9. |
| **Smoke glow toward lights** | Slider: 0.00 to 0.90, steps of 0.05 (default 0.60) | How much brighter smoke is when you look through it toward a light: 0 (the same every way) to 0.9. Wood smoke is about 0.6. Default 0.6. |
| **Smoke billows** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.85) | Fine cloud shapes in the smoke, smaller than the simulation can hold: wisps at the edges and uneven clumps that drift with the air. 0 (smooth, even smoke) to 1. Default 0.85. |
| **Smoke comes in puffs** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.80) | 0: every fire gives off smoke evenly, as a smooth ball. Higher: it comes off in uneven puffs, as from a real fire. The same amount of smoke overall. 0 to 1. Default 0.8. |
| **Puff rate by fire size** | On / Off (default On) | On: a fire puffs at the rate real flames do, set by its width: a torch about three times a second, a campfire about twice. Off: every fire puffs slowly and unevenly. Needs the Smoke comes in puffs row above 0. |
| **Smoke fine detail** | Slider: 0.00 to 1.00, steps of 0.05 (default 1.00) | Small curls and puffs in the smoke that ride along with it, each with its own bright and dark side, so that it looks like rolling smoke and not a haze. 0 (off, faster) to 1. Needs the Smoke billows row above 0. Default 1. |
| **Smoke in round puffs** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.40) | The form of the smoke's fine shapes: 0 (soft clumps) to 1 (round puffs with dark creases between them, as rolling smoke has). Needs the Smoke billows row above 0. Default 0.4. |
| **Puffs kick the air** | On / Off (default On) | On: a fire's heat comes in the same beats as its puffs, so each puff is thrown up as a rolling ring, as a real flame sheds them. Off: steady heat. Needs the Smoke comes in puffs row above 0. |
| **Smoke edge softness** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.10) | 0: thin smoke shows as it is. Higher: thin wisps at the edges are hidden. 0 to 1. Default 0.1. |

**The air**

| Row | Values | What it does |
|---|---|---|
| **Room temperature** | Slider: 0 to 30 C, steps of 1 (default 12) | The temperature of the dungeon's still air: 0 to 30 degrees Celsius. Warm air rises faster in a cold room. Default 12. |
| **Billow size** | Slider: 0.20 to 2.00 sq, steps of 0.05 (default 0.60) | How large the fine cloud shapes of the Fog billows and Smoke billows rows are, in map squares (a square is 2.4 m). Small: fine and wispy. Large: big soft clumps. 0.2 to 2. Default 0.6. |
| **Billows spare the thick middle** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.50) | The fine cloud shapes eat into the thin outer parts of fog and smoke and leave the thick middle whole, as in a real cloud. 0 (the whole cloud is broken up) to 1 (only its edges). Default 0.5. |
| **Wisps stretch with the air** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.60) | Where the air moves, the fine cloud shapes are drawn out into streaks along its way; still air keeps its round puffs. 0 (round everywhere, a little faster) to 1. Default 0.6. |
| **Billows where the air shears** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.50) | 0: the fine cloud shapes are equally strong everywhere. Higher: stronger where layers of air slide past each other (the rolls on top of a moving sheet of fog, the edge of a rising column) and weaker in still air. 0 to 1. Default 0.5. |
| **Sharp wisps** | On / Off (default On) | On: the moving air keeps fine wisps and edges (a second, correcting pass each step). Off: the simpler method, softer and blurred, a little faster. |
| **Air comes to rest** | Slider: 0.00 to 3.00 /s, steps of 0.05 (default 0.10) | How soon moving air slows down by itself: 0 (it keeps going, as real air nearly does) to 3 (it stops at once). Default 0.1. |
| **Curls kept** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.35) | A coarse grid of air loses its small curls and eddies; this puts them back (vorticity confinement): 0 (smooth, lazy smoke) to 1 (lively). Default 0.35. |
| **Draught** | Slider: 0.00 to 1.00, steps of 0.01 (default 0.00) | A steady draught through the whole level that carries fog and smoke along: 0 (still air) to 1 map square a second. Default 0. |
| **Draught direction** | Slider: 0 to 355 deg, steps of 5 (default 0) | Which way the draught blows: 0 north, 90 east, 180 south, 270 west. Default 0. |

**Pushing it**

| Row | Values | What it does |
|---|---|---|
| **You push it** | On / Off (default On) | On: your body moves the air, so fog and smoke part in front of you and curl in behind. Off: you pass through it. |
| **Push strength** | Slider: 0.00 to 3.00 x, steps of 0.05 (default 1.00) | How hard a moving body shoves the air aside: 0 to 3. Default 1. |
| **Wake** | Slider: 0.00 to 1.00, steps of 0.05 (default 0.60) | How much of the air a moving body drags along behind it: 0 (none) to 1 (all of it). Default 0.6. |
| **Creatures push it** | On / Off (default On) | On: creatures move the air as you do. Off: they pass through fog and smoke. |
| **Doors push it** | On / Off (default On) | On: a door that swings open or shut gives the air a shove. Off: none. |
| **Missiles push it** | On / Off (default On) | On: arrows, thrown things and spell bolts leave a trail through fog and smoke. Off: none. |
| **Blast force** | Slider: 0.0 to 5.0 x, steps of 0.1 (default 1.0) | How hard an explosion throws the air outward: 0 (not at all) to 5. Default 1. |

**Light in it**

| Row | Values | What it does |
|---|---|---|
| **Shadows in fog and smoke** | On / Off (default On) | On: walls, pillars and creatures cast shadows into the fog, so light falls through it in shafts. Off: lit evenly, faster. |
| **Light rays a cell** | Slider: 1 to 4, steps of 1 (default 1) | Shadow rays for each light at each cell of air: 1 to 4. More: smoother shafts from wide flames, slower. Default 1. |
| **Light shafts strength** | Slider: 0.00 to 4.00 x, steps of 0.05 (default 1.00) | How brightly torches, fires and other placed lights show in fog and smoke: 0 (not at all) to 4. Default 1. |
| **Your light in it** | Slider: 0.00 to 2.00 x, steps of 0.05 (default 1.00) | How brightly the light you carry shows in fog and smoke round you: 0 (not at all) to 2. 1 is real; too high hides the view. Default 1. |
| **Placed lights light it** | On / Off (default On) | On: torches, fires and glowing things light fog and smoke. Off: only the light you carry does. |
| **It shadows itself** | Slider: 0.00 to 2.00 x, steps of 0.05 (default 1.00) | How much thick fog and smoke keep light from the fog and smoke behind them: 0 (off, faster) to 2. Default 1. |
| **Light scattered many times** | Slider: 0.00 to 1.00, steps of 0.05 (default 1.00) | In thick fog light bounces from droplet to droplet and gets deeper in than a straight beam: 0 (straight beams only: hard, dark cores) to 1 (real). Default 1. |
| **Room light in it** | Slider: 0.00 to 2.00 x, steps of 0.05 (default 1.00) | How much of the light bounced off the walls also lights fog and smoke: 0 (only direct light) to 2. Needs Ray tracing and Bounced light. Default 1. |

**Quality and speed**

| Row | Values | What it does |
|---|---|---|
| **Fineness** | 3, 4, 6, 8 (default 6) | Cells of air to a map square: 3, 4, 6 or 8. More: finer wisps, more work for the graphics card. A change starts the air again. Default 6. |
| **Reach** | 12, 16, 20, 24, 32 (default 20) | The simulated air is a box round you this many map squares wide: 12 to 32. Beyond it there is no fog or smoke. Default 20. |
| **Simulation rate** | 30, 60, 120, Every picture (default 60) | How often the air is moved on: 30, 60 or 120 times a second, or once every picture. Default 60. |
| **Pressure passes** | Slider: 4 to 80, steps of 2 (default 20) | How exactly air flows round walls and bodies instead of into them: 4 to 80 passes. More: truer swirls, slower. Default 20. |
| **View steps** | Slider: 8 to 128, steps of 4 (default 48) | Samples taken along each line of sight through the fog: 8 to 128. More: smoother, slower. Default 48. |
| **Fog drawn at half size** | On / Off (default On) | On: the fog and smoke are worked out for a quarter of the screen's pixels and brought up to full size by distance, with full detail kept at the edges of walls and creatures: much faster, and DLSS smooths it. Off: every pixel worked out, slower. |
| **Light refresh** | All, Half, Quarter (default Half) | The share of the air's cells whose light is worked out again each picture: all, half or a quarter. Less is faster, the light follows later. |
| **Light smoothing** | Slider: 0.00 to 0.95, steps of 0.05 (default 0.80) | How much of the light from earlier pictures is kept in each cell: 0 (none: grainy, instant) to 0.95 (smooth, slow to follow). Default 0.8. |
| **Beyond the reach** | Particles, Nothing (default Particles) | What stands in for fog and smoke outside the simulated box: the older Particles (Water fog, Campfire smoke rows), or Nothing. |

## Sound

### The three levels of sound

The sound rows build on each other. It helps to know the three levels before reading the tables.

1. **Positional sound.** Without it, the game sounds as it did in 1992: each effect is played by the game's
   sound device, with only a little left and right. With it, every effect is placed in the 3D world by OpenAL
   Soft, so it comes from where it happens and fades with distance. It works with the Roland MT-32 as the music
   and effects device, because the effects are the Roland's own sounds, rendered once and then placed. Rows that
   belong to this level: Headphone 3D sound, Effects' sides, Hearing range, the Footsteps tab, the two Loudness
   rows.
2. **Acoustics On.** The level's walls now matter. A few dozen sound rays measure the room round you (how big
   it is, how far apart its surfaces are), and a reverb is set to match, so a hall rings longer than a
   corridor. Rock and shut doors between you and a sound muffle it, and a sound round a corner is heard from
   the opening it comes through. This uses OpenAL's built-in effects (a reverb and filters): cheap, and the same
   reverb for every sound in the room. Rows: Reverb level, Map square size, Muffling by walls, Sound round
   corners, and under Sound tuning the Ring time, delay, Reverb strength, Room change and Room ray rows.
3. **Acoustics High.** Everything in level 2, but the echoes are no longer one reverb for the room. Steam Audio
   traces thousands of sound rays from each sound through the level and builds that sound's own echoes from the
   surfaces they hit. With headphones it can also make the sound itself for your two ears (binaural sound),
   work out what walls and doors let through by their material (occlusion), and bring a hidden sound to you
   along the real routes through the level (pathing). Rows: Echo detail, the Footsteps tab's Footstep echo and Soft floors echo less, and under Sound tuning
   every row that names Steam Audio or echoes.

If a level cannot start (no sound device, or a missing library), the game falls back to the level below and
plays on.

### Sound rows

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Music on / off** | On / Off | The game's music. | |
| **Music volume** | 0% to 100%, steps of 5. Default 100% | How loud the music is. | |
| **Sound on / off** | On / Off | The game's sound effects. | |
| **Sound volume** | 0% to 100%, steps of 5. Default 100% | How loud the sound effects are, the positional ones included. | |
| **Music and effects device** | None, PC speaker, Ad Lib, Sound Blaster, Sound Blaster Pro, Pro Audio Spectrum, Roland MT-32 | Which of the original game's sound devices plays the music and the effects. Takes hold at the next start (the row says so after a change). The Roland MT-32 needs its ROM files. With any other device the effects are that device's own, without positions or acoustics. | |
| **Speech device** | None, Sound Blaster, Sound Blaster Pro, Pro Audio Spectrum | Which device plays the game's recorded speech. Takes hold at the next start. | |
| **Positional sound** | On (default) / Off | Level 1 above: each sound comes from the place where it happens. | Roland MT-32 as the device. |
| **Headphone 3D sound** | On (default) / Off / Automatic | For headphones. Ordinary stereo can only say left or right; this filters each sound the way your head and ears would (an "HRTF"), so you can also tell ahead from behind, above from below. Automatic turns it on when the system reports headphones. Leave it Off for loudspeakers. The value also says whether it is **working now** (what the sound device made of it): "working now", "not in use now", or "this output cannot" (surround speakers, for one). The log says the same: `fx: HRTF on (Built-In HRTF)`. | Positional sound. |
| **Effects' sides** | As the MT-32 plays them / Corrected (default) | The Roland MT-32 swaps left and right, so the original's effects came out on the wrong side. Corrected puts each sound on its true side. | |
| **Hearing range** | Original (6 tiles) (default) / 9 tiles / 12 tiles / 16 tiles / 24 tiles | How far away a sound can be heard. A sound is at full strength within 1 m (since 2026-12-03, always: before, within one tile, so things sounded 2.4 times closer) and fades to nothing at the range; the shape of the fade is set by Distance fall. | Positional sound. |
| **Distance fall** | Original / Real / Physics (default) | (2026-12-01) Physics: free field, 1/r, 6 dB quieter each doubling of the distance (Real's curve to the power 4/3, the same soft fade to the range): about 4 dB under Real at 6 tiles; for the user to choose by ear at the rat (Real was 3.8 dB over 1/r there, rule 16a). How a sound fades with distance (2026-11-29, work\steps\RESEARCH-distance.md). Real: as in a stone corridor, full within one tile, then 4.5 dB quieter each time the distance doubles, and over the last quarter of the hearing range a soft fade to silence (at 6 tiles: -4.5 dB at 2 tiles, -9 dB at 4, silent at 6). Original: the game's own straight line in the note's velocity, which is steep (-24 dB at 4 tiles). The note's velocity carries it, as in the original (the cube root of the level: the Roland's level goes as the cube). | Positional sound. |
| **Sound heights** | On (default) / Off | (2026-12-03, the user: creatures sounded "too close", "on top of me"; sounds "where they really are in the world") A creature's walking step sits at its feet (its own height in the level: a flying creature's is where it flies), anything else it makes where it stands (its death cry, its miss, a blow on it) at its head (its feet plus its height from COMOBJ.DAT); your ears stay at your eye height. The distance is the true one in three dimensions, so a step beside you is about 1.6 m away, not 0.3 m, and the headphones hear it from below. A sound at a creature's head never counts as nearer than 0.5 m for its loudness (other sounds 25 cm). Steam Audio gets the same places (a step a tenth of a square off the floor, as your own). Off: every sound at the height of your ears, as before. Distance fall Original is never changed. | Positional sound; Distance fall Real or Physics. |
| **Creature size loudness** | On (default) / Off | (2026-12-03, the user: "The creatures sound and foot steps shouldn't be louder than the players ... unless it is a huge creature like a golem") A creature's steps and its own sounds scaled by its weight in COMOBJ.DAT: the gain is the square root of the weight (a step's sound energy goes with the foot's impact, which goes with the weight; the loudness with the square root of the energy). Everyone of a person's size (40 to 100 stones: you are 61) is exactly as loud as a person; lighter by the square root of weight / 40, heavier of weight / 100, from -12 dB to +6 dB at most: a giant rat (4 stones) -10 dB, a goblin (30) -1 dB, a troll (130) +1 dB, a dragon (200) +3 dB, a golem (400) +6 dB. Spirits with no weight are left as they are, and so are the blows landing on a creature (the weapon's sound). A small creature's soft step takes this level in place of its own half. Off: as before. | Positional sound; Distance fall Real or Physics. |
| **Acoustics** | Off / On / High (default) | Levels 2 and 3 above. | Positional sound. |
| **Echo detail** | Low (1,024 rays) / Medium (2,048 rays) / High (4,096 rays) (default) / Very high (8,192 rays) | How many sound rays Steam Audio traces, and with them how many times each may bounce (8, 16, 32 or 64). More gives smoother echoes and costs more processor time. | Acoustics High. |
| **Reverb level** | Off, or 10% to 200%, steps of 10. Default 80% | How loud the rooms' echo is, at either Acoustics level. Off leaves the muffling alone. | Acoustics On or High. |
| **Map square size** | 1.5 to 4.0 m a tile, steps of 0.1. Default 2.4 m a tile | How many metres one square of the map counts as for sound. The rays measure rooms in these squares, so a bigger square makes every room bigger and its echo longer. 2.4 m is the game's own 8 feet. | Acoustics On or High. |
| **Muffling by walls** | Off, or 10% to 100%, steps of 10. Default 100% | How much rock and shut doors quieten and dull a sound behind them. Off leaves the reverb alone. | Acoustics On or High. |
| **Sound round corners** | On (default) / Off | A sound round a corner is heard from the opening it comes through, along the way a person would walk, and not straight through the rock. | Acoustics On or High. |
| **How sound gets through** | Set levels / Rays (default) | Rays: rays from your head to the sound decide how much of it arrives. Each ray is multiplied by what every surface it crosses lets through, as acoustics.txt's "through" says for that material: a face of rock about -60 dB (low) to -80 dB (high), so a ray through a rock square (two faces) is silent; a plank door's leaf -20 / -26 / -32 dB (its gaps; -9 / -11.5 / -14 dB until the evening of 2026-11-30, when a rat behind one sounded as if nothing stood between); an iron door -44 / -54 / -66 dB; a stone slab door a little more. A portcullis is its bars: the rays between them pass, the rays on them do not (about a quarter of them, facing it), so the rays alone make it a little quieter. An open doorway is air in its frame: seen straight through, a sound is not muffled at all; off the line, it bends round the frame. The way round a corner is diffraction worked out from the shape of the place (Maekawa's barrier, by band: about -5 dB grazing an edge, more the longer the way round and the higher the sound) and the longer way's spread. On Acoustics High, Steam Audio's own rays (its occlusion, transmission and routes round corners) are heard as they come: none of the game's fixed levels are laid over them, and its routes no longer pass shut doors (2026-11-30: the probes stood in the doors' leaves). The echoes are fed what is heard, in both settings. Set levels: fixed muffling levels, as before 2026-11-30: the rows Solid walls block sound, Solid door muffling, Plank door muffling, Portcullis muffling, Open door muffling and Paths muffled by walls, which show only then. A player's own acoustics.txt gets the "through" numbers and the doors' own materials (planks, iron, slab) added after their lines. | Acoustics On or High. |
| **Corner sound from the opening** | Off / Tile middle / Edge (default) | With Rays, a sound round a corner is heard from where the first of it reaches you, at the diffraction worked out from the bend; Steam Audio's routes add nothing above it. **Edge** (since the night of 2026-11-30): from the corner's edge the way bends round (the taut way's last bend, put on the rock corner or door jamb it rests on: work\steps\PLAN-rays-paths.md step 3). **Tile middle**: from the middle of the opening's first square the listener sees (the evening of 2026-11-30); in a wide room that is up to 30 degrees off the edge. Edge applies with Acoustics High and Rays only (where the row shows); Acoustics On and Set levels hear the opening's tile middle, as before. Off: Steam Audio's routes as they come, as before 2026-11-30 evening: heard from the sound's own place (as if through the wall), and in the harness's corner up to 12 dB louder in the lows than in plain sight. A settings.txt saved before 2026-11-30 night, when this row was On / Off, keeps its number: an old On (1) now reads as Tile middle, not Edge; step the row once to Edge, or delete the acoustics_corner_opening line to take the default. | Acoustics High, Rays. |
| **Silent with no way** | On (default) / Off | With Rays and Corner sound from the opening on: a sound our rays find no way to at all (rock on the straight line at -80 dB or less in every band, no way round within the way finder's reach) is not played by Steam Audio's routes either: they were heard from the sound's own place, through the wall (the harness's winding way at 5 tiles: -10 dB in the lows, from the source). Off: they play it, as before. | Acoustics High, Rays, Corner sound from the opening not Off. |
| **Corner echoes** | On (default) / Off | (2026-12-01) The user's to set by ear: On (the boost) was added for their "too dry / no space" (2026-11-30); it feeds a far, muffled sound's echoes the square root of its level, up to 15 dB over the sound itself (rule 15 "no boost": 0 of 33 cases On), which can sound loud and in the head. Off: the echoes as quiet as the sound. With Rays, a sound round a corner rings more than one in plain sight: its echoes are fed half the bend's loss in dB (the passage's walls carry the sound round while its straight line is gone). Off: its echoes as quiet as the sound itself, as before. | Acoustics High, Rays. |
| **Sound under doors** | On (default) / Off | With Rays (the night of 2026-11-30, work\steps\PLAN-rays-paths.md step 4; the user: a rat behind a shut wooden door "doesn't sound like he is behind anything"): a sound whose straight line goes through a shut door's leaf (not a portcullis's) is heard from the gap under the door, at floor level in the door's plane, at the point of the gap nearest the straight line, so it comes from low down, under the door (its height kept, which a way round's heard point is not). Its level is what our rays let through the leaf, never louder than before (Sound under doors level); Steam Audio's own straight line and routes stand back for it, and its echoes are fed the same. With Ways through doors, a sound beside the door is heard from the gap too. Off: heard from the sound's own place, as before. | Acoustics High, Rays. |
| **Sound under doors level** | Today (default) / -4 dB / Physics | How loud a sound under a shut door is. Today: as the leaf's material lets it through (a plank door -20 / -26 / -32 dB). -4 dB: 4 dB quieter in every band. Physics: a 1 cm gap under a 5 cm leaf by Gomperts' slit (work\steps\research\rays\01-physics.md section 2: -21 / -19 / -24 dB at 2 m either side), wherever that is quieter than Today, so never louder (a plank door then -21 / -26 / -32 dB). | Acoustics High, Rays, Sound under doors On. |
| **Ways through doors** | On (default) / Off | With Rays: the way finder may pass a shut door (a portcullis it passed already). A sound behind a shut door but to its side, whose straight line meets the wall, was silent (rock, -91 dB in the harness) a step from being heard through the leaf (-20 dB): now it comes along the way through the door, at the leaf's through times the bends on its way (with Sound under doors: only those before and after the gap, which is the opening, never more than the whole way's one bend) and the longer way's spread, the louder by band of that and the straight line. When a way round was found as well, the louder of the door's way and the way round by band (not their sum), heard from the door where its way is the louder in the middle band. Heard from the gap (Sound under doors On) or the leaf's middle. The way's shape is kept by the two ends' squares (worked out again when either changes square, or the doors, the square size or the materials change). Never louder than the sound straight through the leaf: iron and stone doors are now heard beside the door, but only at their leaf's level less the bends. Off: as before. | Acoustics High, Rays, Sound round corners On. |
| **Each bend counts** | On (default) / Off | With Rays and Corner bend by the edge: a way round two corners or more loses each corner's diffraction (Maekawa by its own extra length, 4 dB less for a right-angle stone corner, 5 dB at least, the losses added), the spread over the longer way counted once. Bends within 1.5 squares of a corner's first bend count as that corner (the merge distance BEND_APART in uwacoustic.c: more than a wall's thickness; a one-square jog then counts once). Never louder than Off; a way round one corner exactly as before. The harness's winding way (two corners, 3 squares each way) is louder than the shorter L-corner with it Off (-29 against -33 dB in the mid band) and quieter with it On (-45 dB). Not yet in it: ISO 9613-2's two-edge term for corners close together, and the corners' diffuse returns (work\steps\research\rays\01-physics.md), so On is darker than the physics. Off: the whole way's extra length at once, as before. | Acoustics High, Rays, Corner bend by the edge On. |
| **Soft shadow edge** | On (default) / Off | With Rays, behind a shut door: while the slot under the door is in sight of the sound's middle, each of the 33 points of its ball of rays is tested against the door tile's jambs on its side (the face's corners, where the tile beside it is rock; no ray cast), and a point whose line to the slot passes the jamb bends round it at the same barrier as behind it. So a rat moving aside behind the door fades over its whole ball from the lit side on, instead of half the ball going into shadow at one step. The harness's eighth-square sweep, plank door, worst steps 300 Hz / 2.5 kHz / 12 kHz: 5.2 / 7.2 / 8.6 dB Off, 3.2 / 5.9 / 7.8 dB On; never louder than Off (+0.00 dB at most); from 0.75 square on the same as Off. A softer barrier formula (10 log10(1 + 20 N)) was tried and left out: up to 1.3 dB louder than Off and it moved every corner. Off: as step 4. | Acoustics High, Rays. |
| **Fade at the edge of hearing** | On (default) / Off | With Sound round corners: a sound heard only along its way round (or through a door) that goes past the way finder's reach (12 walked squares as it comes) fades out over a quarter of a second, its last way kept and 40 dB down in even dB steps, then cut; it was cut in one 100 ms probe from about -30 dB. Once out, it counts as in again only a square inside the reach (hysteresis), then fades in the same way; a sound that starts is heard as it is. The harness's reach test (a rat walking out, pacing across the edge for 6 s, and back): On, gone once and back once, never while pacing, at most 1.6 dB between 10 ms frames; Off, in and out 5 times while pacing, a 108 dB step each time. Off: as before. | Acoustics On or High, Sound round corners. |
| **Sound takes its time** | On (default) / Off | With Rays: a sound heard along a longer way than the straight line (round a corner: the pulled way; through a door's way: that way) reaches you later by the way's extra length at 343 m/s (a few to a few tens of ms), relative to the straight line, so nothing lags the picture otherwise; heard straight, or through a door's leaf on the straight line, it is not delayed. The sound itself is delayed, not its echoes (Steam Audio times those from the sound's own place). A sound starts at its delay; when its way changes, the delay glides (eased in and out, at most 1 % off in pitch, about 17 cents: no jump, no click), a 15 to 20 ms change in about 2 s. The harness's glide test (a steady 1 kHz tone, its delay 0 -> 20 -> 5 ms): pitch off at most 1.0 %, no click (1.02 against the steady tone), the delay 5.000 ms at the end, settled in 2.1 s. Off: every sound at once, as before. | Acoustics High, Rays. |
| **Echoes wait for the sound** | On (default) / Off | With Sound takes its time: a sound held back by its longer way has its echoes held back along the same gliding delay, so the sound itself comes first and its echoes after it. Without it the echoes (Steam Audio times them from the sound's own place) came 3-8 ms before the sound round every corner of the harness (rule 15 "the dry first": 1 of 11 before, 11 of 11 after), and an echo heard first from all round pulls a sound into the middle of the head. The same glide as the sound's: on the echo feed itself the pitch at most 1.0 % off, no click, the delay to 0.01 ms. Off: the echoes undelayed, as before. | Acoustics High, Rays, Sound takes its time On. |
| **Echoes fit the machine** | On (default) / Off | (2026-12-01) The echo feed measures its own mix time a second at a time. Over 60% of a block, held a second, new sounds may echo only in one slot fewer than are in use (never under 4); under 45% the slots come back one at a time; a change at most every 2 s. Sounds already echoing ring on. The Echo voices row shows the measured load ("mix N%"). Why: in the densest crowd of the game (level 6) at 20 echo voices the stream ran dry 56 times in 44 s (crackle); at 6, never. Off: no cap, as before. | Acoustics High. |
| **Echoes on more cores** | On (default) / Off | (2026-12-01) The echoes' convolution (Steam Audio's reflection effects) runs on worker threads beside the echo feed: 2, never more than the cores less 2, at the feed's own priority, with tiny numbers flushed to zero (FTZ/DAZ: inaudible, and a dying tail no longer slows them). Echo slot i belongs to worker i mod 2 for life, each worker with its own reflection mixer (a mixer is never shared between threads); the feed makes every slot's input as before, the workers apply them while it makes the sounds themselves, and it sums their buffers in a fixed order and decodes once. It waits for them until 90% of the block (or half a block after handing them the work, when the feed's own part was slow), never longer: a worker late loses only that block's share of the echoes (counted in the log); the sound itself is never held back. Why: in the level-6 crowd at 20 echo voices the reflection effects took 100-230 ms of every second on the one feed thread, and the stream ran dry. Off: one thread and one mixer, as before. Taken when Steam Audio starts: changing it starts the echoes again. | Acoustics High. |
| **Corner bend by the edge** | On (default) / Off | With Rays, how far a sound bends round a corner is measured on the way pulled tight round the corners' edges, as sound goes. Off: on the walked way through the middles of the squares, as before: it bent much further and came out quieter and duller (a gap one square off the line, 7 squares apart: -11 / -19 / -21 dB On, -20 / -29 / -31 dB Off). | Acoustics On or High, Rays. |
| **Solid walls block sound** | On (default) / Off | On: no sound comes through solid rock. A sound behind rock is heard only along a way round: the game's own (Sound round corners, up to 4 squares longer than the straight line), and on Acoustics High with Paths muffled by walls Off also Steam Audio's routes, which reach farther. With no way round it is silent, its echo too. Off: a faint muffled sound gets through the rock (about -16 / -20 / -30 dB for the low, middle and high sounds), as before 2026-11-29. | Acoustics On or High. |
| **Solid door muffling** | None, or -2 to -80 dB, steps of 2. Default -46 dB | How much a shut iron or stone door quietens a sound behind it, band by band about -44 / -54 / -66 dB at the default: a dull thud, no click (stone and iron a few dB more again, by their material's numbers in acoustics.txt). It is also every shut door whose own row below says As solid doors. Before 2026-11-29 a door was only about -11 dB; None gives that old door back (the square root of the material's transmit). Called Shut door muffling until 2026-11-30 (the same setting). | Acoustics On or High. |
| **Plank door muffling** | As solid doors, or -1 to -80 dB, steps of 1. Default -11 dB | How much a shut wooden plank door (a door of the "wood" material in acoustics.txt) quietens a sound behind it: about -9 / -11.5 / -14 dB for the low, middle and high sounds at the default. Its gaps let the highs by, so it dulls a sound far less than a solid door; it lets by about 40% of what a portcullis does (2026-11-30). With Acoustics High its leaf is left out of Steam Audio's scene while this row is on, so this row alone sets it. As solid doors gives the old sound: the plank door muffled by Solid door muffling, as before 2026-11-30. | Acoustics On or High. |
| **Portcullis muffling** | As solid doors, or -1 to -40 dB, steps of 1. Default -3 dB | How much a shut portcullis quietens a sound behind it: about -2 / -3 / -4.4 dB at the default. Sound passes its bars, and a sound coming the way round may go through it. With Acoustics High it is left out of Steam Audio's scene while this row is on. As solid doors gives the old sound: a shut portcullis muffled like an iron door, as before 2026-11-30. | Acoustics On or High. |
| **Open door muffling** | None, or -1 to -30 dB, steps of 1. Default -8 dB | How much a sound that comes through an open doorway is quietened and dulled (it bends round the frame's edges): about -6 / -10 / -15 dB for the low, middle and high sounds at the default. A sound a short way round a corner starts at the same, and fades to nothing at 4 squares more than the straight line. Needs Doorways their real size. None gives the old sound back: an open doorway clear, and the way round a corner at 1.0 / 0.8 / 0.5 as before. | Acoustics On or High. |

## Footsteps

Every row for the footsteps, yours and the creatures' (until 2026-11-28 they were on the Sound and Sound tuning tabs;
the settings are the same, so earlier choices are kept). The rows need Positional sound.

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Footsteps by floor** | On (default) / Off | On, a step sounds like the floor under it: wood, water, earth, metal and so on. Stone keeps the original's sound. Off, the original's two step sounds everywhere. | Positional sound. |
| **Footstep sounds** | Original / Recorded (default) | Recorded: footsteps recorded on real floors, one set for each kind of floor (stone, rough rock, marble, dirt, water and puddles, the straw bed). Each step is a different take, never the same one twice running, and a little higher or lower each time, as real steps are. Original: the game's own step, its note moved for the floor. A sound file of your own for a floor (uwr\sfx\001-dirt.wav and the like) still comes first. The sounds' makers and licences are in THIRD-PARTY-NOTICES.md. | Footsteps by floor. |
| **Stone floor steps** | congusbongus (default), Kenney, Fantozzi, Original | The recorded steps on stone floors (dressed blocks, the glowing pathways). Original: the game's own step on that floor only. | Footstep sounds Recorded. |
| **Rough rock steps** | congusbongus (gravel, default), Corsica_S (gravel under snow), Original | The recorded steps on rough rock floors. | Footstep sounds Recorded. |
| **Marble steps** | congusbongus (tiles, default), Fantozzi (stone), Original | The recorded steps on marble floors. | Footstep sounds Recorded. |
| **Dirt steps** | congusbongus (default), Kenney (grass), Fantozzi (sand), Original | The recorded steps on dirt floors, as at the start of the game. | Footstep sounds Recorded. |
| **Water steps** | congusbongus (default), Original | The recorded steps in water and puddles (and on lava). | Footstep sounds Recorded. |
| **Straw bed steps** | Kenney (grass), Kenney (carpet, default), Kenney (snow), Original | The recorded steps on the straw bed (straw lies on a dirt floor; grass was the default until 2026-12-01). | Footstep sounds Recorded. |
| **Small creatures step softly** | On (default) / Off | A small, light creature (a rat: the game's smallest and lightest walking creature, 0.4 stones against a goblin's 6) steps softly: in place of the original's hard tapping (the Roland's effect 14), a recorded step for the floor it walks on, from the softest of that floor's sets (stone and marble Fantozzi, rough rock and dirt congusbongus, water two of its takes, the straw bed Kenney (snow): measured, their onsets slower and less spiky than the stone boots'), half as loud as a person's step (-6 dB, then Footstep volume) and pitched a little higher. Bats, worms and slugs make no footsteps and are left as they are. Off: the creature's step as before. | Footstep sounds Recorded. |
| **Small creatures: your floor sounds** | On (default) / Off | (2026-12-02) A small creature's soft step uses the same recordings as your own feet on that floor: the set the floor's row picks (Stone steps, Marble steps, ...), every take of it, still half as loud and pitched a little higher. Off: the softest set of that floor (the row above), which on stone and marble differs from yours. | Small creatures step softly On. |
| **Soft floors echo less** | On (default) / Off | A step on dirt, the straw bed or water sends only a part of itself into the room's echo (dirt 30%, straw 20%, water 60%: acoustics.txt's "echo"), as on a real soft floor, where a step is a dull sound that hardly sets the rock ringing. Off: steps on every floor echo as on stone. | Acoustics High, Footsteps by floor. |
| **Footstep volume** | Off, or 10% to 200%, steps of 10. Default 50% | How loud footsteps are, yours and the creatures', next to the other sounds. | Positional sound. |
| **Your own footsteps** | 0% to 200%, steps of 10. Default 60% | How loud your own footsteps are, on top of Footstep volume, so you can turn yours down and leave the creatures' as they are. 0% silences your own steps. | Positional sound. |
| **Footstep echo** | Off, or 10% to 200%, steps of 10. Default 40% | How strongly footsteps echo in the room, next to other sounds' echoes. | Acoustics High. |
| **Footstep width** | Middle, or 50% to 800%, steps of 50. Default Middle | How far to the left and right your own two feet sound. Original is the game's own, barely apart. Middle puts both in the centre. 400% is half-way to each side. | Positional sound. |
| **Head for your feet** | On (default) / Off | Your own footsteps are made for the KEMAR head (SADIE II: a dummy with a body, measured down to 81 degrees below), whatever Head shape says, so they sound below you: the body's shadow is the main cue for "below". With KEMAR as Head shape it changes nothing. Without the KEMAR file in `uwr\hrtf`: the chosen head. | Acoustics High, Headphone 3D sound, Sound by Steam Audio. |
| **Feet sound lower** | On (default) / Off | Your own footsteps lose a little treble (a 4 dB high shelf from about 3 kHz) before they are placed for your ears: less treble is heard as lower, as the body shades a sound from below. | Acoustics High, Headphone 3D sound, Sound by Steam Audio. |
| **Footsteps at your feet** | On (default) / Off | Your own footsteps come from below you, where your feet are (about 1.3 m under your ears, a little ahead), so with Headphone 3D sound they sound under you. Off: from just in front of you at ear height, as before 2026-11-19. | Positional sound. |
| **Own footsteps plain** | On / Off (default) | Your own footsteps exactly as the Roland plays them: no echo, no floor sound, no placing for headphones, no muffling. A way to compare by ear with everything else left on. |

## Sound tuning

These rows are the fine controls of the sound system: every number it uses is here, so that it can be tuned by
ear. Most players never need them. Each is heard at once.

### Always shown

| Row | Values | What it does |
| --- | --- | --- |
| **Music buffer** | 50 to 600 ms, steps of 25. Default 150 ms | How much music is kept ready ahead of the sound device. More means fewer gaps in the tune when the computer is busy; the music then answers a little later. |
| **Music thread first** | On (default) / Off | The part of the program that makes the music runs ahead of the game's other work, so a busy moment does not leave a gap in the tune. |
| **Music volume, clean** | On (default) / Off | On, the Roland plays the music at the original level and the Music volume turns the finished sound down, at full precision: each step is as loud as before. Off, the volume is turned down inside the Roland, as before 2026-11-18: the Roland then worked 38 dB down at Music volume 15, its reverb included (in a quiet passage 36 different sample values against 2,617 at full volume). Only while our positional sound plays the effects (otherwise they come from the same Roland and the old way stays). |
| **Roland voices** | 32 voices (original), or 64 to 256 voices, steps of 32. Default 256 voices | How many notes the Roland can sound at once for the music. The real MT-32 and CM-32L have 32 ("32 (original)"), and in a busy passage the unit cuts sounding notes short to start new ones (the main theme loses some 36 notes between 9.7 and 13 seconds). More voices: no note is cut. Heard from the next start. |
| **Music in the menu** | On (default) / Off | On, the music plays on while this menu is open, though the game is paused, and while a new level is being built (the game waits for its picture; in DOS the music played on through a level's load too). Off, the music stops with the game. |

### With Positional sound

| Row | Values | What it does |
| --- | --- | --- |
| **Heat shimmer** | 0% to 300%, steps of 10. Default 100% | Hot air is uneven, and sound travels faster through its warmer pockets, so a sound that crosses the rising air over a fire, lava or a blast is bent this way and that and flickers a little in loudness, the high notes most. The hot places are the ones the fog and smoke use (flames, lava, blasts, at the Fog and smoke page's temperatures), whether the fog and smoke are shown or not. A sound only ever dips (by up to about 4.5 dB in the high notes through a campfire's plume at 100%), never gets louder; your own sounds and a sound whose fire is its own source are left alone. 0% turns it off. Fog and smoke themselves are not added: damp air and smoke change nothing you could hear over a dungeon's distances. Shown while Acoustics is on. |
| **Loudness limiter** | On (default) / Off | OpenAL's own limiter on everything our positional sound plays. With it off, a moment where many loud sounds land together can add up past full scale, and on a sound card that takes float samples (as most do now) Windows then cuts the peaks flat, which you hear as a crackle. On, the whole is turned down for that moment instead; below full scale it does nothing at all. The sound starts again when you change it, which takes a moment. |
| **Roland's own reverb** | Off / On / Automatic (default) | The Roland sound module adds a small room echo of its own to every sound effect. Automatic turns it off while Acoustics is On or High, because the game then adds the echo of the real room you stand in; with Acoustics off it stays, as in the original. On keeps it always, Off never. The effects are made again when you change it, which takes a moment. |
| **Effects interrupt music** | On / Off (default) | The original took a music channel for every sound effect, so notes of the tune went missing while you walked or fought. Off, the music plays whole, because the positional sound plays the effects. On is the original's behaviour. |
| **Loudness, speakers** | 25% to 1000%, steps of 5. Default 215% | The loudness of the positional sound against the game's own mix, when Headphone 3D sound is off. |
| **Loudness, headphone 3D** | 25% to 2000%, steps of 10. Default 520% | The same when Headphone 3D sound is on (the headphone filter loses more level, so the figure is higher). |

### With Acoustics On or High

| Row | Values | What it does |
| --- | --- | --- |
| **Room measured here** | Information only | What the sound rays measure where you stand now: how long the room rings, in seconds, for low, middle and high notes, and how far sound travels between its surfaces, in metres. It changes from room to room. |
| **Furniture in the sound** | On (default) / Off | Tables, benches, barrels, chests, pillars and boulders stand in the way of sound and reflect it, each by what it is made of, so a room sounds by what is in it. Off, the rooms count as empty. |
| **Doorways their real size** | On (default) / Off | For sound, a doorway is an opening half a square wide in a wall, with the door in it when shut. Off, an open door leaves its whole square open, and two rooms joined by a door ring as one. |
| **Muffling change time** | 0 to 2000 ms, steps of 20. Default 300 ms | How quickly a sound turns muffled or clear when a wall or a door comes between you and it. |
| **Room rays** | 16 to 512 rays, steps of 16. Default 112 rays | How many rays measure the room round you. |
| **Room ray bounces** | 3 to 48 bounces, steps of 1. Default 8 bounces | How many bounces each of those rays is followed for. |
| **Room ray reach** | 4 to 64 squares, steps of 2. Default 10 squares | How far a room ray may travel before its sound counts as gone. |
| **Corner reach** | 4 to 32 squares, steps of 1. Default 10 squares | How far round corners a sound is followed, in squares walked. |
| **Material table** | Researched (2026-11-19) (default) / Earlier (2026-11-14) | What the level's walls, floors and doors are made of for the sound. Researched (since 2026-11-19, `acoustics.txt`): rough rock, dressed stone, brick, marble, plaster (the stucco walls), wood, straw, metal, water and dirt, each from published measurements (docs/SOUND_RESEARCH.md): a marble hall now rings longer than a rock cave. Earlier (`acoustics-2026-11-14.txt`): every stone surface rough rock, as until then. The sound starts again when you change it. An `acoustics.txt` you have edited yourself is never written over. |
| **Reverb style** | Measured / Classic EAX rooms (default) | (2026-12-03) Measured: the reverb follows what the sound rays measure in the room. Classic EAX rooms: each place gets one of the classic EAX rooms (Cave, Stone room, Castle hall, Chapel, Small water room, Wooden room...) chosen from what the rays measure (its size, its ring time and what its first rays hit), as late-90s games sounded. The presets' numbers are OpenAL Soft's. With Classic the Ring time and delay rows below are hidden: the room's preset sets them. |
| **Sound lines in the AI log** | On (default) / Off | (2026-12-03) While the AI log is on (Ctrl+L), each sound you can hear gets a line in the message box and in uwr.log: what it is, how far and which way from your facing, how loud and how muffled ("blocked": nothing gets through), whether it comes round a corner ("via opening"), and what plays it (steam, +eax: the EAX layer's copy feeds the reverb, openal); also each Classic EAX room change. Your own sounds are left out. |
| **Classic rooms read the shape** | On (default) / Off | (2026-12-03) With Classic EAX rooms: the sound rays also measure the place's shape (its longest and shortest way across, floor to ceiling). A long narrow corridor gets the Stone corridor sound (rock), the Castle long passage (dressed stone) or the Sewer pipe (water); a tall dressed-stone hall a bigger room's. Off: by size and material alone. Shown with Classic EAX rooms. |

### With Acoustics On only

These shape the OpenAL reverb of level 2. At High the echoes come from Steam Audio and these rows are hidden. The Ring time and the two delay rows are also hidden with Reverb style Classic EAX rooms.

| Row | Values | What it does |
| --- | --- | --- |
| **Ring time** | 10% to 400%, steps of 10. Default 100% | How long rooms ring, as a share of what the rays measure. 100% is as measured. |
| **Ring time, high notes** | 10% to 400%, steps of 10. Default 100% | The same for the high notes alone. |
| **Ring time, low notes** | 10% to 400%, steps of 10. Default 100% | The same for the low notes alone. |
| **First echo delay** | 0% to 400%, steps of 10. Default 100% | The wait before the first echoes, as a share of the measured distance to the nearest surfaces. |
| **Late ring delay** | 0% to 400%, steps of 10. Default 100% | The wait before the room's long ring follows the first echoes. |
| **Reverb strength** | 0% to 100%, steps of 2. Default 32% | The reverb's own loudness, before Reverb level scales it. |
| **Room change time** | 0 to 2000 ms, steps of 10. Default 170 ms | How quickly the ring changes when you walk into another room. The change is all but done after three times this. |

### With Acoustics High only

| Row | Values | What it does |
| --- | --- | --- |
| **EAX reverb on High** | Off, or 10% to 200%, steps of 10. Default 100% | (2026-12-03) Old-style EAX reverb (as Sound Blaster cards had) under the traced echoes: the room's ring, warm and full. Off: High as before. 100%: as loud as Acoustics On's reverb. Walls muffle it as they muffle the sound. Reverb style picks Measured or Classic EAX rooms for it too. |
| **Fast echo rays** | On (default) / Off | The sound rays behind the echoes are traced by Intel's Embree, which comes inside Steam Audio, on several of the processor's threads at once (a quarter of them, 2 to 8): about six times quicker than Steam Audio's own ray tracer on two threads, which Off goes back to. The echoes are the same either way; quicker, they follow you more closely and leave the processor freer. Steam Audio is started again when you change it, which takes a moment. |
| **Sounds with echoes** | 1 to 32 sounds, steps of 1. Default 20 sounds | How many sounds at once have echoes of their own. Up to 64 sounds play at once, every one shaped by Steam Audio; the newest this many also echo. More echoes cost processor time; fewer leaves the processor freer. |
| **Muffling on its own thread** | On (default) / Off | Steam Audio's muffling and sound paths are worked out on a thread of their own, every 8 ms, so the sound is never late waiting for them (they took about a quarter of each block's time in the mixing). Off: worked out while the sound is mixed, as before. |
| **Steam Audio on speakers** | On (default) / Off | With speakers or Headphone 3D off: Steam Audio still shapes each sound, with its muffling and its paths round corners, panned between the two speakers. Off: speakers get OpenAL's sound and our own muffling, as before (the echoes stay Steam Audio's either way). |
| **Surround speakers** | On (default) / Off | With 4, 5.1 or 7.1 speakers (as Windows is set up): Steam Audio's sound and echoes are mixed for every speaker around you, so a sound behind you comes from behind. Off: they come from the front two only, as before. The game's other sounds use every speaker either way. Headphones are not changed: they keep the 3D sound made for two ears. The sound starts again when you change it. |
| **Always headphones** | On (default) / Off | The sound is made for headphones (the 3D head) even when the device says it is 4, 5.1 or 7.1 speakers, as many headsets do: OpenAL Soft is asked for stereo headphone output (ALC_OUTPUT_MODE_SOFT, stereo HRTF). Before 2026-11-30 such a headset got speaker sound with no head. Turn the headset's own virtual surround off in its app, or it changes the sound a second time. On real surround speakers only the front two play then: choose Off. Off: the device's own layout, as before. The sound starts again when you change it. | Headphone 3D sound On. |
| **Head shape** | KU100 head (SADIE II) (default since 2026-12-01), KEMAR head (SADIE II) (the default from 2026-11-29), or Steam Audio's own | The head your headphone sound is made for. Every head hears a little differently; when sounds behind or above you seem to come from in front, try another. Measured heads are `.sofa` files in `uwr\hrtf` (SADIE II's KU100 and KEMAR dummy heads to start with; any SOFA "SimpleFreeFieldHRIR" file works). The list puts a KEMAR head first, then the rest by name; the default is the second in that list, the KU100 head as shipped (KEMAR has a torso and goes down to 81 degrees below, where Steam Audio's own head stops at 45). With fewer than two head files the default is Steam Audio's own. The echoes start again when you change it. |
| **Close sounds louder** | On / Off (default) | A sound within one square of you gets louder the closer it is, up to 3 times (+10 dB) at a third of a square, while its echo stays as it is, so the sound itself stands out from the room as a real one beside you does. Eased over each block, never a jump. Not your own sounds. Needs Sound by Steam Audio. | Only for a sound in plain sight: one close behind a door or reached round a corner gets none of it.
| **Close-by effect** | Off, or 1 to 9, steps of 1. Default 3 | A sound less than a metre from your head gets more bass and more in the nearer ear, as a real one does (the near field; Resonance Audio's model: the sound again with its lows +6 dB, 0.67 ms late, to the nearer ear, at 1 / distance - 1, times this / 9). Held back so that it never lifts a sound by more than 6 dB. Needs Headphone 3D sound and Sound by Steam Audio. | Only for a sound in plain sight: one close behind a door or reached round a corner gets none of it.
| **Echo direction detail** | Plain (1st order, 4 channels) / Fine (2nd order, 9 channels) (default) | Plain: the echoes come from 4 broad directions (first-order ambisonics). Fine: 9 (second order), so each echo comes more clearly from its own wall; about twice the work. The echoes start again when you change it. |
| **Sound by Steam Audio** | On (default) / Off | With Headphone 3D sound (and, with Steam Audio on speakers, on speakers too, panned): each sound itself is made for your two ears by Steam Audio's binaural rendering, from the place where it happens. Off, OpenAL places it. |
| **Muffling by Steam Audio** | On (default) / Off | With Sound by Steam Audio: what the walls, doors and floors between you and a sound let through is worked out by Steam Audio's rays, from what each surface is made of. Off, by the game's own rays. |
| **Sound level (Steam Audio)** | 0% to 100%, steps of 2. Default 80% | With Sound by Steam Audio: how loud those sounds are against the game's own mix. |
| **Sound paths by Steam Audio** | On (default) / Off | With the two rows above: a sound you cannot see reaches you along the routes Steam Audio finds through the level, round corners and through open doorways. It comes from the side it arrives and is duller the more it bends. A shut door closes its route. Off, the game's own way round a corner is used (Sound round corners). |
| **Sound paths level** | 0% to 400%, steps of 10. Default 100% | How loud a sound is along those routes. |
| **Paths muffled by walls** | On (default) / Off | On: a sound behind rock or a door is never clearer than the game's own rays say, band by band, whether it comes straight through or along Steam Audio's routes round corners (the two together). On the game's own way round a corner the sound is heard from the opening at the game's own level, and Steam Audio's routes add nothing above it; a sound behind rock with no way round within 4 squares more is silent. Steam Audio alone lets a step through rock at about -36 dB and through a wooden door at -23 dB, and its routes pass through shut doors. Off: Steam Audio's own levels, much clearer, and its longer routes round corners are heard. Needs Acoustics High. |
| **Echoes muffled too** | On (default) / Off | On: each sound's echo is made from the sound as muffled as you hear it, the same way for every sound, so a creature behind a wall or a shut door does not ring in your room. Off: echoes are made from the unmuffled sound, as before 2026-11-29 (a step behind rock then rang about as loud as one in plain sight). Your own sounds are never muffled. Needs Acoustics High. |
| **Sound source size** | 5 to 300 cm, steps of 5. Default 5 cm | How big a sound's source counts as for the muffling rays. Bigger, and a sound fades more gradually as it passes behind a corner. |
| **Echoes at once** | On (default) / Off | A new sound's echoes start with it, using the echoes of the place where you stand until its own have been worked out. Off, they wait for their own and can come late. |
| **Echo strength** | 0% to 60%, steps of 1. Default 10% | How loud the echoes are against the sound itself, before Reverb level scales them. |
| **Longest echo** | 0.50 to 6.00 s, steps of 0.25. Default 1.50 s | The longest an echo can ring. A change starts the echoes again. |
| **Echo bounces** | As Echo detail, or 4 to 64, steps of 4. Default As Echo detail | How many times a sound ray bounces before it is dropped. Too few and an echo stops short. "As Echo detail" takes 8, 16, 32 or 64 from that row. |
| **Wall roughness** | 0% to 100%, steps of 5. Default 80% | How much of each bounce scatters in every direction and not as off a mirror. |
| **Roughness by material** | On (default) / Off | Each material scatters its echoes as it would: rough rock, dirt and cloth a lot, dressed stone and brick less, marble, metal and water hardly at all (`acoustics.txt`'s `scatter`). Wall roughness is used for any material without its own. Off: Wall roughness for every surface, as before. |
| **Echo buffer** | 2 to 6 blocks, steps of 1. Default 4 blocks | How many blocks of echoes (about 11 ms each) are kept ready ahead. Too few and the echoes crackle; more and they come a little later. |
| **Echoes straight to the ears** | On (default) / Off | The echoes, already made for two ears, go to the headphones as they are. Off, they are placed a second time by Headphone 3D sound, which makes them duller. |

## Controls

| Row | Values | What it does |
| --- | --- | --- |
| **Mouse sensitivity** | 0.1 to 4.0, steps of 0.1. Default 1.0 | How fast the mouse turns the view. Higher is faster. |
| **Invert mouse** | On / Off (default) | On, moving the mouse forward looks down, as a flight stick. |

The keys themselves are listed in [KEYBINDS.md](KEYBINDS.md), and can be changed on the Keys tab.

## Keys

Every function of the game that a key can do, with the key it has now. Change any of them to the key you want.
Every key starts as the one it always had, so nothing changes until you change it. (Since 2026-11-22 every
function is here: the menus' keys, the map's, the conversation answers, the rune keys, the original's icons and the
mouse buttons.)

| Row | Values | What it does |
| --- | --- | --- |
| **Default keys** | Enter | Every command goes back to the key it came with. |
| **A command's row** (Walk forward, Use, Map ...) | A key, a key with Shift, Ctrl or Ctrl + Alt, or none | Enter (or a click) asks for the new key: the next key you press becomes that command's key. Hold Shift, Ctrl or Ctrl + Alt while pressing it for a combination. Shift on its own is taken when you let it go. Esc gives up, Delete leaves the command with no key. Left (or a right click) puts the row's own default key back. |
| **Esc menu, and closing any menu** | Esc (always) | Esc always opens this menu and closes any menu. It cannot be changed, so you can always get out of a menu. The row under it gives the menu a second key (F1). |
| **Conversation answers**, **Runes on the shelf** | Enter: show / hide | These groups are folded: Enter shows their rows (Answer 1 to 4; the 24 runes, taking the last rune off, casting). |

- A key belongs to one command where both would work. Giving a command a key that another one has asks first: the
  row shows "F12 is Jump's: Enter swaps, Esc keeps". Enter swaps the two keys; Esc (or any other key, or a click)
  keeps both as they were. The map's and the conversations' keys only work in those screens, so they can share
  keys with play (W walks in play and goes up a level in the map).
- A key that has lost its command does nothing there. It never falls back to an older meaning.
- Some commands come with two keys (Walk forward: W and Up arrow). Each has its own row, marked "second key".
- The rows by group:
  - Moving: walking, stepping, turning, running, jumping, the standing long jump (Ctrl + Space), looking, auto-run
    on / off (Num Lock; the Game tab's Auto-run key).
  - Acting: use, look, fight mode, cast, track, sleep, map, the original's talk, get and look icons (F2, F3, F4), and
    the mouse buttons: "Left button" and "Right button" give a key that clicks at the crosshair (no key at first).
  - Panels: inventory (I, and Tab as its second key), rune bag, character and statistics pages, the
    conversation journal (T), scrolling the inventory, compass, flasks, pulling the chain (F7).
  - Menus: Esc (fixed), the Esc menu's second key (F1), the settings screen (F11), the key card (F12; the Game
    tab's Key card), and the original's Ctrl + M, F, D and Q, which open this menu.
  - Saving and loading: the save and load pages (F5, F9, and the original's Ctrl + S and Ctrl + R), quick save
    (Shift + F5) and quick load (Shift + F9) of the slot last saved to or loaded from (the Game tab's Quick save keys).
  - The map: the level above (W), below (S), back to your level (C).
  - Conversation answers 1 to 4; runes on the shelf (Ctrl + Alt + the rune's letter, Ctrl + Alt + Backspace takes
    the last off, Ctrl + Alt + Space casts). A rune given a plain key is still sent to the game as Ctrl + Alt + its
    letter, so it works the same.
  - Picture and extras: screenshot, video, ray tracing, DLSS, normal maps, shadows, full bright, the AI log.
- The key under Esc (mouse-look on / off) does nothing in our display, where mouse-look follows what you do, so it
  has no row.
- Your keys are kept in the settings file as `key_<name>` lines.
- The original's display uses the 1992 keys, so the tab is not shown there.

## AI

The creatures' numbers (hit points, damage, speed, every dice roll) are the original's at every setting here.
These rows change only what a creature chooses to do, and a creature acts only on what it saw or heard itself or
was told by its kin: it never knows where you are by cheating. "Kin" are hostile creatures of the same race;
"in earshot" is that creature type's own hearing range. A named character (one with its own conversation) keeps
the original's behaviour, apart from a friendly one's nod or warning.

### Creature AI and its parts

**Devious** makes each creature cunning on its own. **Monstrous** adds creatures working together. Every part
below has its own row, on by default; a row is shown from its own level up. Once a part has been used in this
session its row shows how often: "On (used 3)".

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Creature AI** | Original, Devious, Monstrous | How cunning creatures are. **Original** is the game as shipped. At **Devious** a creature that loses you walks to where it last knew you were and searches there (about 30 seconds); one that hears a blow, a door, a lever, a spell or a hard landing, or sees your light, goes to look; some lie in ambush by a corner or a door (up to a minute); a badly hurt one may run. The dimmest (worms, slugs, rats, lurkers, headlesses) just attack. At **Monstrous** creatures also call, fetch and wait for one another, as the rows marked Monstrous describe. | |
| **Rival creatures fight** | Off, Rare (default), Sometimes | Now and then two creatures of rival kinds that have not noticed you fight each other: the two goblin tribes (who keep to opposite ends of level 1, so theirs is the rarest), trolls and the mountain folk against goblins, and giant spiders hunting giant rats (the game's own kin groups, its race numbers). Only creatures without a conversation of their own, never your friends, never on level 7 or in the Ethereal Void. A fight begins only between two that see each other 3 to 6 squares apart; one at a time on a level; Rare tries at most once a minute and waits 5 minutes after a fight, Sometimes every 20 seconds and 2 minutes. It ends at the first death, when either notices you (you come within 3 squares, or you attack one), after two minutes, or when they are far apart. Their kills give you no experience. Off in the Original AI level. In the AI log: "feud: ...". (Added 2026-11-21.) | Devious or Monstrous. |
| **Friendly creatures** | On (default) / Off | Friendly creatures notice you when you come near: one may nod to you, follow you for a while if your weapon is drawn (half a minute at most, never more than 8 squares from its home), back away to its home, or turn to you and point out a hostile creature it can see. They never fight for you. Off, friendly creatures behave as in the original. | Devious or Monstrous. |
| **Hit and run** | On (default) / Off | A creature that shoots or casts spells holds its ground and lets you come to it (for up to 20 seconds, while it can see you), strikes when you are in range, and when you are close backs off a few steps before it strikes again. At Monstrous it falls back to its kin instead, when it has any in earshot. | Devious or Monstrous. |
| **Hears you run** | On (default) / Off | Your footsteps are heard when you run, by creatures close by (about a third of a creature's hearing range), and they come for the sound. Walking is silent to them, so walking past is a real choice. Off, footsteps are never heard, as before. | Devious or Monstrous. |
| **Searches the ways out** | On (default) / Off | A creature that has lost you and found nothing where it last knew you were goes on to the nearest door within 6 squares of that place, in case you left by it, before it gives up. The hunt lasts 15 seconds longer for that walk. | Devious or Monstrous. |
| **More ambushers** | On (default) / Off | Any clever creature (wits 10 and up) may lie in ambush. Off, only goblins, mountainmen, lizardmen, outcasts, fighters and giant spiders do. The fearless and mindless (skeletons, ghosts, ghouls, trolls, golems and the like) and creatures that live in water never ambush. | Devious or Monstrous. |
| **Wary after a fight** | On (default) / Off | A creature that hunted you and lost you, or ran from you, remembers it for five minutes. The next time it sees or hears you it does not charge: it lies in wait for you (once; if it cannot ambush, it attacks as usual). | Devious or Monstrous. |
| **Takes cover** | On (default) / Off | A creature that fights hand to hand, cannot get to you (you are across water, up a ledge) and was hurt in the last 8 seconds does not stand there to be shot: it goes to the nearest square within 5 that you cannot see, and waits. When it sees you again it comes out; hurt again with no way to you, it goes back. Not for the dimmest creatures or those that live in water. | Devious or Monstrous. |
| **Picks its ground** | On (default) / Off | A clever creature (wits 10 and up) that sees you from 4 squares or more does not charge across the open. One that fights hand to hand, when you stand in the open, takes a doorway or a passage one square wide within 3 squares of itself and lets you come to it; it goes for you when you are within 2 squares, when it is hurt, or after 15 seconds. A shooter or caster with nothing between you takes a square from which it sees you across water, lava or a drop, and shoots from there. Once a minute at most, and not when you look badly hurt. | Devious or Monstrous. |
| **Runs out of sight** | On (default) / Off | A creature that flees does not run straight away from you: it runs for the nearest square within 5 that you cannot see, and hides there for up to 45 seconds. If you find it, it fights. With no such square it flees as in the original. | Devious or Monstrous. |
| **Learns how you fight** | On (default) / Off | A creature that fights hand to hand and is hurt while you are 4 squares or more away (an arrow, a spell) stops walking into it: once a fight it goes out of your sight and waits 20 seconds for you to come, then comes on as before. A shooter or caster that has felt your blade and never your arrows backs off when you are within 4 squares, not 3. | Devious or Monstrous. |
| **Fetches kin** | On (default) / Off | A clever creature that loses you, or hears a noise you made, fetches the kin in its earshot and goes to the place with them. (Until 2026-11-17 this was part of Devious.) | Monstrous. |
| **Calls for help** | On (default) / Off | A creature that finds you while its kin are in earshot but not yet fighting calls them to the place. A creature calls once a minute at most. The dimmest creatures, and the fearless ones (skeletons, ghosts, ghouls, trolls, golems and the like), never call. | Monstrous. |
| **Calls passed on** | On (default) / Off | A clever creature that is called repeats the call to the kin in its own earshot, so the word spreads beyond the first caller's hearing. A call is passed on twice at most. | Monstrous. |
| **Strike together** | On (default) / Off | Creatures called to a fight do not arrive one by one: they gather three squares short of the place and go in together, after 10 seconds at the latest. | Monstrous. |
| **Cut off the retreat** | On (default) / Off | When two or more kin answer a call, one of them does not come to the place: it goes to the nearest door behind you (on the far side of you from the caller, within 6 squares), or failing a door to a square three beyond you, so that your way back is closed. It knows only where the caller met you. | Monstrous. |
| **The lure** | On (default) / Off | A clever creature that sees you from three squares or more, with kin in earshot who are not yet fighting, does not attack and does not call them to it. It tells them to lie in wait round the nearest of them, shows itself, and falls back there to turn and wait with them. If you follow, you walk in among them; if you do not, they come hunting after a minute. A creature tries this once in two minutes at most, and not when you look badly hurt. | Monstrous. |
| **Pack courage** | On (default) / Off | Spiders, bats and other creatures of low wits will not fight you alone when kin are in earshot: they fall back to them once, and then all attack together. With no kin about, with kin already beside it, or when you look badly hurt, it attacks at once. | Monstrous. |
| **Fall back when hurt** | On (default) / Off | A clever creature whose health drops low (under about three eighths; goblins, lizardmen, mountainmen and outcasts already at half) runs to its nearest kin, once a fight, and comes back with them. It does not run when you look badly hurt yourself. The fearless creatures never do this. | Monstrous. |
| **Surround** | On (default) / Off | When two of its kin already fight you hand to hand and a third is 2 to 5 squares off, the third does not queue behind them: once a fight it goes to a square beside or behind you (6 seconds at most to get there), then strikes. | Monstrous. |
| **Won't be drawn out** | On (default) / Off | A creature whose fight began with kin in earshot does not follow you more than 8 squares from that place when none of its kin are with it and you are not at hand: it leaves you, goes back and waits there. If you come back it fights again. At most once in 30 seconds, and not when you look badly hurt. | Monstrous. |
| **Death cry** | On (default) / Off | When a hostile creature dies, its kin at their posts within their own hearing of the place are roused: each goes to the body, which is all it knows of, and is wary and alarmed afterwards (the Wary and Alarm rows). The fearless and the dimmest neither cry nor answer. With AI messages on you read "The goblin's death cry echoes." | Monstrous. |
| **Fighting roles** | On (default) / Off | A shooter or caster whose kin are fighting you hand to hand keeps behind them: when you come within three squares of it, it backs off a few steps and shoots again, while the others hold you. | Monstrous. |
| **Alarm** | On (default) / Off | Creatures that were called to a fight stay roused for three minutes. When their hunt finds nothing they do not go back to their posts: each watches a door or corner near the place for up to a minute, hunts again, and so on until the alarm has run out. | Monstrous. |
| **Hunters bring the pack** | On (default) / Off | A level hunter that goes after you fetches its nearest kin first, every time. Off, and at Devious, hunters come alone. | Monstrous, and Level hunters on. |
| **AI messages** | On (default) / Off | Lines in the message box that tell you what a creature chose: "The goblin shrieks for help", "runs to its kin", "falls back to its kin", "backs away, watching you" (Monstrous), and a friendly creature's "nods to you", "eyes your weapon and follows you", "backs away from you", "points north: a ... is there". Off, the creatures do the same things without the lines. | Devious or Monstrous. |
| **Level hunters** | Off, 1 a level, 2 a level (default) | One or two of the cleverest hostile creatures on each level keep track of you across the whole level. A hunter notices signs of you (noises you made, your light or a light put out, doors opened, things taken, a sprung trap, its kin found dead), makes a short plan (go to where you were last seen, wait by a door, search, follow a light, go to water or rest when wounded, give up) and remembers it across a save and load. If hunters cannot run the row says why: "(no model)" means Decisions by is set to Language model and the model is not loaded. | Devious or Monstrous. |
| **AI log (Ctrl+L)** | On / Off (default) | Shows every decision a creature makes, with its reason, in the message box as it happens ("goblin #12 at 30,14: chose: ambush"). For watching how the AI works. Ctrl+L switches it in the game too. It is not kept: off again at the next start. | Devious or Monstrous. |
| **AI log in the log file** | On (default) / Off | Every decision a creature makes is also written to `home\logs\uwr.log` (and the terminal the game was started from), with the game time in seconds, whether Ctrl+L is on or not. A line that uses one of the parts ends with the part's name and how often it was used this session, "[Hit and run #3]"; when the game ends one line gives the whole count. | Devious or Monstrous. |

### Who decides

| Row | Values | What it does | Needs |
| --- | --- | --- | --- |
| **Decisions by** | Rules (default) / Language model | Who picks among the choices a creature has (hunt, investigate, ambush, fetch kin, go back, attack, flee; a friendly one's nod, follow, keep away, warn; a hunter's plan). **Rules** is the built-in rulebook: it answers at once and needs nothing. **Language model** asks an AI model file on your own computer; its answer comes a moment later (the rulebook's answer is used until then for a creature that sees you). The model is loaded only while this row is set to it. Nothing is sent over the internet. | Devious or Monstrous, and at least one model file. |
| **Language model** | The model files found | The model file used when Decisions by is Language model. Left and Right step through the files in the game's model folder (`.gguf` files). | At least one model file. |

### Language model tuning

Shown only while Decisions by is Language model. Most players never need these rows.

| Row | Values | What it does |
| --- | --- | --- |
| **Model runs on** | Graphics card (default) / Processor | Where the model is worked out. The graphics card is much faster and holds the model in its memory beside the game's picture. The processor is slower but leaves the graphics card to the picture. Takes hold the next time the model is loaded (at the next start, or after it was unloaded for being idle). |
| **Model answers by** | Scoring (default) / Grammar | How the answer is read from the model. Scoring gives the model the choices and rates each one in a single pass, up to eight creatures' questions at once: fast. Grammar lets the model write its answer out, held to the allowed words: slower. Takes hold at once. |
| **Model questions** | 1, 2, 5, 10, 20 (default), 30, 40 or 60 a second | The most questions creatures may put to the model each second. Any beyond that are not asked, which keeps a crowded level from swamping the model. |
| **Model answer too old** | 1, 2, 3 (default), 5, 8 or 12 s, or Never | An answer that arrives later than this after its question is thrown away, because the moment it was asked about has passed. |
| **Model unloaded after** | 1, 2, 5, 10 (default), 20, 30 or 60 min, or Never | After this long without a question the model is unloaded and its memory given back to the game; it is loaded again when the next question comes. |

The settings file has one more switch with no row: `llm=0` keeps the model from ever loading. Since Decisions by
is Rules by default and the model loads only when that row asks for it, the row does the same job.

More about the creatures' AI and the language model: [LLM_NPC_AI.md](../LLM_NPC_AI.md).

## Enhancements

Changes the original game does not have, and fixes for its faults. A new player (a home with no `enhance=` line
yet) starts with every row of this tab On (since 2026-12-01); from then on they are kept in uw1port.cfg's `enhance=` line, the same line `--enhance NAME` writes, and act at once. The ones our display always
has on (mouse-look, the modern keys, the rune keys, combined moves, the wide look up and down) are set by the
Display row and have no row here; invert-look follows Controls > Invert mouse; smart hunting follows AI > Creature AI.
The tab is not shown with the original's display, which has every enhancement off.

| Row | What it does |
| --- | --- |
| **Skip the introduction** | The game starts at its main menu, without the title and the introduction (from the next start). |
| **Menus wrap around** | The start menu and the saved games wrap from the last item to the first. |
| **Fast panels** | The right-hand panel slides twice as fast. |
| **Free heading** | Sliding along a wall no longer turns your view. |
| **Cutscene subtitles** | Cutscenes show their text while the speech plays. |
| **Skill messages** | Says which skill a skill point or a trainer raised, and to what. |
| **Straight walls when looking up** | In the original's 3D picture, floors, ceilings and walls stay straight when the view pitches. |
| **Full-size sprites when looking up** | In the original's 3D picture, creatures and objects keep their size when the view pitches. |
| **Key ring** | A key that does not fit tries the other keys you carry, bags included, and uses the one that fits. |
| **Fix: lost object slots** | A stack too heavy to take part of no longer loses an object slot, and lost slots are freed. Changes play. |
| **Fix: restore at rest** | A restored game starts at rest, without the motion or fall it was saved in. Changes play. |
| **Fix: broken enchanted things** | An enchanted object that breaks loses its spell, so its debris casts nothing. Changes play. |
| **Fix: armour spells** | Resist Blows, Thick Skin and Iron Flesh add to your armour, as they were meant to. Changes play. |
| **Fix: enchantment names** | A melee weapon's enchantment is named for what it does (Damage or Accuracy); the original names them the other way round. |
