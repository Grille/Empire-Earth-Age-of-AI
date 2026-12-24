# The mod's own renderer: the DirectX 7 the game uses

The plan (the player, 2026-10-27): the mod implements the DirectDraw 7 / Direct3D 7 calls the game makes itself, on
Direct3D 11, instead of a wrapper's whole DirectX 7 (DDrawCompat: screenshots, recording and the game's warning dialogs
fail - its own presentation window covers the game's; GOG's wrapper, dgVoodoo: half the frame rate, intro videos fail,
the ground decals z-fight). Owning the renderer is also where the frame time can be won: the game's cost is per call in
the DirectX 7 runtime and the driver (docs/testing.md, the 2026-10-11 profile).

## What the game calls

Measured by the probe (autotest `dx_probe=1`, dll/test/dxprobe.c) on 2026-10-27 with GOG's wrapper: a 10 and a
20-minute game (Continental 101), the intro videos and main menu, the scenario editor. The two display DLLs
(DX7HRDisplay.dll, DX7HRTnLDisplay.dll) are the only importers of ddraw.dll (`DirectDrawCreateEx`,
`DirectDrawEnumerateA/ExA`); everything else is a method of an object made from that. Per frame in the game: ~276
draws, 12.5k vertices, 13.5k indices, 409 SetRenderState, 207 SetTextureStageState, 165 SetTransform, 157
SetMaterial, 73 SetLight, 276 vertex buffer locks, 4 Blt. The menus are 2D (Blt and locks of CPU surfaces, a 3D frame
now and then), the editor the game's 3D at ~440 fps on an empty map.

**DirectDraw7**: QueryInterface (IID_IDirect3D7 only), CreateSurface, EnumDisplayModes, GetCaps, GetDisplayMode,
SetCooperativeLevel (NORMAL, NORMAL|MULTITHREADED), GetAvailableVidMem, AddRef / Release.
Surfaces it makes (DDSD flags caps caps2):

| kind | caps | use |
|---|---|---|
| primary | PRIMARYSURFACE 3DDEVICE VIDEOMEMORY (flags CAPS only) | the screen |
| render target | OFFSCREENPLAIN 3DDEVICE VIDEOMEMORY, 32 bit | the back buffer; locked by the mod (WAIT READONLY, every frame with a wrapper other than DDrawCompat: the D3D11 present reads it back) |
| z-buffer | ZBUFFER VIDEOMEMORY, 32 bit depth | attached to the render target (AddAttachedSurface) |
| CPU surfaces | OFFSCREENPLAIN SYSTEMMEMORY, 565 / XRGB8888 | the UI's software composition, Bink's frames (640x480): Lock, Blt to the back buffer |
| sprites | OFFSCREENPLAIN VIDEOMEMORY + CKSRCBLT, colour key 0xFF..0xFF | UI pieces blitted with KEYSRC |
| textures | TEXTURE, managed, static or dynamic hint | 2x2 .. 256x256 |
| mipmapped textures | TEXTURE MIPMAP COMPLEX, managed static, MIPMAPCOUNT | 8x8 .. 256x256, the full chain (GetAttachedSurface MIPMAP to walk it, Lock per level) |

Pixel formats: ARGB8888 (385 in a game), XRGB8888 (81), RGB565 (11), ARGB4444 (9), the depth format.

**Surface7**: Blt (DONOTWAIT with source and both rects; DONOTWAIT KEYSRC; COLORFILL), GetAttachedSurface (MIPMAP,
ZBUFFER), Lock (none / WAIT / WAIT READONLY), Unlock, SetColorKey (SRCBLT), AddAttachedSurface, GetPixelFormat
(binkw32), GetSurfaceDesc / GetCaps (the mod), AddRef / Release.

**Direct3D7**: EnumDevices, CreateDevice (HAL, T&L HAL), CreateVertexBuffer (WRITEONLY SYSTEMMEMORY, FVF 0x152, 4096
vertices - three of them).

**Device7**: GetCaps, EnumTextureFormats, BeginScene / EndScene, SetRenderTarget, Clear (ZBUFFER; TARGET once),
SetTransform (WORLD, VIEW, PROJECTION), SetViewport, SetMaterial, SetLight (one, DIRECTIONAL), LightEnable,
SetRenderState, DrawPrimitiveVB (triangle lists, line lists), DrawIndexedPrimitiveVB (triangle lists), SetTexture
(stage 0; stage 1 always NULL), SetTextureStageState.

**VertexBuffer7**: Lock (WRITEONLY with NOOVERWRITE, or DISCARDCONTENTS), Unlock. One vertex format for everything:
FVF 0x152 = position, normal, diffuse colour, one texture coordinate pair (36 bytes).

**Render states** (all values seen): ZENABLE 0/1, ZWRITEENABLE 0/1, ZFUNC LESS / LESSEQUAL (NEVER at the start),
ALPHATESTENABLE 0/1, ALPHAFUNC GREATER, ALPHAREF 0 / 127 / 229, ALPHABLENDENABLE 0/1 with SRCBLEND/DESTBLEND
ONE/ZERO or SRCALPHA/INVSRCALPHA, CULLMODE NONE / CW / CCW, FOGENABLE 0/1, FOGVERTEXMODE LINEAR, FOGCOLOR,
FOGSTART / FOGEND, LIGHTING 0/1, AMBIENT (a handful of colours), COLORVERTEX 0/1, DIFFUSE- and
AMBIENTMATERIALSOURCE material / colour 1 (specular and emissive: material), NORMALIZENORMALS 1, LOCALVIEWER 0,
SPECULARENABLE 0, CLIPPING 0/1 (toggled ~285 times a frame - a hint for the runtime, nothing to draw), FILLMODE
solid, SHADEMODE gouraud, DITHERENABLE, COLORKEYENABLE, ANTIALIAS 0, EXTENTS 0. No z-bias, no stencil, no
specular, no table fog.

**Texture stage 0** (stage 1: COLOROP / ALPHAOP DISABLE): COLOROP and ALPHAOP DISABLE, MODULATE, SELECTARG1 (the
editor), arguments TEXTURE / DIFFUSE; ADDRESS WRAP / CLAMP; MAG and MINFILTER POINT / LINEAR; MIPFILTER NONE / POINT /
LINEAR; MIPMAPLODBIAS 0 / -0.75 / -1; TEXCOORDINDEX 0.

