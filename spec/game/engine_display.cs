unsafe struct ee_draw_state
{
    [offset(0x1C), found(c)]
    void* device;
}

[c_type("ee_font")]
unsafe struct GEFont
{
    [offset(0x18), found(c)]
    block hfont;

    [offset(0x24), found(c)]
    void* bitmap;

    /// a line's height (pixels): an edit box's and a label's lines are this far apart (UIEditBox::DrawTextA,
    /// UITextLabel::DrawTextA)
    [offset(0x2C), found(c)]
    int32 height;
}

[c_type("ee_input_mouse")]
unsafe struct ISMouse
{
    [offset(0x4), found(c)]
    uint8 suspended;

    [offset(0x18), found(c)]
    block buttons;

    /// the buttons' counters as the frame before (Refresh copies +0x18 here first; RecomputeCurrentButtonState sets both
    /// alike): a press is a counter odd now and different here
    [offset(0x1C), found(c)]
    block buttons_before;

    /// set by Refresh when the device's buffer held input this frame (cleared first): with a button changed or a
    /// movement delta it makes GetShouldUpdate true - the UI's forms take the mouse's place only then
    /// (UIManager::UpdateMouse, unless a control holds the mouse)
    [offset(0x5C), found(c)]
    uint8 had_input;

    [offset(0x44), found(c)]
    void** device;
}

/// DX7HRTnLDisplay.dll's (DX7HRDisplay.dll's without T&L) implementation of Low-Level Engine's GERasterizer: everything
/// the game draws goes through it (game.rasterizer). Its 82 virtual functions are exported by name in both builds, in
/// the same slots (scripts/re/dll_vtable.py) - those of a frame below, the exported name in each one's comment
[c_type("ee_rasterizer")]
unsafe struct DX7Rasterizer
{
    [offset(0x20), found(c)]
    ee_screen_state** screen_states;

    /// its lock (a TSCriticalSection*): Draw(GEModel *, K, M, bool) holds it around Set3DMode and DrawModelHierarchy
    /// (both display DLLs of both builds: mov ecx, [esi+0x38]; call TSCriticalSection::Enter)
    [offset(0x38), found(c)]
    void* lock;

    [offset(0x6C), found(c)]
    ee_draw_state** dstates;

    // VIRTUAL FUNCTIONS (screen: the screen's index, game.screen)

    /// BeginScene(GESurface *, K): the frame's start, into the screen's back surface (RTSGraphics.frame); 0 = drawn
    [slot(4)]
    extern int32 begin_scene(DX7Surface* target, uint32 screen);

    /// Clear(GEColor const &, GERectangle const &, K)
    [slot(6)]
    extern int32 clear(void* color, void* rect, uint32 screen);

    /// ClearZBuffer(M, GERectangle const &, K): the depth buffer in rect to depth (the render objects' clear slot)
    [slot(7)]
    extern int32 clear_z(float32 depth, void* rect, uint32 screen);

    /// CreatePolygonArray(K): count triangles (the engine's model loading: GERasterizer::sActiveRasterizer's)
    [slot(10)]
    extern DX7PolygonArray* create_polygon_array(uint32 count);

    /// CreateVertexArray(K, K): type 0 a DX7StandardVertexArray, 1 a DX7StdColorVertexArray; count vertices
    [slot(11)]
    extern DX7StandardVertexArray* create_vertex_array(uint32 type, uint32 count);

    /// Draw(GEPolygonArray &, K, GEVertexArray &, K, GETexture *, K, bool): one array of polygons, the units' and the
    /// effects' (DrawModelHierarchy's for each of a model's parts)
    [slot(13)]
    extern int32 draw_polygons(void* polygons, uint32 p2, void* vertices, uint32 p4, void* texture, uint32 screen, int8 p7);

    /// Draw(GETerrainMesh &, K, bool): the map's ground
    [slot(14)]
    extern int32 draw_terrain(void* mesh, uint32 screen, int8 p3);

    /// Draw(GEText *, GERectangle const &, GESurface *): a text clipped to the rectangle - UIForm::DrawClippedText's;
    /// by its font's glyph textures when the font has them (GEFont.bitmap: a form without gdi_text), else GDI on the
    /// surface (GetDC, TextOut)
    [slot(15)]
    extern int32 draw_text_clipped(GEText* text, void* rect, void* surface);

    /// Draw(GEText *, GESurface *)
    [slot(16)]
    extern int32 draw_text(GEText* text, void* surface);

    /// Draw(GERhombus *, K): a filled quad - 4 pre-transformed vertices, DrawIndexedPrimitiveVB (the interface's
    /// backgrounds, a control's own)
    [slot(17)]
    extern int32 draw_rhombus(GERhombus* r, uint32 screen);

    /// Draw(GEPoint *, K, K)
    [slot(18)]
    extern int32 draw_points(void* points, uint32 count, uint32 screen);

    /// Draw(GELine *, K, K): count lines (GERasterizer::Draw(GELine *, K) passes 1)
    [slot(20)]
    extern int32 draw_lines(GELine* lines, uint32 count, uint32 screen);

    /// Draw(GEBitmap *, K): a picture, a textured quad
    [slot(21)]
    extern int32 draw_bitmap(GEBitmap* b, uint32 screen);

    /// GetDirtyRectangleSupport(K): the interface may draw only its dirty rectangles
    [slot(33)]
    extern char8 get_dirty_rectangle_support(uint32 screen);

    /// GetTextureManager(K): the screen's textures (Low-Level Engine's GERasterizer, not virtual)
    [export("Low-Level Engine.dll", "?GetTextureManager@GERasterizer@@QBEPAVGETextureManager@@K@Z")]
    extern GETextureManager* get_texture_manager(uint32 screen);

    /// Draw(GEModel *, K, M, bool): a model with its children (DrawModelHierarchy)
    [slot(19)]
    extern int32 draw_model(void* model, uint32 screen, float32 p3, int8 p4);

    /// DrawSky(GEModel *, K, M, bool)
    [slot(24)]
    extern int32 draw_sky(void* model, uint32 screen, float32 p3, int8 p4);

    /// DrawWater(GETerrainMesh &, K, bool)
    [slot(27)]
    extern int32 draw_water(void* mesh, uint32 screen, int8 p3);

    /// EndScene(K)
    [slot(28)]
    extern int32 end_scene(uint32 screen);

    /// SetAlphaTestingRefValue(M, K): RTSGraphics.draw_objects sets 0 before the render objects draw
    [slot(39)]
    extern void set_alpha_ref(float32 value, uint32 screen);

    /// SetAmbientColor(GEColor const &, K): the ambient light's colour (3 floats; the device's ambient state is it times
    /// the ambient intensity)
    [slot(40)]
    extern void set_ambient_color(float32* colour, uint32 screen);

    /// SetBlending(K, K, K): the source's and the destination's factor (the effects': 4, 5 - by the source's alpha;
    /// 1, 1 - added)
    [slot(43)]
    extern void set_blending(uint32 source, uint32 destination, uint32 screen);

    /// SetCulling(K): which faces are left out (the effects' draw: 0)
    [slot(45)]
    extern void set_culling(uint32 mode);

    /// SetFog(K, K): the fog's use (GERasterizer::GetFog reads it back: the flying pieces' draw puts it back so)
    [slot(51)]
    extern void set_fog(uint32 fog, uint32 screen);

    /// SetShadingColorSource(K, K) (the effects' draw: 1; a flying piece's: 0)
    [slot(59)]
    extern void set_shading_color_source(uint32 source, uint32 screen);

    /// SetViewport(GEViewport const &, K): the camera the next draws use
    [slot(62)]
    extern void set_viewport(void* viewport, uint32 screen);

    /// SetZBuffer(K, K): the depth's use - the units' record draw sets 3 (tested and written) for an opaque record, 2
    /// (tested) for one seen through
    [slot(64)]
    extern void set_z_buffer(uint32 mode, uint32 screen);

    /// SetZCompare(K, K): the depth test's comparison (the effects' draw: 2)
    [slot(65)]
    extern void set_z_compare(uint32 mode, uint32 screen);

    /// ShowScene(K): the back surface onto the screen (the mod's windowed present hooks its exported function)
    [slot(66)]
    extern int32 show_scene(uint32 screen);

    /// DrawModelHierarchy(GEModel *, K, M, bool), protected: a model's parts, each through draw_polygons
    [slot(75)]
    extern int32 draw_model_hierarchy(void* model, uint32 screen, float32 p3, int8 p4);
}

/// the graphics thread's object: it draws a screen's frames through the rasterizer, each by its render objects. Its
/// thread (0x50FE16) takes a message (message), then - unless frames are held (+0x56) or it is ending (+0x59) - the
/// mouse's update (engine_display.call_frame_mouse) and frame(1, 1), then Sleep(1) (engine_display.call_frame_sleep)
[c_type("ee_graphics")]
[vtable((ee)0x0082C4BC, (aoc)0x00841C50)]
unsafe struct RTSGraphics
{
    /// the rasterizer it draws with
    [offset(0x8), found(c)]
    DX7Rasterizer* rasterizer;

    /// its screen's index, passed to every rasterizer call
    [offset(0xC), found(c)]
    uint32 screen;

    /// its render objects (a vector from +0x14), drawn in its order (message 0x404 adds one: engine_display's
    /// render objects, created by the game's start 0x5377B4 ..., added by 0x504DAF)
    [offset(0x18), found(c)]
    RTSRenderObject** objects_begin;

    /// the end of its render objects
    [offset(0x1C), found(c)]
    RTSRenderObject** objects_end;

    /// the screen's back surface (its screen state's +0x2B0): begin_scene's target
    [offset(0x34), found(c)]
    DX7Surface* back;

    /// a movie playing (GEMovie *, message 0x40C): frame shows it instead of drawing
    [offset(0x44), found(c)]
    void* movie;

    /// frames held (message 0x402 sets, 0x403 clears; the thread loop draws none meanwhile)
    [offset(0x56), found(c)]
    uint8 held;

    /// the thread ends (message 0x401)
    [offset(0x59), found(c)]
    uint8 ending;

    // VIRTUAL FUNCTIONS

    /// a message from TSThread::Receive: 0x401 end, 0x402 / 0x403 hold / release the frames, 0x404 add a render object
    /// (p), 0x407 another rasterizer (p) and screen (b), 0x40C play a movie, 0x40D stop it ...
    [slot(2), address((ee)0x0050FF22, (aoc)0x0051A4E1)]
    extern void message(uint32 msg, void* p, uint32 b);

    /// every render object's update (slot 0), before the frame
    [slot(3), address((ee)0x0050FDF0, (aoc)0x0051A3AF)]
    extern void update_objects();

    /// a frame: update_objects, clear_objects, the rasterizer's begin_scene; drawn (0): draw_objects, end_scene,
    /// finish_objects; then with extras 0x510C6E, 0x51078A, 0x510BC2 and 0x5108EE (not looked at), with show the
    /// rasterizer's show_scene. A movie playing is drawn instead. The thread loop calls it with (1, 1)
    [slot(4), address((ee)0x0051015D, (aoc)0x0051A71C)]
    extern void frame(int8 extras, int8 show);

    /// every render object's clear (slot 1)
    [slot(5), address((ee)0x0051033C, (aoc)0x0051A8FB)]
    extern void clear_objects();

    /// the rasterizer's alpha test reference to 0, then every render object's draw (slot 2) - inside the scene
    [slot(6), address((ee)0x00510363, (aoc)0x0051A922)]
    extern void draw_objects();

    /// every render object's finish (slot 3), after end_scene
    [slot(7), address((ee)0x0051039E, (aoc)0x0051A95D)]
    extern void finish_objects();
}

/// the game's graphics (RTTI, the object the graphics thread draws with): RTSGraphics with the world's lock
[@base(typeof(RTSGraphics)), vtable((ee)0x0082C264, (aoc)0x008412C0)]
unsafe struct EEGraphics
{
    /// the render objects' update under the world's read lock (with the interface's critical section; another mode
    /// +0x70 takes the write lock): the frame's only read of the world under it - draw_objects draws from what the
    /// update left. Before it the UI manager's form, its own call (0x823804) unless the rasterizer's +0x84 says so
    [address((ee)0x004FED2D, (aoc)0x00509840), overrides(typeof(RTSGraphics))]
    [vtable_site("graphics_update")]
    extern void update_objects();

    /// vf9, a screenshot (vf8 calls it with the file's name made; vf8 from message 0x505), shot -> its size first: -1
    /// the screen (F9), else the whole map that wide (the keys: Shift+F9 1024, Ctrl+F9 4096; EEUserInterface.screenshot).
    /// The map's in pieces of the screen's size through the orthographic view (camera_fixed set), the camera set to
    /// zoom 1 first and in by 0.1 until a piece is no wider than the screen - each piece's ground region the frustum's
    /// at that zoom (camera_eye_far's distance, camera_far's depth), then the camera as it was
    [slot(9), address((ee)0x004FF1C1, (aoc)0x00509CD4)]
    [vtable_site("graphics_screenshot")]
    extern void screenshot(int32* shot);
}

/// a part of the picture RTSGraphics draws each frame, in four steps: update before the scene, clear (the depth
/// buffer where it needs), draw inside the scene, finish after it. Its own slots are pure (0x683712); a step a class
/// has nothing for is the empty function 0x5248D4
[size(4), c_type("ee_render_object")]
[vtable((ee)0x0082C334, (aoc)0x00841390)]
unsafe struct RTSRenderObject
{
    // VIRTUAL FUNCTIONS

    /// before the frame (RTSGraphics.update_objects)
    [slot(0)]
    extern void update();

    /// before the scene: depth buffer clears (RTSGraphics.clear_objects)
    [slot(1)]
    extern void clear();