So the 3D is one vertex shader (world-view-projection, one directional light with ambient and the material sources,
linear vertex fog) and one pixel shader (stage 0's three operations, alpha test, fog), with the depth / blend /
raster states as a few cached D3D11 state objects.

## How the mod would do it

- The display DLLs' `DirectDrawCreateEx` import returns the mod's objects (C structs with COM vtables) implementing
  the methods above; any other method logs once and returns DDERR_UNSUPPORTED, so a call the probe never saw shows up
  at once. Both display DLLs make the same calls.
- Direct3D 11 on the game window (the device and flip-model swap chain of present_d3d.c): the render target and depth
  buffer are D3D11 textures; textures upload at Unlock (mip levels each); CPU surfaces stay in memory and upload when
  blitted to the GPU; the back buffer reads back only when something locks it (the mod's own shot reads the D3D11
  texture instead).
- The game's vertex buffers become windows into one large per-frame upload buffer; states are compared before they are
  set, so the ~600 state calls per frame cost nothing unless a value changes.
- Screenshots and recording see a normal DXGI window; the warning dialogs paint (nothing covers the window).
- A setting (`[display] renderer`), default off until it plays the same picture: with game_seed the same game frame by
  frame, the mod's `shot` from DDrawCompat and from the own renderer compared automatically.

Steps: the objects and the 2D path (menus, Bink, the UI's blits, present); the 3D (states, shaders, lights, fog,
mipmaps); the picture compared and fixed (half-pixel offset, fog formula, texture formats, the decals' depth); then
the frame time.

## Status

2026-10-27, steps 1 and 2 (`[display] renderer = own`, default `wrapper`; dll/engine/render.c, render_3d.c): the
display DLLs' DirectDraw imports go to the mod's objects (every method the probe measured; any other logs
`# render: X.Y not implemented` once and returns E_NOTIMPL), surfaces in memory and on Direct3D 11, Blt / BltFast
(fills, copies, stretched, colour key), locks of the render target read back only the locked rect, the frame goes
into the window through present_d3d.c's swap chain without a read-back. Checked in headless slot runs: the intro
videos (Bink) and the main menu draw (shots), no call outside the measured list; the 3D is not drawn yet (the
menu's background is black, the device keeps every state and counts the draws). Open: opening the scenario editor
from the menu stopped the game (all threads waiting) once - with the 3D. The display DLL lists 800x600x16 among the
modes it needs: every mode is enumerated in 32 and 16 bits. Autotest `render_trace=N` logs the first N calls
(`# render call`, caller, thread); the pipe's `profile stacks` lists every thread's code addresses.

2026-10-27, step 3 (render_3d.c): the 3D draws. The menus' pictures and buttons are 3D too (textured quads; only
the cursor is a Blt). One vertex shader (world-view-projection, directional lights with ambient and the material
sources, linear / exp / exp2 vertex fog by view depth or range) and one pixel shader (stage 0's operations with
their arguments, alpha test, the colour key, fog); depth, blend, raster states and samplers made once per
combination and set only when they change, the constants uploaded only when changed; each draw's vertices and
indices copied into one upload buffer (4 MB / 1 MB, no-overwrite, discarded when full; an indexed draw's indices
count from its start vertex); half a pixel shift for Direct3D 7's pixel centres; Clear with rects writes depth
through a quad. Only FVF 0x152 and list / strip types are drawn (anything else logs once). Checked: the main menu
and a Continental game draw in full (terrain, water, trees, units, shadows, the interface). Not compared with
DDrawCompat's picture yet (step 4); the editor's stop not looked at again.

2026-10-27, step 4, the picture against DDrawCompat's (docs/testing.md `wrapper_dll`, scripts/test/render_compare.*):
the same game, 20 shots each. Two differences found and fixed: the half-pixel shift went the wrong way (everything one
pixel up-left - the interface matched to 0.7 of 255 once shifted back); the fog factor was clamped per vertex - the
driver interpolates it unclamped and clamps per pixel (the game's fog runs over a narrow depth band, 50 to 58, so
triangles cross its ends: the horizon band's fog was 19% off). After them the mean difference is 5.4-9.2 against
6.3-10.9 between two DDrawCompat runs of the same game (water, swaying trees and the ground's light patches move in
real time, paused too): within the noise. Interface, buildings, units and the decals on the ground (selection circles)
match exactly. Tried and dropped: colour interpolated without perspective (worse).

2026-10-28, batching (the player: 100 fps in a busy base). The game draws an object at a time: 5000 draws a frame in a
late base, 1100-2600 elsewhere. The minute's log line measures it: `# render: frames, draws (the last minute a frame:
draws in batches, ms in them, ms in Present)`. On a copy of the player's autosave (headless, paused at the same step,
the same view, 2580 draws a frame): 0.53 us a draw before, 0.43 after - 1.37 ms a frame to 1.10. Two changes: draws in
a row whose states match go to the GPU as one (2580 draws in 440 batches; the world matrix is the vertex's own, an index
into a ring of matrices read by the vertex shader; strips become lists; anything else that uses the context sends the
batch first - rd3_flush); and the state step is skipped when nothing but the world matrix changed (the setters note a
change only when the value differs - the game sets most states over and over to what they are). Fewer GPU calls alone
gained nothing: the cost was the mod's own per-draw work. The rest of a 10 ms frame is the game's own. Tried and
dropped: the matrices in a constant buffer discarded per batch (the frame rate fell to a third - the driver stalls).
Picture: the same as before (mean difference 0.05-0.46 at the same moment; trees and light patches move in real time).

2026-11-04, the frame recorded (the player, after the shadows' workarounds: "take control of these renderer steps ...
fighting the game's antique renderer seems a bad idea"). engine/render_frame.c: a batch is no longer drawn when it ends
but goes into the frame's list with the states it was collected under (targets, viewport, blend, depth, raster,
texture, sampler; the vertex and pixel constants as snapshots shared by a run of batches) and its place in the upload
buffers; the list is drawn at the scene's end (rf_scene_end), or earlier where something needs the context as the game
left it (rd3_submit: a texture uploaded that the list draws with, a surface freed, a read back or a lock's write, the
2D path, a Clear, the overlay, the present). The mod's own passes go in with the whole frame known - the shadows' maps
from this frame's casters before anything is drawn. The upload buffers (48 / 16 / 4 MB) are a ring written without
overwrite, so a recorded batch's data stays where it is; the ring starts over at a scene's end when less than a quarter
is left, within one only if full (the list drawn first). The minute's line tells it: `# render: the frame's list drawn
N times a frame, M of them inside the scene ..., the ring full K times`. Measured on "choke wolf" running at speed 1:
1.00 lists a frame, 0.00 inside the scene, the ring never full, 1253 draws in 621 batches, 1.25 ms in them. Picture with
the game's shadows: the same as the build before where nothing moves (a terrain patch identical to the pixel; the info
panel and the counters differ with the game's state).

## The frame and the simulation's lock

The graphics thread draws a frame through RTSGraphics.frame: update_objects (every render object's update), the
clears, draw_objects inside the scene, show. EEGraphics (the game's class) overrides update_objects (0x4FED2D, AoC
0x509840): it takes the world's read lock (Low-Level Engine's TSReadWriteLock, with the interface's critical section)
around the update - the frame's only read of the world under the lock; the draws draw from what the update left. The
simulation's loop (RTSPhysics::Main 0x5532FB) takes the write lock once a pass for its step. A frame that comes during
a step waited for the rest of it: the camera stood, then jumped (the player's late game, 2026-11-03: 100-250 frames a
minute 8 ms or more, the holds 30-90 ms). The lock: a writer enters a critical section and waits on an auto-reset event
the last reader sets again; a first reader waits on the same event.
The minute's lines: `frames waiting 8 ms or more for the lock` (the holds that long by where the game took the lock) and
`the frame's read holds of the world` (how long the frame keeps it - what the simulation waits for a frame; 0.5-1.3 ms
on the reference save; frames drawn during a step).

The frame during a step (`[display] draw_during_steps`, default on; the pipe: `picture steps on | off`; render_3d.c
rd_hook_graphics_update, render_frame.c), 2026-11-05: while the simulation holds the write lock the game's update runs
with the world's lock passed over, and the render objects' updates that read the units are skipped - the ground's,
the units', their shadows' and the effects' (spec: their update slots; the effects' read a unit and crashed when it
ran). The frame is drawn from the last update's state - the units as they stood, the camera and the cursor moving on.
The interface's update runs (UIManager::CopyData, under the interface's own lock, and RedrawAll before it - outside
the world's lock in the game too): skipped at first, the chat lines and buttons over the 3D view were missing from such
frames and flickered while moving (the player); with it two chat lines in all of six shots while scrolling, two thirds
of the frames drawn during a step. What that update reads of the world it reads without the lock: the volcano's
placement preview crashed in the area effects' list, emptied and filled again every 2 s by the step (the player,
2026-12-18) - that list has a lock of its own now (engine/area_effects.c). The water's (its animation) runs too. Not in a cinematic (game.cinematic): there the frame waits for the step, as the game does - its frames during a step drew the units, buildings and trees wrong or not at all (the device kept the letterbox's camera for the units' draw, which their skipped update sets; with that put back the walls, huts and trees from the steps' copy were still broken), a flicker every few frames and the picture a pixel back (the player, 2026-11-16).
A simulation that is behind runs its steps back to back, the lock free only for a moment between them - no frame began
in it, every frame was drawn during a step and the units stood for minutes (10844 units at speed 2, the player
2026-11-06). So a frame drawn during a step hands off: the simulation's next write lock waits until a frame has
updated from the step's result (at most 50 ms; g_rwl_want, g_rwl_taken) - every step's result is drawn and no frame
waits for a step. On the 8000 save at speed 4: 62 fps with 9 updates a second, the simulation waiting about 16 ms a
hand-off (about 7 % less game time than frames that waited for a step every 100 ms).
Asked after every step a frame came during, the hand-off held the simulation 1000-1500 times a minute in the player's
450-unit WW1 game (2026-11-07, their log: 4.5-10.8 s of every minute) - the frames come every few ms, so nearly every
step had one, while the frames between the steps would have updated by themselves. Now it is asked only once the
picture has gone `[display] step_handoff_ms` (default 50; the pipe: `picture handoff <ms>`, 0 as before) without an
update. The farm save at speed 2.5, two minutes: 720 hand-offs a minute -> 3-5, the game's pace the same (it kept up
either way). The 8000 save at speed 4, its steps back to back and each longer than 50 ms: still a hand-off a step (510
-> 528 a minute), 176 -> 191 game seconds in two minutes. What the simulation still waits for there is a frame's
draw to end.
What the picture costs the simulation now (2026-11-07; the minute's line has the other threads' write locks and their
wait for a frame's read or claim beside the hand-offs), a minute each: the farm save at speed 2.5 (it keeps up) - a
hand-off once, 0 ms, 2625-2728 write locks waiting 285-292 ms for the frames' reads (0.5 %), the update's read hold
about 0.6 ms; the 8000 save at speed 4 (behind) - 342-348 hand-offs, 4.9-5.4 s (about 15 ms each: the rest of the
frame being drawn, then its update), the read waits 63-84 ms, a read hold 2-5 ms; the player's 450-unit game with the
threshold (their log): 49-59 hand-offs, 0.5-0.6 s. A buffer of the units' records the simulation fills itself (the
units' update, 0x503B83, moved to the end of its step, the frames drawing from the other half) is not the gain it
seemed: the simulation would do the update's work itself every step - more than it waits now where the game keeps
up (the farm save's 0.6 ms a step against its 0.3 s a minute). Where it is behind, the hand-off's 15 ms against the
update's 2-5 ms is the gain left. A unit's pose is the simulation's: the update copies it from the unit's physics
object (0x502622: its frame +0x178, next frame +0x308, the fraction between them +0x23C - the record's +0x12C, +0x130,
+0x104, given to the model by the draw - and its transformation +0x130), which no write touches while the game is
paused (the pipe's watch on a soldier's fraction: none in 2 s; the poses of the click list's units alike a second
apart). What the update moves by the clock is the trees' sway: 40 frames recorded paused, each updated, differ in
87 000-150 000 pixels, all of them trees and the chat's text; 40 inside steps, none updated, in 2300-2900.
Two waits were left behind a step (2026-11-07, the player with the pipe's `stepload 1000`: "the mouse sidescroll lags
for one second once the sim takes control again ... one mouse click and it freezes once the next simstep comes"). The
pipe's `profile stacks` (now reading each stack page by page - one read past its end got nothing - and showing only
the threads with the game's or the mod's code) on the 8000 save, the mouse at the screen's edge:
- The interface's lock. EEGraphics.update_objects (0x4FED2D) enters the UI manager's critical section (UIManager +4,
  spec UIManager.lock) and takes the world's read lock inside it; the game's main thread (its WinMain, 0x535CA7) takes
  the world's write lock inside the same section for the player's input. During a step the main thread held it waiting
  for the step, the frame waited for the main thread. Now the frame takes it first without waiting (TryEnter on its
  CRITICAL_SECTION, the engine's own count kept: game/api ui.c ui_lock_try): while another thread holds it and a writer
  is in or waiting, the frame goes without the game's update at all - drawn as during a step, the interface's draws of
  its last update drawn again (the minute's line: frames "without the game's update"). Drawing the interface as it
  was made the command buttons flicker (the player): each form's DrawPolygons draws the list its CopyData (the
  interface's update) made for the frame and empties it, so such a frame had the panels but not the buttons, the
  cancel button while placing a building, parts of the minimap (the pipe's `record bare`: 26000 pixels a frame). Now
  the interface's batches are kept as the ground's are (render_frame.c g_ku), recorded in every frame whose interface
  was updated, each holding its surface: drawn again, its pixels go up to the card if they changed since (a text the
  game wrote anew after the update was drawn empty).
- The frame's decision. A frame read the world when no write was held at its start; a step's write lock taken between
  that and its read made the read wait for the whole step. Now a writer counts itself before it takes the lock (the
  frame's own not) and a frame claims its read before it looks: one of the two sees the other - the frame is drawn as
  during a step, or the writer waits for the frame's read to be in (a few ms, at most 100).
Measured on the 8000 save, `stepload 1000`, two minutes of the mouse at the left and right edges and a left and a right
click every few seconds, both builds at once: frames waiting 8 ms or more for the lock 10 and 9 a minute (the longest
2000 ms), a frame 48 ms (35 of them waits) before; none, a frame 13 ms with it (2209 and 2607 frames of the minutes
without the game's update). A shot 0.25 s after a right click in a step: the interface, the health bars and the minimap
drawn. AoC: the interface's lock at the same place (0x50989F), a short game normal.
- The ground's draw draws nothing without its update (the clear's sky blue where the ground was; units, trees and
  buildings were there). Its update alone took everything else with it - it makes the visible region the units' draw
  uses. So the ground batches of the last frame drawn with an update are kept on the CPU as they are flushed (vertices,
  indices, world matrices, states, constants: render_frame.c rf_keep_ground) and a frame during a step draws them again
  in the ground's place (rf_ground_again). First the frame before that one was drawn (two buffers swapped at the
  update): one frame's camera move off the units' - while scrolling the ground jumped against the debris on it, up and
  down on hills, and showed a row or two of sky at the edge (the player).
- The game's shadows' render object draws the farms' fields, and draws nothing without its update either: every frame
  drawn during a step showed the farms without their fields (the player, 2026-11-06: "farms flicker in visibility" -
  standing still too). Its batches (the fields alone: the blob shadows aren't drawn) are kept and drawn again the same
  way (g_ks). Found with the pipe's record (below, testing.md): the frame drawn during a step 59 kept batches and no
  field, with it 147 - the 88 fields of every other frame - and the field in the picture.
- The game's view is made in the update too: the units of such a frame are drawn from the camera of the last update.
  The camera's move since (its look-at, the height with it - a hill's worth up or down otherwise) is applied as the
  list is drawn (rf_shift): the units' constants by the world's shift, the ground's and the water's (drawn in the
  camera's space) by the shift seen through the camera's axes. The vertices stay where they were placed, the shadows'
  maps with them.
- The camera's place (rf_shift, every frame, not only those during a step): the camera's move sets its transformation
  (spec EECameraControl.transformation, the eye at +0xC/+0x1C/+0x2C) at once, but the view the game's draws are made
  with follows only at the next simulation step. The player's game, the pipe's `picture camtrace N [dx]` (each frame's
  look-at, its view's eye, the camera's eye; `# camtrace2`): while scrolling the view's eye moved 0.25-0.7 tiles at a
  time, every other frame or so - the first version moved frames during a step by the look-at since the update, the
  frames between steps kept the view's place, and the picture jumped between the two (the player: "all problems are
  still there"; the headless tests scrolled slowly and their views kept up). Now each 3D draw is moved by the camera's
  eye now less the eye it was made with - a view's own (its translation), the ground's the eye at its frame's update.
  A still camera: nothing moved (the same picture as before).
- The ground's view is no identity but swaps y and z (1 0 0 / 0 0 1 / 0 1 0; its world matrix the identity): its
  vertices are the camera's space with y and z exchanged. The shift taken in the camera's space as it was moved the
  ground in depth when scrolling up or down the screen - the ground jumped, far more than sideways (the player). Now the
  shift goes back through the draw's own view. The trace's ground vertices, through that view and the units' camera
  back into the world: whole tiles at height 0 (86 139 0, 100 110 0); a 3-tile pan up the screen during a step against
  the frame after it: the towers, the farm, the trees in the same places.
- The zoom (the player: "zooming in and out still cause heavy camera jitter"): EECameraControl.zoom_to (0x51F2F3, AoC
  0x529EB2; the pipe's `camera zoom <z>`) starts it, the camera's step (0x51EE75, in the simulation's step) turns and
  moves the transformation there over half a second - the eye from 121.4 75.0 24.2 to 114.5 81.9 5.7 at zoom 0.6, not
  along the line of sight: the camera tilts. Moving the eye alone left the turn out. Now each draw's view is replaced
  by the camera's whole view, (M^T)^-1 A with the game's axes A = M^T V taken from a frame whose view has the
  transformation's eye (rf_camera_axes); the ground through its own view to the camera of its update and on to the one
  now. Zooming in and out under 12 ms steps: nine shots through the turn, the trees, buildings and fields on their
  ground. Zooming out, a frame during a step shows the sky blue in a corner the last update's ground doesn't reach
  (the frames between the steps have it).
- The camera itself, made on the render thread (the player, the 8000-unit save: "it feels like before again, a bit
  sluggish", zoom, arrows, edge and middle mouse all - the cursor smooth at 120 fps). Two faults: the axes were never
  taken - rf_camera_axes ran at the scene's end after the overlay's frame end had cleared scene_seen, so from 91c9476 on
  nothing was corrected (the shots lined up because every draw kept the game's own stale view); it now runs before it.
  And the camera's transformation is not the move's: the move (camera.c's scrolling, every frame on the render thread)
  only sets a ride from where the camera stands (+0x34/+0x40, by its blend) to the new place with snap set; the
  camera's step (0x51EE75, in the simulation thread's loop between its steps) makes the transformation by blend
  (make_transformation 0x51D2F2, AoC 0x527EB1) and the device's view from it. In that save the transformation stood
  for up to six frames, then jumped (picture camtrace: the look-at 0.035 tiles a frame, the eye 0 0 0 0.10 0 0 ...).
  Now rf_camera_frame makes it each frame as the step would - at 1 with snap, a zoom's ride its blend moved on by
  blend_rate x the time since the step last changed it, never back within a ride - and every draw is corrected to it.
  Checked on a copy of the 8000 save: scrolling, the eye 0.035 a frame every frame; zoom 0.6, the eye down from 14.6 to
  6.2 in even frames (the game's own blend lagging behind); shots during a scroll under 60 ms steps, the trees and
  units on their ground.
  The camera on a unit (the focus key's follow, 2026-11-30; render_frame.c rf_follow): the camera's step - the first thing
  of the simulation's step, before the units move - put the look-at on the unit and rode there anew every step, while
  the frame draws the unit between its poses a step and a half behind: the unit shook in the picture. Now the step goes
  there at once (snap), its point on the unit and heading are recorded right after it (the step's call hooked:
  ui.camera_step), and each frame puts the camera on that point of the unit as the walk draws it - and the walk's own
  pose moves it once more when the walk read another copy. A followed U-boat at 8x headless (`camera followtrace`): its
  drift in the picture 0.015-0.017 tiles a frame (0.10 at most) with the game's follow, 0 with this one.
  Its wreck (`[camera] camera_focus_stays`, rf_wreck_frame): the unit's death drops the follow (EEUnit::vf24, hooked:
  ui.death_unfollow); the camera's look-at goes on with that point of the wreck as the walk draws it - the dead unit's
  record, a ship's floats, a kept corpse's - the eye over the water turned to it, until the camera is moved otherwise
  or the wreck is gone. `camera followtrace` tells whether it is on a wreck and how many of its poses it saw. The step
  snaps meanwhile (its viewports' camera made anew each step) and both viewports - the map's, the walk's - are turned to
  the wreck as the picture is: the models were tested against the step's camera looking 63 degrees off, the wreck left out.
- The soft edges of the units' textures (`unit_soft_edges`, 2026-11-09): most of the units' draws are blended, write the depth and are alpha tested at 127, so a texel half see-through writes the depth like a solid one, and what lies behind it and is drawn later fails there - the ground showed through a silo along a ladder's rails. `rf_edges` draws such a batch in two parts by the texture's alpha: at 250 or more in the list's order, the rest without writing the depth after the list's last such batch. Trees (tested at 200 or more) stay in one part: their edge is a narrow band and a forest would be drawn twice. The dark age's temple's texture (bld_temple_04t) is painted at alpha 238 and never reaches solid, so all of it counted as edge and its floor came out over its roof: `config/texfix.eeai` (installed once beside ageofai.ini, the player's own after that) lists it by name, `fixalpha = ["bld_temple_04t"]`, and the texture's alpha is scaled to reach 255 when it goes to the graphics card (`tf_hook_load`: the name is only known in the engine's GETextureManager::LoadTexture, the surfaces made inside that call are the texture's). By name and not by the pixels' look: a survey of data.ssa finds this one texture of 2235 images, but in Art of Conquest amb_carbon_3t looks the same and may be meant to be see-through. The game's files stay as they are. Multisampled alpha to coverage would need a multisampled target for the whole picture, and the water's step, FXAA and the read-backs all take a plain one.
- Silhouettes (`unit_silhouettes`, 2026-11-09; the pipe: `picture sil on | off`; render_silhouette.c; needs the mod's walk, units_smooth): a building or a tree no longer goes see-through for what stands behind it; a unit behind one is drawn over it in its player's colour, lit as it is (the brightest channel of its vertex colour): the units go solid into a picture and a depth of their own, and that picture over the scene at 0.55 as one, so that a model's nearer parts cover its farther ones. Only where a building is what the pixel shows and the unit lies behind it: the list's buildings are drawn alone into a depth of their own (the depth buffer can't say who wrote it, and has no stencil), and the unit's pixel compares itself with that and that with the picture's depth, so a unit's own front, another unit, hills and trees show nothing. The fill tags each record (`sil_tag`), the game's draw of a record is hooked (`ro_units_draw_record`'s three calls) so that a batch holds one kind, and the player's colour is the entry's free number.
- Units as instances (`unit_instancing`, 2026-11-09, default off; the pipe: `picture inst on | off`, nothing: its counts; render_instance.c): a unit's or a building's record no longer goes through the display DLL part by part. DrawModelHierarchy is hooked: the same walk of the hierarchy, the view's test and the detail by the engine's own functions, each material straight into the batch. A model's triangles are in a pool on the GPU once, and a batch's draws of one list are one DrawIndexedInstanced: the index's top bits say that the entry is the instance's, the instance stream (slot 1, 0 to 2^19) counts from where the batch's entries lie, so they are uploaded list by list. Trees come in by their own record draw (the hook of draw_tree), and their shadow cards are kept (in_card_of): the same for every tree of a model's frame, made anew when the sun or the camera has moved, two frames' cards blended like two frames, drawn from the pool at the tree's place in a batch of their own. Left to the DLL as a whole: what isn't a record of a unit or a tree, a model bent for the draw (building_lean), vertices with colours of their own, a pushed transformation, the probe. 1295 objects paused at 2560x1440, the same game, on / off: the records' draw 1.21 / 1.73 ms a frame, about 210 / 160 frames a second. What is left is spread over the view's test, the shadows' classifying and the batch's states, a part at a time.
- The lines from an airport to its targets (EEE3DMarchingLine, 2026-11-09) are effects of the third queue, which the ground's pass draws, in pixels. Kept with the ground, a frame during a step showed them where the last update's camera had put them, the ground moving on under them. They aren't kept now: such a frame draws them itself, from the queues (`rf_ground_lines`).
- What the units' draw places in pixels itself (2026-11-07, the player: "the healthbars of selected units dont draw
  based on camera position"): the selected units' health bars are drawn in 2D mode (DX7Rasterizer::Set2DMode: view
  identity, an orthographic projection, depth 0 - `rprobe` shows them as 45 x 3.75 quads at pixel places, the units'
  render object), each at a point the game took to the screen itself (0x50DD81, AoC 0x518676: also the building's
  footprint lines, the goal markers, the waypoints' lines) through the map's viewport's world into the camera
  (GEViewport +0xF0, the inverse of the camera's transformation at +0xB0, made at the camera's step). No view to
  correct, they stood while the units moved under them with the camera - a step's scrolling behind; without a depth
  they can't be taken back into the world either. So that transformation's operands in the units' draw (spec
  engine_display.viewport_view_ops: that function's, and the depth ranges of the building being placed and of the
  objects drawn over the rest) point at the renderer's own (render_frame.c rf_view_now): each frame the inverse of the
  camera's transformation now, the one the 3D draws are corrected to - the viewport's own while there is none. The sound's
  place on the screen (0x53C193, the fourth) keeps the game's. Checked on the 8000 save, the army selected, 4 s steps
  (`stepload`), a 1-tile pan landing in a step, both builds the same scene: the bars about 110 px to the right of their
  units before, each over its ringed unit now; 4 s on, after the step, over their units in both; AoC: the three
  places patched, the spec's checks hold.
- The ground from the map itself (always, with the own renderer; the pipe, for comparing while the game's path still exists: `picture ground on | off`; render_ground.c, 2026-11-09, the player: "raw game map data straight to gpu"): the whole map on the GPU in chunks of 32 tiles, made once through the mesh's exported functions (no offsets of its) and drawn each frame with the camera as it is now, instead of the game's region of 101 x 101 tiles at most, remade at every update. The recipe is UpdateVisibleTerrain's: a quad's corners belong to the four cells around them, the lowest texture by address is the base, the others are blended over it by corner; the colour is the table's times DX7Rasterizer::Light's light clamped to 1, taken while Light runs (the device's lights are off by the time the ground is drawn); the fog of war (UpdateFogOfWar: the sight number as stored, 2 and more 0.25 a cell, 1 0.125) a texture of the cells and the seabed's wobble (TransformToCamera: deeper than -0.5, sin(x y + phase) times the strength) both in the vertex shader. A frame during a step draws it with the states and the projection of the last frame that drew it (the current viewport then is the interface's). The end of the game's draw sets the display state's "3D drawn" (+0x6D): without it Set2DMode leaves the 3D matrices and the interface fails the depth test. On the 8000-unit save: 42372 triangles made in 15 ms; against the game's ground, paused, the same to the level at every place measured but what moves by the clock (trees, the water); both builds. Not yet: the water surface (the game's, its region still that of the mesh), the map's edge (the game's skirts and black beyond it; sky here), a chunk made again when the ground changes under a building.
- The water's surface from the map too (the same setting, 2026-11-09): per chunk a second vertex buffer. A tile `GetIsWaterTile` calls water is a quad at the level with one whole texture of the animation, its frame from the table of 33 x 33 (`of_mesh_water_patches`), read from the group's texture each frame, so `UpdateWaterAnimation` goes on driving it; alpha 0x80, 0 at a corner the bits of `GetWaterInfo` call shore (2 A, 4 B, 8 D, 0x10 C). A vertex holds the ground's height under it, and the vertex shader moves it as `TransformToCamera` does: sin(x y + phase) times the surface's strength, over land half of (sin - 1).
  The lights are the vertex shader's since then (the game's lights in a constant buffer, the table's colour and the normal in the vertex): they change in play, and a whole map made again for it cost 15 ms on 200 x 200 and 100 ms on 440 x 440, each time. A chunk is now made once a map.
  With dynamic shadows the map's ground and water take the game's roles (`SH_RECEIVE`, `SH_WATER`) in the world's space: `rd3_shadow_vc` tells them by the place in their view, the game's having none. Before, the map's ground got no shadows from the casters at all. Checked: the player's island save and the 8000-unit save, paused, dynamic shadows and the water's look on, against the game's from one camera: the ground black in the difference picture, what differs is the water's animation frame and the trees' sway; a 2.5 s step panning over open sea, the furthest zoom; Art of Conquest on Small Islands.
  The black round the map too, once a map (`rg_skirt_build`): the game's `Generate*EdgePolygons` from the boundary out and down to the level within 5 tiles, flat beyond, wedges at the four corners, as far as any view. Art of Conquest's maps with space tiles (`GetIsSpaceMap`) stay the game's ground: not done here.
  The ground's changes: the exe's imports of SetZ, ComputeVertexNormal and ComputeShorelines mark the chunks a corner reaches, the next frame that draws the ground makes those again (`rg_rebuild`); the scenario editor's paths are its own, so what it looks at is made again five times a second and the rest a chunk at a time (`rg_editor`). The pipe: `picture ground raise <x> <y>`.
  Past the mesh's arrays (`camera_distance_max` up to 1000, the own renderer only; without it 42): when the frustum's region would be over the 88 tiles the arrays can take (`rf_hook_terrain_visible`), the rows the units and trees are collected from are made by the mod, as `GetTileRowsInVolume` does, from the true frustum (`vr_make`) - the effects' update, which finds what lies on the ground (a farm's fields, roads, craters) by reading the mesh's vector of rows itself, has them in that vector through its call (`vr_effects_update`) -, and the game's update is given a nearer far depth and if need be a smaller rectangle so that its region fits (`rf_region_fit`): what is left of its use is the highlights on the ground, near the camera's foot. The far depth grows 1.6 tiles per tile back with the own renderer, to the top of the screen.
- Beyond the last update's ground a scroll or zoom out during a long step showed the sky blue (the player, the
  8000-unit save: "i can move the camera so far over the edge that half the screen is sky"). The ground's margin
  (`[display] ground_margin`, default 100%; the pipe: `picture margin <0..2>`, its reply the region's size, the size
  worked out before and the kept ground's vertices; render_frame.c): the game cuts the ground to the screen three
  times, each widened by 1 + the margin for its call -
  - the region (GETerrainMesh::UpdateVisibleTerrain, its call in the ground's update hooked through the import: the
    tiles under the frustum through the viewport's rectangle, its far plane's corners too - 48 x 49 tiles on that save,
    81 x 81 at the margin): the rectangle widened about its centre. The mesh's arrays are 101 x 101 tiles, unchecked:
    the region's size is worked out first from the same corners (the engine's DenormalizePerspectivePoint) and the
    factor taken back to keep it within 88 (estimated from the last region it went to 95 on a zoom out between two
    updates); worked out and made agreed in every case on that save, AoC's came out above the engine's (72 against 66);
  - the clip codes (the display DLLs' TransformToCamera, their vtables at their load - every update): the left and
    right planes stored in the viewport (their normals' depth part times the factor), the top and bottom it makes in
    the call from the field of view (to 2 atan(k tan(fov / 2))). With the region alone the draws stayed the screen's
    (rprobe: 30 ground draws, 3900 vertices at any margin); with the side planes the width grew but the depth stayed
    17 - 37 (the far plane at 50: the far depth widened too only shrank the factor through the region's limit);
  - the vertex buffers: a material's draw writes all of its vertices into the display DLL's 2442 from the start,
    whatever their count - the grass's went past it with the margin (written beyond our memory, the draw dropped):
    each buffer has room for 65536 now (render_3d.c RD_VB_ROOM), a draw up to as many. And LockVB starts the buffer
    over by that room (its immediate patched at each display DLL's load, spec engine_display.of_lock_vb_room): it
    subtracts its place from 2442 unsigned, so after a ground draw of more (2997 on the 8000-unit save) the place
    was never started over and grew with every model until a copy wrote past our memory - the player's crash,
    DX7HRTnLDisplay.dll's CopyAndSmoothStdVertices, 5 game seconds after loading that save (the minute's line
    counts the draws of more than 2442 by render object).
  On that save, a scroll of 4.5 tiles during a 2.5 s step: the sky at the right and top before, ground to every edge
  with it (17400 vertices kept against 3900; the units and trees out there come with the next update); 12.7 tiles
  (more than a screen) still leave a strip. The ground's draw 0.3 -> 0.6 ms a frame, the frames a minute the same.
  AoC (Continental, the same steps): hooked in both display DLLs, the right side's sky filled.
  Toward the camera (2026-11-06, the player: "the ground should extend 1 or two tiles more under the camera ...
  zooming out or moving down still exposes void"). The region is the tiles in the hull of the eight corners
  (GetTileRowsInVolume), narrowing toward the camera to the near ones, at the viewport's near depth - which the game
  sets about at the last region's nearest ground (19.3 at zoom 1, 0.1 at zoom 0.5): the region ended under the screen's
  bottom edge. Now for the region's call the near depth is the viewport's / (1 + the margin) less 12 x the margin
  (below 0 the corners behind the eye, mirrored: -8.6 at zoom 1, -12 at 0.5), the rectangle's bottom 1 + twice the
  margin, and at the 88-tile cap the top gives way first, then the sides, the near end, the bottom last (the reply
  shows each). And the clip codes no longer go by the region's factors: by them the planes still cut into it - the
  sides, through the eye, as lines on the ground from the camera's foot (triangles of sky in the bottom corners after
  a zoom out), the bottom and the near depth level across the screen (a pan toward the bottom) - so the planes are
  widened by 4 and in the T&L DLL the near depth is the region's (at least 0.05; the software DLL projects the vertices
  itself, its near stays). The 8000-unit save in slot 24, 2560 x 1440, 3 s steps (`stepload`), against the installed
  build: a zoom out from 0.5 to 1 - the two triangles before, ground to every edge now; a pan of 0.03 tiles a frame
  toward the bottom - the ground there in both, to the map's edge; the region 84 / 89 tiles at zoom 1 / 0.5, the kept
  ground 17700 -> 21100 vertices, the ground's draw 0.11 -> 0.13 ms a frame.
  A zoom out (2026-11-07, the player: "when zooming out the sky is still often visible - do you consider that the
  flat zoom out moves many tiles backward first before gaining real height?"): the ride from zoom 0.2 to 1 takes the
  eye about 24 tiles back over the ground before it climbs, and every frame drawn during a step showed the ground made
  for the eye of the last update - the bottom third of the screen the sky (the 8000-unit save, 300 ms steps). A region
  reaching further behind did nothing: TransformToCamera marks each vertex against the view's planes (projected: the
  near depth, the rectangle's sides) and leaves out a triangle all of whose corners share a mark - all through the
  eye, so the ground behind it is always left out. Now while a ride takes the eye away from the look-at, the ground's
  update runs with the viewport's camera pulled back over the ground to where the ride ends (its turn and height
  kept, the far plane longer by as much; GEViewport::SetCamera, set back after; spec engine_display.of_viewport_camera):
  the region, the marks and the ground's camera space all of that camera, and the correction of the ground and the
  water starts from the camera TransformToCamera ran with (render_frame.c rf_pull_begin, g_kg_view_ground) - unless
  the pulled camera's region at the screen's own rectangle is beyond the mesh's arrays. The same save, 100 ms steps:
  the sky at the bottom up to the first update after the zoom began, none after it (without: to frame 39 of 87);
  without steps, the frames updated during the ride with the trees, units and shadows on their ground. A zoom begun
  and ended within one step keeps the last ground until that step ends: nothing knew of the ride when it was made.
- The objects' margin (`[display] object_margin`, default 10%; the pipe: `picture objects <0..0.5>`, its reply how
  many passed by it): the units, trees and buildings beyond the screen stayed away in a frame during a step after a
  scroll - the ground there bare (the player: "one extra tile before trees and units vanish would be good"). The game
  tests each object twice against the viewport's four stored side planes (the units' collection's
  GEPhysicalModel::Intersects, the display DLLs' GERasterizer::IsPerspectiveModelVisible); one that fails is tested
  again with the planes widened by 1 + the margin (render_shadows.c's hooks of both, render_frame.c rf_object_again).
  The 8000-unit save, a 3-tile pan during a step: the units at the right edge reach about 70 px further; the units'
  draw 1.35 -> 1.55 ms a frame.
- The frame's depths (the pipe: `picture depths on | off`, its reply the frames that had their own; the player,
  2026-11-11: "when zooming in the near plane clips, and when zooming out the fog and draw distance kick in"): the
  camera's step (0x51EE75, the simulation thread's loop) sets the viewport's near depth - the nearest ground under three
  points of the screen less about 14 tiles, 0.1 .. 85 (0x51CE31) - and its far depth (camera.c's value), and the
  projection and the fog (far - 8 .. far) come from them; the camera is made every frame, the step comes every third
  frame or so, with or without a step load. Zooming in from 200 tiles back the eye moves 12 tiles a frame: the ground
  at the bottom of the screen came 57 tiles away with the near depth at 62, the bottom third cut off (light blue) in two
  frames of each zoom; zooming out from zoom 1 the far depth stayed at 99 for two frames with the top 180 tiles away. A
  frame whose camera isn't the step's now draws with depths of its own (render_frame.c rf_depth_frame): the near depth
  less how much nearer the ground under the screen's bottom edge is than from the step's camera (more than a tile), the
  far depth the one the next step sets (camera.c camera_far_pending: the step copies the float, so a far depth that is
  one written before is a step behind), the fog moved with it - in every draw with the map's perspective (rf_shift),
  in what reads the depth back (the water, the ambient occlusion, the smoothing, the silhouettes), the ground's chunks'
  test and the display DLL's test of a model (near and far widened by the eye's way since the step). A draw whose
  depths are already the frame's is left as it is; a frame during a step's ground, drawn with the projection of the
  last frame that updated it, gets the step's newer ones (at a 30 ms step load it cut at 85 with the step at 62). The
  sky - a box 10000 tiles out, drawn with the terrain on the map's near depth but a far depth of 20002 - isn't the
  map's perspective: a far depth beyond the furthest the camera gives keeps its own (given the frame's, the sky was cut
  off, and above the horizon stood what the frames before left there - the game clears only the depth; the player:
  "sky is gone, just uncleared buffer"). The checks of the cuts above count the sky's colour: from 471d71e7 until the
  sky came back they saw no cut either way. The fog's range (far - 8 .. far): the game sets it at each draw from the
  viewport as it is then, the projection at the frame's start, and the step changes the viewport meanwhile; the kept
  draws of a frame during a step have the update's; the ground gets the frame's depths in render_ground.c and the fog
  of the game's states for it. Moved by the two far depths' difference (471d71e7) the fog of a draw with an older
  projection ended below 0 - the kept units all in the fog's colour zooming in (the player: "when zooming in from far
  all units a drawn in fog color for a frame sometimes"; 100 such draws a run of wheel zooms at a 30 - 100 ms step
  load) - and a draw whose depths were the frame's kept an older, nearer fog - the top of the screen fogged zooming out
  ("when zooming out quickly the top sometimes is drawn in fog for a frame": a far depth of 296, the fog ending at
  139). Every draw of the map's perspective now has its fog end at the frame's far depth (rf_depth_vc), fog and depth
  of one value; at rest none is changed. camera.c's far value is not the fog's end: at rest after a zoom in it was 115
  with the step's far depth and the fog at 296 (the step copies it only when the camera moves).
- The water during a step (AoC, after a long move: dark and sandy squares on the water, pieces of water over the
  map's edge; the same at margin 0): a batch takes the render object current when it is flushed, which is at the next
  draw with other states - the ground's last batch went in with the units' first, the water's last with the
  interface's. So both were missing from what is kept (rf_keep_ground) and the water's last was not moved with the
  camera (rf_shift leaves the interface alone): drawn where the camera had been. Each render object's batch is now
  flushed at its draw's end (RO_DRAW). The water is kept and drawn again like the ground, and during a step the kept
  ground replaces the game's ground draw - in AoC that draws its last lists again (`rprobe step`: the same 73 draws
  as the frame before), the ground came twice. Checked on that AoC map, a 4.5-tile pan during a 2 s step: none of
  either, no hole; the 2017 update's 8000-unit save the same, its pond whole.
  The water's pass is its surface and then the fifth queue's effects (the flames, the smoke, the pieces a dying mech
  throws, the ships' ripples): kept whole, those stood through every frame during a step and jumped at the next real
  one (2026-11-10: at a step load of 30 ms every frame but one in 30 is drawn during a step, and none of them drew an
  effect). Since then a real frame notes how many of the water's kept batches are its surface (render_ground.c rg_hook,
  after the game's DrawWater: g_kw_surface), and a frame during a step draws only those again, then the game's water
  draw with its surface left out (g_rw_fx_only) - its effects anew, from the simulation's queues - when the queues in
  use are the simulation's (collect_copy.c collect_fx_sims: they hold their effects, a step can't free them); else
  all of it kept, as before.
Checked on the reference save (slot 21, speed 2.5, the pipe's stepload 9 - each step held 9 ms, the simulation 410 ms
a second): frames waiting 8 ms or more 260-383 a minute off, 0-2 on; frames a minute 7300-8700 off, 11200-13300 on;
an 842 ms step no wait. Shots in steps held 600-4000 ms: complete frames (six over 3 s of one step the same); a 3-tile
pan during the step against the frame after it: the farm, towers, trees and ground in the same places.

Tried and dropped, 2026-11-05 (the player: "is it possible to decouple the rendering from the simulation lock?"): the
loop runs up to two steps under one hold, so the lock was let go between them while a frame waited (the step's vtable
slot). It never came up: the loop runs a second step only when its timer was late, and its step count is taken from
the time since the timer's wait ended, so even 25 ms steps (the pipe's stepload, longer than the 22 ms pass) ran one
step a hold - 2275 holds a minute of 25 ms each, one frame let in in 10 minutes of the reference save. The holds the
frames wait for are single steps. What came of it: the frame during a step (above).

## The units' collection

The aim (the player, 2026-11-07: "it means bringing a large chunk of the game under our own control again"): the
units' draw lists made by the mod's own code from a copy of the world the simulation makes at each step's end, so the
frame never reads the world and the simulation never waits for it - and with that the units drawn with each frame's
camera (none missing at the screen's edges while it moves), their movement between two steps' places, no fixed limits,
and the lists made the way the instancing wants them. In steps, each checked against the game's own lists.

What the game does: the units' update (EEROUnits::vf0 0x503B83, AoC 0x50EABE; the AoC decompilation's names below)
after its setup (the lists emptied, the selection's pick, the unit under the mouse, the camera's yaw, the frame's
number) walks the terrain mesh's visible tile rows inside the picker's lock (gUnitPickerLock, 0x912874): on each
explored tile every object and the parts it is made of (unit +0x30, its +0x1CC first, then +0x1D0), each the view's
test lets through (IsUnitDrawn 0x5008B8) and the picker (the list the mouse picks from) hasn't got yet into a record -
a tree (type +0x619, mIsTree) into the trees' list (FillObject 0x501DFF), anything else into the objects' (FillUnit
0x502622), the sort map by its opacity (GetUnitOpacity 0x5044D7); then, on a tile out of the player's sight, the
buildings and trees it remembers there (the tile's doppelgangers, +0x1C: FillDoppelgangerUnit 0x5035AD,
FillDoppelgangerObject 0x502224; one on several tiles once). After it the records are finished (0x501C29) and the
music's measure taken. A unit's pose is the simulation's (above, "The frame and the simulation's lock"); the trees'
records hold their sway by the clock (+0x28).

Step 1, the walk (collect.c, 2026-11-07; the pipe: `picture collect own | game`, the game's by default; `drawcount
hash` prints the lists the next update made): the update's first instruction of the walk (mov ecx, [picker_lock],
spec engine_display.units_walk) calls a thunk that runs the mod's walk and goes on after the game's (units_walk_end),
the game's fills still making the records; the walk's locals are the update's (its frame), and its calls at the
game's call sites go to what the sites call now (walls.c's record fill, drawlist.c's search of the picker, the
shadows' rows). AoC's walk is the same instructions but for its addresses and three of the type's fields. Checked,
paused (the lists the same every update): the 8000 save at two places, 7198 and 5210 objects, and an AoC Continental
game at two places - the counts, the picker, the six sort maps' sizes and the objects' records (but their vectors)
the same with either walk; the trees' records too but their sway. The save's player sees the whole map (no
doppelgangers anywhere in a sweep of it), so also as its player 2 (game.local_player poked): at two places with 14 and
415 doppelgangers drawn, the same. Running a minute at speed 3 with the mod's walk.
The picker's room (2026-11-07, the player: "the limited selection is a known limitation"): the list the mouse picks
from (EEUnitPicker, engine_display.pick_list: the walk adds every object it draws) has room for 0x600 - its
constructor's array, +0x2A4 its room, and its add (0x50F6E2) drops any more: in the 8000 save it held 1536 of 7198
objects drawn, the rest couldn't be clicked or boxed. collect.c gives it room for all the draw lists hold (drawlist.c's
limits, objects and trees: 65536 at draw_limit 16384) before the first walk: an array made as its constructor makes
one (the game's new, the count before the entries for its destructor's delete[], each a GETransformation), swapped in
once inside its lock with the list emptied (game/api pick_list_grow; the old array left - a reader may hold it). The
log: `# collect: the picker's room 1536 -> N`; the 8000 save's picker then held 8342. A box (vdrag 200 150 2400 1150,
`seltest -1`) over the save's crowd at 120 120 - 5291 objects, the player's own soldiers most of them: 0 selected
before (the picker full of others), 109 after. The 109 were the selection message's limit (255 packed bytes): the
rest now goes after it as messages that add to the selection (select.c; docs/engine-notes.md) - the same box 286 of
286 found, in 3 messages.

Step 2, the fills (done, 2026-11-08): each of the game's fills in C as two halves - what it reads of the world into a compact
record of the object (in step 3 the simulation's, at its step's end, for every object) and the draw record made of
that (the frame's: the camera's parts - GetUnitOpacity fades what is near the camera, IsUnitDrawn tests the model
against the view). Both halves in the frame first, each fill held against the game's by `drawcount hash`.

The opacity ported (collect.c uc_opacity, 2026-11-07; the pipe: `picture collect opacity game | check | own` - check
runs both on every object the mod's walk lists, keeps the game's and logs the differences with `drawcount hash`;
docs/testing.md). GetUnitOpacity (EE 0x5044D7, AoC 0x50F412) is the object's opacity into its record and whether it is
drawn see-through: "show hidden units" (1: an obstacle or a moved unit hidden behind something, by its update_hidden;
2: every obstacle), a dying unit fading by its rot_ms over its type's rot_time, a cloakable unit by its own opacity -
dimmed to an enemy to at most 0.5 -, and a land building fading as it comes within half a unit (front_fade) of the
front clipping plane of a viewport of its own (0x919470, not the map's). AoC moved the rot and cloak part into a
function (0x63CEE2) and takes it also for an object already see-through while it is cloaked (mIsCloaked, +0x346 - EE
has none), and reads the rot time of the complex unit's type where EE reads the part's. Ported from the disassembly with
the FPU's long doubles between the code's own float stores, so the result is the game's bit for bit whatever the
render thread's precision is: held against the game's, 0 of 8.4 million objects differed in the 8000 save (trees
see-through by show-hidden among them) and 0 of 915 000 on an EE Continental map, 0 of 430 000 in AoC. The near fade
never fires at the game's own constant (its window is half a unit before the plane, and objects behind the plane
aren't drawn); with it poked to 2 .. 40, 3927 (EE) and 2990 (AoC) land buildings faded, all alike. (On a Continental
map at the closest zoom, 0, buildings do fade by the camera: 7967 in EE, 8158 in AoC, all alike too.)

The view test ported (collect.c uc_drawn, 2026-11-07; the pipe: `picture collect drawn game | check | own`). IsUnitDrawn
(EE 0x5008B8, AoC 0x50B3B3 - the same code but for addresses and offsets) decides whether the walk lists an object: on a
tile in the player's sight, or a gaia animal or bush with food left (it shows in the fog), or the free camera; a scale
not 0; room left in its list (its cmp's operand, drawlist.c's limit); not dead; met once when it stands on several
tiles (the update's set); and its model against the view - a complex unit's own physical model, else a physical model
made on the stack at the tile's middle turned to the camera's yaw (a remembered building; a tree shifted off its middle
by its id). Its three calls of GEPhysicalModel::Intersects go to what their sites call now (render_shadows.c's casters
off the screen). A path point is never drawn (the game asks a function that returns false in both builds), a flare
neither, a foundation only for its owner. The check runs ours first with the met set only looked in, then the game's,
which adds to it. Held against the game's, 0 differ: the 8000 save 3.0 million objects (2.99 million drawn), as its
player 2 4.8 million (all in the fog: only the remembered ones drawn, 448 of them), an EE Continental game 4.8 million,
AoC 3.8 million. Found on the way: the set's insert answers a pair (its node and whether it was new, 8 bytes), and the
walk of step 1 gave it room for the node alone - 4 bytes of collect_walk's stack overwritten for each remembered
building on several tiles; now room for both.

The fill ported (collect.c uc_fill, 2026-11-07; the pipe: `picture collect fill game | own`). FillUnit (EE 0x502622,
AoC 0x50D3AD; 1246 instructions, AoC's 1289) makes an object's draw record (spec ee_draw_record, 0x148 bytes): its
type's, owner's and complex unit's values; the health bars (its own hit points, then each unit inside's for its owner
and allies) of a selected unit or one in the list of ids at 0x8D2A90 - and the record into the health bars' list -, a
power bar, the selection circle by the circle mode; its graphics' parts and two lists of the complex unit into the
record's vectors; the name under the mouse (and its owner's for another player's unit); its pose (the complex unit's
transformation, frame, next frame and fraction, turned up to the camera for a type that faces it); one without a
complex unit at its tile's middle turned to the camera's yaw, a path marker on its target (coloured by the target's
id); a building site scaled up by its hit points with its finished building's graphics beside; the ground's height
under it; then into the picker, the sort map by its graphics' key and, with a complex unit, the third map. The vectors'
resize, clear and push, the strings' operator=, the picker's add, the maps' insert, the ambient sounds' turn are the
game's own functions. AoC's code differs in four places, ported by build: a ground circle for its type 0x2F0 when
selected, the circle's sight from GetLineOfSight, two kinds of building sites sunk into the ground, the tile's light
byte tested by its low 7 bits. walls.c's hook of the fill's site calls collect_fill (the game's fill or ours), then
shears its farms. No check mode - the fill changes the game's lists -: held against the game's in a paused game, the
lists' print with either fill alike - the records' bytes and their vectors' and labels' contents, the picker, the sort
maps, the health bars' list: the 8000 save at three places (7264, 5299, 344 objects; 3677 units selected, 4395 health
bars), as its player 2 in the fog, an EE and an AoC Continental game with their start's units selected - each then
30 s at speed 3 with the mod's fill.

The trees' fill ported (collect.c uc_fill_tree, 2026-11-08; the same switch: `picture collect fill game | check | own`).
FillObject (EE 0x501DFF, AoC 0x50CBA3: 352 instructions, the same but for addresses and offsets; EE hands only a wood
tree to the ambient sounds) makes a tree's small record (spec ee_draw_small_record, 0x3C bytes): at its tile's middle
shifted by its id (id % 3 - 1 and id / 3 % 3 - 1 times its size and 0.125), the ground's height there, turned to the
camera's yaw; its hit points; its scale varied by its id (1 + id % 11 times a step); its type's two bar values when a
diagonal neighbour tile has no tree (the forest's edge); its selection circle and the trees' health bars' list while it
is the player's selected unit; its sway in the wind - (1 + cos(the tilt offset less ((the clock + id x 8) % 360 - 180)
times a step)) / 2, for a model of more than one frame; then the sort map, the picker (its transformation) and the sixth
sort map. The game also makes a physical model on its stack it never uses (left out). The sway follows a clock that
runs while the game is paused, so the paused prints differ in it; fill check holds the trees against the game's as
they are filled - the record as it was, the game's fill, ours into a copy without its calls that change the game's
lists, every byte compared: 0 differ of 88 683 trees in the 8000 save, 132 736 on an EE Continental map, 51 832 in AoC;
the paused prints alike in every other dword, the objects' as before.

The doppelgangers' fills ported (collect.c uc_fill_dopp, uc_fill_dopp_tree, 2026-11-08; the same switch). A building or
tree the player remembers on a tile out of sight is a doppelganger (spec EEDoppelganger: one of an object without a
complex unit, EEComplexDoppelganger one with - what it was when last seen); the fills ask it only its virtual
functions (anim, finished, frame, graphics, dead, has_transform, transform, scale, hp: vf6, 8-15). FillDoppelgangerUnit
(EE 0x5035AD, AoC 0x50E3C8) puts a building at its own pose or its tile's middle (turned to the camera's yaw - twice -
by a type that faces it), tests it against the view (calls_units_view's fifth site) and with room left makes its
record: its type's values, opaque, fogged, a building site with its finished building's graphics and its height scaled
by its hit points, the ground's height under it; then the picker and the sort maps by its graphics' first key (not its
animation's). A quirk kept: the finished building's graphics come from the record's player as the record had it
(the fill never sets it - the last record in that place). FillDoppelgangerObject (EE 0x502224, AoC 0x50CFBC) is FillObject for a remembered tree, at
the walk's tile and the type's unknown_42c for its scale, its hit points the doppelganger's; the next frame for its sway
when its model has one more. Both builds the same code but for addresses and offsets and the three differences the
other fills have (the graphics acquired through their vtable, the light byte's 7 bits, every tree to the ambient
sounds). fill check holds them against the game's: the record as it was, the game's fill, ours dry into the copy,
every byte and whether each drew it compared (a record left as it was could match by chance): the 8000 save as its
player 2 (all its 1237 remembered in the fog) 1 081 608 at seven places, an EE Continental game as its player 2
after 5 minutes 2 589 482 (1 439 430 drawn), AoC's 3 025 463 (1 559 686 drawn): 0 differ; the paused prints alike
with the game's fills and ours (a first run as player 2 found the ground's height on a lit tile wrong: the light's
tile had been read with x and y swapped - ours, not the game's).

The ghosts' fill ported (collect.c uc_fill_ghosts, 2026-11-08; the same switch; hooked at its call in the update, EE
0x5041F7, AoC 0x50F132, so with either walk). What the plan called the records' finish (0x501C29) is the AoC
decompilation's FillGhostRecords (AoC 0x50C952): the placement ghosts - the building the player is placing under the
mouse, green or red, an airport's three runways and a granary's farms with it (spec EEGhostUnit, the world's
engine_display.ghost_units, made by EEGhostUnit::Create and moved by the preview) - get a record each (0x420: an
ee_draw_record, then the footprint's 12 x 12 corner heights and cells, the tile) when they changed, inside their lock,
pushed into a vector the frame draws them from (EEROUnits::DrawPlacement). Its model, scale (its player's stats of its
type), frame, animation, can_place, its type's and player's values, the footprint, the pose lifted 0.001 over the
ground (AoC: the types 0x302 and 0x31F by their heights more - the same heights its fill sinks their building sites
by). One record on the game's stack serves them all and the record's constructor leaves the circle, the bars, the
ground's height, the opacity, state, serial and player as the stack had them - in the game's fill too; DrawPlacement
sets the opacity itself and reads none of the rest, so fill check compares the dwords the constructor or the fill
sets (uc_ghost_set). Checked with ghosts the pipe makes (`picture collect ghost <type> <x> <y>`: the game's Create
and preview, as the build menu and the mouse; -1 only moves them): a house, an airport, a granary and barracks at the
camera, each moved four times, 0 differ - EE 136 132 records in 36 614 fills, AoC 123 361 in 32 758; the space types'
lift not met.

Step 3, the world's copy (collect_copy.c, 2026-11-08; the pipe: `picture collect copy off | on | check`, off by
default). The fills read the world no more: what they read of it - per tile of a region its sight for the player, the
objects on it in the walk's order (an object of parts from its first part on), the buildings and trees remembered there;
per object its values, its complex unit's (its physical model byte for byte: pose, model, scale, frame - the view test
asks Intersects of the copy), the units inside's bars, its part values and two lists, its goal's value, a path marker's
target place; per doppelganger its virtual functions' answers - is copied into a copy of the region (uc_copy), and the
walk and every fill read that, the rest the game's data (types, graphics, players' colours and names, the ground) or
the frame's (the camera, the selection, the unit under the mouse, the interface's settings). The halves are the copy
(cp_obj, cp_dopp: the extract) and the fills (the build). With the copy off the walk makes it of its view itself at
its start, under the frame's read lock. With it on the simulation makes it when its loop lets go of the world's write
lock after its steps (render_3d.c rd_hook_write_unlock, the lock's caller the loop's: spec engine_display.
step_write_return) - of the frame's last view and 4 tiles round it -, and the walk takes it when it is for its view,
player, free camera and show-hidden mode; any other writer (the interface's, the lobby's, a load: 70 places in the exe
take the lock) only makes it stale, and the walk then copies the world itself (it holds the read lock). So whenever the
walk reads a copy, the world is as it was copied: the objects' pointers in it are as good as the game's own walk's (the
picker, the met sets, the ambient sounds, the selection's groups take them; the fills never read through them). Three
copies: the newest, the one the walk reads, one being made. update_hidden ("show hidden units" 1) writes to the unit:
the copy asks it, for an obstacle or a moved unit of the region, where the game asks it for those it draws (the
simulation calls it itself when a unit moves; it reads only the game time and the map).
Checked (copy check: at every walk the steps' copy against one made of the world then - every tile, object,
doppelganger and list byte for byte, but update_hidden's state, which the copy's own call changes), 0 differ:
the 8000 save 817 walks (4.2 million objects), as its player 2 917 (4.8 million), an EE Continental game as
player 2 after 5 minutes 19 124 (14.4 million), AoC 20 412 (13.8 million). With the copy on the fills held against the game's beside it: the view test 0 differ of 1.8 million objects
(the 8000 save), 9.3 million (EE Continental, player 2 after 5 minutes), 6.5 million (AoC); the trees', doppelgangers'
(3.5 million, 2.3 million) and ghosts' fills 0 differ; the opacity 1, 6 and 8 differ of millions - update_hidden asked
twice (the copy, then the game's call a step's time later in the check; ours alone asks it once). Paused, the prints of
the game's walk and the mod's from the steps' copy alike in the objects' records, their vectors and labels, the picker
and the sort maps (the 8000 save as players 1 and 2, EE and AoC Continental). Each game then 30 s at speed 3 with all
of the mod's. The walk took the steps' copy at most walks; other writers made it stale 0-4 times in a game. What it
costs the simulation: 3-8 ms a step in the 8000 save (3800-11 000 objects in the region), 0.6-0.8 ms on a Continental
map (900) - off by default till it is measured against what it buys (step 4: the units drawn during the steps, moved
between them). Since 2026-11-08 2.1-2.4 ms (the 8000 save, 6200 objects) and 0.24 ms (Continental, 775): cycle counts
per part of the copy found the time in build_is, which compared the build's name with lstrcmpA (the user's locale,
about 100 ns) 4-6 times an object - strcmp now. A raw copy (memcpy of each object and its complex unit, no fill's
reading) measured beside it is no gain: of the view 1.6 ms, of the whole map 2.9 ms (the 8000 save: 7.4 MB, 12 000
objects) against 2.2 ms, and it would leave out what the objects point to (goals, the two lists, the units inside, a
tile's sight), which the frame couldn't follow while a step runs. The region is the bounding box of the view's rows:
copying only the rows and their margin is the next saving (the box holds about twice the objects the rows do).
Every write must hold the lock for that: the mod's own work between two steps (test/control.c safe_point: treaties,
scripts, the pipe's commands) did not until 2026-12-15 - an alliance made there shared a vassal's sight, the game freed
the trees remembered on those tiles and the next frame walked them in the steps' copy (the player's crash: the picker
given a tree felled long before, which only its doppelganger had kept). It now runs first thing once the steps have the
lock (render_3d.c g_rwl_step_in), what it calls passing over the lock it is in (the lock doesn't nest). Measured on the
player's save, an alliance made and ended 300 times with every frame drawn: before, frames read the world during 79-83 of
the 600 changes and walked freed doppelgangers; now none, in 3 runs each.

Step 4, the moving between steps (collect.c uc_smooth, collect_copy.c cp_pose_swap, 2026-11-08; `[display] units_smooth`,
default off, which turns the mod's walk, fills and the steps' copy on with it; the pipe: `picture collect smooth off |
on | probe`). The frame draws a moving object at a game time of its own - the pieces' clock (`pt_clock`: it runs on
with the real time at the rate the game time goes, drawn toward a step and a half behind the newest step, never past
it) - between the two of its last three poses whose game times hold it; at or past its newest (a pause) it stands as the
game has it. The poses are kept with their game times by the object's pointer in a table of the simulation's (a copy of
the same game time as the last - Art of Conquest's writes without a step - replaces the newest; a frame's own copy reads
them, never writes; an object not in the last copy has none to come from). Until 2026-11-10 the way was the real time
since the last copy over the time between the last two: the units stood whenever a step came late, and until the next
one when two came at once (their copies 0.2 ms apart) - 12 frames at a time in a recording with a step load of 30 ms -
and a frame's own copy (after another writer) drew them as they stood. The record's transformation is blended number by number where it differs (an unchanged -0
stays -0: a still object byte for byte); not across a jump of more than 4 tiles (a unit set down, teleported), and a
turn of more than about 25 degrees (the first column's dot product under 0.9) only moves, because blended matrices
shrink on the way. The picker takes the blended pose - what is clicked is where it is drawn; the view test keeps the
copy's. The animation goes the same way (`uc_anim_between`, 2026-11-09; the pipe: `picture collect anim on | off`): a step moves a walking soldier about 3 of its 15 frames, four poses a pace, so the frame draws frame + fraction blended between the two copies by the same alpha, the same animation only, running on by at most half its length. An animation may hold each pose for several of its model's frames (a dying artillery piece for 2: frames 7 and 8 share a vertex array, 9 and 10 the next; next_frame = frame + 2): the fraction is then the way from one pose to the next, so the place is counted in poses (`uc_anim_between`) and the drawn frame is the pose's first, its next frame the next pose's. Counted in frames, half of each pose's time blended between two identical arrays and stood still. What a dying mech or machine throws (a Minotaur's torso, shards) is no part of its model but an effect, EEE3DParticle in the fifth queue, moved once a step (by the game time gone since its last move, stamped with that time: moved_ms) and drawn from three plain things (the place, the angles, the fade): `pt_hook_draw` (collect.c) draws them at a game time of their own (`pt_clock`): it runs on with the real time at the rate the game time goes (measured over half a second of steps, collect_copy.c `cp_clock_moved`) and is drawn toward a step and a half behind the newest game time, never past it, so a late step or two at once only bend its pace; a piece keeps its last four moves and is blended between the two whose stamps hold that time, seen new at the draw, for it isn't in the copies of the world. Blended by the real time between its changes (39d8ee4) it kept the steps' unevenness, and at the units' time (8c70134) it stood one to three frames whenever a step came late (at the normal speed a step is about 23 ms, up to two run at once); a frame during a step still shows the kept picture of the last real one. The flames and smoke (EEE2DParticle, sprites turned to the camera) are made and moved the same way and blended the same (`pt_hook_draw2d`: their place, turn and fade - the size and alpha); the game makes a new one in the memory of one just gone, so a piece whose fade went down is a new one (blended from the old one's moves it was drawn grown and swept across the gap). The table holds 16384, looked up over 8 slots. A model also moves by a transformation per frame (GEModel frame_transforms), which the engine's PrepareTransforms takes from the frame alone: a part that hangs on a model flies by it - the Minotaur's top thrown off in its death rises and turns half over in frames 13 to 20 - and stood a frame and jumped to the next (at a quarter of the game's speed a tile, then still for a second). The exe calls PrepareTransforms through one import slot; `mt_hook_prepare` (collect.c) does the same with the frame's transformation blended to the next one's (the turn by its quaternion, the scale and the place straight), at the place the frame, next frame and fraction give, the fraction counted from the pose's first frame (the frames before it that share its vertices): the game's own values of a frame (14 at 0.55) and the walk's (13 at 0.55) are the same place. Where nothing is blended it is the engine's to the last bit (checked against it on 200 000 calls). Past the last frame the model blends toward what the game's next frame says, the first in a loop, itself in an animation that ends (2026-11-10, the player: "the death animation of attilery ... stutters, and at the end it reverts to the begining"). probe keeps the poses and counts the steps on the screen of one moving
object, nothing moved: the frames where it didn't move and how even its steps are (rms over mean, 1 is even). A moving
unit's step per frame on Continental at speed 1 (about 8 frames a step), probe -> on: EE 88-93% of the frames without
a move -> under 1%, unevenness 3.1-4.1 -> 1.3-1.7; AoC 87-90% -> 0, 3.1-3.6 -> 1.6-1.9. Paused (time up), the game's
walk and the mod's alike in the objects' records with it off, probed and on.
The turning parts go the same way (2026-11-13, the player: "fields are the last piece that dosnt animate smothly"; with `picture collect anim`): a building's turned parts - a windmill's sails, the part values (a yaw each) and the two lists' first numbers the record draw turns their models by - are moved by the simulation once a step and were drawn as the step left them. A pose now keeps them too (collect_copy.c CP_PV, up to 16, the older poses' in the copy's pool) and the fill blends them by the pose's alpha, each the shorter way round, none that turned more than 1.5 radians in a step (collect.c uc_turns_between). Recorded at 0.25 speed over worked farms and a windmill, blend off -> on in one game: the sails still in 62 of 119 frames -> 0. The wheat is not that: its stalks slide in the texture, set once a step (a field without farmers every 440 ms), still in 76 of 119 frames either way.
A water splash between steps (2026-11-15, the player: "the water splash effect (projectile hit) dosnt animate smothly, it jumps back and fort a bit"). A shot that ends in the water, and a wreck going in, makes its type's ground_gfx, the kind "Water Splash" (EEE3DWaterSplash, graphics Splash1): its update (vf19) adds a step's ms over the kind's life_ms (EEGraphicEffect +0x74, AoC +0x78) to progress; the view's test as the queues are made (vf9) copies progress into drawn; the draw (vf6) reads drawn - the model's height by 1 - drawn^2 - and leaves it eased, 1 - (1 - drawn)^2, for its size and its fade from 0.9. A frame during a step draws the queues made before (collect_copy.c STEP 4) without a vf9 between, so each such frame eased the eased value again: logged with stepload 60, a splash at 0.08 went to 1.0 within 7 frames and fell back at the next real frame, 38 jumps back in 494 draws. collect.c ws_hook_draw puts drawn back after every draw and draws the splash at the pieces' game time (pt_clock): its progress is even in the game time, so its birth is taken once at its first sight and its progress drawn is the pieces' time since over its life, never past the game's. The same load: 0 jumps back in 479 draws, at most 0.008 a frame (the game's own, without load: 2 - 3 frames still a step).
The farms' stalks sway between steps too (2026-11-13, the player: "do the weat next, it looks like an uv animation"; with `picture collect anim`). A farm's crops are an effect of their own (EEE3DFarm: a ground mesh and a stalks mesh, drawn by vf2), and the stalks sway by their tops' points: the update (vf19) adds the step's ms over the kind's period (100 ms) to sway_left and, past 1, moves one entry on in a table of 64 (engine_display.farm_sway) and sets each stalk top's x and y to its bottom's plus the entry (the even tops forward, the odd backward). One entry an update at most: the rest is kept - tens of thousands after a game at speed 8, the wheat then stepping at every step for minutes; at speed 1 it steps every 100 ms. collect.c fsw_hook_draw: the draw puts each top between the two entries round its place at the pieces' game time - the entry the game shows at the farm's first draw, then one a period - and back after; the stalks are a DX7StdColorVertexArray (0x24 a vertex, its point at +0; game/api vertices_point_at for both kinds). The first version took the vertex array's slots for the texture coordinate's and moved the tops' texture coordinates instead (the player, the same day: "its not smooth and also broken now" - the wheat thin strands, still stepping); its recording's small frame-to-frame change was the broken wheat holding still, a measure that can't tell broken from smooth: look at the frames. A probe found the tops' points off their bottoms' by the entry, the texture coordinates the rows' own. The frames during a step (the player, the same day: "with stepload 100 the weed still dosnt animate smothly"): the farms are drawn in the game's shadows' render object, whose batches of the last real frame such a frame draws again (render_frame.c g_ks), the wheat standing until the step's end. The stalks' draw of a real frame tags its tops' vertices in the batch (render_3d.c rd3_append -> collect.c fsw_rb_tag: a draw whose vertices are the farm's stalks' point for point), the tags follow the batch into the kept ones, and a frame during a step puts each tagged top at the sway of its own time (fsw_tags_apply). The game's own sway step (the update, vf19: every stalk top's point set one by one on the simulation's thread, a twentieth of a late test game's simulation) is held off while this draw sways them (collect.c fsw_hook_update, 2026-11-16, the player: it belongs on the graphics side) - and always headless; its entries gave only the phase at a farm's first draw.
A unit's lights between steps (2026-12-24, the player: "some effect like lights on planes arent getting their position interpolated yet"). An aircraft's, a ship's or a building's blinking lights are an effect of their own (EEE2DLightGlow): a sprite turned to the camera at each of its model's light tag points (tag kind 0xD). Its step (vf19 -> vf21) places them from the unit's matrix once a step, its Queue (vf9) copies each place into what the draw (vf6) reads - so they stood for a step while the plane glided on and jumped to it. The walk now keeps, for each unit it draws off its newest pose, that pose and the one drawn (collect.c lg_note; the newest is the pose the lights were placed by: in a probe of flying aircraft a light's place in its unit's frame stayed the same to 4 decimals over the whole flight), and the lights' draw (lg_hook_draw) carries each spot by drawn x newest^-1 - moved and turned with the plane - and puts it back after; its Queue never beside it (effect_draw_puts_back). A unit at its newest pose, or not in the walk, keeps them as they are.

Step 4, the units' update during a step (collect.c collect_during_begin, render_3d.c rd_hook_ro_units_update,
2026-11-08; the pipe: `picture collect during off | on [hand-off ms]`; `[display] units_smooth` turns it on, hand-off
250). A frame during a step ran no units' update: the units stood till the step's end. It now runs from the steps'
newest copy, which needs nothing of the world - the game's update with what would read the live world left out: the
ground's pass (the region stays the last one's: the ground isn't updated either), the two picks (they read through the
picker's objects, and the mouse's takes a reference on one; spec: units_ground_pass, units_pick_rect, units_pick_mouse),
the picker's reset and adds (a running step may free an object of the copy, and the add would reference it: the
picker stays the last full update's, so a click picks from that), the ambient sounds; an object is drawn once by a
stamp of the walk in the copy (the picker's `listed` no more), the unit under the mouse is the last full update's
(only compared), the selection's group the copy's (uc_obj.in_group, asked for the player's own units when the copy is
made). All the fills must be ours (the game's read the world); not with the free camera. Only beside the simulation's
own step: every other writer (the interface's, a load, which may free the map) counts itself before it takes the lock
and waits for such an update to end, and the update doesn't begin while one is counted (g_rwl_nonstep, g_uc_in_during:
one of the two sees the other). The ground and the shadows' update still wait for a full update, so the
hand-off stays, only later: the picture goes 250 ms (the pipe's ms) without a full update first, not while the camera
moves (the ground must follow it). Checked: with the steps held 150 ms (stepload), speed 1, AoC Continental, a moving
unit in 25 s moved in 89 and 93 frames without it, in 16 164 and 18 955 with it; 41 551 such updates in AoC and 8435 in
the 8000 save at stepload 200 under selection boxes, clicks, orders and the mouse over units without a fault; the
picture of such a frame (11 000 units; a selection's bars and panel) as the game's own when paused beside it. What it
does not buy: speed. The 8000 save at speed 4 alternating a minute each, the game's walk against this: 79.2 / 60.0 /
58.6 game seconds against 76.2 / 56.0 / 62.1 - the hand-offs' wait falls from 6-8 s a minute to 3.5-5 s, and the
copy (4.3 ms a step of 11 000 objects there) costs what that saves. Its gain is the picture: units that keep moving
through long steps.

Step 4, the effects (collect_copy.c collect_fx_step, 2026-11-08; the pipe: `picture collect effects off | on | check`;
`[display] units_smooth` turns it on). The frame draws the effects from five queues (engine_display.effect_queues) that
EEROEffects' update remakes: every effect under the view's rows is asked its PrepareQueue and Queue, and Queue is the
game's own buffer - it copies what the steps wrote (age, frame, transformation) into the fields the draw reads, and
reads the unit the effect belongs to, which is why that update crashed when run beside a step (a step can clear the
effect's unit). A frame during a step skipped it and the effects stood. Now the simulation makes the queues at a step's
end, inside the world's lock, into queues of its own (the game's rows and order; Queue takes the queues as its
argument), and a frame during a step takes them in place of the ones it drew. References are plain counts, so they
are only taken and given back inside the lock: the queues a frame replaces are retired for the simulation to release
at its next step's end; a full update finds them or the game's own in place and releases them under its read lock as
ever. Queue's writes to the draw fields can meet a draw of the same effect (a torn number for a frame; no memory is
moved). At the scene's release (EEReleaseScene, spec scene_release) what the simulation's queues hold is given back
first, and queues of another map are never drawn or released. Checked (check: after a full update, when no other writer
came and the camera is as when they were made, the simulation's queues against the game's, entry by entry): the 8000
save 730 updates, 0 differ; EE Continental 25 475, 0 differ; AoC Continental 24 428, 1 differs (right after the test
moved the camera: 4 effects against 0 - the camera was set and the rows not yet remade, it seems; not proven). Each
then with the steps held 200 ms and at speed 5 for a minute, without a fault, 170-2900 queues made and taken by frames.
It costs the simulation 0.05-0.13 ms a step (up to 600 effects). Not run: a load or an end to the menu with it on (the
pipe's quit ends the process; nothing in the tests reaches the scene's release; the player tried both: they work).
A finished effect is the catch (the player's picture, 2026-11-08: muzzle flashes standing on their last frame for
good). Its Step ends it and the manager gives back its two references, but it leaves its map region only when the last
one goes. The game's update releases the old queues before it makes the new, so one only they held is gone by then;
the simulation makes the new ones while the frame still holds the old, and queued such an effect again, for ever. It
now passes over an effect nothing but the queues in use holds (its references against a set of those, the frame's and
the retired). The check had not seen it: the simulation's own references kept the dead effects in the regions, so the
game's update queued them too. The same EE Continental game, the old build against this: 488 effects queued a step at
speed 5 against 12 (641 finished ones passed over); the check 36 901 updates, 2 differ (9 effects against 1, a test
camera jump as above), the 8000 save 850, 0 differ.

`[display] gpu_animation` (default on; the pipe: `picture morph on | off`; render_morph.c), 2026-11-06. EE animates a
model by morphing: every frame of its animation is a whole vertex array (spec GEModel.vertices, frames alike share
one), and the T&L DLL's DrawModelHierarchy draws each material by copying its run of the frame into the vertex buffer
- blended with the next frame's by the model's fraction (CopyAndSmoothStdVertices: position and normal; the texture
coordinates the first frame's; plain CopyStdVertices at fraction 0) - for every unit, every frame. The light is the
card's already (hardware T&L). The renderer then copied the vertices into its batch and uploaded them again. On the
8000-unit save, paused: 4566 unit draws a frame, 296 000 vertices, of 33 different parts (the soldiers 1385 units of
three parts) in 12-15 poses each; the profile had the drawing thread half in the DLL's model draws, a fifth in the
upload.

The two copy functions are hooked (the T&L DLL's only - the software DLL has the same, its own): they note what they
would copy and copy nothing. The draw that follows takes the note: each run goes once into a pool on the GPU (64 MB,
the 32-byte vertices as they are, two float4 each; known by its address, checked by its first and last vertex - a
model's memory reused - and started over when full), and the draw becomes a batch entry in the world matrices' table
(the two runs' places, the fraction, its matrix's slot) and indices that name the entry and the vertex in the run (top
bit set; the vertex buffer isn't read for them). Both vertex shaders (the picture's, the shadows' map) blend the two
runs (RD3_MORPH_HLSL). Such batches hold blended draws only; their indices are moved to the entries' place at the
upload. The shadows' role needs only the draw's box: each run's is kept with it. The copy is made after all where the
vertices are read on the CPU - a tree's shadow card (the tree itself still the GPU's), the probe, a draw without depth
- and for a model building_lean bends for its draw (walls.c; its arrays aren't its frames then).

Measured 2026-11-06 on the 8000-unit save, paused, in one game (picture morph on / off, 120 recorded frames each,
twice): 51.6 / 43.6 and 53.2 / 43.2 fps. Running: walking units drawn as before; two shots on / off differ no more than
two shots in a row. Left on the CPU per frame there: about 1700 trees' cards (their copies), and the DLL's own work per
draw - a SetTransform, SetMaterial, the vertex buffer's lock, the draw call - 2800 draws a frame: instancing (a draw
for all units of a part and frame) is the next step.

The material per draw (2026-11-06, the next step). Over the 8000-unit save's army (camera on it, running) the frame
had 19 100 draws in 12 300 batches - batching merged almost nothing - and the renderer's work for them was 12 ms of a
27 ms frame (37 fps); the profile: a seventh in the upload of each small batch (a Map of three rings each), a twelfth
in building and comparing the vertex constants. One frame's unit draws by the probe: 16 553 draws in 24 states, the
state changed 15 286 times - all but 21 of them the material: a model's parts alternate between white and the
player's colour (its banner parts). The material (diffuse, ambient, emissive) is now each draw's own like its world
matrix: the batch's table holds an entry of 8 rows a draw (rb_world: the matrix, the material, a blended draw's runs),
the vertex shader reads it there, and SetMaterial notes no change of the states. Measured the same way: 647 batches a
frame, 6.0 ms in the draws, 55 fps (3282 frames in the minute against 2227). Picture: a shot of each build paused at the
same step differs from the other no more than two shots of one build (the units and trees animate while paused:
42-44 % of the pixels either way). That was the instancing's gain without a draw call of its own per part: the batches
are few now, the game's own work per draw (the T&L DLL's model draw, its visibility test of each model - a ninth of
the drawing thread) is what is left.

The dead sink into the ground (2026-11-11, the player: "how about letting them slowly sink into the ground instead of
the fafing out?"; [display] remains_sink, on, with units_smooth - the fill is the mod's). First by a share of the type's
rot time; then (the player, the same day: "the games remains fade out times are weirdly mixed, lets try uniform times:
30s where they just lay, 2m where they linelary sink into the ground") every kind alike: remains_lie_seconds (30) as it
fell, then down at an even pace over remains_sink_seconds (120) by 0.1 of its model's radius x scale, faded over the
last 5 s (what a slope or a tall wreck leaves out; uc_cloak: whole until then). Its age: the type's rot time less
rot_ms (the game sets it at the death and takes each step's ms off), plus the time from its copy's step to the walk's
game time, so it goes down between steps too. The game removes a corpse at the end of its rot time (a Clubman's 40 s):
collect_remains.c keeps it then (uc_corpse: its last pose, graphics, animation and parts; a user of the graphics of ours -
EEGraphicObject.release in the spec, EE 0x4D343B, AoC vf2 - as the last user's release frees the models) and the walk
draws it where the player sees, as the remembered buildings are drawn, until its time is up; let go at the scene's
release. One not met by a walk was removed when its rot_ms was under 2 s at its last sight, else it went out of view
(let go, made anew when met again). Since 2026-11-12 the remains seen once stay (the player: "maybe we should make all
remains visible in fog of war? (as long as they where seen once ofcourse)", "also keep them during the sink time"): a
corpse the walk met once - on the screen, in the player's sight - is kept when not met, whether removed, out of the view
or in the fog, and drawn on any explored tile until its lie and sink time are over, fogged out of sight as a
remembered building; met again it is the game's again. Entries match by object and id (one kept long after the game
freed its object is not taken for a new one at that address). The cause the player saw first: a dead ship sees
nothing, so one lost where nothing else of theirs looked went into the fog as it died, and the wreck vanished when the
game let its unit go (a few seconds) though it floats on far longer. Checked headless (Continental seed 5, the
watching player's fog): the player's own three ships, three tanks and five Clubmen killed alone - before, the wrecks
gone by 20 s, the tanks and Clubmen by 28 s; now all drawn fogged at 28 s (the camera away and back) and 100 s, gone
at 175 s; without fog six ships sunk, the camera away and back four times, all six kept.
The depth from pictures of a Clubman (radius x scale 0.70 tiles; its corpse shows hardly 0.06 over the ground): by
twice the radius over a share of the 40 s it was gone in 2 s. With the uniform times (checked 2026-11-11, pictures from
5 s to 152 s after the kill): still to 32 s, no change across the game's removal at 40 s, mostly under at 90 s, a sliver
of the head to 145 s, gone at 152 s; the game quit with kept corpses cleanly. A kind whose rot time is 0 leaves no
corpse - it blows up and the game removes it at once: the Apache and the Sea King (logged: Clubman, horseman, knight,
artillery, howitzer 40 s, Minotaur 10, tanks 7); kept, an Apache stood whole on the ground for the whole time (the
player's picture, "the rotors are still rotating here"), so those are neither kept nor drawn. And a corpse's parts stay
as they were when it was first met (the record draw 0x50B4AC turns the parts' models by their values and the two lists'
by theirs, which the simulation goes on turning on a dead unit).

Ships sink by their floats (2026-11-11, the player: "maybe 4 points (one front, one back, and 2 in the middle to keep it
upright) - each point has a buoyancy, 1 to 3 point get a negative buoyancy"; the outcomes weighted, a wreck half out of
the water in the shallows welcome; [display] remains_physics, with remains_sink). The game sinks every ship alike, moving
the unit itself, its animation still (logged, a frigate: state 6000 turned about one axis to 36 degrees in 2 s, down at
0.28 tiles a second to 1.3 tiles under, then rotting 2 s, gone). collect_remains_physics.c (us_*) draws a dead ship (hit points 0, the
naval classes) from its first sight by four floats - bow and stern 0.8 of the way to its hull's ends along the longer
side of its frame's bounding box, port and starboard as far out, at the waterline - a rigid frame (six distances held,
Verlet, 10 ms steps of game time) under gravity, each float lifted by its buoyancy times how deep it lies, slowed by the
water, stopped by the seabed at the hull's depth under it (the keel as far as it is upright, half the beam under bow and
stern as far as it lies on its side: held at the keel alone, a ship that rolled over stood up again on the bottom). The
buoyancy leaks: all four slowly to less than their weight, and by the plan of the ship's serial one or two fast to below
nothing - by the bow or the stern half the time (now and then with a list), onto one side a quarter (the other holding
on longest), level a quarter. The water's level is the renderer's measured one (else the ship's own height at its
death), the hull's pose its floats' (along, across, up), kept with the corpses after the game removes it and its time
theirs from its death. Checked headless, ten ships sunk at once on shallow water by the coast: dives by the bow and the
stern (one stood near upright on its bow), rolls, level ones, all on the bottom in 4 to 10 s with their masts out of the
water, the rolled one on its side. Each float goes into the seabed by a depth of its own (the player, the same day:
"each point should have a random value how deep it can sink into the ground"; US_DIG, up to 0.6 of the beam, drawn
from the serial after the leaks): a wreck comes to rest unevenly buried - by the bow, the stern, one side. It keeps the
speed it had when it died (the player: "also let the unit keep its velocity on death"): the floats start with its
last step's move along the water (the collection's poses before its death; the one before when the game stopped it
in the step it died; none when met already sinking, or beyond 1.5 times its own top speed, at least 4 tiles/s - a
jump: a fixed 4 stopped the player's ship of 170 dead), the water's drag and the seabed stop it (along its length
the light drag below: a frigate at 0.8 tiles/s coasts about 2.3 tiles; at the sinking's drag it was half a tile,
hardly seen). An aircraft's up or down as well (the player, 2026-11-12: "can it be that airplanes lose speed when they
die?" - "its espacialy noticable at launch when they are pointing up"): a P-51 shot climbing from its airfield (0.9
tiles/s on, 0.45 up, its nose 27 degrees up) went on level only, across its wings, which took a fifth of its way in a
quarter second and up to half in 1.5 s; with its climb it keeps 0.86 - 0.95 of it at first, rises half a second
longer and noses over (logged, 8 planes; one a round its tailplane pitches up into a stall, as drawn).
A falling airplane's surfaces no longer draw their own angles (the player, 2026-11-12: "the airplanes dont make me
happy yet, disable the per point randomness. the planes points should get feed 3 angle values: roll ... pitch ... and
a yaw value"): every plane alike, its wings at a base angle (4 degrees front up, the glide) plus the roll on one wing
and minus it on the other, the tailplane's two points at the pitch (+ nose up), the fin at the yaw (collect_remains_physics.c
g_us_ctl, us_wings), all 0 but the base - the pipe's `wreck plane <base> <roll> <pitch> <yaw>` (degrees, -45 .. 45)
sets them for the planes killed from then on, for the player to try before any range is drawn at random. Logged with
P-51s shot climbing from their airfield: at 0 one climbs on for a second and noses over into a dive steepening to
57 degrees by 3.5 s; pitch +15 holds its nose up and stalls (0.15 tiles/s at 2 s), -15 dives it vertical at once; roll
+15 banks it to 40 degrees and it turns toward its low wing; yaw +15 turns it the same way as + roll.
A surface's push is across the flight path (the player, the same day: "roll is very unstable, instead of rolling
properly it start to tumble very quickly", "its the base 4", "also it stillloses speed on death"). Pushed along its
own up, a surface tilted by a degrees braked the plane by sin(a)^2 of its way: at roll 45 the wings were two flat plates
into the wind (45% of its energy gone in 2.5 s), and with the base 4 they stood at 49 and -41 degrees and braked
unequally (0.57 against 0.43), yawing it into a tumble. Now the part of each push along the flight path (the points'
mean way, so a turn about its middle is still held whole) is left out but 10% of it when it brakes (collect_remains_physics.c
US_SURF_DRAG). An aircraft also keeps its own turn: each point starts a step behind by the turn between the same two
poses as its way (us_spin; a snap of over 30 degrees none), and an airplane's kick is a roll of 0.5 radians/s at most
(2.5 before). Logged, P-51s shot in level flight: their energy (speed and height) kept within 1 - 5% over the fall
where roll 45 lost 45%, base 4 and 0 at roll 45 now alike, the game's own turn 0.08 - 0.10 radians/s.
Each plane then draws its own (the player, the same day: "4 lift is good as a modifier. roll: -30 to 30 pitch: -5 to
30 yae -30 to 30 would be the random values i would try"): the base 4 for all (10 since 2026-11-20, the player: "set it to 10"), roll, pitch and yaw even over those
ranges by its serial (hashed: a stream of their own; collect_remains_physics.c US_RND_*). `wreck plane <base> <roll> <pitch> <yaw>`
fixes them for every plane killed from then on, `wreck plane random [<base>]` draws them again. Logged with 8 P-51s:
each drew its own, within the ranges.
A plane is held rigid (2026-11-20, the player: "the lift cause the planes to jitter, 10 make sit noticable, on 45 its extreme"): its surfaces push their own points, and the links between its nine points (four rounds a step) gave - the wings and the body rang against each other at about 6 Hz, the pose's place the floats' mean (logged every 10 ms step at a base of 45: the wings 0.013 - 0.026 tiles over the body and back, the body's way up and down 0.32 - 0.55 tiles/s). Putting the two wings' common push on every point stilled the base's ring but not a roll's (the wings pushed apart: 3 - 10 times the shake at base 10 with the drawn controls). collect_remains_physics.c us_rigid: after the links each step the points are put back on the plane's shape as one rigid thing - their middle by the weights, its turn the linear map that best takes the shape onto them (the points' spread times the shape's own spread's inverse: the fin above the tail counted out; a first try fitting each axis by its own spread leaned it up every step and spun the planes), its along and across axes made square. The body's way's shake (its departure from its own 0.17 s mean): at base 45 0.078 -> 0.0012 tiles/s, at base 10 with drawn controls 0.004 - 0.013 -> 0.001 - 0.002; the planes bank and nose down as before.
Its engine runs on (2026-11-20, the player: "right now planes lose trust imediatly, how about a random value 0 -10 seconds where they still acelerate in the direction they are pointing if bellowe their max speed?"): for 0 - 10 s after its death (by its serial; collect_remains_physics.c US_THRUST_S) each point dry in the air is pushed along its nose at 1 tile/s^2 (US_THRUST, the pull down's) while its way along the nose is under its type's top speed. Logged with three P-51s killed in level flight over land (engine times 3.9, 8.3, 1.8 s): each died at its top speed, 1.05 tiles/s, and the engine pushed only while it was a hair under it in the first second; nosing down they went faster by the pull and hit 2.5 - 3 s after their death from about 2 tiles up, as before - the engine shows where a plane is slowed (pitched up, a stall). It stops at a float's or the crown's first touch of the ground or the seabed (k->touched; 2026-11-29, the player: "after any flaot made contact the trust some planes have should stop" - it pushed on along the ground until its time ran out; logged: P-51s shot down with 1.4 - 5.2 s of engine left lost it at their noses' touch).

The water's drag is the hull's own (the player, the same day: "what do you think of adding a lift plane? basicly that
vertical movment from the orientation of the model get converted to horizontal movment. real ships glide when they
sink right?"): a hull slips along its length (US_ALONG 0.35/s) and is held across it, sideways and through its deck
and keel (US_DRAG 1.6/s) - each point's way split by the hull's length as it lies. So one going down by the bow or the
stern glides on along its line instead of dropping (as the Titanic's bow did, which came to rest about 600 m from its
stern), one that sinks level goes straight down, and its way at its death carries it where its bow points. Before, the
drag went by the world's axes (0.5/s along the water, 1.6 up and down).
Its turning is held harder still (the player: "the plane should heavely discurage quick rotation underwater right?"):
a turning hull sweeps its whole flanks through the water, its ends the most. The points' way about their middle (by
their weights; the way of the whole kept) is slowed by US_TURN (8/s) times how much of it is under (its floats' mean).
With the drag alone a leaking bow pivoted a frigate on end in about a second.
A hull under way lifts its leading end (the player: "how about an slight upwards rotation scaled by speed?"): as a boat
planes, the water pushes the end it moves toward up and the other down - a pair, nothing lifted as a whole - by its way
along its length (US_RISE 3 tiles/s^2 per tile/s, no more than US_RISE_TOP 2 tiles/s counted), the bow going ahead,
the stern going astern, as far as each end is under. A ship killed under way rears a little and settles as it slows;
a dive's glide is flattened a little.
A point's drag goes from the water's to the air's by how wet it is (the player, the same day: "does the drag get
stronger the further down the ship is?" - no, not with depth: water's the same down there; what changes is how much of
the hull is in it): wholly the water's from the waterline down (the hull under it), wholly the air's half its range
up; until then a point had the water's whole as soon as it was wet at all.
The aircraft too (the player: "i want helicopters and airplanes to use the same system, with the difrence betwen
water and air being just the drag. aiplanes mayb could also have boyancy that only drains once they hit water, so they
raise up a bit before sinking"): the airplanes and the helicopters (their three classes) go on the floats from their
first sight dead. The game glides a plane shot down to the ground over about 3.5 s (its dying state 6000, on
forward), then it lies as a wreck for 30 s (the model a wreck's then); a helicopter it lets down at about a tile a
second and removes at the ground (rot time 0; logged with a P-51, a B-17 and an Apache - a plane spawned without an
airport crashes as it takes off). Here it falls from where it was hit with its way and the kick, through the air's
light drag, onto the ground or into the water: an airplane floats there as a ship does, its leaks' clock from its first
touch of the water (wet_at: it comes up before it goes down), a helicopter has no buoyancy. Its length is its model's y
(the way it faces: a fighter is wider than long), a tilt is no sign of its going down (it banks in flight), and it
digs into the ground by at most 0.1 of its span (US_DIG_AIR). On the ground it lies as it came down for the corpses'
time, faded at its end (not sunk into the ground, as the ships aren't).
The effects of the fall are the wreck's (the player, the same day: "the explosion and water splash still get triggerd by
the old system, smoke also dosnt follow the demaged unit"). The game crashes an aircraft by moving it itself, in its
physics model's crash step (EEPMAirplane 0x54B540, EEPMHelicopter 0x54CC8C: vf12): the splash (the type's ground_gfx,
placed: EEEffectManager.add_at) where it comes down through z 0 over a tile under the water, the death effect
(impact_gfx, on the unit: add_on_unit) each step it is under the ground's height - at its own place and moment, while
the wreck drawn fell elsewhere and sooner. And every effect on a unit reads the unit's matrix (its complex unit's
+0x130) itself at each of its steps (the damage smoke's puffs, the fire, the trails; a ship's death effect, made as it
starts to die: EEUCNaval::vf29) - there is no getter between, only the effect manager's step (0x4FC94E, called in
EEPhysics::step at 0x546D76). So while the wrecks are the mod's (its fills, remains_sink, remains_physics):
- the four calls in the crash steps are let out (collect_remains.c us_hook_crash_effect, us_hook_crash_splash);
- the fall makes them itself (us_fx): the splash where a float goes down through the water over a tile under it, the
  death effect where one hits the ground going down faster than 0.5 tiles/s (an aircraft killed standing on its airfield
  none) - on the unit when the game still has it, else placed;
- around the effects' step (us_hook_effects_step) each wreck's unit, found by its id, has the wreck's pose for its
  matrix, the game's put back right after - so the effects follow the wreck and the simulation never sees it.
The fall runs on the frame's thread, the effects on the simulation's: it notes them (fx_due), the step makes them.
Effects are the picture only (made or left out by each PC's detail setting, their own random numbers; the addresses
and the effect fields found with the AoC decompilation as the guide, confirmed in EE's code). Checked headless with
an airport, P-51s and Apaches: the splashes rose where the wrecks went into the water, an explosion where a P-51 hit
the runway, damaged Apaches' smoke rose from their wrecks, on land and in the water. A helicopter's wreck still goes
when the game's own copy reaches the ground (rot time 0, its model the blown-up one from then).
An aircraft crashes by rules of its own (the player, the same day: "the settling on the floor like sunken ships after
an crash is silly ... airplanes and helicopters have only ground collison on a single point in the middle, once that
point hits ground its stuck. no air drag, only planing. helicopters get a strong yaw kick, and airplanes an roll kick";
a starting point closer to the game's): in the air nothing slows it, only the planing turns it (US_RISE, the end it
moves toward up - in the air too); the ground holds only its middle (its floats' mean), and once that touches the
ground or the seabed it stays as it hit, no more steps (stuck); in the water it floats and is slowed as a ship is. Its
kick: a helicopter's about its up (US_KICK_HELI_YAW, up to 4 radians/s), an airplane's about its length
(US_KICK_PLANE_ROLL 2.5), 0.2 about its other axes - unslowed in the air, the turn goes on until it hits. Checked
headless with an airport, P-51s and Apaches: a helicopter spins down, blows up where it hits the ground and lies there
on its side, smoking; one over the water splashes in and goes down; the P-51s roll and dive in steeply, over land one
stuck nose first in the runway with its tail out (the game's crash pitches a plane down to 72 degrees at most).
An aircraft falls by a gravity of its own, 1 tile/s^2 for the ships' 3 (US_G_AIR; the player, the same day: "reduce
grafithy to 1 tile/s"), its float in the water scaled alike: its spin or roll and its planing have longer to show.
Checked the same way: P-51s hit over the water fell about 3 s before their splash, an Apache spun down over about 3 s.
An airplane's wings hold it up in the air instead of the planing (the player, the same day: "lets disable the plaing
for planes in the air, underwater it could make for a nice dive, but in the air i wnat lift, that the wings basicly
cancel movement that goes aginst them"): its way through its wings' plane (along its up, its length x its span) is
slowed by US_WING 8/s as far as it is dry - the whole's way only, its turning kept, so its roll goes on: level it sinks
at about g / 8, rolled it slips off sideways and down. In the water it planes as a ship does; a helicopter as before.
Checked the same way: the P-51s hit over the water rolled and glided on for 5 s and more before their splash.
The game makes the same death effect once more as it takes a unit off the map (EEUnit::vf24, EE 0x616C31, AoC 0x62975A,
with its death sound, when not taken off quietly; spec ui.unit_remove_effect): a helicopter's copy falls straight down at
its own pace and is taken off where it lands, so it blew up a second time there (the player, the same day: "helicopters
now have 2 explosions on impact, on where they landed, and one on the ground over hwere they originaly died"). Let
out for a unit whose wreck is the mod's (us_hook_remove_effect, by its id). Checked the same way: an Apache killed over
land blew up once, where its wreck hit.
An airplane falls as a dart instead (the player, the same day: "keep the middle point as a coliider only, no lift. add 4
new points, two for each horizontal wing and one for the yaw wing. they are towards the back of the plane. the 4 point is
a pure weight placed in the front", and "2 extra point for the main wings? along the center of weight? the ideas is that
the wing points can be disabled or weakend randomly, to simulate failing wings"). Nine points (US_PTS_AIR): the floats
and the ballast as before, the tailplane's two at the stern float, 0.35 of the wings' half span out (US_TAIL_SPAN), the
fin's over them, the nose weight (US_NOSE, twice a float) at the bow. Each surface point cancels its own way through its
surface as far as it is dry - the wings (its side floats, at the middle of its length: US_WING 16/s times their
strength) and the tailplane (US_TAILPLANE 12) through its up, the fin (US_FIN 12) sideways; each on its own, so the tail
turns its nose into its way. The wings' strengths by its serial: whole half the time, one weakened to 0 .. 0.6 a
quarter, one gone an eighth, both weakened an eighth. The middle is its collider only, no lift on the whole any more;
no planing in the air (in the water as before). Checked headless with the player's ini, eight P-51s from about 2 tiles
up at about 1 tile/s, logged: a sink of 0.24 tiles/s with both wings whole, 0.38 with one at 0.12, their noses over to
about 50 degrees, along their way, as they came down in 2.5 s (the kick's roll held to about 6 degrees by whole wings;
28 with one at 0.12); over land they stuck in nose first along their dive, over the water they went in and pulled up
under it (the water's planing), two of them past level to standing on their tails before they went down.
Its wings meet the air at 8 degrees, their front up (US_WING_TILT; the player, the same day: "no plane started rotating,
are you sure the brocken wings work?"): a surface that only cancels the way across it pushes nothing once the tail has
turned the nose into the way, so a weak wing made no difference after the first second; tilted, each wing lifts by the
speed along it, the whole one more than the broken one for as long as it flies, and it rolls on. Its ballast is at its
wings' height (under them it hung from their lift as a pendulum). Checked the same way, the probe logging the bank
(about the plane's length, not the span's tilt to the horizon - a plane nose down rolls without tilting its span much):
the three P-51s of eight with a wing at 0.12 - 0.15 rolled on toward it, 17 - 21 degrees after a second, 53 - 69 after
two, 67 - 89 as they hit; the five with whole wings stayed within 9 degrees, came down in 3 - 3.5 s and hit at about
40 degrees nose down.
A wreck stays its own when the game's copy of its unit leaves the view (the player, the same day: "the crashing planes
sometime vanish, when zooming the camera further out they apear again", "the original games crashed plane position
replaces ours when i move the camera away and come back", "helicopters still have secondary explosions at the base
games crash spot"). The walk meets a dying unit on the game's tile and lets it through by the game's pose, and the game
moves its copy itself (a plane glides down its own way, a helicopter straight down): with that copy out of the view the
wreck wasn't drawn, and not met it was taken for out of the view and let go (its rot time over UC_GONE_ROT) - met
again it was made anew from the game's pose, a helicopter's in the air over the game's crash spot, where it fell and
blew up a second time. Now the effects' step, on the simulation's thread, notes by its id whether the game still has
the unit (k->in_game); one it has that the walk didn't meet is kept and drawn as a kept one, by its floats' middle and
its own pose (uc_corpses_walk), one it no longer has is removed (kept, its time on). Checked headless with the player's
ini and a probe of the corpses' walk: P-51s and Apaches killed over the water, the camera away and back - three wrecks
unmet while the game had them, kept (none made anew), two of them drawn by their own place.
An airplane's surfaces steer it instead of failing (the player, the same day: "maybe disabeling/softening wings is the
wrong lever, your (8 degrees nose-up) ... add a random number ... the same for the tailfins, instead of just not doing
their job when failing they stear the plane. pitch the plane up and stall it, yaw it into a trun"): each wing's angle
between 8 degrees front up and 6 front down (US_WING_UP, US_WING_DOWN), the tailplane's within 20 degrees either way
(US_TAIL_TURN; positive pitches the nose up), the fin's within 15 (US_FIN_TURN), by its serial - hashed first: ids one
apart drew nearly alike (all eight of a test's tailplanes at -4 or -5). Every surface works whole; each pushes by the
speed along it across its tilted surface: two wings alike glide, two apart roll it, the tailplane rears or dives it, the
fin yaws it, and a bank turns it. Checked headless with the player's ini and a probe logging the angles, pitch, bank and
heading of eight P-51s: tailplanes at 13 - 15 reared them to about 6 degrees nose up and they sank slowly, 5 s instead of
3 (8 had hardly lifted a nose), nose down ones dived at 55 - 60; wings 8 - 11 degrees apart banked them to 33 - 52, and
the banked ones turned 45 - 75 degrees as they fell. A plane dies at about 1 tile/s here, so no surface flips it.
A helicopter's fall (the player, 2026-11-12: "now lets improve the helicopters, bougancy, some other ideas?", then "yes
do 1- 4"): six points (US_PTS_HELI) - the floats, its ballast high over them (US_HELI_HIGH of its height: its engine
and rotor over its cabin), its rotor's hub at its top. It floats briefly (US_HELI_FLOAT, its leaks at US_HELI_LEAK of a
ship's times) and, top-heavy, rolls over in the water and floats on its back before it goes, as ditched ones do. The
hub's way along its up is slowed by US_ROTOR times its hold, 0 .. 1 by its serial (autorotating down slowly, or
dropping), and a little every way (US_ROTOR_SIDE: it hangs under its rotor upright, a shuttlecock); its disc's tilt, up
to US_DISC_TILT any way, drifts the whole sideways by the rotor's push - pushed at its top by a tilted disc it tumbled
(on its side in 2 s). Its main rotor's torque turns it about its up the more the longer it falls (US_HELI_TWIST, the
same way for all; its kick's yaw down to a start, US_KICK_HELI_YAW 1), and its rotors' parts turn on (US_ROTOR_SPIN) until
it hits or is wet, then are held - all of it in the air only. No planing in the air any more, a helicopter's neither:
spinning, its drift's way along it turned to and fro and rocked it over. Checked headless with the player's ini and a
probe logging six Apaches twice a second: holds 0.62 - 0.94 came down upright (their up's height 0.8 - 1.0) at 0.35 -
0.55 tiles/s in about 5 s, spinning faster as they fell; one of 0.02 dropped at up to 1.9 tiles/s; all four in the
water rolled onto their backs within 2 - 3 s of their splash, floated and sank.
An aircraft's ground collider is up in its body, 0.35 of its model's height over its foot along its own up (US_HIT_HIGH;
the player, the same day: "the ground collider should be placed a bit heigher, so that upright crashes sink in a bit
and upside ones dont completly vanish"): at its floats an upright one stopped on its skids, untouched, and one on its
back went in to its floats, its body buried. Checked headless with the player's ini and a probe at each hit: upright
Apaches stopped with their floats 0.03 - 0.08 tiles in the ground, one on its back on the seabed with its body 0.15
under it and 0.16 over it.
A falling helicopter's rotors turn (the player, the same day: "btw the rotor animation dosnt play while it falls"): its
rotors are its graphics' turned models, an Apache's the first values of its list a (logged: the main rotor +7 radians/s,
the tail rotor -3.5, no part values) - the fall turned its part values, which it hasn't, and a corpse's lists are held
from its death on. Falling dry, its parts' and lists' turns are the game's while it is met, each one's rate measured by
the copy's game time (us_turn_seen), and on by those rates while it isn't (us_turn: out of the view, or taken off where
the game's copy lands); held from its hit or its first wet on. Checked headless with the player's ini and a probe of the
turns drawn: rates of 6.98 and -3.49 radians/s measured, the drawn turn the game's while met, on at 7 radians/s after the
game took the unit off, held from the hit and in the water.
A crash's death effect from 0.15 tiles/s down (US_CRASH_V, 0.5 before; the player, the same day: "if i delete the
selected helicopter it wont explode on impact for some reason"): a helicopter its rotor holds comes down at 0.35 - 0.55
tiles/s and mostly landed without it; one killed standing doesn't move at all. Checked headless with the player's ini
and a probe: three Apaches killed in the air blew up where they hit, each one's unit already taken off by the game -
their death effect (a pair, kind 0x3b) is one the effect manager places too.
A crashed helicopter lies burnt out (the player, the same day: "could you generate wreck models for the helicopters?
swaping the textures for the games generc bunrt out texture and removing the rotor completly"). The game has no burnt
helicopter: its graphics give all 14 animations the same texture (logged, an Apache). A tank keeps its model when it
dies, but its death animation (5) is drawn with the game's generic death texture - each graphics names a texture per
animation (EEGraphicObject.anim_texture_names, EE +0x1C4, AoC +0x1D4: acquire loads each into anim_keys), a tank's
fifth textures\gen_deathT, one texture for every graphics that names it (a Panzer's and a Sherman's the same). A
helicopter's wreck that hit land is tagged from its hit on (SIL_WRECK, collect_remains.c us_burnt): the mod's record draw
(render_units.c ud_draw) draws it with that texture and the models of its list a - its rotors - shrunk to nothing;
without unit_instancing the game's draw draws it as it was. The texture is the first unit type's whose graphics name
it, their models loaded for it once and held until the scene's release. Checked headless with the player's ini: the
texture found (a type's animation 5), an Apache green with its rotors as it fell, charred and without them from its
hit on, its player's colour kept as a tank wreck's is.
A machine that dies still (collect_remains.c A MACHINE THAT DIES STILL; the player, 2026-11-15: "there a certain units
like hercules PA that just frezze on death, they need a burnt death texture model. also tanks even with death texture
just frezze, maybe a small random rotation and sink into ground"). A graphics' animation 4 is the dying, 5 the dead,
each with its frames (anim_first, anim_last) and texture; logged over the retail types, a tank's dying has no frames and
its dead is the standing model in gen_deathT, while the Hercules and Thor AT guns, the Cargo Truck and the Staff Car have
neither - they stood as they lived, the names empty. A corpse of a machine's family (tanks, anti-tank, machines, land
AA, siege, artillery, rams, field weapons, mechs) whose 4 and 5 have no frames is turned at its death by a yaw of up
to 8 degrees and a lean of 2 - 6 degrees each way and let down by 4 - 9 % of its radius, at once, by its id (a look again
the same); one whose 4 and 5 don't name the death texture is drawn burnt too (SIL_BURNT: the death texture, its parts
kept), its player's colour kept as the game's own wrecks keep theirs (a soot colour for a day; the player: "the player
color is intended"). Checked headless on Continental: the Hercules, Thor, Cargo Truck burnt, turned
and dug in; the Panzer and Sherman turned and dug in, burnt by the game as before.
Not still any more (2026-12-19, the player: "next the tanks, they are still very static, what do you think of making their
turret fly off on death?"; dll/engine/collect_remains_machines.c A MACHINE'S WRECK): the turn and the sinking come as a
spring's over half a second, with a small jump (UC_JOLT) of what blows up (tanks, anti-tank guns, machines, mobile AA);
one killed driving rolls on until it has slowed down (UC_COAST 0.3 tiles/s2 and UC_DRAG 0.15 times its speed's square: 0.5 tiles at 0.6 tiles/s, 0.9 at 0.8), from
where it was last drawn alive with the speed it had then (uc_machine_alive; by the step it died in, which the game stops
halfway, a tank of 0.8 tiles/s seemed to drive 0.1 - 0.3 and rolled on hardly or not at all - the player, the same day:
"the roll dosnt seem to work, never seen a tank roll on"; traced frame by frame since: an even slowing down from the
driving speed, at game speed 1 and 2.5), slewing a little, and stops before another tile with a building (a foundation is driven over) or a mine on it, a tree it would touch, the water or a
step in the ground (asked of the walk's copy of the world). A fast one too (the same day, the player: "the tanks going
speed 1000 dont seem to make it happy" - the scenario editor's 1000 is 50.85 tiles/s): over 3 tiles/s a move was taken for
a jump, its speed none, and the roll ended at 1.5 tiles; what is a jump goes by the unit's own top speed now (us_fastest,
the ships' rule), and the drag ends any speed's roll (uc_rolled: 50 tiles/s after 24 tiles and 7 s). One still over 1
tile/s at what it runs into stops dead there, a slower one is slowed down to end short of it; its turret flies on with
its speed through the same drag, not off the map, and a wreck the game's corpse is out of the view of is drawn by where
it has rolled to. Traced frame by frame at top speeds of 5 and 50.85: from 4 and 25 tiles/s an even slowing down, or the
dead stop at a wood's first tree. The wreck lies as the ground does where it ends. The game's
corpse stays where it died; its unit has the wreck's pose for its matrix during the effects' step, as the ships' have, so
its explosion goes with it. The turret is the model the game turns as the record's first part; the A7V's is a single
triangle (none), the Sherman's and the Mk V's is in the hull's mesh (none), the Skywatcher plays a death of its own (left
alone). By the wreck's id 35 % are blown off, 30 % come off their ring and lie crooked in it, the rest stay. One blown off
is a body of its own (ut_step): up to 16 outermost points of its mesh, its middle and turning mass by its faces' areas (the
gun weighs little), 1 - 1.9 tiles up, spinning, to any side, against the ground and the hull's box up to its ring; two of
three go at the tank's own explosion, the rest up to 2.5 s later with a small blast of their own. The walk tags the record
(ship_masts.c sm_tag, no ship) with the part's model and the pose of a hull it would sit on, and the record draw places
that part by it (render_instance.c in_loose). Turrets have no bottom: lying on its side one showed only its edges, like a
wire, so a loose part's triangles are drawn from both sides (in_both_sides). Without the mod's record draw they stay on.
A machine met later than a second after its death (it died out of sight) is drawn as it ended. The pipe: `wreck turrets
all | crooked | none | random`. Checked headless in both games (Continental seed 5), standing and driving tanks: of
144 wrecks logged in seven runs 45 lost their turret, 53 had it crooked, 46 kept it; those blown off lay at rest after
3.6 - 8.2 s with their lowest point on the ground (within 0.001 tiles), 0.3 - 2.6 tiles from their hulls, any way up.
A fifth point is its ballast (the player, the same day: "a thried point in the middle that a bit lower than the others
with a heigher wieght, to simulate a real ships balance better"): under the hull's middle at 0.6 of the keel's depth
(US_LOW), three times a float's weight (US_BALLAST), no buoyancy of its own - the floats carry it, their lift times all the
weight over theirs, so it floats half under at rest and the leaks sink it by the same shares as before. Its weight below
the floats rights a heeling hull; the frame's distances are held by the points' weights, the seabed stops it above the
keel (half the beam on its side), and it has a dig of its own. Heeled past 53 degrees it breaks loose and slides to the
low side over 1.5 s (US_SHIFT, as a cargo shifts), and the hull stays over: held in the middle it righted every rolled
ship as it filled - all ten of the test came to rest upright, their sails out of the water. Checked headless, the ten
ships beside the build before (the same plans): the dives as before, the rolled ones lying on their sides or keel up,
the level ones upright on the bottom.
The submarines too (the player, the same day: "next add subs to the system"; the class submerged naval, rot time 0 - the
game slid them down and removed them). The game holds one 0.4 tiles under the water, its model standing on its keel
(0 to 0.5 of its scale, logged for the U-boat and the Trident): its floats are at its hull's middle height, the keel
depth from there, their buoyancy neutral (US_SUB_FLOAT 1: it hangs at its depth until the leaks take it down - the same
plans, dives, rolls, level), and it is met already sinking only by its tilt or its rot, not by lying under the water.
No point is pushed up out of the bottom where the game had it (a ship's or a submarine's alike): one below its stop at
the start digs in as deep as it was - a Trident in the shallows came up with its nose out of the water. Checked
headless, four U-boats and four Tridents sunk by the coast beside the game's own sinking: the U-boats dived and rolled
to the bottom, the Tridents in the shallows stayed in the sand, one dug in nose down.
The aircraft carriers too (the player asked whether they were, the same day): their class is naval building (21; in
the game's data the Enterprise and the Nexus only), which class_is_ship (game/api/engine_display.c) left out - so they
sank the game's way and kept their hulls open below. Now a ship's class: floats and ballast like any ship (they float
at the waterline, keels of 0.21 and 0.15 tiles, logged), the hull's bottom capped. Checked headless, two of each sunk
in the shallows by the coast: they dipped by an end and settled with their decks just under the water, their bottoms
capped (lists of 591, 138, 93 and 102 indices).
Each gets a kick at its death (the player, the same day: "on death an units should get a bit of random rotation for a
start. even if it levels out again, the kick is suposed to make clearer something happend"): us_kick starts it turning
about its own axes - its length (US_KICK_ROLL 0.8 radians/s), its beam (0.35) and its up (0.3), half to all of each, either
way, by a stream of its serial of its own (the leaks' plans as before) - about its points' middle by their weights; the
buoyancy, the ballast and the drag level it out again. Not when met already sinking.
A ship's hull is open below (the player, the same day: "that the ships have no underside is very noticable now ... a
simple face betwen oposidte lowest edges"): its models end at the waterline, nothing under it was ever meant to be
seen, so a wreck on its side or keel up showed its inside. render_instance.c closes it: a record of the naval classes
(render_silhouette.c's draw hook tells it; not the submarines) has each of its index lists capped once (in_capped, a
cache of IN_CAPS lists by their indices) - the vertices merged by place, the edges only one triangle has (the open
rims), of their closed loops the lowest on average that reaches across the middle of the short side and over half the
long one (the hull's bottom: not the lowest vertex, the oars hang lower and many bottoms slope), ear-clipped in plan
view into triangles with the rim's own vertices (their texture, their normals), added to the list. Only where the
mod's instancing draws (unit_instancing; the game's own draw keeps them open). Checked headless, paused, the same
frame with and without (picture inst off): a frigate and a galley of the Middle Ages, a Renaissance battleship, a
cruiser, the Bismarck - the rolled hulls closed, no other change in the picture but the game's blinking marks.
A corpse has no silhouette (the player, the same day: "dead units should no longer have silluetes"): uc_fill tags a
rotting object as no unit for render_silhouette.c, so it is drawn as it lies, hidden behind a building like the ground.
A ship breaks in two (the player, 2026-11-13: "could ships split in halp on sink?", "short ones like fisihing boats shouldnt snap"). collect_remains_physics.c A SHIP BREAKING IN TWO: a
ship of 1.5 tiles or more (the fishing boats are 0.7 - 1.3 long, the first transports 1.4, the warships 1.6 - 3.8:
logged, every type) draws it by its serial, 30% of them (the pipe: `wreck snap all | none | random`); kicked at its
death, 0.25 - 0.4 s after it (the kick's turn begun, the halves take it on: the player, "make the ship break the moment
it dies after the kick") it breaks at 0.45 - 0.55 of its length - its entry the bow's half, a new
one (twin, never the game's unit's) the stern's, each with its floats over its own stretch, placed by the ship's pose
then and a step before (its way and turn kept); the broken end floods at once, the far end last, the broken ends drop
and the halves drift apart: each stands up on its broken end and goes under by it. Each half is a model of its own
(render_units.c A BROKEN SHIP'S HALF; the clip drawing of before showed the model's back faces through its cut - most
hulls have none inside, the sails only one side: the player, "the enabled backfaces often dont trigger, they mess with
the sails badly, maybe generating the two halfes and filling the holes with the death texture is the better choice").
Its record is tagged with the break's plane in the world (us_clip_tag -> ud_clip_tag, by the walk's number); its first
draw walks the model taking every part (the frame's vertices, the full detail's triangles, the bottom filled) and
uh_make cuts them in the root model's own space, where both halves agree: a piece (triangles joined by their places)
that reaches under the hull's top along most of the ship is cut - the hull, its deck -, any other goes whole to the
half its middle lies in (a sail, a mast, an oar). A triangle across the plane keeps its side, its new corners blended
from its edges' ends, each edge's corner shared and moved along the edge by a noise of its place - the break's teeth,
the same in both halves. The cut's edges are chained into outlines (an open one closed by its chord, two open ones that
meet joined), filled flat with the game's death texture, facing out. The half is drawn from those lists by the record
draw's walk (render_instance.c in_part -> uh_part: each part at its place, frozen at the break's frame), a part it
hasn't left out; never drawn whole by the game. Kept 48 at a time, the longest unseen given up (made again alike).
Checked headless with the player's ini on open water: a Middle Ages frigate and an Imperial battleship broken (39 and 10
edges of the cut, filled by 28 and 9 triangles), their sails whole and none dark; a probe colouring the filling magenta
showed it closing the battleship's hull at the break.
A long ship that doesn't break at its death draws again, 50% (BREAKING ON THE SEABED; the pipe: `wreck floor all |
none | random`): it breaks at its first touch of the bottom going down faster than 0.05 tiles/s, its halves going on
as broken halves on the water do (flooded through at once they dropped, jarring - the player: "dont do that"), their broken ends sunk deeper into the seabed, drifting apart. Checked headless: an Imperial battleship
broke on the bottom 11 s after its death (0.24 tiles/s), an Atomic transport, capsized, 14 s after it (0.30).
The two halves of a ship keep apart (THE HALVES KEPT APART: they slid into each other): each a capsule along its length,
its radius half its side floats' spacing, short of its ends by it so they just touch at the break; closer, each is moved
apart by half the overlap, most where they touch, and loses its way toward the other there - they come to rest against
each other. Only the two halves of one ship. Measured: without it, up to 0.93 of the radii overlapped (a Middle Ages
frigate broken on the water); with it, never more than 0.02.
A submarine breaks too, by its own shares (A SUBMARINE BREAKING: 50% at its death, every one that doesn't on the
seabed), its own way down kept (it hangs at its depth until its leaks take it down). The Nautilus's hull is rings: a
piece under the hull's top across half the beam is cut too (UH_WIDE; its cut fell in one ring 0.04 of its length long,
its halves parted at a seam, unfilled).
An Art of Conquest spaceship (spaceship, space transport, planet spaceship) is a wreck of the mod's too (A SPACESHIP'S
WRECK): drawn burnt from its death, no drag, a pull down of 0.02 tiles/s^2, held only by a planet (rg_space_tile: over
space nothing). Kicked at its death, it breaks 0.25 - 0.4 s after it into two pieces, three from 1.5 tiles long (cuts at
about a third and two thirds: the pieces' cut by a slab, cut[0] <= F < cut[1], the middle's filled at both ends), each
kicked again - apart along the ship, sideways, down, a spin of its own - and blown up 10 - 30 s after the death, each
in its own time, by the ship's death effect where it is (US_FX_BOOM); one that comes down on a planet blows up there.
Checked headless in Art of Conquest, Small Planets, over space: a capital ship and a corvette in three pieces, a space
transport and a space fighter in two, all cut and filled; the pieces scattered, tumbling, drifting down, and blew up
between 10 and 30 s.
The Space Carrier and the buildings in space the same (2026-11-26, the player: "the space carrier, aswell as the 3 space
buildings dont have the new death animations yet"; collect_remains_physics.c THE SPACE CARRIER AND THE BUILDINGS IN SPACE).
The carrier's class is the space building's (32), now one of the spaceships'. The Space Dock, the Space Turret and the
Orbital Space Station are plain buildings: one whose middle stands on a space tile is a spaceship's wreck too, with no
way or turn taken from its poses (a freshly made one's read 4 tiles/s). The Orbital Space Station's rot time is 0 - the
game takes it off in the step it dies, never met dead - so a living building in space with none gets the Space Dock's
1000 ms (its type's and its complex unit's type's). Found on the way, for every space wreck: one met already rotting was
"late" - no break, no blast, it sank on for good (a Space Dock); a space wreck is never late now. The halves' capsules
are not a space wreck's (the Space Dock's pieces, 0.5 tiles long and 0.75 across, overlapped from the break and were
flung at 4 tiles/s; they are kicked apart anyway). A piece drifting off the map's edge is let go there unseen (it was
the off-map guard's fault notice). Checked in AoC, Small Planets: the four killed over space and at a planet's edge -
each in three pieces (the turret in two), cut and filled, drifting at 0.3 - 0.6 tiles/s, blown up from 14 s; no notice.
The ground ignores space for every wreck (2026-11-28, the player: "the ground colison points of ships and planes should ignore space"): a space tile has a height of its own far down, and only a spaceship's middle left it out - a ship's floats took it for the seabed, an aircraft's middle for the ground, the splash's test for water. collect_remains_physics.c us_ground_at (a tile of the map that is no space) is every ground read's now: the floats on the bottom, an aircraft's middle, a half's dig, the start's, the splash, a shattered flier's lying place. Checked: an AoC P-51 killed over space fell on through it (17 tiles under by 30 s); an EE one killed on land crashed and lay burnt as before.

The water only over a seabed (the same day, the player: "water colliders should only be armed if the terrain height at their current position is bellow 0"): a point was wet by its height alone, under the water's level - a plane falling into space was held up by "water" there (those 17 tiles in 30 s), one over flat land met it in the ground. us_water_at: a point is wet, its splash made, only where the ground under it (no space) lies below 0. Checked: the AoC P-51 over space stayed dry and fell 73 tiles in 13 s; an EE P-51 on land stayed dry; an EE Copper Frigate sank as before (wet 0.5 to 0.9, the seabed at -1.4).

An aircraft's floats on the ground too (the same day, the player: "what if the floats also had ground collision? but with a speed limit, over it the point is part of the sim for one tick and than breaks/disables. the center point stays as stuck point"): its four floats (an airplane's nose, tail and wing tips, a helicopter's skids) are held on the ground as a ship's on the seabed; one coming down faster than 1.5 tiles/s (1 until the player, 2026-11-29: "increse the max speed to 1.5") is held that step only and then goes through the ground (k->gnd_off); once one has broken, the others break at any touch, however slow (the player, 2026-11-29: "once any float exploded all other floats become fragile"). Between the two a damaged float (the same day: "a step betwen fully broken and ok (yellow) ... it explodes but keeps its collsion, and dosnt turn the wreck fragile"): one that comes down faster than 0.6 tiles/s but not 1.5 gets its blast once, burns the wreck out on land as a break does ("damaged should burn it out too") and stays held, breaking later only as an undamaged one would - the pipe's `wreck ground <break> <damage>` sets both. Measured (1.5): the Apaches' skids came down at 0.56 - 0.76, damaged from 0.6; of the P-51s shot down three broke their noses at 1.7 - 2.0 as before, the fourth, its nose at 1.38, a wing at 1.2 and its tail at 0.96, was damaged on all three and broke none (at 1 all of them broke). The middle's hit still ends the wreck; one at rest on held floats (under 0.05 tiles/s) ends there too, burnt, without the crash's blast. The pipe's `wreck ground [<tiles/s>]` sets the limit. Logged, P-51s shot down over land and Apaches killed in the air: the P-51s' floats came down at 1 - 2+ and broke (on the nose as before, their tails up), the Apaches' at 0.35 - 0.55 held and they settled on their skids in 1 - 2 s; at 0.3 everything broke, at 2 the planes slid on their noses up to 4 s and lay flatter.

A fin and a rudder (the same day, the player: "the planes have nothing that prevent horizontal movement across right? that was the tailfins job but thats a control surface now"): the fin turned whole by the yaw pushed nothing once the air ran along it, so a plane skidded sideways by its yaw all the way down. Now the fin stands straight (US_FIN, the tail's way across) and a rudder on the same point turned by the yaw pushes at US_RUDDER 4 (a third). Logged, P-51s shot down in flight at base 10, pitch 10: at yaw 30 the skid 30 degrees before, 8 now, and the plane turns 6 - 14 degrees/s (before not at all, -2 .. 6 as at yaw 0); at -15 13 before, 5 now; at 0 2 both.

Every end on land blows up, and the floats' touches show (2026-11-29, the player: "the center point should always explode when it reaches the floor, and if a plane comes to rest on its floats it also should explode (on land) also give it some time before you frezze it as resting", then "if a point breaks it shoudl give a small explosion of its own, if a point hits ground for the first time and dosnt break it should span a dust effect, this could aslo work nicely for ships"): an aircraft's middle hit on land makes its crash effect however slowly it comes down (only faster than 0.15 tiles/s before); one at rest on held floats ends after US_REST_S 1.5 s in which none of its points went up or down more than US_REST_D 0.04 tiles (by its points' heights since 2026-11-29, the player: "airplanes come to rest quickly after a float hit ground, giving them no opertunithy to fall over" - a P-51 tipping over from its nose started at 0.07 - 0.09 tiles/s and the window counted on; by every way, held wrecks creeping along the ground at 0.03 tiles/s rested 4 - 33 s later; logged, P-51s and Apaches as before: the standing P-51s rested at 1.8 and 3.1 s, 0.2 s sooner, the Apaches at 6.5 and 10.4 s, 0 and 1.6 s later, a damaged P-51 tipped over from its nose onto its tail, a wing and its crown and rested 0.9 s later, there). Until then under US_REST_V 0.1 tiles/s - its floats' middle's way: each float's own never fell under the limit for an airplane fitted to its shape on the ground, it shook at 0.055 - 0.07 - with its crash effect on land; at rest not once a float's or its crown's blast burnt it out (the same day, the player: "when the model is alredy burnt out than resting shouldnt trigger an explosion again"), a middle hit still. Stricter the same day, and for ships too (the player: "for rest to trigger the wreck should not move or rotate much for at least 5 seconds"): US_REST_S 5 s in which no point went further than 0.04 tiles from its place at the window's start, every way (a turn moves the points too); a ship's wreck at rest on the seabed is no longer stepped (it was until the game took it away), not while its floats still flood or a break into halves is to come, a half at rest no longer pushed by the other. An aircraft's wreck starts with its turn as it last flew (ITS LAST POSE ALIVE, the same day, the player, of a jet stuck nose first in the ground by his airport: "planes that start from the ground and are killed turn horizontal downwards, thats game behavior that shoudl be disabled"): the game's crash step (EEPMAirplane's vf12, 0x54B540) turns a dead airplane's nose down each tick, in the air toward 72 degrees under the horizon (its limit, 0x82D080), at the ground's height or under at once to 90 (0x82D07C), and the wreck took the pose the walk first met it dead in - after that step, pointing down. The walk keeps each living aircraft's turn by its serial (collect.c, uc_air_alive), the wreck takes it if it was seen alive within the last second; met first in the dive (more than 70 degrees down, which no living one is) without it, it is levelled on its heading. Logged, F-117s killed taking off with their wrecks held back until the game's crash glide had ended (a probe: met late as the walk can): HEAD's started at the game's 72 degrees down at the ground and stood on their noses, now level and lay flat; met at once as usual (also at the game's speed 4, standing P-51s, F-117s and B-2s killed) the game's pose was still the living one, both the same. Wrecks slid along the ground and the seabed - for a minute and more at 0.01 - 0.04 tiles/s, on slopes faster again after they had slowed (the next day, the player: "most ships and aircraft slide a lot on the floor, any idea what the cause is? they should come tho rest naturaly if the simulation is corect right? even witout anchor", "it espacialy seem to be terrain slopes that cause this behavior, there the wreck even speed up and slides 1 whole tile after alredy having slowed down", a transport helicopter of his game). A probe summed each step's move of the wreck's middle (by the points' weights) by what made it: not the links or the ground (they keep it, the ground pushes straight up), not the slope's fall (the slides' ways went any way to it) - the crown's lever, which put each point back along its line from the crown pinned on the ground: sideways too, with nothing against it, a way the next step kept (THE CROWN PUSHES NO WAY: a transport helicopter on a skid and its crown slid 1.5 tiles at 0.04 - 0.054 tiles/s, a quarter of it the crown's shifts, the rest the way they gave; their mean taken back, the lever still turned wrecks about their up, never at rest) - now it only raises and lowers the points. And what flies on the ground (A WRECK ON THE GROUND GLIDES NOT): a helicopter's rotor - its brake on each step's fall under the gravity, turned sideways by its disc's tilt, and its torque - ends at the first touch as an airplane's engine; an airplane's surfaces act only while none of its floats is held (the fall cancelled through a wing tilted on a slope went along it: standing P-51s crept at 0.006 - 0.01 tiles/s, 0.002 without). A lying wreck's way dies out by the drag of its held floats in a second or two, 0.001 - 0.007 tiles/s left; a pin of the held floats that the first day held them instead (HELD STILL: put back where they were at the step's start under 0.05 tiles/s) is gone. Logged (P-51s shot down, rolled hard or not, Apaches killed over land and over the water, P-51s killed standing, 18 transport helicopters killed over the land, three long ships and 24 frigates sunk): the standing P-51s rested at 5.4 and 6.5 s, the Apaches over land at 10.1 - 12.9 s, on the seabed at 14.7 - 40.6 s (with the pin: one never), all eight transport helicopters that came down on land at 8.5 - 20 s (without the crown's change four turned on for 39 s), 38 of the frigates' 41 wrecks and halves at 15 - 77 s, three still settling at 90 s; a long ship's half lying on its bow's float alone rocked in the water for a minute (its side floats up and down 0.03 tiles/s), never at rest. On the overlay its ground collider's diamond turns red at a middle hit, hollow magenta at rest (stuck 2 and 1; the player: "turn the center point red when it hit ground, so that its esier to diferentiate betwen rest anchor and it having collided"). A float that breaks makes the data's "Explosion - Small" (gfx kind 226) where it hit, with the bang of the data's "Explosion" (its sound 37, explosion5-8.wav, the same in Art of Conquest's; 2026-11-30, the player: "the small demaged explosion has no sound effect" - the graphical effects have no sound of their own, a wreck's crash sounds by its model's animation) at half its own loudness, 0.25 (0.35 at first; the player: "its good, but reduce it to 0.25"), placed as the game places an animation's sound (engine_sound_functions.sound_at 0x62ECD1, AoC 0x6449CA: its volume and pan for the local player, none on a tile not explored). The data's sounds are the game's sound objects (engine_sound.sound_objects, EESoundObject: dbsounds.dat's records in file order, a record's index its second number - its first is another; logged, the crash's own bang the sound manager's sample 84 is sound 235 "tankexplode"), and the sound manager's Play takes the sample one holds - loaded at its first use (load_media; unused its sample is 0), the samples numbered as they are loaded: the record's first number, 43, played as a sample, was a miner's pickaxe in the player's game ("lol, you picked the pickaxe sound from miners"). Logged: sound 37 unused at the first blast, its sample 88 once loaded, 19 bangs of it over three crashed P-51s and the Apaches at 0.35 (its loudness 0.5 x 0.7, then), the sound manager taking the first of several floats breaking at once and dropping the others, a float's first touch that holds - an aircraft's on the ground, a ship's on the seabed - its "Dust - Effect" (171; dbgfxeffects.dat's 232-byte records, the id each one's second field: the same in Art of Conquest's). Logged, P-51s shot down in flight, Apaches killed in the air, P-51s killed standing, a Copper Frigate sunk: every P-51 in flight blew up at its middle hit after small blasts at its broken floats; the Apaches blew up at their hits or at rest on their skids (dust where they touched); the standing P-51s, which never blew up before, rested at 2.1 s and blew up; the frigate's floats made dust on the seabed 1.2 under the water (not seen through it).

The wrecks' points on the overlay (the same day, the player: "could you add an overlay option that display these points?"): the overlay's layer `wrecks` ([display] overlay, the pipe's `overlay wrecks`) marks each simulated wreck's points where they are in the air, drawn over everything: its floats circles (green held on the ground, red broken, yellow damaged, white free), its ballast grey, an airplane's tailplane yellow, its fin cyan, its nose weight orange, a helicopter's rotor hub cyan, an aircraft's ground collider a magenta diamond (hollow once it has hit). A mark at a height of its own is base/overlay.c overlay_mark_at (render_overlay.c ro_project_at; the other marks lie on the ground).

A helicopter's ballast weighs only in the water (the same day, the player: "the helicopter ballast should only activate once the core collider hit the water surface"): until its ground collider comes down to the water's surface over water its ballast weighs 0.1 of a float (US_HELI_BALLAST_DRY), then 3 (ballast_on; the overlay draws it hollow until then). Logged, Apaches killed in the air: over the water it weighed from 5 - 8 s on and they rolled over sinking as before; over land two of three had rolled onto their backs on hitting, now one landed on its skids and one tipped over. Their rotors hold more of them as they fall: 1.15 up at 4 s, 0.72 before.

The sinking only under water (the same day, the player: "the ground sinking meses things up a bit, ground sinking only for underwater - start gradualy and let it reach full strength by -4 depth"): a point's drawn dig into its ground (k->dig: a ship's float into the seabed, an aircraft's into the ground, a broken half's sag) counts by its ground's depth - none at 0 and above, all of it from 2 of the editor's height units down (half the map's height step each, 0.204 tiles: 0.41 tiles; us_dig, US_DIG_FULL - from 4 tiles until 2026-12-06, about 20 editor units: the player, "is it editor height?" ... "yes, try -2 editor units"; the bay's seabed 0.4 - 2.6 tiles down had given the wrecks 10 - 65 % of their dig; logged, 23 ship types sunk in the bay: 34 pieces at rest 0.04 tiles deeper on the mean, 21 deeper, 9 shallower); how deep a point already lay at its start or as its half broke (k->dug) counts everywhere, so nothing is pushed up out of its ground. Logged: P-51s and Apaches on land lay on the ground and ended as before (the standing P-51s rested at 2 s), a Copper Frigate settled on the seabed at -2.

A half keeps its points (the same day, the player: "ships that break up have lots of edge cases ... mostly becaus they are a fresh set of floats. what if a half only copies the points its intrested in at their exact relative position. both halfes get a copy of the two middle floats, and a copy of the edn float on their side"): until then each half got four floats and a ballast of its own over its stretch, placed by the ship's pose. Now the bow's half keeps the ship's bow float, side floats and ballast as they are (places, ways, digs), the stern's half its stern float and copies of the same, and each half's float at the break is the side floats' middle (us_half_points); the halves' capsules (THE HALVES KEPT APART) take their stretch from the cuts by the half's pose (us_capsule). A spaceship's pieces as before. Logged, three long ships (Copper Battleship, Galleon, Imperial Battleship) breaking at their death and three breaking on the seabed: a point of a half faster than 0.5 tiles/s in 6 samples of 10607 (19 of 10991 before - a bow's half flung up at 1.2 - 2.2 tiles/s for 15 of them as it broke on the seabed); what remains are single steps of the halves' push apart, there before too.

Its flooding goes on (the same day, the player: "is the flooding sim still going after the break?"): a half's floats kept from the ship start from their own buoyancy at the break and never gain any (their aims the half's plan's, at most what they have), the float at the break from its side floats' mean; until then all of them started from the ship's floats' mean (a flooded end rose again, a dry one dropped). The ships broken at their death the same as before (their floats alike then: 0.01 apart at 3 and 8 s); those broken on the seabed settle from where each float had flooded to. A half's flooding aims are of a float's own weight (the player: "broken halfes end have a tendency to stand up, even when the end point is fully flooded", "its when they alredy rest on the floor still"): a float's buoyancy is its plan's times its share of all the weight (us_carry, 1.75 for a ship: its floats carry its ballast), so an end flooded to 0.3 - 0.7 still lifted 0.5 - 1.2 of its own weight and, its half's ballast at the break on the seabed, rose there (0.02 - 0.03 tiles/s; the planing, the halves' push, the turning's hold and the ballast's floor ruled out one by one); the aims are over the carry now. Logged, the six ships' halves 30 s after their death: 1 - 45 degrees up (33 - 66 before, the seabed's two still rising at 11 and 17); they rise as long as their end floats, then lie down. Its flood carried over (the player: "the flood level isnt carried over on a break"): each kept float began a plan of the half's from its buoyancy, 1.5 - 9 s on - its flooding paused, and the overlay (its colour by the plan's progress) showed it dry again. Now one under way goes on on its own clock (its plan's start moved so that it is where it was), one not begun takes the half's start, one done stays done unless it lifts more than the half's aim (then on from now toward it) - us_flood_on; logged at the breaks: every float under way the same progress and buoyancy after as before (0.43, 0.45, 0.49, 0.69, 0.79). The overlay colours a float by what it lifts: deep blue under its share of the weight, light blue under what it had at first, white as at first.

A touch stops it, a break burns it (the same day, the player: "once a collider hits the floor stop the objects animations, if the colider breaks switch to the burnt out model", "it alredy frezes on sea contact"): a helicopter's rotors stand from a float's first touch of the ground as from its first wet (they turned on as it lay on its skids until its middle hit), and a float that breaks on land burns the aircraft out from that step (at its middle's hit only before; not a flier that shatters). Logged: the Apaches' rotors stood from their first touch to their end, the P-51s whose floats broke burnt from then. A flier that shatters meets the ground with its middle alone (the player: "disable ground collsion for shattering fliers completly, they just collide with their center"): no floats on the ground, no crown. Logged, three Ares and three Apollos killed in the air over land: all six hit with their middles and shattered (2.0 - 8.0 s); before, the floats of three held them up and they never did. The halves' sharpest vertical change at the break is the break's own drop and drift either way (2 - 9 tiles/s^2, 14 - 22 on the seabed).

Its crown (the same day, the player: "add a new contact point a good bit above the center, its a pure collider (no boyancy or weight) so that fliped over ships dont vanish in the ground, planes and helicopters should use it too"): a point up the wreck's body from its floats' middle - a ship's hull's top (k->deck), an aircraft's 0.8 of its model's height - that never moves itself: on its ground (no space) the whole wreck is held up by as much as it went in, its way down there gone, dragged along it as a float (us_crown). A ship on its back lies on it; an aircraft that reaches its ground with it ends there as at its middle's hit, with its blast on land (on its back its crown is under its middle's collider). The wrecks overlay draws it a violet triangle. Logged: three Apaches killed over the water rolled over and ended on their crowns on the seabed (9.7 - 13.5 s; they sank into it to their middles before), two of six P-51s shot down rolled hard (wreck plane 10 45 0 0) came down on their backs and ended on their crowns, the other four on their middles; three long ships sunk to the seabed upright or on a side never touched theirs.

A sunk sail ship's masts fall (ITS MASTS FALL, collect_remains_masts.c; 2026-12-19, the player: "what do you think on making the masts of sail ship fall over on death?", "maybe a hinge at the bottom and a floater at the top? that would stop the mast when its top hits water and than slowly filly up so it sinks. (just a weak one to influence only the mast)"). ship_masts.c finds them in the model: its vertices welded by place and joined by the triangles give the hull and, nearly always, each mast, yard, sail and flag as a piece of its own; a mast is a thin steep piece on the hull's middle line (a quarter of the model's height, a fifth of its length tall at least, no flat strip: a stay), its rigging the pieces over the hull's sides nearest to its line, shrouds too, also those welded to the hull's piece. Tried on the 54 ship models' files first: the masts of 27 of the 28 sail and oar ships whole (not the copper transport's two crossed poles), of the steamers only a fishing boat's one. Each mast breaks by the ship's own draw: three of four 1 - 7 s after the death, any past a heel of 29 - 49 degrees, one by the place where the ship breaks in two as it breaks. Then it is a pendulum: its foot the hinge, its top a Verlet point at the mast's length from it, with a push toward the side the ship leans to; its top floats at the water (1.8 of its weight, filling over 7 - 15 s from its first touch to 0.35), the ground holds it, and it never goes past lying on its ship: on the rail across it, on the deck along it. The ship feels nothing of it. Its hinge resists its turning against the ship (the player: "the hinges should get some resitance i think, elsewise thy flap around to much"): 0.5 1/s as it goes over, 6 within 0.6 s once it has met the ship, the water or the ground (logged over 40 s, about 20 masts each: 3.1 radians turned in all instead of 5.0, up again by 0.31 instead of 0.59). As it goes over its foot comes up out of the hull to the deck, where its line goes through the ship's own triangles (ship_masts.c sm_deck; the rail from the cut across the hull there) - at first the highest of the hull's sides near it, a bulwark or a castle: the player, the same day, "for many ship the hinge dosnt seem to sit where the mast sits on the deck? it rotates floating a bit above the deck" (the frigate's mainmast at 0.25 over a deck at 0.10, the carrack's at 0.38 over 0.20 of their heights). Drawn (render_units.c A FALLEN MAST) as one more draw per mast of the same vertices with its own triangles and matrix, the sails' animation going on; a half's the same from its own pieces, its masts with all their rigging by their feet. The pipe: `wreck masts all | none | random`; the overlay `wrecks` marks their floats, small. Checked headless by pictures over 45 s: 10 sail ship types sunk, whole and broken, 60 at once, Art of Conquest's too.

A broken ship's oars have no filling (render_units.c THE MODEL'S PIECES; 2026-12-19, the player: "the rudders are alsoclosed of with a face on breaking up, wich looks wrong"): an oar bank is a sheet beside the hull, counted to it by the distance (UH_WELD), and where the break cut it its open edge was closed like a hull's without a deck - a wooden face from the hull to the oars' tips. A piece of the triangles' own that reaches over 1.15 of the hull's half beam out is filled only where its cut closes by itself with some width. Logged, 16 ship types broken: 12 had fillings' triangles beyond the hull (2 - 10 of 12 - 29), none has now; the modern ships' fillings as before.

A ship's side floats on its hull (ITS HULL'S BEAM, 2026-12-05, the player, of galleys lying on the seabed on their oars' tips: "you take the meshes widt, and not the coliders? for models with rudders this is a very bad idea, many ships end up laing on their side on the thin rudders"): they were 0.4 of its model's box's width out, the box taking in its oars, side rudders and yards - an oared galley's 1.8 - 2.2 tiles wide, its hull 0.5 - 0.6. The game's collider is a sphere by its length (unit_type collider_size), no beam; the hull is read from the model's mesh at the frame it died in - its vertices welded by place into pieces joined by its triangles (oars, rudders, masts, sails pieces of their own), the hull the longest piece crossing its middle line low down (lowest point in the box's lowest third) -, its floats 0.4 of that piece's width out and centred on it. Logged, 23 ship types sunk in the bay (Continental seed 5): the galleys' floats 0.10 - 0.24 tiles out (0.38 - 0.89 before), the galleons', frigates' and battleships' 0.09 - 0.22 (0.35 - 0.61), the modern ships' as before; at rest 9 of 38 wrecks and halves heeled over 45 degrees (6 of 32 before), the mean 25 degrees (19): a hull's narrow bottom tips over where its oars' tips held it up.

Its crown a float (the same day, the player: "make the collider above the center a normal float that can break etc, just with no weight or boyancy"): us_crown is called in each of the step's four rounds after the floats' ground, and under its ground the crown is held there as a float is - its way down at its first touch in a step (from where it was at the last step's end, k->crown_q) deciding as a float's: an aircraft's breaks over 1.5 tiles/s or on a fragile wreck, is damaged over 0.6, burns it out on land either way; its dust or blast (us_touch's bit 4, pt_due's 4 and 9); broken it goes through from then on. Weightless it has no place of its own - it is where the floats put it -, and held, each point is put back at its distance in the shape from it: a lever, the points over it pushed up the most, those beside it hardly (the whole wreck went straight up before), a point's way up from that gone as a float's, all dragged along the ground once a step. An aircraft no longer ends at its touch: it lies on it as on a float, ending at rest there as on held floats. The overlay's triangle coloured as a float (red broken, yellow damaged, green on the ground), violet free. Logged: two Apaches killed over land tipped over onto their crowns at 0.44 - 0.48 tiles/s, lay on them and ended at rest 1.5 s later; P-51s shot down, rolled hard or not, broke theirs at 1.7 - 1.9 after their noses and ended at their middles' hits; Apaches over the water lay on theirs on the seabed (0.1 - 0.5); long ships sunk as before, theirs untouched.

## The units' draw, the mod's own (2026-11-11 on)

Why (the player, 2026-11-11: "lets make the drawing code ours too, its the bigest gain even ifits work"): fully zoomed
out on their 440-tile map with three AIs near 1000 units each the frame took 66 ms (15 fps). The GPU's side is cheap -
the batches go up in about 1.4 ms, unit_instancing draws a list's units in one call - but the CPU does the game's work
for every record and every part of its model. The test: Continental huge, 3 AIs, 3000 units spawned, the player's ini,
zoom 28.7, paused, only the units drawn (`rprobe skip water shadows effects terrain`): about 3700 records and 2600 trees
a frame.

What the game does per frame (EEROUnits::vf2 0x50D90E): the selection's circles and bars before (0x50B348, 0x50AC6D,
0x509E00), the trees' lists 0x8D2CDC and 0x8D2CE8 (0x50B235: per record the alpha state, draw_tree 0x50AE59), the
objects' lists 0x8D2CB8 and 0x8D2CC4 (0x50B9A4: per record a fog override for one under the water (+0x146), the alpha
state, draw_record), the 0x420-byte records (0x50A4A1), the circles after (0x509D0B, 0x50BC0B), the third effects
queue. draw_record (EE 0x50B4AC, AoC 0x515CC7; spec engine_display EEROUnits.draw_record) for the record's animation
(+0x124) takes its graphics' model and texture of frames (EEGraphicObject anim_model, anim_keys); sets the alpha test's
reference and the depth's use, the player's colour into the model's materials (0x4D33C5), on the shared GEModel - down
its hierarchy, through the engine - the opacity, the texture (each root material after the first its frame by
texture_index; AoC the root's children's materials too), the parts turned by the record's three lists
(SetOrientationYPR into their own transformations), a gate's leaf, the frames, the size, the place, the fraction while
frame_blending, then PrepareTransforms, one type's tint, and DrawModelHierarchy through the rasterizer's Draw (its lock,
its 3D mode) with the detail bias by detail_mode; then the same for what its gfx_built adds on.

1. Done: the record draw ours (render_units.c; `picture draw game | own | check`, on with unit_instancing). The
   record's values go to the walk (render_instance.c in_node with an in_rec) instead of onto the shared model: the
   transformations made there (in_local: PrepareTransforms' formula, the frames' blend of collect.c), the textures
   picked there (in_tex), the part turns by the game's cosine table without the engine's calls. Left to the game's draw:
   a record with something on it (gfx_built: a few), at first the objects walls.c bends onto the ground (bl_noted - 37 %
   of the records in the test: resources and ambient objects, drawn by the display DLL). `picture draw check`
   compares every record's parts with the game's draw's (model, material, texture, pose, indices, place): 1.25 million
   records, none differ, the places to the bit. The records' draw 5.1 ms a frame by the game's, 4.9 by ours.
2. Done: the bent objects kept (render_units.c ub_get): an object's frame bent once by walls.c's own code (bl_bend_at
   into a copy), kept by model, frame and place while the map is the same, and drawn instanced like the rest (the walk's
   in_pose va); walls.c's draw hooks bend nothing for such a record. Only while a game runs and for a frame's own (the
   editor's ground changes; bl_bend bends no blend). Compared: 286 000 bent records' kept copies against one bent anew,
   none stale; 742 copies in the test. The records' draw 5.6 ms a frame by the game's, 4.1 by ours, the units' 8.1 and
   6.6 (the same run, the two alternating; the machine shared with other games).
   A debris' copy is draped since 2026-12-16 (render_drape.c): its triangles cut along the drawn ground's edges - the
   tiles' sides and their diagonals - and every corner put at the ground's height, kept with the copy and made again
   with it (a debris is a few triangles over up to 4 x 4 tiles: with its corners alone on the ground a slope or a
   levelled edge covered most of it). An earthquake's strip of cracks the same way at each draw (dr_strip, at the
   device: the game fits its corners, a tile apart, every frame). The pipe's `picture draw` counts both.
   The bend goes by the ground as it is drawn (map.c ground_drawn: the tile's triangle, as the engine's GetMeshZ) since
   2026-12-16, and the fills' kept heights (collect_ground.c) last until the ground changes: kept for the whole game,
   with the bend by the four corners' mix, a mine beside a levelled site floated, sank in or wasn't bent at all.
   A card turned to the camera (a plant: unit_type faces_camera) is kept by its place, not its turn, and bent again in
   place as the camera turns, its kept record likewise (2026-12-18): kept by the turn every step left a copy of each
   plant in sight, 578 427 on a Titanic map, until the process' 4 GB were full and Present failed for good. The copies
   hold at most 384 MB (UB_BYTES); `picture draw` tells how much they do.
3. Done (2026-11-11, the player: "keep b in mind as a task after"): the trees' record draw ours (render_units.c ut_draw,
   with the records': draw_tree EE 0x50AE59 / AoC 0x515674 set the opacity, the texture, the frames, the sway as the
   fraction, the size and the place into its caller's turn on the shared model, then PrepareTransforms and Draw - here an
   in_rec), and the comparison takes the device's states and the material's colour too (ud_states, a hash of all but
   the world, the material and the texture bound - the part's own texture is compared): 1 019 861 records and trees, none
   differ. The parts were cheaper besides: the minute line's time in the draws by the cycle counter (rd_cyc; two
   QueryPerformanceCounter a part, about 55 ns each, of 11 000 parts a frame), the shadows' classification keeps the
   view x projection while they stay (g_rd_vgen), the flying pieces' blend reads the frame's time. Units only, zoomed
   out, paused: the units' draw 6.0-6.4 ms a frame before, 4.5-5.0 now (the records 3.6-3.8 to 2.6-2.9, the trees 1.45
   to 1.05-1.15); 6.0-6.9 with the game's record and tree draw in the same build. Next: the view test and the detail
   (GetPixelSize) by our own code.
4. Done (2026-11-12, the player: "could checking trees (and units) by the 32x32 chunks be a good idea? ... build
   meshes from trees and buildings and update them on changes"): the trees kept (render_units.c kt_draw; the pipe:
   `picture kept on | off`). Measured first over the player's 7-player save (zoomed out, 33 ms frames as in their game):
   a frame draws 10 800 trees (one part each, 5.0 ms), 3 050 units (7 400 parts, 3.05), 1 740 buildings (3 250, 1.23),
   1 275 gaia objects (2 375, 1.98); the units' update 6-7 ms, the lists to the GPU 3.5. A tree's parts are taken once
   from the walk at sways 0 and 1 (alike, or not kept) - model, material, texture, place of every material - and kept by
   its graphics, animation, model, frames, size and the trees' turn with its place; each frame chooses the detail as the
   walk (in_lod: GetPixelSize - every tree there has several) and hands the parts to in_part. Kept in the order first
   drawn, each with the one drawn after it as the guess (99.6 % found so; a 27 MB table by hash alone cost more than it
   saved). Compared (`picture draw check`, the trees through the kept draw): 1.55 million records and trees, none differ
   - with the mipmaps' bias left out of the states' hash: the DLL's SetTexture sets it by the texture, and the noted
   side, which binds none, carried the record before's into its second part (2 360 of 1.9 million over that save; the
   part's texture is compared). The trees 4.9-5.1 ms a frame to 4.0, the frame 34-35 to 33-34.
   Fixed the same day (the player: "tress flicker in and out in frames"; gone with `picture kept off` in their game):
   the kept draw skipped the DLL's Draw, and with it what Draw does before the walk - its lock (DX7Rasterizer +0x38)
   and Set3DMode, which sets the camera's view and projection when they are stale (after its 2D drawing, the camera
   moved). Kept trees drawn first in the units' object took the frame before's camera or the 2D one. Now kt_draw takes
   the lock and the 3D mode as Draw does. Art of Conquest's check with the camera moved between spots had shown it: 71
   trees of 1.5 million differed in the view and projection; 0 of 1.55 million after.
   The records kept (2026-11-12, the player: "continue with the buildings"; render_units.c kr_find, kr_parts, in the
   same table): what stands still - a building's record, a remembered one's, a bent object's (mines, bushes: walls.c
   bends them onto the ground) - kept by its graphics, animation, model, frames and fraction, size and transformation,
   taken once by the walk at its own fraction, its bent copy's vertices with it. Not kept: blended between two frames
   (an animation moving on: an entry each frame), turned parts, a gate, a tint on its model (written into the shared
   models the walk reads), a building site (a wall's skirt is part of its model from its load since 2026-11-19: walls.c
   PART OF THE MESH). Measured first on the save (udtime9: the walk's records by kind): a building a frame costs its
   view test 0.07 us (5 350 tests for 1 740: on each of its tiles), its fill 0.55 us, its draw 0.73 us; a gaia object
   0.15, 0.39 and 1.6 us - the bent copy's lookup at every draw (ub_get, 3 % of the render thread). After: gaia 2.05 ms a
   frame to 1.28, the buildings 1.27 to 1.26 - their draw is the parts' own (in_part, about 0.25 us a part) and the
   states a record sets; the record loop 6.8 to 6.1 ms. Checked: `picture draw check` 2.32 million on the save and 3.57
   million on perf41's fogged random map, none differ - it compares no bent object's parts (the game's side goes to the
   DLL), so those by pictures: a stone mine on that map, kept on and off, paused, the same to the pixel.
   The trees' own list (render_units.c g_tl, collect.c tl_tree; the pipe: `picture trees on | off`): measured after the
   kept draw, a tree still cost the walk of the units' update its test (uc_drawn: a physical model made and the view
   asked - 134 ns, with every model let through anyway while the shadows' casters off the screen are collected) and its
   fill (212 ns: the record, two of the game's sort maps, its graphics' user), and the game's tree loop (EEROUnits
   draw_trees, EE 0x50B235, AoC 0x515A50) its lights and blending: 1.5 + 2.3 + about 1 ms a frame for the save's 10 800.
   A tree the list can take - every model let through (its rows widened: its test its tile's sight and its size), the
   mod's walk, test, opacity and fill, the kept and the mod's tree draw, no free camera; of one tile, whole, not
   selected nor with its bar shown - gets its record there, filled as the game's (uc_fill_tree's mode 2: the picker's and
   the ambient sounds' entries, no sort map - the shadows' render object draws only blobs from its map, which the dynamic
   shadows drop - and no user of its graphics: the list holds one of each, given back at the next walk and the scene's
   release). One tree stays in the game's list, the anchor: right after the game's loop draws it, under the states it
   set for a whole tree, the list is drawn in the sort map's order (key, then the walk's) by ut_record. Trees the player
   remembers under fog (the doppelgangers, 2026-11-12: collect.c tl_dopp, uc_fill_dopp_tree's mode 2 - no view test: it
   passes every model while the list is made) are listed too. The game's loop lights a tree by its record's flag
   (+0x38: EE 0x50B2A9, AoC 0x515AC4), a remembered one with the fogged lights (all halved: EE 0x504D17, AoC 0x50FB74),
   so they have an anchor of their own - the walk's first, in the game's list - and are drawn after it, the others after
   the normal one. Checked on perf41's random map (Continental huge, seed 6) with the watching player's see-all off
   (the map explored, fogged out of sight; 95% of the listed trees remembered ones): the check 3.16 million in the 2017
   update and 1.55 million in Art of Conquest, none differ - it compares a tree's two draws under the same lights, so
   the lights by pictures: paused, off and on, the fogged forests alike, at the closest zoom too; the picker's list the
   same (2922 and 1578 entries). Zoomed out over 2600 trees the units' draw 2.8 to 2.45 ms. Checked before: `picture draw check` with the list's
   trees compared too, 1.56 million records and trees in the 2017 update and 1.55 million in Art of Conquest, none
   differ; the picker's list the same with the list off and on (15 807 entries, their units in the same order); two
   shots paused, off and on, differ only inside the forests, by the sway between them. The save's frame 37-38 ms to
   32-34 with the list (timers in), the update 10.3-10.8 to 7.3-8.0, the units' draw 17.1-17.5 to 15.1-15.5.
5. Then no DX7 state per record (alpha, textures, materials straight into the batch entries) and the records sorted
   for long instanced draws; the 0x420 records, the circles and bars, the shadows' render object.

The larger part of the zoomed-out frame is the units' update, not their draw (the same test's render thread: the update
about 42 %, the units' draw about 25-30 %): the game's sort maps built and freed every frame (std::map nodes, 0x41DBDD,
0x4FCAA1), each record's seven vectors and label freed and made again (0x5064F0, 0x500DB2), the pick under the mouse
(0x50EC37) - heap work (ntdll 14 % of the thread) - beside the mod's own fill (uc_fill, uc_fill_tree) and the effects'
update. A draw from the mod's own collection, without the game's maps and records, takes that away too.

The sort maps built at once (collect_maps.c, 2026-11-11; `picture maps game | own | check`, own with the mod's walk):
the fills push their records into plain lists, and after the walk each list is sorted by its key (stably: the
multimap keeps equal keys in their order) and linked into the game's map as a balanced red-black tree of the game's own
node layout, so every reader (the draw's lists, the circles and bars 0x509E00 / 0x50AC6D, the ground shadows'
EEROGroundShadows::vf2 - the exe's only references to the maps besides the update and EEReleaseScene) reads them as
before. The maps' two clears (0x504E82 the objects' type, 0x504E96 the trees'; 12 calls, the update's and
scene_release's) are hooked: the nodes - the game's operator new's - are kept for the next update instead of deleted.
`picture maps check` keeps the game's inserts and compares each map's order with the sorted list: 2796 maps, none
differ. The units' update 5.25 ms a frame with the game's inserts, 4.4 with the built maps (the test, paused, only the
units drawn, the two alternating).

The ground's height kept (collect_ground.c, 2026-11-11): the fills asked the engine for the ground under every tree,
building and remembered object at every update (GETerrainMesh::GetMeshZ, about 5 % of the render thread); while a game
runs the ground doesn't change, so each point's answer is kept (the engine's to the bit), made anew with a new game
(game/world.c g_game_starts; the bent copies too) and not kept while none runs. Checked against the engine on every
hit: 95 % of the asks hit, none differ. Playing, the maps and the heights together save 1 - 1.3 ms of the update a frame.

The whole picture of a battle is another matter (measured 2026-11-11 with nothing skipped: the test's 3000 Minotaurs
spawned to fight, 40 s played): about 22 000 effects lie on the map afterwards - 9000 flying pieces (EEE3DParticle: the
wrecks a dying mech or machine throws), 9000 flames and smoke (EEE2DParticle), 3000 smoke plumes, all in the fifth
queue - and the water's render object, which draws them (EEROWater::vf2 EE 0x50E1F4, AoC 0x518AE9: the water's surface
by DrawWater, then the queue node by node, a node a texture with a batch of sprites flushed at its end), took 12-17 ms of
a 31-36 ms frame: the units 7-8, the update's read holds 5-9 (the effects' update 0.7 ms playing, 3 paused; the pick
under the mouse 0.25-0.8; acquire 0.5). The sprites are batched by the game (0.3 us each). A flying piece's draw (vf6 EE
0x4EB951, AoC 0x4F556B) sets eight of the device's states, its model's outer transformation (SetOrientationYPR of its
turn, its place), size (its kind's start to its end by its fade) and opacity, its first material's colour and texture,
PrepareTransforms, Draw, and puts the colour, the opacity and the fog back - 1.4 us a piece, the renderer preparing its
states anew each time. Sent through the instanced walk as it is, a piece cost the same.

The flying pieces' draw ours (render_effects.c, 2026-11-11, the player: "yes do A"; `picture pieces game | own | check`,
on with unit_instancing): EEROWater's draw is drawn by the mod the same way, and the pieces lie in long runs of one kind,
graphics, glow and model (7600 in 73 runs): a run's states are set once as the piece's draw sets them (spec
EEGraphicEffect, effects_lit, the rasterizer's set_ambient_color ... set_z_compare), each piece goes to the walk as an
in_rec (mat_tex: its materials' own textures), and the run ends - the model left as the game's draw leaves it - before
anything else of the queue draws and before a node's sprites are flushed. Left to the game's draw: a glowing piece (its
ambient faded by the fog over its place, per piece), a model of more parts or none. `picture pieces check` notes each
piece's parts by this draw (its run begun anew) and by the game's, through the walk, with the device's states and the
material's colour as a hash (render_units.c ud_states): 750 000 pieces in the 2017 update and 683 000 in Art of
Conquest, none differ, the places to the bit; a wreck field's pixels the same. The water's object 13-18 ms a frame by the
game's draw, 8-9 by ours; 25-30 fps against 32-36 (the test, paused, the two alternating three times).

## The interface's text without reading the picture back

2026-11-06 (the 8000-unit save ran at either about 3200 or about 1900 frames a minute, by game, whatever the build).
The minute's line now breaks the frame into its parts - `# render: a frame N ms: the render objects' draws, the
update's read holds, the lists to the GPU, Present, the rest; reads back from the GPU N a frame, N ms`. The slow games'
rest was 12-15 ms against 1, and they read the picture back from the graphics card 8 times a frame (6-9 ms in the
reads); the text log (pipe `textlog`): those games drew the epoch's name and the resource numbers with GDI every frame,
the fast ones never. In some games the interface redraws its bars every frame (why: below), and each text phase
(display_text.c's own text DC) locked the target twice, to load the tiles under its text and to store them: a read
back that waits for the card to finish the frame so far, so the card's time and the frame's added up.

Why some games redraw (2026-11-07): every frame EEGraphics (0x4FED2D) calls UIManager::RedrawAll unless the
rasterizer says the screen keeps its back buffer (GetDirtyRectangleSupport: a byte of the display DLL's screen object,
+0x71). DX7Rasterizer::ActivateTheScreen sets it - yes but for two old cards -, DX7TnLRasterizer's own (the T&L DLL,
EE's and AoC's alike) never does, and the screen object comes from operator new: the byte was the heap's left-over.
Found with the exe's calls of RedrawAll hooked (a slow game: 2486 a minute, all from there; the fast ones none) and the
byte read in running games (00 in the slow one, 03 in the fast one - a value no code writes). [patches]
interface_redraw (display.c dirty_rects_loaded): the T&L rasterizer's vtable slot of it answers yes, as DX7Rasterizer
does for any other card. Three pairs of games with it: the byte 00 in three of the six, all at 56-58 fps and 0.05 text
phases a frame; the resource bar's population count, shot 10 s apart, redrawn clean. The pipe's picture now reports
the frames, text phases and reads back so far (two replies a few seconds apart: the rates).

The T&L rasterizer always (2026-11-07, the player: "the game defaults to non T&L and most won't know"). The video
options offer Direct3D Hardware (the game's default: its DLL transformed and lit the vertices on the CPU) and Direct3D
Hardware TnL (the card did). The own renderer's vertex shader does it either way; what is left between them is each
DLL's own code, and the renderer's work is made for the T&L DLL (the units' animation on the card hooks only its
copies). So while the own renderer draws, the display's start (0x5392E9, AoC 0x5444D0) takes the T&L rasterizer: its
one comparison of a rasterizer's name with the setting's (spec game.settings_rasterizer_name, through the exe's import
of UString's operator==) answers by the candidate's DLL, and the setting takes its name (display.c hook_ustr_eq). With
the setting on Direct3D Hardware: EE and AoC log the T&L rasterizer taken, the 8000 save's units blended on the card
(16 110 draws a frame), the picture as before. A wrapper's games keep the player's choice.

Now (picture text on | off, the pipe; on): on the own renderer's target nothing is locked. Each tile the text touches
starts black in the text DC's DIB and white in a second one, each text output is drawn on both (the second DC given
the first's font, colours, alignment, origin, position and clipping), and at the phase's end the box of its tiles goes
to the renderer (render.c rd_text_layer): one texture with both, drawn onto the target with a second pixel shader
output as the target's factor - GDI's text over a background x is b + x * (w - b), for any colour, fill and smoothing
that blends linearly. Measured in one game redrawing its bars every frame (paused, the mouse placed on the resource bar
by vmouse, shot, resumed): 33.4 ms a frame with the locks (8 reads, 9.0 ms), 23.3 without (no reads) - the frames of
a game that doesn't redraw them took 17-19 ms (a rest of 0.4 ms), so the redrawing still costs about 5 ms of the
game's own. Picture: the two bars, paused, against the locks' - at most 1 apart, at 578 and 137 of their pixels (the
text's smoothed edges).

## The debug overlay

2026-10-28 (the player: what the renderer could do - the AI's plans on the map). `[display] overlay = routes,danger`
(or `all`; the pipe: `overlay <layer>` turns that one on or off, the others as they are; `overlay <a,b>` those alone, `overlay off` none) draws the AI's own data into the map's view: base/overlay.c keeps the
shapes (lines, circles, runs of tiles, in tiles; per layer and key, replaced when their producer draws again or
dropped after a time to live in game time) - the AI may use base/ only, not engine/ -, engine/render_overlay.c draws
them once a frame where the game turns from the map to the interface (its first draw without the depth test after a
draw with the map's camera, else at EndScene): with that camera (the world matrix places objects in tiles, one view
and projection serve the whole map), lines and circles as ribbons on the ground (tile heights bilinear, 0.06 above),
depth tested and not written (hills, buildings and trees hide them), blended, under the interface. Layers: `routes`
(attack.c route_overlay: each attack subgroup's route in its player's colour, red rings at waypoints in reach of known
defences, a ring at the goal; 3 game minutes) and `danger` (attack.c danger_overlay: each AI's danger map, a faint fill
where enemies reach, stronger where its fight is lost, the zones' edges strong - a fill alone tinted half the map;
every 5 game seconds), `fronts` (fronts.c) and `ai` (ai/ai_overlay.c, 2026-11-13 - the player: "mostly for when
zoomed far out, draw symbols for the ais towns and armies, draw line to where they are moving, a few stats as text":
each AI's base, force, other armies and towns, each second) and `territories` (game/territory.c, 2026-11-13: the map
split into territories - the borders on land white, on water blue, each one's middle with its number, tiles, border,
coast and mines, the held ones faintly in their holder's colour; every 5 game seconds). The screen's shapes (`overlay_mark`, `overlay_arrow`,
`overlay_text`) have a place on the map but their size in pixels: projected with the same camera, drawn after the
map's shapes without the depth test (over everything of the map); the text from a font atlas made once with GDI
(Tahoma bold 20 px, the code page's 256 characters), each line on a dark plate, edged in black. Shapes under an anchor (`overlay_anchor`: a unit's serial, an army's number) glide between their producer's updates (render_overlay.c ro_glide: from the place drawn to the new one at the speed that arrives as the next update comes; the anchor's text and arrows with it). A layer off costs its producer one test. A new layer: its name a bool field of `overlay_fields` in
`dll_cs/settings/display.cs` (rows.h's `OVERLAY_FIELDS` is made of it) (the setting is a FLAGS row since caa7ea7: a name not there is a mistake in the ini), `overlay_layer("name")` once,
`overlay_on(layer)` before the work, `overlay_begin(layer, key, now, ttl)` ... `overlay_line / overlay_circle /
overlay_tiles` ... `overlay_end()`.

Readable on big maps (2026-12-08, the player of a gigantic map with six AIs: "the ai overlay is still a mess, espacialy
on larger maps its lost of noise and lines all across the map" - seen in a test game: every territory's lines of every AI
and the territories' own at its middle, at the screen's size at any zoom, three and four deep; most of the lines the
borders between territories nobody holds). Three things, base/overlay.c DETAIL BY ZOOM:
- A shape says from which zoom on it is drawn and how much its text matters: `overlay_level(detail, pri)` before the
  shapes it is for (`OVD_ALWAYS`, `OVD_MID`, `OVD_NEAR`; `OVP_LOW` .. `OVP_TOP`; overlay_begin starts with OVD_ALWAYS,
  OVP_NORMAL - the layers that say nothing are drawn as before). The renderer measures the screen's pixels a tile where
  the camera looks at the ground (render_overlay.c ro_scale: 8 and more everything, 3.5 and more OVD_MID, under it
  OVD_ALWAYS alone; a level left only 8% past its bound) and draws what the zoom allows (ro_shapes; the ground's picture
  too). Far out a line is at least 1.5 pixels wide and a dashed one whole. The pipe's `overlay` names the detail.
- No label over another (ro_labels): a label is the lines one producer wrote at one place; placed by weight, of one
  weight the nearer to the screen's middle first; one that would cover a placed one is left out whole. Labels of one
  place (several AIs' and the territories' own on one territory) are stacked by whole lines, 6 at most; one of
  OVP_HIGH or more moves 2 lines out of another's way.
- Less said: ai/ai_overlay.c BY ZOOM (no "0 warships, 0 enemy", "fish 0 food", "0 of 0 soldiers"; scouts, defences and
  sieges of fewer than 5, citizens, empty seas close up only; a push, a territory under attack or being lost at any
  zoom and first), game/territory.c ter_border BY ZOOM (a border between two holders at any zoom, inside a holder's land
  from the middle zoom on, between two territories nobody holds close up only and fainter; an unheld territory's facts
  close up only).

The setting's default is `auto` (2026-10-27, the player): the own renderer when the game folder has no ddraw.dll -
Windows' own DirectDraw crashes the game windowed (DX7HRTnLDisplay.dll+c7d8) - else the wrapper there; `wrapper` and
`own` choose either outright. With `own` a ddraw.dll in the folder is still loaded (the engine loads every DLL there,
the display DLLs import it) but never called; DDrawCompat hooks parts of Windows at its load, so keep it out then.

## The picture's sharpness

engine/render_fxaa.c, 2026-11-05 (the player: "start with them" - of the ideas after the shadows):
- Anisotropic filtering (`[display] anisotropy`, off, x2, x4, x8 or x16, default x16; the pipe: `picture aniso <n>`): the game's samplers
  with linear minifying and mip levels are anisotropic (rd3_mk_samp, the level in the sampler key's bits 20..24). The
  ground at the camera's slant kept its grass far into the picture instead of a blur.
- FXAA (`[display] antialias`, default on; the pipe: `picture aa on | off`, `picture edge <0..1>`): the simple form
  (Lottes's four diagonal neighbours), once a frame at the first of the interface's draws after the 3D scene's
  (rf_replay) - the scene's viewport copied into a texture and drawn back through the filter, the interface's text and
  panels drawn over it after. A pixel is an edge where its neighbours' luma range is at least half of the brightest's
  (picture edge 0.5): at 0.25 the grass texture's own grain counted, 42% of a patch of grass changed and it looked
  blurred; at 0.35 9%, at 0.5 0.1% - the wall's stair-stepped top edge still smoothed (24% of its pixels changed).
  Checked on "choke wolf" in the same paused frame, pixel counts by scripts and zoomed shots.

- The silhouettes fade with the distance behind the face they appear on (2026-11-10, the player: "is it possible to fade silluetes outt with distance to the face they apear on?"; `[display] silhouette_fade_start` 3, `silhouette_fade_end` 12 tiles; the pipe: `picture silfade <start> <end>`): per pixel, the unit's depth and the building's there turned back into distances along the view. The face is the one the pixel shows, so a unit just behind a large building is measured from its front.
- Cloaked units (2026-11-10, the player: "hidden unist have shadows, so the shadows give them away"): a cloakable unit below full opacity casts no shadow, is not mirrored in the water and has no silhouette behind a building; the fill tags its record (collect.c, SIL_CLOAKED), so this holds with the mod's own fill (`units_smooth`), as the silhouettes do.
- The interface and the filter (2026-11-09, the player: "the panel is blurry all the time ... it gets blured, builds up, and than resets again", "the lines of shift write into the interface and tay there"). EEROUserInterface's clear (0x50DF0D) sets the depth to 0 under the unit panel and the minimap (at 2560 x 1440: 0,1032 - 435,1302 and 2118,1032 - 2560,1302), so the 3D doesn't draw there and what was drawn stays; the scene's viewport holds those rectangles and the filter went over them every frame. A pixel of depth 0 is left alone now, in both forms of the filter. The filter runs after the list's last 3D batch; it used to look for the first batch that is no longer 3D, which the silhouettes' unbinding hid when no water followed them: on land no frame was filtered. What the 3D phase writes outside its viewport is put back after it (`rd3_bars`): the bars are only drawn when they change, and the lines of orders drawn in a frame during a step come with the interface's whole-screen viewport.

## Ambient occlusion

engine/render_ao.c, 2026-11-10 (`[display] ambient_occlusion`, default off until the player has seen it, `ambient_occlusion_radius` 60% = 0.6 tiles, `ambient_occlusion_strength` 100%; the pipe: `picture ao on | off | view` - view shows it alone -, `aoradius`, `aostrength`, and `picture ao` tells the passes and the last time on the graphics card): the picture darkened where things stand close, so that units and buildings stand on the ground instead of lying over it. Scalable Ambient Obscurance (McGuire's) from the scene's depth, full size, 12 samples on a spiral turned per pixel, blurred along both axes without crossing a jump of the depth, multiplied into the picture. A sample's weight is gone at the radius, so a soldier far in front of the slope behind him leaves no halo. The view's place comes from the depth by the projection of a batch of the units (`d = A + B / z`, the ground's view is another one), the radius in tiles. It runs after the last of the units' batches drawn in their place (rf_replay, before the silhouettes): all that writes the depth is there, and the water's surface, what is held back for after it, the silhouettes and the interface stay as they are; what was drawn before it and writes no depth (over land a selection ring, a health bar) is darkened with what lies under it. A pixel of depth 0 is the panels', of depth 1 nothing. The ground doesn't darken itself (the player, the same day: "is it possible to stop teh terrain from casiting ao on itself?"; the pipe's `picture aoself on` for the comparison): the depth buffer can't say who wrote a pixel, but the ground is drawn first, so the depth is copied after its last batch (`rd3_ao_ground`, only the map's own ground: Art of Conquest's space maps darken themselves as before), and a pixel and a sample that both still equal that copy, within 0.005 tiles, are ground on ground and skipped. A unit or a building still darkens the ground, and the ground the unit. A tolerance of 0.03 tiles took a wall's lowest pixels for ground, a bright line at its foot. Only a sample that would darken the pixel reads the copy: every sample reading it took the pass from 0.40 to 0.82 ms, this way 0.43. Checked headless on a copy of "choke wolf" (2560 x 1440, dynamic shadows; water look, reflections and soft edges on in part of it), the same paused frame off / on / alone: the bunkers' and tanks' feet, the wheat's rows, nothing on the water's surface, smoke or fire, the panels whole; the closest zoom (0.45) the ground without blotches; a frame during a 1.5 s step with a 3-tile pan. Close up the radius in pixels reaches its limit (a 15th of the picture's height) and is less than the radius in tiles: the weights go by the radius really sampled, or all the samples lie near the pixel at the full weight of the larger one (the player's close-up, the same day: the steps and the columns' feet black, "in horizontal view up close it way to intemce"; zoom 0 on the same save, old against new against none: an AA gun and the wheat nearly black, then close to none; the usual zoom unchanged). The pass takes 0.40 - 0.52 ms a frame on an RTX 3080 (a timestamp query; its cost is per pixel). Art of Conquest not run; nothing in it depends on the build.

## The ground's borders

render_ground.c `rgb_height`, 2026-11-10 (`[display] ground_blend`, default off until the player has seen it, `ground_blend_noise` 50%, `ground_blend_soft` 25%; the pipe: `picture gb on | off`, `gbnoise`, `gbsoft`, `gbscale`; the player: a height from the colours for the blending, normalized per texture): a layer of the ground fades between a quad's corners, a soft gradient along the tile grid. With this its high texels come first, its low ones last. A texture's height is its brightness a little blurred (twice three texels each way, wrapping) and ranked, the share of its texels darker than this one, so that at any fade that share of every texture shows, bright sand and dark rock alike; made on the CPU once per texture when a frame first wants it, an R8 texture with mip levels (44 textures in 11.5 ms on "choke wolf"). The shader mixes it with two octaves of noise over the map, because the textures repeat and their heights alone would follow the grid; `a = saturate((a (1 + soft) - (1 - h)) / soft)` keeps 0 at 0 and 1 at 1 whatever the height, so that neighbouring tiles still meet. The colour too goes by the texture (the player's desert, the same day: "the cliffs sorounded by yellow tinted dessert sand have that white border"): a point of the map has one cell, so one texture and one colour of the table; the desert's sand is nearly white and made yellow by that colour, and the colour between the points was the mix of a cliff's and the sand's, near white next to the cliff. The old fade hid it, a ragged border puts sand there. So each pass takes the colour of its own corners only (`o->w`, 1 where the corner's cell has the texture; the vertex shader's `gt`, the table's colour times that and that, and `gl`, the light and the fog of war as before; the pixel shader `gt.rgb / gt.a * gl`). Only with `ground_blend`: the game's look stays otherwise. Under the level (the vertex's height, a band of 0.005 below 0) both are the game's, the fade and the colour: the seabed's depth is painted in its colours, and a ragged border showed through the water as streaks (the player, the same day: "anything under 0 to fallback to the games blending"). A band of 0.05 above the level took the borders of island land too, which lies within hundredths of it. Each pass sees only its own texture and not the one it covers; comparing both would need all of them in one texture array. Only a layer's pixels in their fade pay for it (`gnd.x == 1`, the pixel shader's b3 and t13 are bound in `rg_replay`). Checked: "choke wolf" at the usual zoom and at 0.4, grass against rock and beach sand, no seams along the tiles, a frame during a step. Not measured: the frame's cost. Not run: snow, Art of Conquest, the editor.

## The cliffs' rock and frost

The player, 2026-12-19: "generate "procuderal" cliffs based on the games own look, getting a saturation map for color, a
brightness map, a overlay to apply for frost. and than a thried biome value for rock type" (`[display] cliff_rock`; the
pipe: `picture rock on | off | map | <a rock> | <a set>`, `picture frost map | <0..1>` - one rock, one frost for all -,
`picture weather map | <temperature>,<moisture> | <strength>`: one climate for all, or the weather weaker, 0 none).
- The game's six cliff textures are one 256 x 256 picture: Cliff_2 is Cliff_1 turned by 90 degrees; Cliff_11 / _12
  (CliffRock) the same through one colour matrix (0.4 of 255 left over); the Cliffwinters through another on 84% of their
  texels, ice painted on the rest. Cliff_1's colour goes by its brightness but for 4.9 of 255 (three colours between dark
  and light): so a rock is its middle colour, that ramp's steps into dark and light scaled to its brightness, a share of
  what the picture's colour differs from the ramp, and a second tone in soft patches (ochre in limestone, rust in basalt).
  The first ones had dark and light colours of their own, the light half as far off as the game's: "flater than the games
  own" (the player, the same day). Measured on one cliff, the spread of the brightness over its mean: the game's 0.19, the
  rocks' 0.20 to 0.25.
- The map's climate (engine/ground_climate.c): the generator's temperature before the height cools it, its moisture and a
  rock at a point every 4 tiles (8 past 528 tiles a side), in the map file's block as record CLIM. A map without
  the record has the game's cliffs.
- Sets of rocks (the player, the same day: "some rock types dont mix well, what do you think of limiting
  continets/islands to sets of rocks?"): ground_climate.c k_gc_set, three rocks each that lie on each other - canyon, pale,
  grey, alpine, volcanic. An island is one region, a continent one for every 4500 tiles, 8 at most; the borders keep to the
  lowlands (a way over mountains and cliffs counts an eighth), so a range and the cliffs at its feet are of one set. The
  region's mean climate draws its set, one that shares a rock with its neighbour's, the sets the map has already a little
  less likely (mapgen.c mg_climate_keep; the log's `# mapgen: climate and rock` line gives the sets' shares). The record
  holds a rock byte a point: a set and how far the region's layers are shifted, or one rock alone (the moons', and
  the maps of the first hours, which keep theirs).
- How a set lies (the player, the same evening: "maybe the layers should be a sometimes thing? also more varirety in
  height, including section where a layer fades out fully"): a region is plain (one rock of its set), partly layered (two:
  a cap, a foot or thin bands) or layered (all three), by shares of its set - canyon mostly layered, the grey ones mostly
  plain -, one the map has already a little less likely. In the rock byte beside the set (gc_form; a byte of that day's
  first maps reads as layered). `picture layers <0 layered | 1 plain | 2 partly><draw 0..7>`, then `picture rock <a set>`.
- The layers (render_3d.c `rock`, `rkl`): each starts at a height of its own, 3.4 height steps apart and up to 0.8 of that
  off by noise over 22 tiles, the highest that has started is seen: thick here, thin there, and where the next one starts
  under it, it has run out to a point. In quiet stretches of 40 tiles the third starts later still and the second goes on
  alone. The whole tilted and waved by noise, the edges going round the picture's stones; over the third layer the
  second and the third in turn. Thin lighter and darker bands lie in what water and wind laid down, none in granite and basalt.
- The weather on the rock (the player, the same evening: "in colod weather the rock is wet and icy, turning its a bit
  darker. in hot dry its dusty etc."; render_3d.c `rkw`, under the frost): by the temperature at the pixel's height and the
  record's moisture. Wet about freezing (meltwater; none in the deep cold, nor without rain) and in the hot rainy lands: up to
  a third darker and fuller in colour, a dark rock half of that, in streaks of noise over the map alone, which run down a steep
  face. Moss where it is rainy and not cold, in patches, in the cracks and on flatter ground. Dust where it is hot and
  dry: the sand's colour and the rock's own, on ledges and bright faces, hardly on the rest - a veil over all of it would
  look flat. None under water, none on the moons and at the points beside them; the alien planet's moisture is kept as 0, so it has dust only.
- engine/render_rock.c: the pictures read from the player's data.ssa at the first frame that needs them (50 ms), the
  ground's textures known for cliffs' pieces by their pixels (24 of a map's 88), whichever of the six sets a tile has drawn
  alike; the shader (render_3d.c `rock`) reads the grid between its points at a place shifted by noise. Frost by the
  temperature at the pixel's height, as the generator's ground is cooled (gc_cooling): the picture's alpha is the order its
  texels freeze in - the game's own ice first, then bright faces - spread evenly, so a frost of f covers the share f. At its
  lower end, from a little under freezing to a little over it, and down to the water, the patches shrink to nothing: the
  brightest faces were still frozen where f reached 0 and ended in a straight line along the height (the player,
  2026-12-20: "the cuttof for ice is very noticable").
  Its colour goes from blue ice to white snow by patches; over it lies the ice the game painted (the teal pools, the white
  icicles: what in Cliffwinter isn't Cliff_1's rock), and frozen rock turns a little bluer.
- Checked: the generator's maps unchanged (the log's lines the same, 152 and 440 tiles a side), a save and its load, a
  Continental map without a climate, Art of Conquest's planets and moons. With the sets: the 440 tiles map's lines the same
  again, the planets; the record written and read back in a program of its own (six map sizes, single rocks and sets); over
  eight huge maps all five sets come up, volcanic on about a tenth of the land. With the layers of changing thickness a frame of cliffs takes 0.5 to
  1.6 ms more of the graphics card than the game's cliffs (RTX 3080 with test games beside it; the ground 2.2 to 5.9 ms).
  The weather at its dearest, hot and wet with cliffs all over the screen: 0.0, 0.9 and 1.0 ms more.

## Shadows

The player, 2026-11-04: dynamic shadows, cast on the terrain only - the models are low-poly and shading on them
would show it (on everything since 2026-11-05, below). `[display] shadows = dynamic` (default `game`; the pipe: `shadows game | dynamic [strength]`, the reply
tells the last map's casters, ground batches, box, sun and shadow colour), engine/render_shadows.c:
- FXAA by the depth (`[display] antialias_depth`, default off; the pipe: `picture aadepth on | off`, `aajump`, `aacontrast`, `aasub`, 2026-11-09): the filter of Lottes's quality form (the edge followed to its two ends, what is thinner than a pixel blurred by half) with the threshold from the depth, as SMAA's predication does it. The scene's depth is copied at the filter. A flat surface's depth changes evenly across the screen at any slant, so what isn't even across a pixel against the distance there is an outline or a fold: there a luma range of 0.05 is an edge, elsewhere what the simple form wants (half of the brightest). The choke wolf copy at the usual zoom, pixels changed against no filter: brick 14.3% with the simple form, 4.5% with this, wheat 6.5% and 2.9%. A jump of 0.005 or 0.002 instead of 0.02 changed these hardly (tanks 4.1% to 4.8%): where something meets what it stands on the depth is continuous, and it stays the colour's to see. The water and what writes no depth (the soft edges) have only the colour.
- Each draw gets a role: the terrain's receive (not the sky drawn with it); in the units' render object the lit draws
  that don't lie flat cast (trees - alpha tested at 200 or more - without the tint below), the textured ones lying flat
  (decals: roads, craters) receive; in the game's shadows' render object (EEROGroundShadows) the blobs (depth not
  written) are not drawn, the farms' fields (depth written, alpha tested at 127) receive; the water's surface (its
  render object's draws in the ground's camera space) receives.
- Trees cast a card (rd3_shadow_card). The game's camera never turns, and its trees are curved cards made for it (the
  player, 2026-11-05: "there no real 3d shapes, they are curved billboards to sell the illusion better, but from the
  side or behind they break" - static objects' back faces are left out too). Each piece of a tree draw (its triangles
  joined by shared vertices: a crown, a card) is laid flat along the camera's view - its width across the screen and
  its height kept, the depth dropped - and stood up facing the sun about its own middle; made each draw from the
  vertices as the game animated them (the wind's wave), drawn into the map only (SH_AWAY), the tree itself drawn without
  casting (off the screen not at all: SH_GONE). A tree: alpha tested at 200 or more (palms' crowns 229, their trunks
  127 - the trunks cast as they are). The pipe: `shadows cards on | off`. Three tries came before, the same day, each
  turning the tree as a whole in the shadow pass: every vertex laid out across the sun's rays at its distance from the
  trunk (a palm's crown a solid blob), the model's x axis turned across them (the game doesn't turn trees - their world
  matrices are plain scales - and many cast narrow), the widest of 12 directions of the draw's vertices (flipped with
  the wave where two were nearly as wide, and a multi-tree object's crowns came off their trunks: turned about its
  origin). The alpha test of the shadow pass reads a tree's texture at most one mip level down: the map has about 60
  texels a tile, fewer than the texture over a crown, and at the level that fits a palm's fronds' alpha was averaged
  away - only the crown's dense middle passed 229, a smooth blob. Checked on "choke wolf" with trees spawned (firs,
  cedars, spruces, dead pines, maples, palms, the multi-palm 356), cards on and off in the same paused frame: palms cast
  their crowns, dead pines their sparse width instead of a line, the multi-palm's crowns beside their trunks.
  The instanced walk queues a run of trees' cards (render_instance.c in_card_queue) and draws them at the next part of
  another texture or at the units' render object's end - with the alpha test of that moment, a unit's (none), so a
  run's cards cast solid (the player, 2026-11-12: "the trees dont use the alphacutout anymore for shadows"; the trees'
  own list made a kind's trees one run, but the last run of the game's tree loop had it before as well). The queue
  keeps its trees' alpha test and is drawn with it, and a part whose alpha test differs ends it like another texture.
  Checked on the player's 7-player save paused, list on and off, the build before and after: the fronds back in the
  palms' shadows in both.
- Shadows on everything (the player, 2026-11-05: "how hard would it be to make the shadows affect everything"): the
  casters and the trees receive too, per pixel - the same 3x3 comparisons as the ground's, with a bias of 0.15 tiles
  against their own shape in the map. The vertex shader works out each vertex's colour without the lights' diffuse
  part (as much as the strength takes) and hands over its ratio to the lit colour; a shadow multiplies with that. A face
  turned from the sun has no diffuse part to lose, so it isn't darkened twice. A tree drawn while its card casts is
  SH_TREE: it receives its card's shadow as well, its far half shaded. The pipe: `shadows all on | off` (on). Checked
  on "choke wolf" (the sun at 30 and at 20 degrees, turned 150): towers shade the bunker and wall beside them, the
  gate's wall its own; units in a wall's shadow darker; trees shaded on their side away from the sun; no acne on the
  buildings' lit faces.
- One map a frame needs the frame's list whole (2026-11-05, the player on the 8000-unit save: "on the main mass of
  the archers the shadows repeatedly load in like scanlines"). The map is drawn from the list's casters before the list
  (rd3_shadow_frame), and an upload ring running full draws the list so far: over the archers (3 million vertices a
  frame) twice a frame, the ground in the first part with the casters recorded before the cut, the rows drawn after
  it without their shadows on the ground - a cut that moved every frame. A ring full inside a frame now grows (twice,
  up to 8 times its first 48 / 16 / 4 MB; the log's "upload ring full inside a frame"), and a ring starts over at the
  frame's end when less is left than the frame used. Checked there, 2560 x 1440: the vertices' ring 96 MB, the
  indices' 32 MB after one cut each, then the list drawn once a frame (before: 3.29 times, 2762 cuts a minute in the
  player's game), two shots a second apart with the same shadows over the mass.
  The start-over was itself a cut (2026-11-12, the player: "ao flickers for evrething"): a ring was marked full at the
  frame's end, and the next frame's first use of it found it full while the list held that frame's draws from the other
  rings - the ground's and the units' entries - so each start-over drew the frame in parts and grew the ring, to 384 MB
  in every game of the player's log, 16 - 31 frames a minute in their air test. A ring marked at the frame's end now
  starts over at its next use without the list drawn (RD3_RESTART: nothing the list draws from is in it). Over their
  7-player save: the rings full inside a frame 95 and 206 times a minute before, 1 and 0 after; none grew past its
  first size but the entries' (8 MB, once).
- The ground's shadow by the light it faces (2026-11-05). The game re-shades the terrain's vertices as the sun moves
  (measured with the pipe's `shadows hour <0..24>`, which sets the time of day as the daylight-hour effect does -
  EEWorld.set_time_of_day: the hillsides' light and dark sides swap between 10 and 15 o'clock, the ground's mean
  colour 135 at 7, 238 at noon, 100 at 18, bluish at night). The terrain's map from the sun (what the hills hide) kept
  the casters' shadows off the slopes it hid - from the shadows' sun, never lower than 25 degrees, while the evening's
  baked shading is the lower light's: a tower's shadow on a hill broke off on its far slope, lit in the picture (the
  player's shot). Now a shadow leaves a ground vertex the ambient part of the game's light as its normal faces it (the
  units' ambient and sun colour, as on level ground before): a slope turned away loses nothing, and the map isn't read
  (gone with the hills' shadows, below). Checked: "choke wolf" at 8 o'clock (the light 24 degrees), towers and trees
  spawned on the hill, the installed build and this one side by side: the long shadows run on over the far slope
  instead of breaking off.
- The hills' shadows (2026-11-05, shadow_hills). A map over the whole map of the height below which the hills hide the
  sun: each texel's ground (from the tile's corners: ground_corner, once a map), then one sweep from the sun's side,
  each texel the higher of its ground and the texel before it toward the sun lowered by the sun's slope over the step
  (that texel between two of the line before - interpolated, so a shadow's edge softens with its length). 4 texels a
  tile up to a 256-tile map, 2 up to 512, at most 1024 a side. Made again when the sun has turned by a third of a degree
  (the last two blended as it turns on, the casters' maps by 0.5 degrees as well: THE SUN IN STEPS),
  on a thread of its own (0.5 ms at 600 a side, 1.1 at 840; 10 ms in the frame before its loop was simplified) and
  uploaded with the next frame. The sun is the light's own height, not the casters' floor of 25 degrees: the map covers
  everything, no reach to keep short - and the ground's shading is the light's (the casters' floor left the hills of
  "choke wolf", gentler than 25 degrees, with hardly a shadow). Everything that receives compares its world height with
  it: in the shadow below it, full 0.75 tiles under it (0.25 before 2026-11-05 - the player: the ground cut level for
  a building site in a slope was a pit whose rim, a few tenths of a tile high, laid a full shadow over the site in the
  evening light; now such a rim gives under half, a hill's deep shadow stays full, its edge a wider soft band), a bias
  of 0.05; the darker of it and the casters' shadow - the ground, decals, water, and with shadows all on the units,
  buildings and trees (a tower's foot in a hill's shadow, its top in the sun). The terrain's second depth map is gone.
  The pipe: `shadows hills on | off`, `shadows hillsoft <tiles>`; the reply tells the map's size and its last making. Checked: "choke wolf" at 8 and 17 o'clock (the light 24 and 12 degrees), hills off
  and on in the same paused frame: at 17 the hill's eastern side and the plain behind it in shadow, a tower and the
  trees standing there darkened with it; a 210-tile random map (840 texels) made in 1.1 ms.
- Casters off the screen (the player, 2026-11-05: with the day's cycle a low sun casts long shadows, and they dropped
  out as soon as the building's or unit's bounds left the screen - his AoC shot: towers' shadows of 3-4 tiles). The
  game culls twice: its units' render object collects the objects on the terrain mesh's visible tile rows that pass
  GEPhysicalModel::Intersects against the view (EEROUnits.draw: GetNumVisibleTileRows / GetVisibleTileRow, five
  Intersects calls - spec engine_display), and the display DLLs draw a model only where
  GERasterizer::IsPerspectiveModelVisible / IsOrthographicModelVisible pass (DX7Rasterizer::DrawModelHierarchy, their
  imports from the engine; the second flag they write is the D3D clipping state). The mod widens the collection's rows
  toward the sun by the longest shadow (the tallest caster's height - measured each map, at least 2 tiles - over the
  sun's slope, at most 24 tiles; tiles the map hasn't got left out: the game's tile test would read them), as rows of
  their own after the game's, on which every object passes Intersects; the display DLLs' test passes every model in
  the units' render object. A draw wholly off the screen (its box's corners all beyond one side) is SH_AWAY: drawn into
  the casters' map only, not in the frame. Only with the draw list moved (draw_limit over 512). The sun for the shadows
  is never lower than 25 degrees (the pipe: `shadows sun <degrees>`; the shadows' colour keeps the light's true height):
  shorter evening shadows, and a shorter reach. For looking at it without the day's cycle the pipe sets the sun's
  height and turns its direction (`shadows height <deg>`, `shadows turn <deg>`), and `shadows reach on | off`.
  Checked 2026-11-05 on "choke wolf" (sun at 15 degrees, 60,88 - 64,92): the towers beyond the left edge cast their
  long shadows over the fields with the reach on, none with it off; the collection 271 -> 413 objects at 56,84, about
  200 casting draws off the screen; the frame's units part 1.14 ms with the reach off, 1.38 on (a
  minute each, paused, the sun at 15 degrees: the longest reach).
  A caster on a hill casts farther by its height over the ground its shadow falls on (the player's shot, 2026-11-05:
  a tower on a hill, its shadow gone with it off the screen - the reach was the tallest caster on level ground). Since
  then the reach is as far as a caster as tall as the tallest, on the highest ground of the blocks that far toward the
  sun, casts onto the lowest ground of the screen's rows (the ground's highest and lowest in blocks of 8 tiles, made
  with the hills' map once a map; each half tile of the sweep checks the blocks the swept rows cross). The whole map's
  height range instead put every hilly map at 24 tiles. Checked: "choke wolf" at 17 o'clock (casters' sun 25 degrees),
  a tower on the hill at 64,86, the camera at 74,100 (the tower off the screen): its shadow across the slope, which
  the build before didn't draw (reach 6.6 -> 21 tiles, 167 -> 475 casting draws off the screen, the units part 2.52 ->
  3.25 ms); on level ground at 40,60 no change (1.54 / 1.60 ms).
  The game's own rows kept their test against the view: an object there whose box had just left the picture lost its
  shadow at the screen's edge (the player, 2026-11-05: "the unit and building shadow still vanishes the second their
  exact bounding leave the image"). While the rows are widened every object on all of them passes now. "choke wolf" at
  17 o'clock: casting draws off the screen 558 -> 669 at 74,100 and 18 -> 117 at 40,60, the units part 3.44 -> 3.95
  and 2.23 -> 2.54 ms (two games side by side - they drifted apart, so no picture of the same edge).
- Dusk and dawn (2026-11-05, shadow_dusk). With the pipe's `shadows hour` stepped through the day: the light sets
  at about 17:45 (12 degrees at 17, 6 at 17:30), the mod took no light under 3 degrees - the shadows stayed, from the
  last sun's direction - and at about 20 the light is the moon's, 24 degrees high from the other side (44 at 22, the
  shadows as dark as at 16), the shadows turning at once. Now a shadow's share is a smooth step from none with the light
  2 degrees over the horizon to all at 12, a light under 3 degrees counts as 0, and the share moves there within
  1.5 s; a light turned by more than 20 degrees at once starts it from 0. Checked: hours 12 to 8 the next morning on
  "choke wolf": 1.00 down to 17, 0.36 at 17:30, 0 at 18 and 19, back to 1 with the moon at 20.
  By moonlight (19 o'clock to 6 - the game's light bluish, 0.49 0.49 0.90 at 22; the sun's warm, full red) a shadow
  takes 75% (the player: "moon should probably be a bit softer 75% maybe"; the pipe: `shadows moon <0..1>`); the hour
  is the world's time of day (spec EEWorld.daytime, +0xB74 in both builds). At 22 a shadow's colour 0.73 instead of
  0.64, the day's unchanged.
- Under the water a shadow fades out with the depth (the player, 2026-11-05: none under water, ideally fading): gone
  0.8 under the level (the pipe: `shadows fade <depth>`). The level is the water's vertices' mean height each frame (in
  the world through the units' camera); measured on "choke wolf": the water at 0.00, the deepest seabed at -0.84 (rprobe
  logs each draw's view translation and its heights in the world now) - a fade to -2 the player asked about would leave
  60% of a shadow on the deepest seabed. The water is drawn half see-through (vertex alpha 0x80): a shadow on deep water
  is half of one on land, on the shallows by the beach nearly all. Both the seabed under it and the surface took the
  shadow, the shallows twice: too strong (the player, 2026-11-05). The surface takes half of one since (it shows the
  sky's light too; the pipe: `shadows water <0..1>`).
- The frame is recorded (above, "the frame recorded"): before its list is drawn, its casters are drawn from the sun
  into a 4096x4096 depth map fitted to their box, its ground into a second one (what the hills hide from the sun) -
  this frame's, from the batches where they lie in the upload buffers (no copies). The terrain, the decals and the
  fields then receive in the main pixel shader (3x3 comparisons; a layer of the terrain blends SRCALPHA/INVSRCALPHA, so
  each layer times the shadow is the ground times it).
  The map is fitted across the sun's rays to no more than the view (2026-11-12, view_bounds): a caster and the
  ground it darkens lie on one ray, one texel of the map, so only what the screen shows needs to be in it - the
  screen's corners, widened by a quarter (frames during a step have the eye moved), down to the planes of the ground's
  lowest under the game's rows and the casters' highest. The casters' box alone was all of the game's rows, which reach
  well past the screen and where every object casts: about 100 tiles square in the middle of the player's map at their
  zoom, 30 by 35 at its top edge, where the rows end with the map - the middle's shadows three times as coarse (the
  player: "the shadows are heigher qualithy at the top of the map than in the middle/bottom"). On their save after: 48
  by 36 tiles in the middle, 36 by 24 at the edge; the helicopters' shadows show their rotors, the shadows of those
  above the screen's top edge still there. The pipe's `shadows` tells the map's size.
- The cascades (2026-12-06, the player: "the shadows and also territory effect lose noticable in qualithy when zooming
  in to the horizontal far view"; render_shadows.c THE CASCADES, the pipe: `shadows cascades on | off`): with the camera
  low over the ground a tile under the eye fills hundreds of the screen's pixels, and the one map over the whole view
  gave it 60 texels - a tree's shading by its neighbours broke into square blotches. Two near maps (2048 texels a side,
  side by side in one texture: shader model 4.0 compares no texture array's texels) cover the view from the eye out to
  a third and two thirds of its depth (between the even and the even-by-ratio split), each fitted across the sun's rays
  as the main map is, its depth the main map's - a pixel finds its place in a near map from its main map's u and v,
  scaled and moved (render_3d.c `shlook`: the finest map that holds it, faded into the next over the band at its edge).
  A near map no finer than the next by 1.5 isn't drawn: looking down from the usual zoom or farther (2.2: 92 tiles
  across, 44 texels a tile) the main map alone is drawn, as before. The older sun step's map (THE SUN IN STEPS) has
  near maps of its own. Measured on Continental seed 5, paused, the same frame both ways: at zoom 0.6 a near map 16
  tiles wide, 128 texels a tile (the main map 64); at 0.3 11 tiles, 186. The overlay's pictures of the ground are cut
  the same way, by distance from the eye (render_ground.c THE OVERLAY'S LEVELS, `picture ovlevels [1..6]`): up to six
  2048-pixel squares, each out to twice the last's distance, at a power of two pixels a tile (128 at most), the last
  the whole view - so a line keeps its sharpness from one camera step to the next, where the one near picture of before
  (the near half by ratio, 128 pixels a tile, against the whole one's 32) went four times coarser at its edge.
- The ground's vertices are the game's own transform into the camera's space (its view only swaps y and z - measured:
  ground vertex (-0.7, 31.2, -6.8) with the camera at tile 73,86), so their place in the world needs the camera the
  units are drawn with - later in the frame, known when the list is drawn: the terrain's constants get the map's
  matrix through it then (rd3_shadow_vc).
- What came before (2026-11-04, the same day): the frame drawn as the game sent it, the ground darkened at the units'
  first draw with a copy of its batches into a depth of its own, the frame multiplied by a picture of the shadow, the
  panels' depth clears copied into it, the map a frame behind. Each fix a guess at the game's order, and the player's
  shots found the next: the panel turned black where a selected building's info sat, the fields vanished (the game's
  shadows' render object was skipped whole - it draws the fields too). With the frame recorded all of it is gone.
- A unit (not a tree) standing in a shadow: its sun light scaled by the map at its origin (four texels), counting only
  what is nearer the sun than its own size - its own body must not shade it. Off since 2026-11-05 (the player: "it
  mostly comes off as bugged flicker" - a unit darkening and brightening as it moves through shadows; the pipe's
  `shadows tint on` brings it back).
- The player's shots of the first version, 2026-11-04, and what came of them: (1) shadows on ground the hills hide from
  the sun - the terrain's map: where it hides a point the casters' shadow is left out (the hill's shading is the
  game's, baked into the ground; no hill shadows of their own); (2) black over the info panel (the multiply above);
  buildings drawn see-through (no depth written) were left out of the casters - wrong: the game draws a building
  see-through while units stand behind it, and its shadow came and went with that (the player's shot, 2026-11-05:
  "they should always see the real building"); now every lit draw that doesn't lie flat casts, see-through or not
  (the see-through ones: material alpha 0.35 or 0.60, alpha tested at 7 or 127); (3) no shadows at some camera spots
  - the sun had been taken from the trees' light, nearly overhead (0.01, 0.11, -0.99), which some other objects are lit
  by too: a light that steep is no sun.
- The shadow's colour: the units' ambient light over ambient + sun on level ground, 80% of the way (strength 0.8).
- Checked 2026-11-04 on "choke wolf" (WWI) and a Continental game at 8 min (epoch 4): towers, bunkers, AA guns,
  vehicles, biplanes (on the hillside), the town centre, giraffes' legs and trees cast their shapes; recorded, the fields
  are drawn and tanks' shadows lie on them, the info panel is clean, a building under construction see-through over the
  shadowed ground. The frame's units part 1.35 ms (running at speed 1; the copying version 2.57, the game's shadows
  1.6-1.8). The water: ships' shadows on its surface, fading on the deep seabed (shots at 73,86 with fade 0.8, without
  fading and with the game's shadows). Open: the player's verdict; the units' tint not checked in a picture yet.

What the game draws (the pipe's `rprobe`: the next frame's draws logged one by one with their render object, states,
light, material, texture, world matrix and their vertices' extent and flatness; `rprobe skip <parts>` leaves render
objects out of the picture). Probed 2026-11-04 in a Continental game at 8 min (epoch 4) and on the player's save
"choke wolf" (WWI, 153 min, five camera spots, 4744 draws):
- The game's shadows (EEROGroundShadows) are a blob a unit: one quad lying on the ground, a soft dark texture of
  16x16 to 256x256 per kind of object (18 textures in the WWI view: 628 draws of one 16x16 - the soldiers -, every tree
  the same 32x32), scaled to the object, turned with it, unlit (light off, ambient white), blended, depth tested and not
  written. Faint: in the WWI view they are hardly seen beside the units.
- The terrain is drawn unlit (LIGHTING 0): its shading - the hillsides' - is baked into the vertex colours. A shadow
  there multiplies the colour.
- The units' light: one directional, dir (0.08, 0.75, -0.65) (z is up: about 40 degrees above the horizon), white,
  ambient 0xff657899. Trees (alpha test 229, no culling) are lit by another, nearly overhead: (0.01, 0.11, -0.99) - the
  sun for the shadows is the units' light.
- No upright flat sprites: of 2882 unit draws 2429 are solid meshes; the flat ones lie on the ground (decals - 277
  unlit 128x128, 56 untextured, a few lit) - those must not cast. 3 nearly flat upright draws of 56 vertices (a
  0.12 x 0.04 x 0.06 part scaled 2x). Buildings under construction are drawn translucent (alpha test 7).

## The fog's start (2026-11-12)

`[camera] fog_start` (share of the fog's end, default 0% = the game's; the pipe's `picture fog <0..0.95>`; the player: "add a fog start distance, with long render distances propper fogging becomes desiarble"). The game's linear distance fog is a band of 8 tiles before its end, whatever the view distance; render_frame.c already moves its end to the frame's far depth (rf_depth_vc). rf_fog_start puts the start at that share of the end, never later than the game's own: a share because the end grows as the camera goes out (zoomed far out with the player's ini: the near ground 34 from the eye, the far depth 162), so the haze keeps its shape at every zoom. Every world draw passes it (rf_shift), the mirrored picture too; the water's fog under the level is the same fog (fog_at). Checked headless with the player's ini, zoomed far out and paused: at 50% hardly a change in that view (all of it nearer than 81), at 30% the far half hazy. Seen then: the large dark pieces beyond the map's edge take the fog in steps, one shade each - the fog is worked out at the vertices (range fog, a distance) and their triangles are large; per-pixel fog would smooth that.

## The water (2026-11-08)

`[display] water_look` and `water_reflections` (dll/engine/render_water.c, the pipe's `water`; both need dynamic shadows, the first the hills too).
The game draws the surface at one alpha over the seabed, and paints the depth into the seabed's vertices (turquoise shallows, dark deeps): that colour is the look, so it stays.
- By the depth: the hills' map holds the ground (its ceiling less its second number), so the surface's shader knows the depth under a pixel. The surface is thinner in the shallows and thins out to nothing over the last 0.05 at the shore; the seabed's texture goes toward its last mip level with the depth.
- Tried and dropped: the surface thicker with the depth (the sea went one flat blue with more white caps); the ground darkened at the waterline by its height (land on an island map lies within hundredths of the level: whole tiles went dark).
- Reflections: the units, buildings and trees on the screen drawn again mirrored about the level into a picture of half the size before the list, the surface takes 35% of it (moved by its ripples), none at the shore and all from 0.4 of depth on. Tree cards (SH_CARD) are left out: they are stand-ins for the shadow. What lies off the screen is in it too (2026-11-10, the player: "the culling loses reflections taht are just out of screen"): mirrored, an object beyond the top of the screen comes down onto it. Such objects were in the list already, for the shadows (SH_AWAY, a tree's SH_GONE: the collection's rows and the tests of the view passed, `shr_hook_rows`), only this pass left them out; the pipe's `water away off` for the comparison. The ground from the map is mirrored too (what the list holds of it; what lies under the level is left out, like anything else).
- The caustics on units too (2026-11-11, the player: "next making casutics work on units again"): moved to the seabed's draw they had left what stands in the water. Their constants are every draw's now (rd3_pcb cau, cat: strength, scale, the wind's way, their clock - render_water.c rw_caustics_pc; the ground's own constants back to 76 floats), one shader function (render_3d.c `caus`) for the seabed (light added) and for the casters' pixels under the level - a ship's hull, a wading unit - whose lit colour is made brighter on the lines (times 1 + the light), faded in over their first 0.075 tiles (a hull lies hardly deeper: with the seabed's fade, to 0.45, the ships got none).
- A ship's wake under the surface (2026-11-11, the player: "the wave circle behind ships is suposed to render under the water surface, not over it"): the rings are a see-through decal of the units' pass (SH_DECAL, 6 indices a ring - found by logging the see-through batches while ships moved: 132, 138, 144 indices), split by height like the other see-through batches, and lying at the level they were all "not under" (the split 0.05 below the level, for a move's circle) - drawn after the surface. A decal of the units' pass splits 0.1 higher (render_frame.c rf_water_split, wsp.z; render_water.c rd3_water_high): the rings come before the surface, which covers them as it covers the seabed.
- The seabed's wobble can be switched off (2026-11-10, `[display] seabed_wobble`, default on as the game draws it; the player: "add an option to disable the terrain wobble underwater that tries to fake refraction"): the ground deeper than -0.5 moves by sin(x y + phase) times the rasterizer's seabed strength (`TransformToCamera`, render_3d.c's `ground`); off, render_ground.c hands the ground's draw a strength of 0. The surface's own movement stays.
- The water by the game time (2026-11-10, `[display] water_game_time`, default off; the player: "water surface and caustics should probably respect game time?", "add it as an option"): the game moves its water by the real time, paused or not - the wobble (the exe's ground update 0x503A7F hands TransformToCamera the `TMGetTime` gone) and the animation's frames (`UpdateWaterAnimation`, `TMGetTime`); paused, with the game's own ground and water drawn (`picture ground off`), 37% of the water's pixels changed in 2 s. With the setting render_ground.c advances the wobble's phase (and so the caustics) by the game time - the real time at the rate the steps measure (collect_copy.c `g_cp_rate`), none while paused, else the game's speed setting - and draws water group j with the texture of group j + ours - the game's frame counter (`of_mesh_water_frame`): the groups hold the animation's frames in turn, so that shows frame ours + j, ours counted in the game's ms a frame (`of_mesh_water_frame_ms`). The game's own animation goes on underneath, unchanged.
- The water's frames blended (2026-11-13, the player: "the reflection disortion moves for half a second than stops", "it abselutly moves, but only every second for half a second" - "yes, blend the games water texture"; the pipe: `water blend on | off`): the animation is a few textures shown in turn, at speed 0.25 by the game time each a second, and the water and the reflections it wobbles jumped at each switch. A group's next frame is the next group's texture now, so each water draw also gets that one (render_frame.c `rf_cmd.gwn`, the shader's t14) and the shader blends them by how far the frame is through (render_ground.c `rg_water_blend`: by the water's own time with `water_game_time`, else by the real time since the game's counter changed). Recorded on the coast at speed 0.25 with the player's ini, a ship's reflection and open water, 120 frames each: blend off a change of 0.1 a frame and 4 - 7 at each switch, on at most 0.6.
- The overlay on the ground (2026-11-13, the player: "right now our overlay lines all fail when the terrain isnt level, could the be projected on the terrain (and waterline) ?"; the pipe: `overlay ground on | off`): the overlay's shapes on the map - lines, circles, rings, tiles - were ribbons whose corners took the ground's height from the tiles' centres, bilinear, the water at 0: on a slope they sank into the ground or floated over it, and at the shore they missed the moving surface. Now they are drawn from above, once a frame before the list's first ground batch, into a picture of the ground's visible chunks (render_overlay.c `ro_ground_map`; 4096 pixels across, 32 a tile at most), and the ground's and the water's pixels lay it over their colour by their own vertices' place on the map (render_3d.c `gom`, `gov`; render_ground.c fills the region and the constants) - on every slope and on the water's surface, under the buildings and units. The ground under the water's level takes none: a line there is the surface's. The screen's shapes (marks, arrows, text) as before. Checked headless on Continental seed 5 with all the layers on, paused, the same frame both ways: the territories' and the danger map's fills whole over the hills where the ribbons had left bare patches, the borders on the slopes.
- The water still (2026-11-13, the player: "please add a command that completly disables the waters vertex movement and texture animation"; the pipe: `water still on | off`): the surface's vertices at the level (the wobble's strength 0 in the water's constants and in the level the shadows take from them) and each water group drawn with one frame of the animation, group j frame j (render_ground.c `rg_water_frame`), not blended. The caustics, the refraction and the reflections' ripples go on.
- The water's side at the map's edge (2026-11-29, the player: "what do you think on conecting the surface and the floor tiles with a quad, it would be fully transparent and untextured, just appling the water shader"; the pipe: `water wall on | off`): from a low camera in front of the map's edge the seabed between the surface's edge and its own lay under no surface - a pale band, clear as on land. A face along each edge tile of water from the surface's edge down to the seabed's (render_ground.c THE WATER'S SIDE AT THE MAP'S EDGE, built with the black round the map), drawn in the water's step alone, culled to its outside (render_water.c `rw_wall`): what lies behind it fogged and tinted by the way through the water, no refraction (down a standing face it came out as noise), not the surface's own layer. Its bottom corners keep their height and move as the seabed (bit 25 of the vertex's entry, the seabed's wobble in the water's constants: grl.w). Checked in the editor's Age of AI map at a low zoom: a 2-tile-deep edge deep blue, a shallow one the tinted seabed close behind; from inside the map no change.
- The camera under the water (2026-11-29, the player: "there is atleast one campaign mission with an underwater cutscene, for that it be nice if a water plane is put before the camera when its below the waterline"; the pipe: `water under on | off`, `water under <depth> [pitch]` - a test: the eye that deep under the level, its sight turned to 0.15 rad under level or to the pitch given (over 0 up at the surface), `water under 0` back): with the eye under the level the surface's step is left out (from below it would fog what lies above the water), and at the 3D scene's end, before the smoothing (render_frame.c `rf_scene_done`), the picture is fogged as a plane before the camera would fog it (render_water.c `rw_under`, render_3d.c `wund`): each pixel by the way its line of sight runs under the level from the eye - all of it to what lies under the water, up to where it rises out to what lies above -, the place behind it from the depth through the inverse of the map ground's view x projection, tinted by its depth as behind the surface. Checked in the editor with the test eye half a tile under the level in a 2-tile-deep channel: the seabed near by tinted, the slopes fading into the deep blue, a rock fogged by its distance, the land above faint at the top. The campaign's cutscene itself not found yet. From under the level (2026-11-30, the player's free camera turned up at fish: "the unit stats get blacked out", "fish have that black square under them"): the pass leaves a pixel of depth 0 alone - the unit's panel and the minimap, kept from frame to frame, went teal and then black under its tint at every frame -; and a unit's flat part lying face up (a few vertices at one height, their normals up) isn't drawn while the eye is below it (render_3d.c `rd3_face_up_below`, in both the game's draws and the instanced ones): every fish has a 1.6-tile quad 0.62 under the level on its texture, depth written (rprobe), never seen from above, a black square over the fish from below - with the water look off as well. Checked headless (Continental seed 5, fish, sharks and U-boats, the test eye 1.2 under, pitched 0.05 and 0.2 up): the squares gone, the view from above unchanged.
- Caustics (2026-11-10, the player: "could our water throw casutics? (a cheap version)"; `[display] water_caustics`, default 60%, the pipe's `water caustics <0..2>`; their size and pace `water_caustics_size`, `water_caustics_speed` (factors, 100% as before), 2026-11-11 - the pace a clock of their own, `gcc.x` of the ground's constants, at 100% the wobble's half pace as before): the light the surface's waves focus onto the seabed, drawn by the ground's pixel shader on the ground under the level at its own place (the player: "instead of bothering the water shader, should this maybe be part of the terrain renderer? blur and fogging come than for free later"): the water's step fogs it by the way through the water as it fogs the seabed, the shadows on the seabed darken it, and whatever the step does to the seabed later (refraction, blur) does it to the caustics too. The surface covers about half of the seabed (its vertices at alpha 128, the water look's 0.75 to 1 over that), and what the surface drew before showed at that same share - so the same strength. Hulls under the water no longer catch it. The pattern ("to uniform", "in realithy they move in one direction, not random cells"): eight waves within 0.66 of a radian of the wind's way (render_water.c RW_CAUSTICS_WIND, along the map's x: along the screen's axes the lines read as streaks), each as curved as the others and as fast as deep water's waves of its length - all run downwind. A ray of sunlight moves by the depth times the slope where it enters; `cwl` finds the place it entered by three steps back and takes the inverse of how much the rays round it are squeezed (the determinant): a line where they fold. The light moved, not added - over the mean on the lines, under it in the cells; red bent a little less than blue. The depth sets the focus: soft at the waterline, sharp from half a tile down, never past 0.35 (the steps miss beyond: blots); less the deeper (exp of -0.8 the depth). None at the waterline, by the shallower of the ground's own depth and the hills' map's - the surface thins out by the hills' map, and by its own depth alone a line lay on sand the surface no longer covered (a white streak on the beach). Gone where a line is thinner than a pixel. Prototyped in numpy against the rays themselves counted on the seabed, and as the tilted camera sees the pattern. Cost: 32 sines and cosines and a hills' map read a pixel of the seabed (not in the mirrored picture). Tried: drawn by the surface - first of the point straight below it ("very obvius that they are projected from the water surface" in a low view), then of the point behind it from the water step's copy of the depth; on the seabed at first, by the cells (the surface seemed to hide it; why is not known - drawn as now it shows); contour lines of two noises (loose wavy lines); a net of moving cells bent by a sine, then bent and broken by noise ("too uniform"); a second, smaller net over the first (cracked glass); only the light over the mean (a few long folds, no web).
- The caustics on objects ([display] water_caustics_objects, 2026-11-12, default 400% since the player saw it (first 200%: "with *4 its finally visible"); the pipe's `water objects <0..8>`; the player: "the caustics intensithy on objects arent a setting yet right? i think they need 200% for a start"): what stands in the water takes the light times this over the seabed's (render_3d.c, `cat.w`). Why it takes that much: the seabed has the light added (its colour plus the light times the pattern), an object has its own colour scaled by it (a grey hull at 0.35 gets a third); a hull lies 0.02 - 0.1 tiles under the level, where the waves have hardly focused the light (the pattern's focus by the depth: about a fifth of the seabed's at 0.05), and its light fades in over the first 0.075 tiles - together about a tenth of the seabed's.
- The waves' bending (2026-11-12, the player: "can we do refraction for underwater and diortion for the surface reflections?"; `[display] water_refraction`, `water_reflection_ripples`, both 50% by the player's choice after trying them (first 100%); the pipe's `water refract <0..4>`, `water ripples <0..4>`): one sea - the surface's slope is the caustics' waves' (render_3d.c `wslope`: `cwg` turned back to the map's axes), so the light on the seabed and its bending run together. A move on the map becomes one on the screen by how the map's place changes from pixel to pixel (`wpix`: the inverse of ddx, ddy of the world point; no more than 48 pixels, for the surface seen edge on). The refraction is the water's step (`wfog`) reading its copy of the picture aside - only where what it reads there lies behind the surface too (a hull or the shore in front stays put), none at the shore and all where the line of sight runs a quarter tile through the water -, at 100% 0.06 tiles at a middling slope (render_water.c RW_REFRACT, RW_SLOPE 0.5); it needs the step (`water_opaque_depth` over 0). The reflections read the mirrored picture aside by the same slope, 0.06 tiles (RW_RIPPLES); the water texture's own wobble (`water wobble`) stays under it. Checked headless with the player's ini, paused by the coast with three ships: at 100% seaweed and fish bend gently and the mirrored funnels stay recognisable but wavy; at 0.1 and 0.2 tiles (the first tries) the reflections broke into swirls; at 300% the shore smears.
- The fog: what lies under the level takes the fog of the place its line of sight enters the water (the game's own again toward the fog's end). Tried first: no fog of its own under the level and a surface more opaque in the fog - a hard line at the water's far end and orange streaks on beaches, where ground under the level has no surface over it.
- The way through: `[display] water_opaque_depth` (default 20, the editor's height numbers: a height over half a height step, 0.204 tiles), a step over the picture. Before the surface's first batch of a list the target and its depth (D32_FLOAT, whole subresources: a depth buffer can't be copied in part) are copied, and each batch of the surface is drawn once more first, unblended, without writing depth: its pixel is the copy's colour toward the deepest of the map's underwater colours (the last of the mesh's water colour set) by the way from the surface to what lies behind it - the two depths' ratio along the line of sight, `d = A + B / z`, A from the list's matrix (`rw_depth`), B falls out - wholly at that way, and wholly where nothing was drawn behind it (depth 1: the edge of the world, past the game's draw distance). The colour is multiplied by the surface's vertices (the light, and black at what isn't explored) and takes the surface's fog. The surface goes over it as ever. Tried first, each face under the water fading by itself: the table by depth made things stand out (the player: one colour), and a light of its own from the vertices flickered at the edge of what is explored. What is see-through and writes no depth (a move's green circle on the seabed, smoke) leaves nothing in the depth the step reads, so those batches of the units' pass are drawn after the list's last water batch (`rd3_water_late`; the pipe's `water late off` for the comparison). `[display] water_fog_color` (#RRGGBB, a colour setting - ageofai_config.exe's colour button and picker; the pipe's `water color <red green blue>`) puts a colour of its own in place of the map's deepest; none, the map's.
- In front of the surface or behind it (2026-11-10, the player: "the confirmation cicles are drawn behind the water surface, as do the healthbasr of selected units, and on smoke etc, id like them to draw behind the water surface when they are under it"). The surface writes no depth, so the order of the draws alone decided: a move's circle (the ground's pass, at the level) and the health bars (the units' pass, in pixels) came before it and lay under it, smoke (the water's own pass, after the mesh) lay over it from wherever it started. While the water's step runs (`rd3_water_last`; the pipe's `water late off`: the game's order), rf_replay draws the whole surface's step first, then what is see-through and writes no depth in the part under the level (more than 0.05 below it, per pixel: `wsp` in the shader, its own constant buffer b5), then the surface, then the part above it. What the 3D passes draw in pixels (health bars, the lines of orders) comes after the surface and the water's effects. The circles on the ground (a move's, the selected units') are drawn at depth 0 by the viewport's depth range and rely on what comes later to cover them: drawn after the buildings a move's circle lay over the building in front of it, so over the land they stay in their place (the hills' map says which pixel is over the water).