    /// its part of the picture, inside the scene (RTSGraphics.draw_objects)
    [slot(2)]
    extern void draw();

    /// after the scene (RTSGraphics.finish_objects)
    [slot(3)]
    extern void finish();
}

/// the map's ground (engine_display.ro_terrain): update 0x506FB9, draw
[@base(typeof(RTSRenderObject)), size(8), c_type("ee_ro_terrain")]
[vtable((ee)0x0082C3C4, (aoc)0x00841B7C)]
unsafe struct EEROTerrain
{
    // VIRTUAL FUNCTIONS

    /// the ground's update: the camera's matrices, the terrain mesh's patches and fog for it - the visible region the
    /// units' draw walks with them
    [address((ee)0x00506FB9, (aoc)0x00512638), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_terrain_update")]
    extern void update();

    /// the ground's draw (the rasterizer's draw_terrain, the grid, the highlight)
    [address((ee)0x00508390, (aoc)0x005131A4), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_terrain_draw")]
    extern void draw();
}

/// the units' shadows on the ground (engine_display.ro_shadows)
[@base(typeof(RTSRenderObject)), size(4), c_type("ee_ro_shadows")]
[vtable((ee)0x0082C398, (aoc)0x008413F0)]
unsafe struct EEROGroundShadows
{
    // VIRTUAL FUNCTIONS

    /// the shadows' update (the units' shadows from the world's units)
    [address((ee)0x00506840, (aoc)0x00511DE7), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_shadows_update")]
    extern void update();

    [address((ee)0x00506AD8, (aoc)0x0051207F), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_shadows_draw")]
    extern void draw();
}

/// the units, buildings, trees and their effects (engine_display.ro_units): draw walks the objects in sight, finish
/// (0x50DC3A) the draw list's records (hooks.draw_old - the mod's larger list)
[@base(typeof(RTSRenderObject)), size(4), c_type("ee_ro_units")]
[vtable((ee)0x0082C42C, (aoc)0x00841BBC)]
unsafe struct EEROUnits
{
    // FUNCTIONS (the update's - the collection, 0x503B83 - for each object it meets on the visible tiles; the AoC
    // decompilation's names)

    /// IsUnitDrawn: whether the collection draws the object - its model against the view (calls_units_view), and not
    /// met on another tile before (met: a set of the update's own)
    [address((ee)0x005008B8, (aoc)0x0050B3B3)]
    extern uint8 drawn(EEUnit* u, ee_unit_vis* tile, void* met);

    /// GetUnitOpacity: the object's opacity into *opacity (its record's: +0xFC, a tree's +0x24); whether it is drawn
    /// see-through - the sort map it goes into (engine_display.sort_maps)
    [address((ee)0x005044D7, (aoc)0x0050F412)]
    extern uint8 opacity(EEUnit* u, float32* opacity);

    /// FillObject: a tree's record (hooks.draw_small_old, 0x3C each) into the sort map; info: the update's
    /// (walk_info)
    [address((ee)0x00501DFF, (aoc)0x0050CBA3)]
    extern void fill_object(EEUnit* u, void* record, void* sort_map, void* info);

    /// FillDoppelgangerUnit: a building as the player remembers it under the fog (the tile's doppelgangers) - its
    /// records from record on, counted in *count up to room (the list's: the operand drawlist.c moves), the tile x, y
    [address((ee)0x005035AD, (aoc)0x0050E3C8)]
    extern void fill_doppelganger(EEDoppelganger* d, void* record, uint32* count, void* sort_map, uint32 room, int32 x, int32 y, void* info);

    /// FillDoppelgangerObject: the same for a remembered tree (the trees' list and room)
    [address((ee)0x00502224, (aoc)0x0050CFBC)]
    extern void fill_doppelganger_object(EEDoppelganger* d, void* record, uint32* count, void* sort_map, uint32 room, int32 x, int32 y, void* info);

    /// the ground's update (the AoC decompilation's Fn10E8D1: the visible region of the ground for the camera, its
    /// light, the camera's transformation) as the units' update calls it at its start - collect.c leaves it out of an
    /// update run during a step (the region stays the last one's, as the ground's own update is skipped then)
    [address((ee)0x00503A7F, (aoc)0x0050E8D1)]
    [call_site("units_ground_pass", (ee)0x00503C4F, (aoc)0x0050EB8A)]
    extern void ground_pass();

    /// FillGhostRecords: after the walk, a record (ghost_records' element) for each placement ghost (ghost_units),
    /// when they changed (ghosts_changed), inside their lock (ghost_lock) - collect.c's hook of its call
    [address((ee)0x00501C29, (aoc)0x0050C952)]
    [call_site("fill_ghosts", (ee)0x005041F7, (aoc)0x0050F132)]
    extern void fill_ghosts();

    /// one record of the draw list drawn: its model, its parts - render_silhouette.c's hook of its calls, which tells the
    /// renderer whose draws follow
    [address((ee)0x0050B4AC, (aoc)0x00515CC7)]
    [call_site("units_draw_record", (ee)0x0050A578, (aoc)0x00514D93)]
    [call_site("units_draw_record", (ee)0x0050A67A, (aoc)0x00514E95)]
    [call_site("units_draw_record", (ee)0x0050BB78, (aoc)0x0051646D)]
    extern void draw_record(void* record);

    /// one tree's record drawn (a record of hooks.draw_small_old), under the turn its caller made once for all of them
    /// - render_silhouette.c's hook of its call, as draw_record's
    [address((ee)0x0050AE59, (aoc)0x00515674)]
    [call_site("units_draw_tree", (ee)0x0050B315, (aoc)0x00515B30)]
    extern void draw_tree(void* transform, void* record);

    // VIRTUAL FUNCTIONS

    /// the units' update (from the world's units)
    [address((ee)0x00509D06, (aoc)0x00514521), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_units_update")]
    extern void update();

    [address((ee)0x0050D90E, (aoc)0x00518203), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_units_draw")]
    extern void draw();
}

/// the water (engine_display.ro_water): the rasterizer's draw_water
[@base(typeof(RTSRenderObject)), size(4), c_type("ee_ro_water")]
[vtable((ee)0x0082C480, (aoc)0x00841C10)]
unsafe struct EEROWater
{
    // VIRTUAL FUNCTIONS

    [address((ee)0x0050E1F4, (aoc)0x00518AE9), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_water_draw")]
    extern void draw();
}

/// the interface (engine_display.ro_ui, made by 0x50DE78 with the UI manager): update 0x50DEBA, clear 0x50DF0D (the
/// depth under the panels), finish 0x50E1A4
[@base(typeof(RTSRenderObject)), c_type("ee_ro_ui")]
[vtable((ee)0x0082C45C, (aoc)0x00841BEC)]
unsafe struct EEROUserInterface
{
    // VIRTUAL FUNCTIONS

    [address((ee)0x0050E012, (aoc)0x00518907), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_ui_draw")]
    extern void draw();
}

/// effects (engine_display.ro_effects): update 0x5067CF and clear 0x5067D4 (the whole view's depth to 1) only - no
/// draw of its own
[@base(typeof(RTSRenderObject)), size(4), c_type("ee_ro_effects")]
[vtable((ee)0x0082C378, (aoc)0x008413D0)]
unsafe struct EEROEffects
{
    // VIRTUAL FUNCTIONS

    /// the effects' update: in the 2017 update a jump to 0x5010A9, which reads the units the effects belong to
    [address((ee)0x005067CF, (aoc)0x00511D76), overrides(typeof(RTSRenderObject))]
    [vtable_site("ro_effects_update")]
    extern void update();
}

/// a line from an airport to its target (the graphical goal manager's kind 0): an effect of the third queue, drawn in pixels
/// from world points (0x50DD81, AoC 0x518676)
[vtable((ee)0x0082B9D4, (aoc)0x0084099C)]
unsafe struct EEE3DMarchingLine
{
}

/// falling drops (the weather's rain), an effect of the fifth queue: its Queue (vf9, EE 0x4EDA86, AoC 0x4F76DA) empties its
/// draw's list (20-byte records from +0xB4 to +0xB8) and fills it anew from the drops its update (vf25, EE 0x4EDB3E, AoC
/// 0x4F7792) moves (24-byte records from +0xC4 to +0xC8), its draw walks the draw's list - the list made anew while a frame
/// drew it, the draw read freed memory (EE 0x4EDFB6, the player's crashes 2026-11-19: collect_copy.c's Queue at a step's
/// end beside the frame's draw; since then the two under one lock, collect_copy.c fx_hook_remake_draw)
[vtable((ee)0x0082BC30, (aoc)0x00840C04), c_type("ee_rain")]
unsafe struct EEE3DRain
{
    /// vf6: draws it from the draw's list (EEROWater's draw calls it on the fifth queue's)
    [slot(6), address((ee)0x004EDF01, (aoc)0x004F7B55)]
    [vtable_site("rain_draw")]
    extern uint32 draw();
}

/// falling snow, an effect of the fifth queue: as EEE3DRain, its Queue (vf9, EE 0x4EFEEE, AoC 0x4F9E42) makes its draw's
/// list from +0xB4 anew from its flakes at +0xC4, its draw walks it
[vtable((ee)0x0082BD8C, (aoc)0x00840DC8), c_type("ee_snow")]
unsafe struct EEE3DSnow
{
    /// vf6: draws it from the draw's list (EEROWater's draw calls it on the fifth queue's)
    [slot(6), address((ee)0x004F04B0, (aoc)0x004FA404)]
    [vtable_site("snow_draw")]
    extern uint32 draw();
}

/// a Prophet's plague over a group, an effect: its Queue (vf9, EE 0x4E374E, AoC 0x4EBFD0) empties lists of its own (+0xA4,
/// +0xAC) and fills them again for its draw, one entry for each of its units (+0xB4 of them) - their number changes
[vtable((ee)0x0082B730, (aoc)0x0084061C), c_type("ee_disease")]
unsafe struct EEE3DDisease
{
    /// vf5: draws it from the lists its Queue made (EEROUnits' draw calls the effects' vf5: EE 0x50D90E)
    [slot(5), address((ee)0x004E391B, (aoc)0x004EC19D)]
    [vtable_site("disease_draw")]
    extern uint32 draw();
}

/// a Prophet's hurricane, an effect: its Queue (vf9, EE 0x4E7E0A, AoC 0x4F17C2) empties lists of its own (+0xA8, +0xB4)
/// and fills them again for its draw, as EEE3DDisease (+0xBC entries)
[vtable((ee)0x0082B8B0, (aoc)0x00840870), c_type("ee_hurricane")]
unsafe struct EEE3DHurricane
{
    /// vf6: draws it from the lists its Queue made (EEROWater's draw calls it on the fifth queue's)
    [slot(6), address((ee)0x004E80A9, (aoc)0x004F1A61)]
    [vtable_site("hurricane_draw")]
    extern uint32 draw();
}

/// a Prophet's malaria, an effect: its Queue (vf9, EE 0x4F3F3A, AoC 0x4FDD68) empties lists of its own (+0xA4, +0xAC,
/// +0xB8) and fills them again for its draw, as EEE3DDisease
[vtable((ee)0x0082BFE4, (aoc)0x0084102C), c_type("ee_virus")]
unsafe struct EEE3DVirus
{
    /// vf5: draws it from the lists its Queue made (EEROUnits' draw calls the effects' vf5: EE 0x50D90E)
    [slot(5), address((ee)0x004F40E0, (aoc)0x004FDF0E)]
    [vtable_site("virus_draw")]
    extern uint32 draw();
}

/// a flying model: the pieces a dying mech or machine throws (a Minotaur's three that roll off along the ground, an
/// artillery piece's shards; the Minotaur's top is no such piece but its model's child, flown by GEModel
/// frame_transforms), an effect of the fifth queue, moved once a step
[vtable((ee)0x0082BAF8, (aoc)0x00840AC4), c_type("ee_particle3d")]
unsafe struct EEE3DParticle
{
    /// what it is (its kind's look: size, opacity, colour, blending)
    [offset(0xC), found(c)]
    EEGraphicEffect* graphic_effect;

    /// whose model it is: vf6 draws its built_model with its first material's texture anim_keys' first (the texture
    /// of its first animation)
    [offset(0x8C), found(c)]
    EEGraphicObject* graphics;

    /// the ambient light it is drawn in (vf6: SetAmbientColor of it three times; 0 for most of a Minotaur's pieces)
    [offset(0xA4), found(c)]
    float32 glow;

    /// where it is drawn: x, then y and z after it (vf6 reads the three into its transformation)
    [offset(0x80), found(c)]
    float32 place;

    /// how far gone: its size and alpha shrink with it (vf6)
    [offset(0x90), found(c)]
    float32 fade;

    /// its turn about the axes: x, then y and z after it (vf6)
    [offset(0x98), found(c)]
    float32 angles;

    /// the game time of its last move (EEPhysics time_ms): its update (EE 0x4EB498, AoC 0x4F50B2, from vf9) moves it
    /// whenever that time has gone on since, by the time gone, and sets it - so it moves once a step
    [offset(0xA8), found(c)]
    float32 moved_ms;

    /// vf6: draws it
    [slot(6), address((ee)0x004EB951, (aoc)0x004F556B)]
    [vtable_site("particle3d_draw")]
    extern uint32 draw();
}

/// a farm's crops: two meshes of its own - the ground ("graphics farm ground model") and the rows of stalks ("graphics
/// farm stalk model") - drawn by vf2. The stalks sway by their tops' points: the update (vf19) adds the step's ms over
/// its kind's period to sway_left and, past 1, steps sway_up on and sway_down back (both kept within 0..63) and sets
/// each stalk top's point (x and y; vertex array slots 5 GetPoint and 12 SetPoint) to its bottom's plus an entry of
/// engine_display.farm_sway - the even vertices by sway_up, the odd by sway_down; vf9 copies them into the stalks'
/// model drawn (with the crops shown). A probe of a worked farm: the tops' points off their bottoms' by the entry, the
/// texture coordinates the rows' own (0 1, 2 1, 4 1 over 0 0, 2 0, 4 0)
[vtable((ee)0x0082B7EC, (aoc)0x008407A8), c_type("ee_farm_fx")]
unsafe struct EEE3DFarm
{
    /// its kind: period, the ms a step of the sway takes
    [offset(0xC), found(c)]
    EEGraphicEffect* graphic_effect;

    /// the stalks' model drawn (vf2's second, when stalks_drawn): its vertices the rows' tops and bottoms in turn,
    /// rows of them each (a top at i, its bottom at i + rows)
    [offset(0xA0), found(c)]
    GEModel* stalks;

    /// the sway's way to its next step (vf19: + step ms / period; past 1 its steps move on and it goes down by 1)
    [offset(0xA4), found(c)]
    float32 sway_left;

    /// the odd vertices' entry of farm_sway (vf19: one back each step, 0..63)
    [offset(0xA8), found(c)]
    int32 sway_down;

    /// the even vertices' entry (one on each step, 0..63)
    [offset(0xAC), found(c)]
    int32 sway_up;

    /// the vertices of a row (the farm's size + 1, vf15)
    [offset(0xB0), found(c)]
    int32 rows;

    /// the stalks drawn (vf9: the crops shown, the farm built, and seen by the player)
    [offset(0xB7), found(c)]
    uint8 stalks_drawn;

    /// vf2: draws the ground and, when stalks_drawn, the stalks
    [slot(2), address((ee)0x004E7399, (aoc)0x004F0CE2)]
    [vtable_site("farm_fx_draw")]
    extern uint32 draw();

    /// vf19: the update - the sway's step (the stalk tops' points set one by one: a twentieth of a late test game's
    /// simulation, 2026-11-16), and 7 when its farm is gone (the effect ends)
    [slot(19), address((ee)0x004E76BE, (aoc)0x004F1043)]
    [vtable_site("farm_fx_update")]
    extern uint32 update();
}

/// a projectile's splash on the water (the kind "Water Splash": graphics Splash1), an effect drawn from a model that rises
/// and fades over its kind's life_ms
[vtable((ee)0x0082C0AC, (aoc)0x008410F4), c_type("ee_water_splash")]
unsafe struct EEE3DWaterSplash
{
    /// what it is (its kind: life_ms)
    [offset(0xC), found(c)]
    EEGraphicEffect* graphic_effect;

    /// how far gone, 0 .. 1: the update (vf19) adds a step's ms over its kind's life_ms, past 1 it is done
    [offset(0x74), found(c)]
    float32 progress;

    /// how far gone as drawn: vf9 (the view's test, as the queues are made) copies progress into it, and vf6 reads it
    /// and leaves it eased (1 - (1 - it)^2) - so a second draw without a vf9 between (a frame during a step, which draws
    /// the queues made before) starts from the eased one
    [offset(0x78), found(c)]
    float32 drawn;

    /// vf6: draws it - its size by 1 - drawn^2 and the eased drawn, its alpha down from 0.9 on
    [slot(6), address((ee)0x004F7BDD, (aoc)0x00501DB4)]
    [vtable_site("water_splash_draw")]
    extern uint32 draw();
}

/// an effect's kind (an effect's +0xC: its look, shared by all of the kind) - the fields EEE3DParticle's draw (vf6) reads
[c_type("ee_graphic_effect")]
unsafe struct EEGraphicEffect
{
    /// whose alpha_ref the alpha test takes (none: 0)
    [offset((ee)0x8, (aoc)0xC), found(c)]
    EEGraphicObject* alpha_graphics;

    /// the model's scale at the end of its life and at its start (vf6: start + (end - start) x fade)
    [offset((ee)0x18, (aoc)0x1C), found(c)]
    float32 size_end;

    [offset((ee)0x1C, (aoc)0x20), found(c)]
    float32 size_start;

    /// its opacity (vf6: times 1 - fade, unless it glows)
    [offset((ee)0x24, (aoc)0x28), found(c)]
    float32 opacity;

    /// a farm's (EEE3DFarm): the ms a step of its stalks' sway takes (vf19 adds the step's ms over this)
    [offset((ee)0x28, (aoc)0x2C), found(c)]
    float32 period;

    /// its life (ms): a water splash's (EEE3DWaterSplash vf19: progress + a step's ms over it)
    [offset((ee)0x74, (aoc)0x78), found(c)]
    int32 life_ms;

    /// its colour: the model's first material's while it is drawn (white again after)
    [offset((ee)0x34, (aoc)0x38), found(c)]
    vec3 colour;

    /// nonzero: it adds its light (blending 1, 1; its ambient light faded with it and by the fog over its place)
    [offset((ee)0x84, (aoc)0x88), found(c)]
    uint8 glows;
}

/// a flat particle: the flames and smoke of a burning or dying thing, sparks ... (a sprite turned to the camera), an
/// effect of the fifth queue, moved once a step as EEE3DParticle is (its update EE 0x4DDE48, AoC 0x4E4C31, from vf9;
/// not while the game is paused)
[vtable((ee)0x0082B0EC, (aoc)0x0083FEA4), c_type("ee_particle2d")]
unsafe struct EEE2DParticle
{
    /// where it is drawn: x, then y and z after it (vf6)
    [offset(0x60), found(c)]
    float32 place;

    /// how far gone (its age over its type's life): its size grows or shrinks and its alpha fades with it (vf6)
    [offset(0x70), found(c)]
    float32 fade;

    /// its turn on the screen (vf12: at random, kept)
    [offset(0x78), found(c)]
    float32 angle;

    /// the game time of its last move (EEPhysics time_ms), as EEE3DParticle moved_ms
    [offset(0x80), found(c)]
    float32 moved_ms;

    /// vf6: draws it
    [slot(6), address((ee)0x004DE279, (aoc)0x004E5078)]
    [vtable_site("particle2d_draw")]
    extern uint32 draw();
}

/// a unit's blinking lights (an aircraft's, a ship's, a building's): a sprite turned to the camera at each of its
/// model's light tag points (tag kind 0xD; their names give colour, on time, period and start), an effect of the
/// fifth queue. Its step (vf19) places them while the unit is near the view (vf21: each lit spot's place from the
/// unit's matrix - its complex unit's location - and its animation's frame), so once a step; its Queue (vf9) copies
/// each spot's place and lit flag into what vf6 draws
[vtable((ee)0x0082AF04, (aoc)0x0083FCA8), c_type("ee_light_glow")]
unsafe struct EEE2DLightGlow
{
    /// whose lights they are (vf21 reads its hit points, model and location)
    [offset(0x8), found(c)]
    EEUnit* unit;

    /// its spots (new[]: spot_count of them)
    [offset(0x54), found(c)]
    EEE2DLightGlowSpot* spots;

    [offset(0x64), found(c)]
    uint32 spot_count;

    /// vf6: a sprite at each spot drawn lit, at its drawn place
    [slot(6), address((ee)0x004DB78A, (aoc)0x004E2512)]
    [vtable_site("light_glow_draw")]
    extern uint32 draw();
}

/// a light of EEE2DLightGlow: its place (+0, vf21's), its colour (+0x18), its blinking (+0x24 on time, +0x28 period,
/// +0x2C start: lit while (age - start) % period <= on time), lit (+0x30)
[size(0x34), c_type("ee_light_spot")]
unsafe struct EEE2DLightGlowSpot
{
    /// where vf6 draws it: x, then y and z after it (vf9's copy of its place)
    [offset(0xC), found(c)]
    float32 drawn;

    /// drawn lit (vf9's copy of its lit flag): vf6 draws only these
    [offset(0x31), found(c)]
    uint8 drawn_lit;
}

[c_type("ee_screen")]
unsafe struct DX7Screen
{
    [offset(0x10), found(c)]
    uint8* modes_begin;

    /// IDirectDraw7 *
    [offset(0x30), found(c)]
    void* ddraw;

    [offset(0x38), found(c)]
    uint32 mode;

    [offset(0x3C), found(c)]
    uint8 desktop;

    [offset(0x3D), found(c)]
    uint8 fullscreen;

    /// CreateSurface(GESurfaceDescription &, GESurface **) (GEScreen's second virtual, both display DLLs of both builds):
    /// a surface of the description's kind (its 9 dwords: kind - 5 a texture's -, the pixels' format - 0 ARGB of 32 bits,
    /// 2 ARGB of 4 each -, 0, width, height, 0, 0, the bits a pixel, three bytes of flags - all 0 a texture DirectDraw
    /// manages); 0: made, its one reference the caller's. GEFontBitmap::CreateNewFontTexture makes a font's so
    [slot(1)]
    extern int32 create_surface(void* desc, DX7Surface** surface);
}

unsafe struct ee_screen_state
{
    /// what DrawModelHierarchy takes the view's width from, for the detail by a model's size on screen (800 / (right -
    /// left)); [guess]: named from that use
    [offset(0x14), found(c), guess]
    float32 view_left;

    /// the other end of that width (DrawModelHierarchy: +0x18 - +0x14) [guess]: named from that use
    [offset(0x18), found(c), guess]
    float32 view_right;

    [offset(0x2A8), found(c)]
    DX7Screen* screen;

    [offset(0x2AC), found(c)]
    DX7Surface* front;

    [offset(0x2B0), found(c)]
    DX7Surface* back;

    [offset(0x2BC), found(c)]
    GEWindow* window;

    [offset(0x2C4), found(c)]
    block stats;
}

[c_type("ee_surface")]
unsafe struct DX7Surface
{
    /// IDirectDrawSurface7 *
    [offset(0x48), found(c)]
    void* dds;

    [offset(0x54), found(c)]
    block dc;

    [offset(0x5D), found(c)]
    uint8 dc_out;
}

/// a text the engine draws (GEText, 0x50 bytes: game_new, then the constructor with its font - engine_display's
/// iat_text_new; the attributes' numbers, 0x65105F). UIForm::DrawClippedText draws it at its corner, clipped
[c_type("ee_text"), size(0x50)]
unsafe struct GEText
{
    /// its top left corner on the screen (the attributes' numbers put it a little into their control, 0x6510B3)
    [offset(0x0), found(c)]
    float32 x;

    [offset(0x4), found(c)]
    float32 y;

    /// its colour, red, green, blue (0..1; the attributes' numbers set them from their constructor's argument, 0x651082)
    [offset(0x14), found(c)]
    float32 red;

    [offset(0x18), found(c)]
    float32 green;

    [offset(0x1C), found(c)]
    float32 blue;

    /// its extent's left and right edge (ComputeTextExtent's rectangle: bottom, left, right, top): right less left is its
    /// width (EEUICChatLine's: the room its title takes, 0x641140)
    [offset(0x24), found(c)]
    float32 extent_left;

    [offset(0x28), found(c)]
    float32 extent_right;

    /// its text (a UWideString: its characters at +4): set it, then ComputeTextExtent (the attributes' numbers,
    /// 0x65115F)
    [offset(0x30), found(c)]
    wstring @string;

    [offset(0x44), found(c)]
    GEFont* font;

    /// drawn without a background (GEText::SetIsTransparent; the attributes' numbers set it, 0x651076): 0 its
    /// rectangle filled behind it (GDI's OPAQUE - textlog's bkmode 2)
    [offset(0x4C), found(c)]
    uint8 transparent;

    /// its alignment in its rectangle (SetAlignment)
    [offset(0x48), found(c)]
    uint32 aligned;

    /// thiscall(memory of game_new(0x50), GEFont*)
    [export("Low-Level Engine.dll", "??0GEText@@QAE@PAVGEFont@@@Z")]
    extern void* init(GEFont* font);

    [export("Low-Level Engine.dll", "??1GEText@@QAE@XZ")]
    extern void destroy();

    /// a UWideString
    [export("Low-Level Engine.dll", "?SetText@GEText@@QAEXABVUWideString@@@Z")]
    extern void set_text(void* text);

    /// a GEColor (red, green, blue: floats 0..1)
    [export("Low-Level Engine.dll", "?SetFgColor@GEText@@QAEXABVGEColor@@@Z")]
    extern void set_fg_color(float32* rgb);

    [export("Low-Level Engine.dll", "?SetAlignment@GEText@@QAEXK@Z")]
    extern void set_alignment(uint32 alignment);

    [export("Low-Level Engine.dll", "?SetIsTransparent@GEText@@QAEX_N@Z")]
    extern void set_is_transparent(char8 on);
}

/// a filled rectangle the engine draws (GERhombus, Low-Level Engine.dll, 0x18 bytes: +0 its vertices, +4 .. +0x10 its
/// rectangle): one colour or one per corner (a gradient), an opacity - the rasterizer's draw_rhombus draws it
/// (UIControl's background is one; the editor makes its own, 0x58A72D)
[size(0x18), c_type("ee_rhombus")]
unsafe struct GERhombus
{
    [export("Low-Level Engine.dll", "??0GERhombus@@QAE@XZ")]
    extern void* init();

    [export("Low-Level Engine.dll", "??1GERhombus@@QAE@XZ")]
    extern void destroy();

    /// a GEColor (red, green, blue: floats 0..1)
    [export("Low-Level Engine.dll", "?SetColor@GERhombus@@QAEXABVGEColor@@@Z")]
    extern void set_color(float32* rgb);

    /// the corners' colours (GEColors)
    [export("Low-Level Engine.dll", "?SetColorPerVertex@GERhombus@@QAEXABVGEColor@@000@Z")]
    extern void set_color_per_vertex(float32* c1, float32* c2, float32* c3, float32* c4);

    [export("Low-Level Engine.dll", "?SetOpacity@GERhombus@@QAEXM@Z")]
    extern void set_opacity(float32 opacity);

    /// a GERectangle (bottom, left, right, top: the screen's pixels)
    [export("Low-Level Engine.dll", "?SetRectangle@GERhombus@@QAEXABVGERectangle@@@Z")]
    extern void set_rectangle(void* rect);
}

/// a line the engine draws (GELine, Low-Level Engine.dll, 0xC bytes: a vertex buffer per screen), one pixel wide - the
/// rasterizer's draw_lines draws an array of them
[size(0xC), c_type("ee_line")]
unsafe struct GELine
{
    /// thiscall(memory, GE2DPoint* from, GE2DPoint* to, GEColor* from_rgb, GEColor* to_rgb, float) - the float not read
    /// (the exe's lines pass it: 0x646ECA, 0x59AD0B)
    [export("Low-Level Engine.dll", "??0GELine@@QAE@AAVGE2DPoint@@0AAVGEColor@@1M@Z")]
    extern void* init(float32* from, float32* to, float32* from_rgb, float32* to_rgb, float32 f);

    [export("Low-Level Engine.dll", "??1GELine@@QAE@XZ")]
    extern void destroy();
}

/// a picture the engine draws (GEBitmap, Low-Level Engine.dll, 0x30 bytes: a textured quad) - UIControlsTable's
/// CreateBitmap makes a database control's: the texture loaded (GETextureManager.load_texture by its file name, the
/// manager the rasterizer's for the screen), a new GEBitmap, set_texture, then compute_stretched_coords_and_scale for
/// its rectangle; the rasterizer's draw_bitmap draws it
[size(0x30), c_type("ee_bitmap")]
unsafe struct GEBitmap
{
    [export("Low-Level Engine.dll", "??0GEBitmap@@QAE@XZ")]
    extern void* init();

    [export("Low-Level Engine.dll", "?SetTexture@GEBitmap@@QAEXPAVGETexture@@K@Z")]
    extern void set_texture(GETexture* texture, uint32 screen);

    /// (GERectangle* to, GERectangle* stretched, GERectangle* texture's part, screen)
    [export("Low-Level Engine.dll", "?ComputeStretchedCoordsAndScale@GEBitmap@@QAEXABVGERectangle@@00K@Z")]
    extern void compute_stretched_coords_and_scale(void* rect, void* stretched, void* part, uint32 screen);

    /// its scale (a 20 x 20 cell of the UI's drawn 20 pixels at 1)
    [export("Low-Level Engine.dll", "?GetXScale@GEBitmap@@QBEMXZ")]
    extern float32 get_x_scale();

    /// its corners in its texture, 0 .. 1 of its sides (u, v each): top left, top right, bottom left,
    /// bottom right (compute_stretched_coords_and_scale 0x100267D5 sets them so)
    [export("Low-Level Engine.dll", "?SetTextureCoordinates@GEBitmap@@QAEXAAVGETextureCoordinate@@000@Z")]
    extern void set_texture_coordinates(void* a, void* b, void* c, void* d);

    /// its scale set (x, y): UISlider's SetLocation sets its ball's so to the bar's width
    [export("Low-Level Engine.dll", "?SetXYScale@GEBitmap@@QAEXMM@Z")]
    extern void set_xy_scale(float32 x, float32 y);
}

/// the textures of a screen (GETextureManager, Low-Level Engine.dll): one per file, shared
[c_type("ee_texture_mgr")]
unsafe struct GETextureManager
{
    /// thiscall(manager, UString* file name ("textures\EEGenericBack_Gold"), GETextureDescription*): the texture,
    /// loaded once
    [export("Low-Level Engine.dll", "?LoadTexture@GETextureManager@@QAEPAVGETexture@@ABVUString@@ABUGETextureDescription@@@Z")]
    extern GETexture* load_texture(void* name, void* desc);

    /// a texture of a surface (GEFontBitmap::CreateNewFontTexture's): it takes a reference to it
    [export("Low-Level Engine.dll", "?MakeTexture@GETextureManager@@QAEPAVGETexture@@PAVGESurface@@@Z")]
    extern GETexture* make_texture(DX7Surface* surface);

    /// its screen (what makes surfaces: create_surface)
    [export("Low-Level Engine.dll", "?GetScreen@GETextureManager@@QBEPAVGEScreen@@XZ")]
    extern DX7Screen* get_screen();
}

/// a model as the engine loaded it from its .cem (GEModel, Low-Level Engine.dll: a unit's EEUnit.model), the same
/// offsets in both builds' engines (their exports ComputeBoundingBoxes, SetModel)
[c_type("ee_model")]
unsafe struct GEModel
{
    /// its centre in its own space (GE3DPoint; the AoC decompilation's mCenterPoint): the units' opacity puts it
    /// through the unit's transformation and the camera's inverse for its depth
    [offset(0xC8), found(c)]
    vec3 center;

    /// a bounding radius per frame (the AoC decompilation's mBoundingRadii): the units' opacity takes the frame's,
    /// times the unit's scale, off the centre's depth
    [offset(0x124), found(c)]
    float32* radii;

    /// its transformation (3 x 4 floats by row, as a unit's matrix): DrawModelHierarchy draws it there - under the
    /// hierarchy's stack's top when one is pushed - so a model drawn for several objects is set to each one's before
    [offset(0x88), found(c)]
    fixed float32 transform[12];

    /// its own transformation (a GETransformation, 4 x 4 floats by row, the translation in the fourth column): its
    /// frame's is applied to it (PrepareTransforms: transform = outer x (frame_transforms[frame] x own, its 3 x 3 times
    /// scale))
    [offset(0x8), found(c)]
    fixed float32 own[16];

    /// the transformation over the frame's (PrepareTransforms, above)
    [offset(0x48), found(c)]
    fixed float32 outer[16];

    /// a transformation per frame of its animation (16 floats each; the .cem's frame chunk, SaveFrameChunk):
    /// PrepareTransforms takes the frame's alone, without next_frame and fraction - a part that hangs on a model (a
    /// Minotaur's top thrown off in its death) moves by these, and stood a frame and jumped to the next
    [offset(0xF0), found(c)]
    float32* frame_transforms;

    /// what hangs on it (child_count), each drawn after it under its transformation (DrawModelHierarchy)
    [offset(0xFC), found(c)]
    GEModel** children;

    [offset(0x13C), found(c)]
    uint32 child_count;

    /// its size: what DrawModelHierarchy gives the view's test, times its parent's for what hangs on something
    [offset(0x128), found(c)]
    float32 scale;

    /// its opacity (the exe's unit draw sets it): the material's alpha times this is the draw's
    [offset(0x12C), found(c)]
    float32 alpha;

    /// the frame drawn: CopyStdVertices copies vertices[frame]
    [offset(0x134), found(c)]
    uint32 frame;

    /// the frame blended toward: CopyAndSmoothStdVertices copies (1 - fraction) x vertices[frame] + fraction x
    /// vertices[next_frame] (position and normal; the texture coordinates frame's)
    [offset(0x138), found(c)]
    uint32 next_frame;

    /// how far between frame and next_frame (SetFractionalFramePosition); the exe's unit draw sets 0 unless smoothing
    /// is on (0x50B4AC), and 0 draws by CopyStdVertices
    [offset(0x130), found(c)]
    float32 fraction;

    /// a box per frame of its animation (0x24 each), in the model's own space: ComputeBoundingBoxes (engine 0x31218)
    /// from the frame's vertices
    [offset(0x110), found(c)]
    GEBoundingBox* boxes;

    /// per level of detail (lods): its triangles - DrawModelHierarchy takes one by the model's size on screen, each
    /// material's from its polygon_first[lod] (AllocateInternalData makes the first, LoadPolygonsChunk the others)
    [offset(0x100), found(c)]
    DX7PolygonArray** polygons;

    /// per frame: its vertices (a frame like another shares that one's array: AllocateInternalData); every material's
    /// are copied from the frame drawn into the vertex buffer each time it is drawn (CopyStdVertices)
    [offset(0x104), found(c)]
    DX7StandardVertexArray** vertices;

    /// its materials (material_count): each a texture and its share of the vertices and of each lod's triangles
    [offset(0x108), found(c)]
    GEMaterial** materials;

    /// each material's texture file name (material_count of them, in the materials' order): LoadTexturesForScreen
    /// loads each by it, one texture a file. A model can have its names before its textures (a tower of a scenario with
    /// none on the map, read in a running game: its names there, its materials' textures 0)
    [offset(0x11C), found(c)]
    UString* texture_names;

    /// its frames, the boxes' count (the trees' fill: a tree's model of more than one sways)
    [offset(0x140), found(c)]
    uint32 frames;

    /// LoadCountsChunk
    [offset(0x144), found(c)]
    uint32 material_count;

    /// the first lod's triangles (LoadCountsChunk; AllocateInternalData's polygons[0])
    [offset(0x148), found(c)]
    uint32 polygon_count;

    /// each frame's (LoadCountsChunk; AllocateInternalData's vertex arrays)
    [offset(0x14C), found(c)]
    uint32 vertex_count;

    /// levels of detail, polygons' count (LoadCountsChunk; 1 if the file has none)
    [offset(0x154), found(c)]
    uint32 lods;
}

/// a model's material (GEMaterial, Low-Level Engine.dll, 0x48: AllocateInternalData; its ranges LoadMaterialsChunk):
/// its vertices a run of the model's, its triangles a run of each lod's whose indices count from vertex_first - drawn
/// as one: the run copied into the vertex buffer, the triangles indexed into it (DrawModelHierarchy)
[c_type("ee_material")]
unsafe struct GEMaterial
{
    /// per screen: its texture (GETexture, the texture manager's - one per file, shared by the models that load it:
    /// LoadTexturesForScreen, SetTexture counts its users)
    [offset(0x24), found(c)]
    void** textures;

    /// its colour, the draw's diffuse and ambient (DrawModelHierarchy)
    [offset(0x18), found(c)]
    vec3 colour;

    /// the draw's alpha, times the model's
    [offset(0x44), found(c)]
    float32 alpha;

    /// per lod: its first triangle in the model's polygons[lod]
    [offset(0x2C), found(c)]
    uint32* polygon_first;

    /// per lod: its triangles (none: not drawn at that lod)
    [offset(0x30), found(c)]
    uint32* polygon_count;

    [offset(0x34), found(c)]
    uint32 vertex_first;

    [offset(0x38), found(c)]
    uint32 vertex_count;

    /// its frame of a texture of frames (SetTextureIndex): the units' record draw gives it that frame of the
    /// record's texture (GETexture.frames)
    [offset(0x3C), found(c)]
    uint32 texture_index;
}

/// a texture of the engine (GETexture, Low-Level Engine.dll): a graphics' texture per animation (EEGraphicObject
/// anim_keys) is one of frames, its models' materials each drawn with the frame of their texture_index
[c_type("ee_texture")]
unsafe struct GETexture
{
    /// its frames' textures (GetFrameTexture: frames[i], or frames[0] while one_frame is set)
    [offset(0x40), found(c)]
    GETexture** frames;

    [offset(0x50), found(c)]
    uint32 one_frame;

    /// the frames' count: the record draw takes frames[0] for a material whose texture_index is past it (EE; AoC
    /// leaves a child's material its texture then)
    [offset(0x58), found(c)]
    uint32 frame_count;

    /// the texture SetTexture takes the surface through (DX7Rasterizer::SetTexture, both display DLLs: this +0xC, its
    /// +0x3C, that one's +0x38 the surface) - itself, and its card_texture itself, in the command circle's texture
    /// (ui.circle_texture, a texture of one frame: seen); [guess]: named from that use
    [offset(0xC), found(c), guess]
    GETexture* draw_texture;

    /// the next step of SetTexture's way to the surface (above) [guess]: named from that use
    [offset(0x3C), found(c), guess]
    GETexture* card_texture;

    /// its surface on the card (the display DLL's; its dds the DirectDraw surface SetTexture binds - with the own
    /// renderer one of its own surfaces)
    [offset(0x38), found(c)]
    DX7Surface* surface;

    /// its pixels for writing: the first one's address, a row's bytes; 0: locked (until unlock)
    [export("Low-Level Engine.dll", "?Lock@GETexture@@QAEJAAPAEAAK@Z")]
    extern int32 @lock(void** pixels, uint32* pitch);

    [export("Low-Level Engine.dll", "?Unlock@GETexture@@QAEJXZ")]
    extern int32 unlock();

    /// how its stage (0xFFFFFFFF: every one) is filtered, mode 1 between pixels (linear), 0 the nearest: smaller, larger
    [export("Low-Level Engine.dll", "?SetStageMinFilterMode@GETexture@@QAEXKK@Z")]
    extern void set_stage_min_filter_mode(uint32 mode, uint32 stage);

    [export("Low-Level Engine.dll", "?SetStageMagFilterMode@GETexture@@QAEXKK@Z")]
    extern void set_stage_mag_filter_mode(uint32 mode, uint32 stage);

    /// what its alpha and its colour do to what is drawn with it: 2, 2 the interface's pictures (UIManager::LoadTexture)
    [export("Low-Level Engine.dll", "?SetStageAlphaMode@GETexture@@QAEXKK@Z")]
    extern void set_stage_alpha_mode(uint32 mode, uint32 stage);

    [export("Low-Level Engine.dll", "?SetStageColorMode@GETexture@@QAEXKK@Z")]
    extern void set_stage_color_mode(uint32 mode, uint32 stage);
}

/// the display DLLs' triangles (GEPolygonArray; DX7PolygonArray, the same in both and both builds:
/// DX7Rasterizer.create_polygon_array) - three 16-bit vertex indices each
[c_type("ee_polygons")]
unsafe struct DX7PolygonArray
{
    [offset(0x4), found(c)]
    uint16* indices;

    /// 3 x count
    [offset(0x8), found(c)]
    uint32 index_count;

    [offset(0xC), found(c)]
    uint32 count;
}

/// the display DLLs' vertices without colours (GEVertexArray; DX7StandardVertexArray, type 0 of
/// DX7Rasterizer.create_vertex_array - type 1 DX7StdColorVertexArray, another layout)
[c_type("ee_vertices")]
unsafe struct DX7StandardVertexArray
{
    [offset(0x4), found(c)]
    D3DVERTEX* data;

    [offset(0x8), found(c)]
    uint32 count;

    /// GetType: 0 this class, 1 DX7StdColorVertexArray
    [slot(8)]
    extern uint32 get_type();
}

/// the units' collection's (EEROUnits::vf0) list of what it drew this frame, at engine_display.pick_list: an entry
/// per object - its model, a transformation, the object (it takes a reference to it, 0x50F6E2) - the mouse's to pick
/// from [guess]: the entries hold what a pick test needs and nothing reads them in the drawing; hooks_functions.pick_listed
/// searches it
[c_type("ee_pick_list")]
unsafe struct EEPickList
{
    [offset(0x2A0), found(c)]
    EEPickEntry* entries;

    /// the entries' room (the constructor's 0x600; the add 0x50F6E2 drops an object past it - collect.c gives it more)
    [offset(0x2A4), found(c)]
    uint32 room;

    [offset(0x2A8), found(c)]
    uint32 count;

    /// Reset (the AoC decompilation's EEUnitPicker): emptied (0x50F5EF) and the map's viewport copied in - the
    /// collection starts it over each update before it walks the tiles
    [address((ee)0x0050F663, (aoc)0x00519F7C)]
    extern void reset();

    /// PickUnits: the player's objects in the rectangle (the selection box being drawn) into a list - it reads through
    /// the entries' objects; the units' update's call, which collect.c leaves out of an update run during a step
    [address((ee)0x0050F589, (aoc)0x00519EA2)]
    [call_site("units_pick_rect", (ee)0x00503D44, (aoc)0x0050EC7F)]
    extern void pick_units(void* rectangle, EEPlayer* player, int32 type, void* into);

    /// PickUnit: the object under a screen point, a reference taken on it for the caller; the units' update's call for
    /// the unit under the mouse, which collect.c leaves out of an update run during a step (answer: none)
    [address((ee)0x0050EC37, (aoc)0x00519540)]
    [call_site("units_pick_mouse", (ee)0x00503E7E, (aoc)0x0050EDB9)]
    extern EEUnit* pick_unit(void* point, int32 prefer_resources);
}

[c_type("ee_pick_entry"), size(0x50)]
unsafe struct EEPickEntry
{
    [offset(0x4C), found(c)]
    EEUnit* unit;
}

/// a vertex of DX7StandardVertexArray (Direct3D 7's D3DVERTEX: CopyStdVertices)
[c_type("ee_vertex"), size(0x20)]
unsafe struct D3DVERTEX
{
    [offset(0x0), found(c)]
    vec3 point;

    [offset(0xC), found(c)]
    vec3 normal;

    [offset(0x18), found(c)]
    float32 u;

    [offset(0x1C), found(c)]
    float32 v;
}

/// a vertex of DX7StdColorVertexArray (type 1 of DX7Rasterizer.create_vertex_array; SetPoint, SetTextureCoordinate,
/// SizeOf: 0x24 each in both builds' display DLLs) - a farm's stalks are such an array
[c_type("ee_color_vertex"), size(0x24)]
unsafe struct DX7ColorVertex
{
    [offset(0x0), found(c)]
    vec3 point;

    [offset(0x1C), found(c)]
    float32 u;

    [offset(0x20), found(c)]
    float32 v;
}

/// the engine's narrow string (0x10 each in GEModel.texture_names: LoadTexturesForScreen's step; its length at +8)
[c_type("ee_ustring"), size(0x10)]
unsafe struct UString
{
    /// its characters, 0 at the end
    [offset(0x4), found(c)]
    char8* text;
}

/// the engine's box (GEBoundingBox::Define: the corners, then ComputeDimensions its size)
[c_type("ee_box"), size(0x24)]
unsafe struct GEBoundingBox
{
    [offset(0x0), found(c)]
    vec3 min;

    [offset(0xC), found(c)]
    vec3 max;
}

[c_type("ee_window")]
unsafe struct GEWindow
{
    [offset(0x0), found(c)]
    block hwnd;

    [offset(0x4), found(c)]
    float32 _4;

    [offset(0x8), found(c)]
    float32 _8;

    [offset(0xC), found(c)]
    int32 width;

    [offset(0x10), found(c)]
    int32 height;
}

/// engine_display's data of the game, places in its code and numbers
static unsafe class engine_display
{
    /// the graphics thread's Sleep(1) after every pass of its loop (the thread function RTSGraphics starts, 0x50FE16:
    /// a message, then a frame unless paused, then this): call [Sleep]
    [address((ee)0x0050FEE8, (aoc)0x0051A4A7)]
    static code call_frame_sleep;

    /// its call of ISMouse::update (one of that function's call sites): on the path that draws a frame only
    [address((ee)0x0050FEC8, (aoc)0x0051A487)]
    static code call_frame_mouse;

    /// the exe's import slot of Sleep
    [import_slot("kernel32.dll", "Sleep")]
    [address((ee)0x0082318C, (aoc)0x00837174)]
    static block iat_sleep;

    /// the farms' stalks' sway (EEE3DFarm): 64 pairs of floats, the move of a stalk top's point (x, y) from its
    /// bottom's per step of the sway - made once by the farms' update (EE 0x4E68AA, AoC 0x4F01CB), read there (vf19)
    [address((ee)0x008D240C, (aoc)0x008E8B84)]
    static float32* farm_sway;

    /// the units' render object's collection (EEROUnits.draw): the terrain mesh's visible tile rows - how many, then
    /// each by its index (its y, first and last x: map tiles) - and the objects on their tiles; call
    /// [GetNumVisibleTileRows], call [GetVisibleTileRow] (the other GetNumVisibleTileRows, 0x4DB8A9, isn't the
    /// collection's)
    [address((ee)0x00503EBB, (aoc)0x0050EDF6)]
    static code call_units_rows;

    [address((ee)0x00503EE9, (aoc)0x0050EE24)]
    static code call_units_row;

    /// the collection's test of an object's model against the view (call [Intersects]): 0x5008B8's three (an object
    /// of its own, one riding another, a small object), the remembered small objects' (0x502224) and buildings'
    /// (0x5035AD) in the fog - all of the collection's (the other one, 0x625991, isn't)
    [address((ee)0x00500A2C, (aoc)0x0050B527)]
    [address((ee)0x00500B7A, (aoc)0x0050B675)]
    [address((ee)0x00500CD9, (aoc)0x0050B7D4)]
    [address((ee)0x0050239B, (aoc)0x0050D133)]
    [address((ee)0x00503741, (aoc)0x0050E55C)]
    static code calls_units_view;

    /// the exe's import slots of GETerrainMesh::GetNumVisibleTileRows, GetVisibleTileRow (thiscall: the row's index,
    /// then its y, first x, last x written) and GEPhysicalModel::Intersects (thiscall: the viewport, a flag; a bool)
    [import_slot("Low-Level Engine.dll", "?GetNumVisibleTileRows@GETerrainMesh@@QBEKXZ")]
    [address((ee)0x00823768, (aoc)0x00837728)]
    static block iat_terrain_rows;

    [import_slot("Low-Level Engine.dll", "?GetVisibleTileRow@GETerrainMesh@@QBEXKAAJ00@Z")]
    [address((ee)0x00823864, (aoc)0x00837838)]
    static block iat_terrain_row;

    [import_slot("Low-Level Engine.dll", "?Intersects@GEPhysicalModel@@QBE_NABVGEViewport@@_N@Z")]
    [address((ee)0x00823850, (aoc)0x00837820)]
    static block iat_model_intersects;

    /// the ground's update's (0x503A7F, AoC 0x50E8D1) call of GETerrainMesh::UpdateVisibleTerrain - thiscall on the mesh
    /// (0x91831C): the camera's transformation, the viewport, 2, 1, 3, game.camera_fixed; ret 0x18. The visible region
    /// it makes - the tiles under the frustum through the viewport's rectangle (GetFrustrumWorldPoints, all eight
    /// corners, the far plane's too, then GetTileRowsInVolume) - is the ground drawn and the rows the units' collection
    /// walks: call [UpdateVisibleTerrain], its only call in both builds
    [address((ee)0x00503B05, (aoc)0x0050E9AA)]
    static code call_terrain_visible;

    [import_slot("Low-Level Engine.dll", "?UpdateVisibleTerrain@GETerrainMesh@@QAEXABVGETransformation@@AAVGEViewport@@KKK_N@Z")]
    [address((ee)0x00823860, (aoc)0x00837830)]
    static block iat_terrain_visible;

    /// Low-Level Engine.dll's GETerrainMesh: the visible region's size in tiles less one, x then y at +4 - set by
    /// UpdateVisibleTerrain from GetTileRowsInVolume's corners (the 2017 update's engine 0x1003CD4D, AoC's 0x1002C299
    /// writes it at +0x1905B8). Its arrays per tile of the region are 101 x 101 (a row 0x65, memset 0x27D9 twice, a tile
    /// and its +1 neighbours written) and nothing checks the size against them
    [value((ee)0x17C6AC, (aoc)0x1905B8)]
    static uint32 of_mesh_visible_size;

    /// GETerrainMesh: the visible tile rows, a vector (MSVC: the first element at +4, the end at +8) of { y, first x, last x }:
    /// GetNumVisibleTileRows and GetVisibleTileRow read it (the 2017 update's engine: +0x24, +0x28), and EEROEffects' update
    /// directly, as the map's +0x3C (0x5010A9, AoC 0x50BDD2; the map's mesh is at +0x1C in both)
    [value((ee)0x20, (aoc)0x20)]
    static uint32 of_mesh_visible_rows;

    /// GETerrainMesh's polygons (GETMPolygon, 0x30 each: three vertex pointers first, the clip codes the display DLLs'
    /// TransformToCamera reads at a vertex's +0x20), which UpdateVisibleTerrain makes for its region from two pools in the
    /// mesh, taken in turn and never checked: the ground's (12000 - every tile's two, two more for each of up to four
    /// neighbours' textures blended over it, four for a map edge's skirt) and the water's (5000 - a water tile's two).
    /// Each pool is followed by its vertex grid (101 x 101), so a region with more runs into the grid: the grid then
    /// overwrites the polygons (the 2017 update's constructor 0x100066A8, AoC's 0x100273C9)
    [value((ee)0xCEC, (aoc)0xD28)]
    static uint32 of_mesh_ground_polygons;

    [value((ee)0xE7170, (aoc)0xF1110)]
    static uint32 of_mesh_water_polygons;

    [value((ee)12000, (aoc)12000)]
    static uint32 mesh_ground_polygons;

    [value((ee)5000, (aoc)5000)]
    static uint32 mesh_water_polygons;

    /// GETerrainMesh: the index of the water's colour set among its colour sets (SetWaterColorSet: a corner under the water
    /// takes the slot height * of_mesh_water_scale * (slots - 1) of it, past the last the last)
    [value((ee)0x17C6C4, (aoc)0x1905D0)]
    static uint32 of_mesh_water_set;

    /// GETerrainMesh: the water's animation (UpdateWaterAnimation, the 2017 update's engine 0x1003CCA1): the frame its first
    /// group shows - group j shows (this + j) % groups -, moved on by the TMGetTime gone (the real time); the ms a frame
    [value((ee)0x17C6BC, (aoc)0x1905C8)]
    static uint32 of_mesh_water_frame;

    [value((ee)0x17C6C8, (aoc)0x1905D4)]
    static uint32 of_mesh_water_frame_ms;

    /// GETerrainMesh: 33 x 33 numbers, which of the water's groups a tile takes: the one at (x % 33) * 33 + y % 33
    /// (SetGlobalWaterState fills them at random, UpdateVisibleTerrain reads them) - tiles side by side at different
    /// frames of the animation
    [value((ee)0x17B5A8, (aoc)0x18F4B4)]
    static uint32 of_mesh_water_patches;

    /// GETerrainMesh, Art of Conquest's: the textures of its space maps' edges (SetSpaceCliffTextures, a vector of
    /// GETexture pointers: the first element here, the end at +4; NumSpaceCliffTextures). UpdateVisibleTerrain
    /// (0x1002C299) draws 0-7 as the faces hanging under a space tile's edge (AddCliffPolys), 8-12 laid on a space tile
    /// at the edge by its pattern and 12 on a land corner beside one; the display DLLs' Draw draws 0-7 first
    [value((ee)none, (aoc)0x1955A4)]
    static uint32 of_mesh_space_cliffs;

    /// GETerrainMesh: float, that scale (SetWaterColorSet's flds)
    [value((ee)0x17B580, (aoc)0x18F488)]
    static uint32 of_mesh_water_scale;

    [value((ee)0x30, (aoc)0x30)]
    static uint32 size_mesh_polygon;

    /// UpdateVisibleTerrain (exported by name): its lea eax, [mesh + of_mesh_ground_polygons] (6 bytes: 8D, a modrm
    /// [reg + disp32] into eax, the offset) that starts the ground's pool - the 2017 update's with edi, AoC's with esi
    [value((ee)0x3A1, (aoc)0x3A4)]
    static uint32 of_visible_ground_pool;

    /// and its lea eax, [mesh + of_mesh_water_polygons], the water's
    [value((ee)0x3AA, (aoc)0x3AD)]
    static uint32 of_visible_water_pool;

    /// GETerrainMesh: its polygons by texture - a vector (MSVC: the first element at +4, the end at +8) of groups
    /// (0x34 each; the group's own vector of polygon pointers at +4: the first at +8, the end at +0xC) - the ground's
    /// at +0x10, the water's (one per frame of its animation, UpdateWaterAnimation) at +0x30; what the display DLLs'
    /// TransformToCamera walks. Both builds
    [value((ee)0x10, (aoc)0x10)]
    static uint32 of_mesh_ground_groups;

    [value((ee)0x30, (aoc)0x30)]
    static uint32 of_mesh_water_groups;

    [value((ee)0x34, (aoc)0x34)]
    static uint32 size_mesh_group;

    /// Low-Level Engine.dll's GEViewport: its rectangle (GERectangle, 4 floats: bottom, left, right, top - pixels;
    /// GetFrustrumWorldPoints' x from +4 and +8, y from +0xC and +0), the one UpdateVisibleTerrain's frustum goes through;
    /// both engines
    [value((ee)0x10, (aoc)0x10)]
    static uint32 of_viewport_rect;

    /// GEViewport, the rest GetFrustrumWorldPoints reads (2017 update 0x1004928A, AoC 0x100375A6 the same): the pixels'
    /// scale (+0x26C: a point x = (px - centre x) / it, y = -(py - centre y) / it), the centre (+0x274 x, +0x278 y),
    /// the near depth (+0x264: the corners' first points, z 0) and the far (+0x270: z 1), each corner then through
    /// DenormalizePerspectivePoint (x, y, z times the depth, the camera's inverse +0x170 applied)
    [value((ee)0x26C, (aoc)0x26C)]
    static uint32 of_viewport_scale;

    [value((ee)0x274, (aoc)0x274)]
    static uint32 of_viewport_centre;

    [value((ee)0x264, (aoc)0x264)]
    static uint32 of_viewport_near;

    [value((ee)0x270, (aoc)0x270)]
    static uint32 of_viewport_far;

    /// GEViewport: its four side planes' normals in the camera's space (ComputePlanes, 2017 update 0x10048E28, AoC the
    /// same: a point and a normal each, 0x18 apart - the left's normal at +0x5C, the right's +0x74, the top's +0x8C,
    /// the bottom's +0xA4; through the eye, y the depth: the left (cos h, sin h, 0), h half the field of view), what
    /// the display DLLs' TransformToCamera gives the ground's vertices their clip codes by
    [value((ee)0x5C, (aoc)0x5C)]
    static uint32 of_viewport_side_normals;

    /// GEViewport: its field of view (radians; ComputePlanes' left and right from half of it). The display DLLs'
    /// TransformToCamera makes the top and bottom planes from it itself (atan(+0x268 x tan(it / 2) / (+0x26C - 1))),
    /// not from the stored ones (2017 update DX7HRDisplay.dll 0x10007204)
    [value((ee)0x25C, (aoc)0x25C)]
    static uint32 of_viewport_fov;

    /// GEViewport: its camera's transformation (a GETransformation, 4 rows - the eye in the fourth column), what
    /// GEViewport::SetCamera copies (2017 update 0x10005E48, AoC 0x1000E910 the same: then the look vector at +0x230, the
    /// inverse at +0xF0, the projections made again) - the camera the display DLLs' TransformToCamera puts the ground
    /// into its space with
    [value((ee)0xB0, (aoc)0xB0)]
    static uint32 of_viewport_camera;

    /// DX7HRTnLDisplay.dll: the caps of the vertex buffer each rasterizer state creates (D3DVERTEXBUFFERDESC.dwCaps, a
    /// mov [ebp-0xC], imm32: D3DVBCAPS_WRITEONLY - video memory; its other buffer and DX7HRDisplay.dll's add
    /// D3DVBCAPS_SYSTEMMEMORY)
    [value((ee)0xF475, (aoc)0x103CE)]
    static uint32 rva_tnl_vb_caps;

    /// the display DLLs' vertex buffer, in vertices: DX7Rasterizer::LockVB starts it anew when fewer than a material's
    /// are left - a material of more would overrun it (the 2017 update's both DLLs; AoC's DX7HRTnLDisplay.dll)
    [value((ee)0x98A, (aoc)0x960)]
    static uint32 vb_vertices;

    /// DX7Rasterizer::LockVB (exported by name): the immediate of its mov ecx, vb_vertices - the room it subtracts the
    /// buffer's place (+0x28 of the screen's state) from, unsigned: past it the place is never started anew and grows
    /// with every draw. Both DLLs of both builds
    [value((ee)0x15, (aoc)0x15)]
    static uint32 of_lock_vb_room;

    /// the render objects RTSGraphics draws (pointers; the game's start makes them, 0x504DAF adds them in this
    /// order: effects, terrain, shadows, units, water, interface)
    [address((ee)0x00943318, (aoc)0x00965360)]
    static block ro_effects;

    /// the frame's light, worked out by the frame's lighting (0x50130D) for the hour and handed to the device by the
    /// units' draw (0x504BA4, AoC 0x50FA01): 3 floats, the direction the light travels - the world's sun or moon vector
    /// (EEWorld +0x98C / +0x980) for the hour
    [address((ee)0x008D2A70, (aoc)0x008E9210)]
    static block light_direction;

    /// its ambient colour (3 floats), times light_ambient_intensity and light_fade
    [address((ee)0x00912564, (aoc)0x00928D04)]
    static block light_ambient;

    /// float
    [address((ee)0x009125A0, (aoc)0x00928D40)]
    static block light_ambient_intensity;

    /// the light's colour (3 floats), times light_intensity and light_fade
    [address((ee)0x00912570, (aoc)0x00928D10)]
    static block light_color;

    /// float
    [address((ee)0x009125A4, (aoc)0x00928D44)]
    static block light_intensity;

    /// float, 0..1: the picture's fade in and out, over every light
    [address((ee)0x008A7F68, (aoc)0x008BE368)]
    static block light_fade;

    /// byte: the units are drawn with that light; 0: an ambient colour alone
    [address((ee)0x00919462, (aoc)0x009308E3)]
    static block light_on;

    [address((ee)0x00943314, (aoc)0x0096535C)]
    static block ro_terrain;

    [address((ee)0x00943310, (aoc)0x00965358)]
    static block ro_shadows;

    [address((ee)0x0094330C, (aoc)0x00965354)]
    static block ro_units;

    [address((ee)0x00943308, (aoc)0x00965350)]
    static block ro_water;

    [address((ee)0x00943304, (aoc)0x0096534C)]
    static block ro_ui;

    /// the units' collection's list of what it drew (EEPickList; its address the collection passes, 0x503F8D)
    [address((ee)0x009125D8, (aoc)0x00928D78)]
    static block pick_list;

    /// THE EFFECTS' QUEUES (the AoC decompilation's gEffectQueues; EEROEffects' update, QueueEffects EE 0x5010A9, AoC
    /// 0x50BDD2): five maps from a texture to the effects to draw with it, remade each full update - the old entries
    /// released, then of every map region under the view's rows each effect shown to the player asked its PrepareQueue
    /// (slot 11) and Queue(the queues) (slot 9: its view test, its draw state copied from what the steps wrote - mDrawAge ...
    /// -, its entry; 0 = queued, and a reference is taken at +4)
    [address((ee)0x008D2C78, (aoc)0x008E9418)]
    static block effect_queues;

    /// the map's table of effects by region (RTSRegionTable: +4 the regions, 0x10 bytes each with a vector of EEEffect*
    /// at +4 .. +8; +8 a region's size in tiles; +0x10 its width, +0x14 its height - a region at x * height + y)
    [value((ee)0x181720, (aoc)0x19563C)]
    static uint32 of_map_effect_regions;

    /// an effect's virtual Queue and PrepareQueue, its player (+0x20: whose alone it is when) its local-only byte (+0x2D) is 1
    [value((ee)9, (aoc)9)]
    static uint32 slot_effect_queue;

    [value((ee)11, (aoc)11)]
    static uint32 slot_effect_prepare;

    /// an effect's virtual Draw (EEROTerrain's draw calls it on the third queue's: EE 0x508390, AoC 0x5131A4)
    [value((ee)4, (aoc)4)]
    static uint32 slot_effect_draw;

    /// ... and the one EEROWater's draw calls on the fifth queue's (the flying pieces' EEE3DParticle.draw, the flat
    /// particles' EEE2DParticle.draw ...)
    [value((ee)6, (aoc)6)]
    static uint32 slot_effect_draw_water;

    [value((ee)0x20, (aoc)0x20)]
    static uint32 of_effect_player;

    [value((ee)0x2D, (aoc)0x2D)]
    static uint32 of_effect_local_only;

    /// the collection's lock over pick_list (a TSCriticalSection*; the AoC decompilation's gUnitPickerLock): the
    /// update walks the tiles inside it
    [address((ee)0x00912874, (aoc)0x00929014)]
    static block picker_lock;

    /// the draw lists' sort maps (std::map heads, 12 bytes each): the objects' (+0), the objects' see-through (+0xC),
    /// a third (+0x18, emptied with them), the trees' (+0x24), the trees' see-through (+0x30), a sixth (+0x3C) - the
    /// collection's opacity (EEROUnits.opacity) chooses between the first two of each, the draw goes through them
    [address((ee)0x008D2CB8, (aoc)0x008E9458)]
    static block sort_maps;

    /// the collection's walk over the visible tiles (the update 0x503B83 from the picker's lock to its Leave; the same
    /// instructions in AoC): its first, mov ecx, [picker_lock] (6 bytes) - collect.c's patch -, and the update's next
    /// after the walk
    [address((ee)0x00503E9F, (aoc)0x0050EDDA)]
    static code units_walk;

    [address((ee)0x005041F4, (aoc)0x0050F12F)]
    static code units_walk_end;

    /// the simulation's loop (RTSPhysics::Main, EE 0x5532FB) takes the world's write lock for its steps through
    /// EEPhysics' vf5 (EE 0x546B0A, AoC 0x552F29: the lock in ecx, a jmp to TSReadWriteLock::WriteLock), its steps
    /// (vf8) under it, and lets go through vf10: the return address the lock sees (after its call [eax+0x14], EE
    /// 0x55340E, AoC 0x56151B) - the units' collection copies the world when the steps let go of it (collect.c's copy;
    /// the other writers - the interface's, the lobby's, a load - only make it stale)
    [address((ee)0x00553411, (aoc)0x00561522)]
    static code step_write_return;

    /// the update's frame (ebp less these) as the walk reads it, the same in AoC: the render object, the local player,
    /// the map, the objects with a physics part counted (float, for the music), the info its fills get (the AoC
    /// decompilation's: the unit under the mouse +0, the camera's yaw +4, the fighting units +8, the frame +0xC, the
    /// ambient sound's turn +0x10), the doppelgangers met (a set: a building on several tiles), the objects met
    [value((ee)0x4, (aoc)0x4)]
    static uint32 walk_this;

    [value((ee)0x1C, (aoc)0x1C)]
    static uint32 walk_player;

    [value((ee)0x24, (aoc)0x24)]
    static uint32 walk_map;

    [value((ee)0x28, (aoc)0x28)]
    static uint32 walk_complex;

    [value((ee)0x3C, (aoc)0x3C)]
    static uint32 walk_info;

    [value((ee)0x68, (aoc)0x68)]
    static uint32 walk_doppelgangers;

    [value((ee)0x88, (aoc)0x88)]
    static uint32 walk_met;

    /// the engine's lock over the graphic objects' users (a TSCriticalSection*): EEGraphicObject.acquire takes it
    [address((ee)0x008D1D50, (aoc)0x008E8430)]
    static block graphics_lock;

    /// the map's GEViewport (its rectangle is game.select_rect, +0x10) +0xF0: the world into the camera (a
    /// GETransformation, 4 rows: the inverse of the camera's transformation at +0xB0 - GEViewport::SetCamera, at the
    /// camera's step)
    [address((ee)0x008D2858, (aoc)0x008E8FF8)]
    static block viewport_view;

    /// its operands (mov ecx, viewport_view) in the units' draw (EEROUnits.draw): a world point to the screen's pixels
    /// (0x50DD81, AoC 0x518676: the selected units' health bars, the building's footprint lines, the goal markers, the
    /// waypoints' lines), the depth range of the building being placed (0x50A4A1) and of the objects drawn over the
    /// rest (0x50B9A4) by their depth in the camera. The fourth (0x53C193: a sound's pan and volume by its place on
    /// the screen) isn't the draw's
    [address((ee)0x0050DD99, (aoc)0x0051868E)]
    [address((ee)0x0050A5F5, (aoc)0x00514E10)]
    [address((ee)0x0050BA99, (aoc)0x0051638E)]
    static code viewport_view_ops;

    /// THE UNITS' OPACITY (EEROUnits.opacity, the AoC decompilation's GetUnitOpacity; collect.c's port) reads these.
    /// The "show hidden units" mode (int; gRenderEnvironment.mShowHiddenUnits): 1 an obstacle or a moved unit hidden
    /// behind something (EEUnit.update_hidden) drawn see-through, 2 every obstacle
    [address((ee)0x009125C8, (aoc)0x00928D68)]
    static block show_hidden;

    /// float constants of its code: a hidden one's opacity; 1 (the cloak's full opacity, the depth range's numerator);
    /// a cloaked unit's opacity to an enemy (kCloakedOpacity); 0; how near the front plane a land building starts to fade
    /// (times the depth range's inverse); a tile's middle (0.5)
    [address((ee)0x0082C2F0, (aoc)0x00841350)]
    static block hidden_opacity;

    [address((ee)0x008254DC, (aoc)0x0083948C)]
    static block float_one;

    [address((ee)0x0082C314, (aoc)0x00849B04)]
    static block cloaked_opacity;

    [address((ee)0x00824E64, (aoc)0x00838EDC)]
    static block float_zero;

    [address((ee)0x0082C30C, (aoc)0x0084136C)]
    static block front_fade;

    [address((ee)0x00824AD0, (aoc)0x00838AAC)]
    static block float_half;

    /// int32: the units' detail mode - the record draw's bias for DrawModelHierarchy: 0 the graphics' detail_bias, 1
    /// half of it, another 1 (EEROUnits.draw_record)
    [address((ee)0x00919418, (aoc)0x00930898)]
    static block detail_mode;

    /// byte: the animation's frames blended - the record draw sets a model's fraction to the record's only while it is
    /// set (else 0: the frame alone)
    [address((ee)0x0091944F, (aoc)0x009308CF)]
    static block frame_blending;

    /// floats of the record draw: the alpha test's reference while the record's opacity is under its graphics'
    /// alpha_ref; the opacity above which it writes the depth (SetZBuffer 3, else 2: tested, not written)
    [address((ee)0x0082C414, (aoc)0x00841BA4)]
    static block alpha_ref_low;

    [address((ee)0x0082C418, (aoc)0x00841BA8)]
    static block depth_write_opacity;

    /// the unit type whose record's tint becomes its model's first material's colour (the record draw, after the
    /// player's colour)
    [value((ee)0x104, (aoc)0x104)]
    static uint32 tinted_type;

    /// float: 1 less cloaked_opacity (kCloakedOpacityRange, made at the start), the cloak's range
    [address((ee)0x009128C0, (aoc)0x00964498)]
    static block cloaked_range;

    /// the GEViewport its land buildings fade by (the AoC decompilation's gViewport; not the map's, viewport_view's):
    /// its camera's inverse at +0xF0 (opacity_view_inverse), its front and rear clipping distances at +0x264 / +0x270
    /// (of_viewport_near, of_viewport_far)
    [address((ee)0x00919470, (aoc)0x009308F0)]
    static block opacity_viewport;

    [value((ee)0xF0, (aoc)0xF0)]
    static uint32 of_viewport_inverse;

    /// GEViewport: the direction its camera looks along (3 floats; SetCamera writes it after the transformation and its
    /// inverse - the camera's axis the side planes' depth runs along)
    [value((ee)0x230, (aoc)0x230)]
    static uint32 of_viewport_look;

    /// the exe's import slots of GETransformation::Apply (thiscall on the transformation: a GE3DPoint in, one out) and
    /// GETerrainMesh::GetMeshZ (thiscall on the mesh: x, y; the ground's height, a float on the FPU's stack)
    [import_slot("Low-Level Engine.dll", "?Apply@GETransformation@@QBEXABVGE3DPoint@@AAV2@@Z")]
    [address((ee)0x008231C4, (aoc)0x008371C0)]
    static block iat_transform_apply;

    [import_slot("Low-Level Engine.dll", "?GetMeshZ@GETerrainMesh@@QBEMMM@Z")]
    [address((ee)0x0082327C, (aoc)0x00837278)]
    static block iat_mesh_z;

    /// the camera's move's look-at height (0x51D5AF, AoC 0x52816E, within game.camera_lift_reach): call [GetMeshZ] under
    /// the look-at, 0.4 (0x82C6D4) added - its only call there
    [address((ee)0x0051D6E9, (aoc)0x005282A8)]
    static code call_camera_lift_z;

    /// the camera's go-to's look-at height (0x51EC85, AoC's by the same bytes: a jump to a spot - the minimap, the
    /// pipe's camera x y, a unit followed): call [GetMeshZ] under the spot, 0.4 added the same way
    [address((ee)0x0051ED59, (aoc)0x00529918)]
    static code call_camera_goto_z;

    /// the eye's floor in the camera's transformation (0x51CC45, AoC 0x527804): call [GetMeshZ] under the eye, the eye
    /// put 0.4 (0x82C6D4) over it when lower - then over 0.4 too unless the camera is on a unit (EECameraControl
    /// follow_unit, lock_unit), the free camera or a cinematic's path; over the sea the seabed's height
    [address((ee)0x0051CD1B, (aoc)0x005278DA)]
    static code call_camera_eye_z;

    /// ... its second call there, under the eye again after the transformation is made: the eye put on that height
    [address((ee)0x0051CDCD, (aoc)0x0052798C)]
    static code call_camera_eye_z_2;

    /// the point on the map under the cursor (0x66326E, AoC 0x67A77A - the placement ghosts' preview 0x5F4DDA, the right
    /// button's press): the cursor's ray met with the ground, else the middle of the tile its ray meets the plane in,
    /// and call [GetMeshZ] there - a tile past the map's edge as well, which the engine reads outside its mesh
    /// (engine+3b72c)
    [address((ee)0x006632DA, (aoc)0x0067A7E6)]
    static code call_cursor_ground_z;

    /// a unit's script state while it dies and rots (EEUnitAction.id; the AoC decompilation's kActionUnitRotting): the
    /// opacity is its rot_ms over its type's rot_time
    [value((ee)0x1772, (aoc)0x1772)]
    static uint32 state_rotting;

    /// EEUnit.hidden_flags' moved bit (kHiddenFlagMoved)
    [value((ee)0x10, (aoc)0x10)]
    static uint32 hidden_moved;

    /// THE UNITS' VIEW TEST (EEROUnits.drawn, the AoC decompilation's IsUnitDrawn; collect.c's port) reads these. The
    /// camera's yaw (float; gRenderEnvironment.mCameraYaw): an object without a complex unit (a remembered one, a
    /// tree) is tested turned to it
    [address((ee)0x009125C4, (aoc)0x00928D64)]
    static block camera_yaw;

    /// float 0.125: a tree's shift off its tile's middle by its id (id % 3 - 1, id / 3 % 3 - 1, times its size and this)
    [address((ee)0x0082B380, (aoc)0x0084014C)]
    static block tree_shift;

    /// a unit's script state once dead (EEUnitAction.id; kActionDead): not drawn
    [value((ee)0x1773, (aoc)0x1773)]
    static uint32 state_dead;

    /// the type of a path point (kUnitTypePathPoint): not drawn but as a complex unit's
    [value((ee)0xDF, (aoc)0xDF)]
    static uint32 type_path_point;

    /// the exe's import slots of Low-Level Engine.dll's GETransformation::SetOrientationYPR (thiscall: yaw, pitch, roll),
    /// its operator= (thiscall: the other; returns this), GEPhysicalModel::SetModel (thiscall: a GEModel) and its
    /// destructor - the view test's own physical model (0x4C bytes: a GETransformation, the model +0x40, the scale
    /// +0x44, the frame +0x48) and transformation, on its stack
    [import_slot("Low-Level Engine.dll", "?SetOrientationYPR@GETransformation@@QAEXMMM@Z")]
    [address((ee)0x00823408, (aoc)0x0083739C)]
    static block iat_set_orientation;

    [import_slot("Low-Level Engine.dll", "??4GETransformation@@QAEAAV0@ABV0@@Z")]
    [address((ee)0x008232F4, (aoc)0x0083738C)]
    static block iat_transform_assign;

    [import_slot("Low-Level Engine.dll", "?SetModel@GEPhysicalModel@@QAEXPAVGEModel@@@Z")]
    [address((ee)0x00823848, (aoc)0x00837818)]
    static block iat_set_model;

    [import_slot("Low-Level Engine.dll", "??1GEPhysicalModel@@QAE@XZ")]
    [address((ee)0x0082384C, (aoc)0x0083781C)]
    static block iat_model_free;

    /// GEModel::PrepareTransforms (thiscall on the model): its transform and its children's from their frames before a
    /// draw - the exe calls it through this slot alone (49 places: the units' draw, the effects' ...)
    [import_slot("Low-Level Engine.dll", "?PrepareTransforms@GEModel@@QAEXXZ")]
    [address((ee)0x00823748, (aoc)0x00837708)]
    static block iat_prepare_transforms;

    [import_slot("Low-Level Engine.dll", "??0GETransformation@@QAE@XZ")]
    [address((ee)0x00823254, (aoc)0x00837250)]
    static block iat_transform_new;

    [value((ee)0x4C, (aoc)0x4C)]
    static uint32 size_physical_model;

    [value((ee)0x40, (aoc)0x40)]
    static uint32 of_physical_model_model;

    [value((ee)0x44, (aoc)0x44)]
    static uint32 of_physical_model_scale;

    [value((ee)0x48, (aoc)0x48)]
    static uint32 of_physical_model_frame;

    /// THE UNITS' FILL (EEROUnits' FillUnit, EE 0x502622, AoC 0x50D3AD; collect.c's port uc_fill) reads and writes
    /// these. The ambient sounds' (thiscall ambient_add / ambient_add_object on it, while the update's info asks: its
    /// turn, +0x10)
    [address((ee)0x009174E4, (aoc)0x0092F5D4)]
    static block ambient_sounds;

    /// a vector of unit ids (the first at +4, the end at +8): a unit in it gets its health bar drawn [guess: what
    /// adds them]
    [address((ee)0x008D2A90, (aoc)0x008E9230), guess]
    static block bar_ids;

    /// a vector of the records whose health bars are drawn (vector_push adds one)
    [address((ee)0x008D2D10, (aoc)0x008E94B0)]
    static block bar_records;

    /// the record of the local player's unit under the mouse (ui_unit), and of another player's (its owner's name
    /// in hover_name); show_labels: the stats' name into the record of the info's picked unit also when not the
    /// player's [guess]
    [address((ee)0x00912530, (aoc)0x00928CD0)]
    static block ui_record;

    [address((ee)0x009128A4, (aoc)0x00929044)]
    static block hover_record;

    [address((ee)0x00912890, (aoc)0x00929030)]
    static block hover_name;

    [address((ee)0x00912D60, (aoc)0x00929510), guess]
    /// a flag: the fill copies the stats' name into the record of the info's picked unit while it is set and the unit is not the player's
    static block show_labels;

    /// the selection circles' size (int): 0 the type's mark_size, 1 twice the sight, 2 twice the range
    [address((ee)0x009128D0, (aoc)0x0092906C)]
    static block circle_mode;

    /// byte: count the fighting units for the music (the update's info +8: one more for each unit whose goal's state
    /// is 2, 3 or 11)
    [address((ee)0x0091945F, (aoc)0x009308E0)]
    static block music_counts;

    /// float: a path marker is drawn at least this high
    [address((ee)0x009125B0, (aoc)0x00928D50)]
    static block marker_min_z;

    /// float constants of the fill's code: the tint's fourth value, a full bar (1), a path marker's colour step (by
    /// its target's id), the tilt's offset off the arc cosine
    [address((ee)0x008257CC, (aoc)0x00839784)]
    static block tint_alpha;

    [address((ee)0x00827B3C, (aoc)0x0083C324)]
    static block bar_full;

    [address((ee)0x0082C370, (aoc)0x008413C8)]
    static block marker_color_step;

    [address((ee)0x00825984, (aoc)0x0083C008)]
    static block tilt_offset;

    /// AoC's: how far its building sites of two types (0x302, 0x31F) are drawn sunk
    [address((ee)none, (aoc)0x008CC9FC)]
    static block sink_302;

    [address((ee)none, (aoc)0x008CCA00)]
    static block sink_31f;

    /// the gate's class the fill casts a gate's type to (__RTDynamicCast's type descriptors: from, to)
    [address((ee)0x008A0A98, (aoc)0x008B6700)]
    static block rtti_unit_class;

    [address((ee)0x008A0AB8, (aoc)0x008B6720)]
    static block rtti_gate_class;

    /// GETerrainMesh (the map's +0x1C): the rows of tiles it has (a count, then a row's first x and its count, 0xC
    /// each); EEMap: a row's tiles' light (0xC each: the first x, the data +8; 4 bytes a tile, the fill tests the
    /// fourth)
    [value((ee)0x17C6D0, (aoc)0x1905DC)]
    static uint32 of_mesh_rows_n;

    [value((ee)0x17B57C, (aoc)0x18F480)]
    static uint32 of_mesh_rows;

    [value((ee)0x17B598, (aoc)0x18F49C)]
    static uint32 of_map_light_rows;

    /// the player's selected group (EEPlayer.ui_group): its vf3, thiscall(group, unit) - whether the unit is in it (the
    /// fill draws the health bars of one that is)
    [value((ee)3, (aoc)3)]
    static uint32 slot_group_contains;

    /// EEComplexUnit.producing's nothing
    [value((ee)100000, (aoc)100000)]
    static uint32 producing_none;

    /// the exe's import slots of UWideString::operator=, GETransformation::Apply (a GEVector), UMArcCos and
    /// GETransformation::Scale (x, y, z)
    [import_slot("Low-Level Engine.dll", "??4UWideString@@QAEAAV0@ABV0@@Z")]
    [address((ee)0x008231D0, (aoc)0x008371CC)]
    static block iat_wstring_assign;

    /// GEText's constructor (thiscall(text, font), on game_new(size_text)) and ComputeTextExtent (after its string
    /// is set): the attributes' numbers, 0x65105F and 0x65116A
    [import_slot("Low-Level Engine.dll", "??0GEText@@QAE@PAVGEFont@@@Z")]
    [address((ee)0x008237B4, (aoc)0x0083778C)]
    static block iat_text_new;

    [import_slot("Low-Level Engine.dll", "?ComputeTextExtent@GEText@@AAEXXZ")]
    [address((ee)0x008237AC, (aoc)0x00837784)]
    static block iat_text_compute_extent;

    [import_slot("Low-Level Engine.dll", "?Apply@GETransformation@@QBEXABVGEVector@@AAV2@@Z")]
    [address((ee)0x008233FC, (aoc)0x00837394)]
    static block iat_transform_apply_vector;

    [import_slot("Low-Level Engine.dll", "?UMArcCos@@YAMM@Z")]
    [address((ee)0x008237E4, (aoc)0x00837754)]
    static block iat_arc_cos;

    [import_slot("Low-Level Engine.dll", "?Scale@GETransformation@@QAEXMMM@Z")]
    [address((ee)0x008237DC, (aoc)0x008377B4)]
    static block iat_transform_scale;

    /// THE TREES' FILL (EEROUnits' FillObject; collect.c uc_fill_tree): the trees' health bars' records (a vector,
    /// vector_push_small adds one), the sway's clock (int), the scale's step by id, the sway's step
    [address((ee)0x008D2D20, (aoc)0x008E94C0)]
    static block tree_bar_records;

    [address((ee)0x009128E8, (aoc)0x00929084)]
    static block sway_clock;

    [address((ee)0x0082C2F4, (aoc)0x00841354)]
    static block tree_scale_step;

    [address((ee)0x0082C2E4, (aoc)0x00841344)]
    static block sway_step;

    /// the exe's import slot of GETransformation::SetPosition (x, y, z); UMCos's is game.iat_cos
    [import_slot("Low-Level Engine.dll", "?SetPosition@GETransformation@@QAEXMMM@Z")]
    [address((ee)0x00823414, (aoc)0x008373B0)]
    static block iat_set_position;

    /// EEUnit.resource_type's wood (EE's trees' fill hands only a wood tree to the ambient sounds)
    [value((ee)3, (aoc)3)]
    static uint32 resource_wood;

    /// EEUnit.resource's food (kResourceFood): an animal or a bush of the gaia player with food left is drawn on a
    /// tile the player hasn't in sight (its fog) as long as it has a complex unit and isn't a citizen
    [value((ee)2, (aoc)2)]
    static uint32 resource_food;

    /// THE DOPPELGANGERS' FILLS (EEROUnits.fill_doppelganger, fill_doppelganger_object; collect.c uc_fill_dopp,
    /// uc_fill_dopp_tree): the exe's import slot of GETransformation::MakeIdentity - a remembered building without a
    /// pose of its own starts from it
    [import_slot("Low-Level Engine.dll", "?MakeIdentity@GETransformation@@QAEXXZ")]
    [address((ee)0x008232F0, (aoc)0x0083772C)]
    static block iat_make_identity;

    /// THE GHOSTS' FILL (EEROUnits.fill_ghosts; collect.c uc_fill_ghosts): the placement ghosts - the world's vector of
    /// EEGhostUnit* (EEGhostUnit::Create, ghost_unit.create, fills it: a building being placed, an airport's runways,
    /// a granary's farms), their lock (a TSCriticalSection*), whether they changed since (a byte: the preview sets it,
    /// the fill makes records only then), the frame's vector of their records (0x420 each: an ee_draw_record, then
    /// float[12][12] the footprint's corner heights, uint8[12][12] its cells, the tile x, y; push_back
    /// ghost_record_push), the lift over the ground every record gets (a float, 0.001)
    [address((ee)0x00918CC0, (aoc)0x00931700)]
    static block ghost_units;

    [address((ee)0x00918E18, (aoc)0x00931858)]
    static block ghost_lock;

    [address((ee)0x00941444, (aoc)0x00963240)]
    static block ghosts_changed;

    [address((ee)0x008D2D00, (aoc)0x008E94A0)]
    static block ghost_records;

    [address((ee)0x00827AC4, (aoc)0x0083C2A4)]
    static block ghost_lift;

    /// a ghost record's size and its parts' offsets
    [value((ee)0x420, (aoc)0x420)]
    static uint32 size_ghost_record;

    [value((ee)0x148, (aoc)0x148)]
    static uint32 of_ghost_record_heights;

    [value((ee)0x388, (aoc)0x388)]
    static uint32 of_ghost_record_cells;

    [value((ee)0x418, (aoc)0x418)]
    static uint32 of_ghost_record_tile;
}

/// the game's functions engine_display.c wraps, by the names the C side gives them
[c_prefix("")]
static unsafe class engine_display_functions
{
    /// thiscall(the collection's set of the doppelgangers met (walk_doppelgangers), found: its node, &the doppelganger):
    /// find - the set's head (+4) when not met (std::set; AoC's is a shared copy far off, 0x42B588). A set of pointers:
    /// the view test (EEROUnits.drawn) keeps the objects met (walk_met) in one too, with the same two functions
    [address((ee)0x005050BD, (aoc)0x0042B588), thiscall]
    static extern void* doppelganger_set_find(void* set, void** found, EEDoppelganger** d);

    /// the fill's helpers. thiscall(engine_display.ambient_sounds, a complex unit / an object): it into the ambient
    /// sounds' turn
    [address((ee)0x0051A4C5, (aoc)0x00524D63), thiscall]
    static extern void ambient_add(void* sounds, EEUnit* cu);

    [address((ee)0x00506249, (aoc)0x00524E80), thiscall]
    static extern void ambient_add_object(void* sounds, EEUnit* u);

    /// MSVC's vector: thiscall(v, n, value) resize (a 4-byte value); thiscall(v) clear; thiscall(v, &value) push_back
    [address((ee)0x004D0945, (aoc)0x0041D79B), thiscall]
    static extern void vector_resize(void* v, uint32 n, uint32 value);

    [address((ee)0x00526AFF, (aoc)0x005B5772), thiscall]
    static extern void vector_clear(void* v);

    [address((ee)0x00504F0A, (aoc)0x0050FDA9), thiscall]
    static extern void vector_push(void* v, void** value);

    /// the sort maps' insert: thiscall(map, found: 8 bytes, a pair {key, record})
    [address((ee)0x0044F431, (aoc)0x0051005E), thiscall]
    static extern void sort_map_insert(void* map, void** found, void** pair);

    /// a sort map emptied (thiscall on the map: erase(begin, end) - every node given to operator delete, the head
    /// emptied), the objects' maps' type (sort_maps +0, +0xC, +0x18) and the trees' (+0x24, +0x30, +0x3C): the units'
    /// update's six calls at its start and scene_release's six - collect_maps.c's hooks keep the nodes for the next
    /// update's maps instead
    [address((ee)0x00504E82, (aoc)0x0050FD21), thiscall]
    [call_site("units_maps_clear", (ee)0x00503CC7, (aoc)0x0050EC02)]
    [call_site("units_maps_clear", (ee)0x00503CDB, (aoc)0x0050EC16)]
    [call_site("units_maps_clear", (ee)0x00503CEF, (aoc)0x0050EC2A)]
    [call_site("units_maps_clear", (ee)0x005043D0, (aoc)0x0050F30B)]
    [call_site("units_maps_clear", (ee)0x005043E4, (aoc)0x0050F31F)]
    [call_site("units_maps_clear", (ee)0x005043F8, (aoc)0x0050F333)]
    static extern void sort_map_clear(void* map);

    [address((ee)0x00504E96, (aoc)0x0050FD35), thiscall]
    [call_site("units_trees_clear", (ee)0x00503CBD, (aoc)0x0050EBF8)]
    [call_site("units_trees_clear", (ee)0x00503CD1, (aoc)0x0050EC0C)]
    [call_site("units_trees_clear", (ee)0x00503CE5, (aoc)0x0050EC20)]
    [call_site("units_trees_clear", (ee)0x005043C6, (aoc)0x0050F301)]
    [call_site("units_trees_clear", (ee)0x005043DA, (aoc)0x0050F315)]
    [call_site("units_trees_clear", (ee)0x005043EE, (aoc)0x0050F329)]
    static extern void sort_map_clear_trees(void* map);

    /// an effects' queue (std::map from a texture to a deque of EEEffect*, 12 bytes: engine_display.effect_queues): made,
    /// emptied (the deques and nodes; the effects' references are the caller's)
    [address((ee)0x00521704, (aoc)0x0056D077), thiscall]
    static extern void effect_queue_new(void* queue);

    [address((ee)0x00504FC8, (aoc)0x0050FE93), thiscall]
    static extern void effect_queue_clear(void* queue);

    /// an object's reference given back (RTSObject: the count at +4, its slot 13 at the last): plain, not interlocked -
    /// inside the world's lock only
    [address((ee)0x004FCAD3, (aoc)0x00401DB4), thiscall]
    static extern void object_release(void* o);

    /// THE EFFECTS' DRAW (EEROWater's draw, after the water's surface; render_effects.c draws it the same): the light
    /// off (the ambient intensity 0, the lights removed, no lighting), the fog of the frame (on with its colour and range,
    /// off with the camera fixed), and a flying piece's light (lighting on, the scene's ambient colour and intensity, at
    /// night its lights)
    [address((ee)0x00504881, (aoc)0x0050F6DE), cdecl]
    static extern void effects_unlit();

    [address((ee)0x005047B2, (aoc)0x0050F60F), cdecl]
    static extern void effects_fog();

    [address((ee)0x00504BA4, (aoc)0x0050FA01), cdecl]
    static extern void effects_lit();

    /// the sprites' batch of a queue's node (the flat particles add their four corners to it, 0x800 vertices at most):
    /// begun with the node's texture (its references + 2), drawn, ended (the texture's references given back)
    [address((ee)0x004F842F, (aoc)0x00502724), cdecl]
    static extern void sprites_begin(GETexture* texture);

    [address((ee)0x004F9716, (aoc)0x00503F64), cdecl]
    static extern void sprites_flush();

    [address((ee)0x004F8C2B, (aoc)0x00502F20), cdecl]
    static extern void sprites_end();

    /// EEReleaseScene: the frame's lists, the effects' queues and the picker emptied (a game's end, a load): the graphics
    /// thread's two calls of it; collect_copy.c gives back what the simulation's effects' queues hold first
    [address((ee)0x005042FE, (aoc)0x0050F239), cdecl]
    [call_site("scene_release", (ee)0x004FED15, (aoc)0x00509828)]
    [call_site("scene_release", (ee)0x004FEE3B, (aoc)0x0050994E)]
    static extern void scene_release();

    /// thiscall(engine_display.pick_list, the unit, its record, its opacity): it into the list the mouse picks from
    [address((ee)0x0050F6E2, (aoc)0x00519FFB), thiscall]
    static extern void pick_list_add(void* list, EEUnit* u, void* record, float32 opacity);

    /// thiscall(map, float pos[3], float out[3]): out the point on the ground under pos (its z when off the mesh)
    [address((ee)0x004C0201, (aoc)0x004C0894), thiscall]
    static extern void ground_point(void* map, float32* pos, float32* @out);

    /// thiscall(a path marker's target's complex unit, x, y, float** at): where the marker at tile x, y is drawn on it
    [address((ee)0x005EDB5E, (aoc)0x005FBC3B), thiscall]
    static extern uint8 marker_place(EEUnit* target, int32 x, int32 y, float32** at);

    /// MSVC's __RTDynamicCast(object, 0, from, to, 0) and the gate's class's test of a complex unit (thiscall on the
    /// cast type) [guess: what it tests - drawn open]
    [address((ee)0x00683720, (aoc)0x0069D180), cdecl]
    static extern void* rt_dynamic_cast(void* o, int32 vf_delta, void* from, void* to, int32 is_ref);

    [address((ee)0x00414C14, (aoc)0x0041076F), thiscall, guess]
    static extern uint8 gate_drawn_open(void* gate_class, EEUnit* cu);

    /// AoC's: EERenderObject::DrawGroundCircle (thiscall on the collection: a transformation, a radius, a mode) and
    /// EEUnit::GetLineOfSight (thiscall: a float) - the AoC decompilation's names
    [address((ee)none, (aoc)0x0050BBA4), thiscall]
    static extern void ground_circle(void* collection, float32* at, float32 radius, int32 mode);

    [address((ee)none, (aoc)0x005F9DCB), thiscall]
    static extern float32 line_of_sight(EEUnit* cu);

    /// the trees' fill's: thiscall(engine_display.ambient_sounds, a tree) into the ambient sounds' turn (AoC's the
    /// object's, ambient_add_object); cdecl(tile): a tree on it (its objects' types' is_tree); push_back into
    /// tree_bar_records' vector type
    [address((ee)0x0051A5D5, (aoc)0x00524E80), thiscall]
    static extern void ambient_add_tree(void* sounds, EEUnit* u);

    [address((ee)0x00502200, (aoc)0x0050CF98), cdecl]
    static extern uint8 tile_has_tree(ee_tile* t);

    [address((ee)0x00504F36, (aoc)0x0050FDD5), thiscall]
    static extern void vector_push_small(void* v, void** value);

    /// thiscall(ghost_records, the record): push_back (a copy: its vectors and label copied)
    [address((ee)0x00504EAA, (aoc)0x0050FD49), thiscall]
    static extern void ghost_record_push(void* v, void* record);

    /// thiscall(the same set, found: 8 bytes - its node, then a byte: 1 inserted, 0 there before -, &the doppelganger):
    /// insert (ret 8; the pair std::set::insert returns, through the hidden pointer)
    [address((ee)0x00505007, (aoc)0x0050FED2), thiscall]
    static extern void* doppelganger_set_insert(void* set, void** found, EEDoppelganger** d);
}
