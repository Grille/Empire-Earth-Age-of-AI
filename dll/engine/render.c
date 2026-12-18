// The mod's own renderer ([display] renderer = own; docs/renderer.md): the DirectDraw 7 / Direct3D 7 the display DLLs
// call, on Direct3D 11, instead of the ddraw.dll in the game folder (a wrapper: DDrawCompat covers the game window
// with its own - screenshots, recording and the game's warning dialogs fail -, GOG's dgVoodoo halves the frame rate).
// Only the calls the game makes are implemented (measured by the probe, dll/test/dxprobe.c); every other method logs
// once ("# render: X.Y not implemented") and returns E_NOTIMPL, so a call nobody measured shows up at once.
//
// The objects are C structs whose first field is the vtable; a vtable is an array filled from k_rd_args (each method's
// argument count with its this pointer - a stdcall method pops them, so the stub of a method that isn't implemented
// must know them) with a logging stub per slot, then the implemented methods over it. The display DLLs' import of
// DirectDrawCreateEx (and of the enumeration) is replaced at their load. Windowed / borderless only (the mod's
// display mode): the game never presents itself there - the mod's ShowScene hook calls render_present, which draws
// the render target into the window's swap chain (present_d3d.c) without reading it back.
//
// Surfaces: CPU memory for everything the game writes (system memory surfaces, the UI's sprites, textures and their
// mip levels), uploaded to a Direct3D 11 texture when the GPU needs it and the pixels changed (B8G8R8A8: 16-bit
// formats are converted on the way); the render target and the depth buffer live on the GPU, a lock reads the target
// back (only what is locked) and writes it again at the unlock. All under one lock: the device context is single
// threaded, the game and the mod's own code call from more than one thread.
// render_3d.c: Direct3D 7, the device, vertex buffers.
// Linux and macOS have no DirectDraw or Direct3D: the renderer is Windows only (the #else at the end: what other files
// call of it, doing nothing). render_3d.c is included outside the #if: its files give their own stand-ins.

#ifdef _WIN32
// g_rd_on: display.c (its present path asks it first)
// g_rd_cs: display.c (its pipe command "profile stacks" names the owner)
#define RD_LOCK() EnterCriticalSection(&g_rd_cs)
internal volatile LONG g_rd_churn;   // surfaces made and freed so far: a frame after some doesn't wait for the screen (render_present)
#define RD_UNLOCK() LeaveCriticalSection(&g_rd_cs)

enum { RDI_DD, RDI_SURF, RDI_D3D, RDI_DEV, RDI_VB, RDI_N };
internal const char *const k_rd_iface[RDI_N] = { "DirectDraw7", "Surface7", "Direct3D7", "Device7", "VertexBuffer7" };
internal const char *const k_rd_dd[] = { "QueryInterface", "AddRef", "Release", "Compact", "CreateClipper",
    "CreatePalette", "CreateSurface", "DuplicateSurface", "EnumDisplayModes", "EnumSurfaces", "FlipToGDISurface",
    "GetCaps", "GetDisplayMode", "GetFourCCCodes", "GetGDISurface", "GetMonitorFrequency", "GetScanLine",
    "GetVerticalBlankStatus", "Initialize", "RestoreDisplayMode", "SetCooperativeLevel", "SetDisplayMode",
    "WaitForVerticalBlank", "GetAvailableVidMem", "GetSurfaceFromDC", "RestoreAllSurfaces", "TestCooperativeLevel",
    "GetDeviceIdentifier", "StartModeTest", "EvaluateMode" };
internal const char *const k_rd_surf[] = { "QueryInterface", "AddRef", "Release", "AddAttachedSurface",
    "AddOverlayDirtyRect", "Blt", "BltBatch", "BltFast", "DeleteAttachedSurface", "EnumAttachedSurfaces",
    "EnumOverlayZOrders", "Flip", "GetAttachedSurface", "GetBltStatus", "GetCaps", "GetClipper", "GetColorKey", "GetDC",
    "GetFlipStatus", "GetOverlayPosition", "GetPalette", "GetPixelFormat", "GetSurfaceDesc", "Initialize", "IsLost",
    "Lock", "ReleaseDC", "Restore", "SetClipper", "SetColorKey", "SetOverlayPosition", "SetPalette", "Unlock",
    "UpdateOverlay", "UpdateOverlayDisplay", "UpdateOverlayZOrder", "GetDDInterface", "PageLock", "PageUnlock",
    "SetSurfaceDesc", "SetPrivateData", "GetPrivateData", "FreePrivateData", "GetUniquenessValue",
    "ChangeUniquenessValue", "SetPriority", "GetPriority", "SetLOD", "GetLOD" };
internal const char *const k_rd_d3d[] = { "QueryInterface", "AddRef", "Release", "EnumDevices", "CreateDevice",
    "CreateVertexBuffer", "EnumZBufferFormats", "EvictManagedTextures" };
internal const char *const k_rd_dev[] = { "QueryInterface", "AddRef", "Release", "GetCaps", "EnumTextureFormats",
    "BeginScene", "EndScene", "GetDirect3D", "SetRenderTarget", "GetRenderTarget", "Clear", "SetTransform",
    "GetTransform", "SetViewport", "MultiplyTransform", "GetViewport", "SetMaterial", "GetMaterial", "SetLight",
    "GetLight", "SetRenderState", "GetRenderState", "BeginStateBlock", "EndStateBlock", "PreLoad", "DrawPrimitive",
    "DrawIndexedPrimitive", "SetClipStatus", "GetClipStatus", "DrawPrimitiveStrided", "DrawIndexedPrimitiveStrided",
    "DrawPrimitiveVB", "DrawIndexedPrimitiveVB", "ComputeSphereVisibility", "GetTexture", "SetTexture",
    "GetTextureStageState", "SetTextureStageState", "ValidateDevice", "ApplyStateBlock", "CaptureStateBlock",
    "DeleteStateBlock", "CreateStateBlock", "Load", "LightEnable", "GetLightEnable", "SetClipPlane", "GetClipPlane",
    "GetInfo" };
internal const char *const k_rd_vb[] = { "QueryInterface", "AddRef", "Release", "Lock", "Unlock", "ProcessVertices",
    "GetVertexBufferDesc", "Optimize", "ProcessVerticesStrided" };
internal const char *const *const k_rd_names[RDI_N] = { k_rd_dd, k_rd_surf, k_rd_d3d, k_rd_dev, k_rd_vb };
internal const int k_rd_slots[RDI_N] = { 30, 49, 8, 49, 9 };
// each method's arguments with this (ddraw.h, d3d.h): what its stub pops
internal const uint8_t k_rd_args[RDI_N][49] = {
    { 3, 1, 1, 1, 4, 5, 4, 3, 5, 5, 1, 3, 2, 3, 2, 2, 2, 2, 2, 1, 3, 6, 3, 4, 3, 1, 1, 3, 4, 3 },
    { 3, 1, 1, 2, 2, 6, 4, 6, 3, 3, 4, 3, 3, 2, 2, 2, 3, 2, 2, 3, 2, 2, 2, 3, 1, 5, 2, 1, 2, 3, 3, 2, 2, 6, 2, 3, 2,
      2, 2, 3, 5, 4, 2, 2, 1, 2, 2, 2, 2 },
    { 3, 1, 1, 3, 4, 4, 4, 1 },
    { 3, 1, 1, 2, 3, 1, 1, 2, 3, 2, 7, 3, 3, 2, 3, 2, 2, 2, 3, 3, 3, 3, 1, 2, 2, 6, 8, 2, 2, 6, 8, 6, 8, 6, 3, 3, 4,
      4, 2, 2, 2, 2, 3, 6, 3, 3, 3, 3, 4 },
    { 3, 1, 1, 4, 1, 8, 2, 3, 8 },
};
internal void *g_rd_vt[RDI_N][49];
internal volatile LONG g_rd_told[RDI_N][49];

// the stubs' call: logged once per method, with its caller - the method's return address, after the id the stub pushed:
// the frame's [ebp + 12], past the saved ebp, the return into the stub and the id (&id is a copy: -mstackrealign)
internal void __cdecl rd_unimplemented(uint32_t id) {
    int i = (int)(id >> 8), s = (int)(id & 0xFF);
    if (i < RDI_N && s < 49 && !InterlockedExchange(&g_rd_told[i][s], 1)) {
        char at[160];
        crash_addr(at, sizeof at, ((const uintptr_t *)__builtin_frame_address(0))[3]);
        log_locked("# render: %s.%s not implemented (called from %s)\n", k_rd_iface[i], k_rd_names[i][s], at);
    }
}
// push id; call rd_unimplemented; add esp, 4; mov eax, E_NOTIMPL; ret 4 * args
internal int rd_vtables(void) {
    uint8_t *code = VirtualAlloc(NULL, 4096, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!code) return 0;
    uint8_t *p = code;
    for (int i = 0; i < RDI_N; i++)
        for (int s = 0; s < k_rd_slots[i]; s++) {
            g_rd_vt[i][s] = p;
            p[0] = 0x68; *(uint32_t *)(p + 1) = (uint32_t)(i << 8 | s);
            p[5] = 0xE8; *(int32_t *)(p + 6) = (int32_t)((uintptr_t)rd_unimplemented - (uintptr_t)(p + 10));
            p[10] = 0x83, p[11] = 0xC4, p[12] = 0x04;
            p[13] = 0xB8; *(uint32_t *)(p + 14) = (uint32_t)E_NOTIMPL;
            p[18] = 0xC2; *(uint16_t *)(p + 19) = (uint16_t)(4 * k_rd_args[i][s]);
            p += 24;
        }
    FlushInstructionCache(GetCurrentProcess(), code, 4096);
    return 1;
}

// ---- pixel formats ----
enum { RF_NONE, RF_XRGB8888, RF_ARGB8888, RF_RGB565, RF_XRGB1555, RF_ARGB1555, RF_ARGB4444, RF_Z16, RF_Z24, RF_Z32 };
internal int rf_bytes(int f) { return f == RF_XRGB8888 || f == RF_ARGB8888 || f == RF_Z24 || f == RF_Z32 ? 4 : 2; }
internal void rf_pixel_format(int f, DDPIXELFORMAT *pf) {
    memset(pf, 0, sizeof *pf);
    pf->dwSize = sizeof *pf;
    switch (f) {
    case RF_Z16: case RF_Z24: case RF_Z32:
        pf->dwFlags = DDPF_ZBUFFER;
        pf->dwZBufferBitDepth = f == RF_Z16 ? 16 : 32;
        pf->dwZBitMask = f == RF_Z16 ? 0xFFFF : f == RF_Z24 ? 0xFFFFFF : 0xFFFFFFFF;
        if (f == RF_Z24) pf->dwZBufferBitDepth = 32;   // D24X8: 24 bits of depth in 32
        return;
    }
    pf->dwFlags = DDPF_RGB;
    pf->dwRGBBitCount = (DWORD)rf_bytes(f) * 8;
    static const DWORD masks[][4] = {   // r g b a by format
        { 0, 0, 0, 0 }, { 0xFF0000, 0xFF00, 0xFF, 0 }, { 0xFF0000, 0xFF00, 0xFF, 0xFF000000 }, { 0xF800, 0x7E0, 0x1F, 0 },
        { 0x7C00, 0x3E0, 0x1F, 0 }, { 0x7C00, 0x3E0, 0x1F, 0x8000 }, { 0xF00, 0xF0, 0xF, 0xF000 } };
    pf->dwRBitMask = masks[f][0]; pf->dwGBitMask = masks[f][1]; pf->dwBBitMask = masks[f][2];
    pf->dwRGBAlphaBitMask = masks[f][3];
    if (masks[f][3]) pf->dwFlags |= DDPF_ALPHAPIXELS;
}
// the bits a colour key compares: colour only (DirectDraw ignores the unused X bits - the cursor's key 0xFF is blue)
internal uint32_t rf_key_mask(int f) {
    return f == RF_XRGB8888 || f == RF_ARGB8888 ? 0xFFFFFFu : f == RF_RGB565 ? 0xFFFFu : f == RF_ARGB4444 ? 0x0FFFu : 0x7FFFu;
}
internal int rf_from(const DDPIXELFORMAT *pf) {
    if (pf->dwFlags & DDPF_ZBUFFER)
        return pf->dwZBufferBitDepth == 16 ? RF_Z16 : pf->dwZBitMask == 0xFFFFFF ? RF_Z24 : RF_Z32;
    if (!(pf->dwFlags & DDPF_RGB)) return RF_NONE;
    int alpha = (pf->dwFlags & DDPF_ALPHAPIXELS) && pf->dwRGBAlphaBitMask;
    if (pf->dwRGBBitCount == 32 && pf->dwRBitMask == 0xFF0000) return alpha ? RF_ARGB8888 : RF_XRGB8888;
    if (pf->dwRGBBitCount == 16 && pf->dwRBitMask == 0xF800) return RF_RGB565;
    if (pf->dwRGBBitCount == 16 && pf->dwRBitMask == 0x7C00) return alpha ? RF_ARGB1555 : RF_XRGB1555;
    if (pf->dwRGBBitCount == 16 && pf->dwRBitMask == 0xF00) return RF_ARGB4444;
    return RF_NONE;
}
// a row of n pixels in format f -> B8G8R8A8 (alpha 0 where a colour key matches the raw value)
internal void rf_to_bgra(int f, const void *src, uint32_t *dst, int n, int keyed, uint32_t key) {
    const uint32_t *s32 = src;
    const uint16_t *s16 = src;
    for (int i = 0; i < n; i++) {
        uint32_t v, raw;
        switch (f) {
        case RF_ARGB8888: raw = s32[i]; v = raw; break;
        case RF_XRGB8888: raw = s32[i]; v = raw | 0xFF000000u; break;
        case RF_RGB565: raw = s16[i];
            v = 0xFF000000u | ((raw >> 11 & 31) * 255 / 31) << 16 | ((raw >> 5 & 63) * 255 / 63) << 8 | (raw & 31) * 255 / 31;
            break;
        case RF_XRGB1555: case RF_ARGB1555: raw = s16[i];
            v = (f == RF_XRGB1555 || raw & 0x8000 ? 0xFF000000u : 0) | ((raw >> 10 & 31) * 255 / 31) << 16 |
                ((raw >> 5 & 31) * 255 / 31) << 8 | (raw & 31) * 255 / 31;
            break;
        case RF_ARGB4444: raw = s16[i];
            v = (raw >> 12 & 15) * 17u << 24 | (raw >> 8 & 15) * 17u << 16 | (raw >> 4 & 15) * 17u << 8 | (raw & 15) * 17u;
            break;
        default: raw = 0; v = 0;
        }
        if (keyed && ((raw ^ key) & rf_key_mask(f)) == 0) v &= 0x00FFFFFFu;
        dst[i] = v;
    }
}
// B8G8R8A8 -> format f (the render target read back into a 16-bit surface; 32-bit formats as they are)
internal void rf_from_bgra(int f, const uint32_t *src, void *dst, int n) {
    if (rf_bytes(f) == 4) { memcpy(dst, src, (size_t)n * 4); return; }
    uint16_t *d = dst;
    for (int i = 0; i < n; i++) {
        uint32_t v = src[i], r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255;
        d[i] = f == RF_RGB565 ? (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3)
             : f == RF_ARGB4444 ? (uint16_t)((v >> 28) << 12 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4)
                                : (uint16_t)(0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3);
    }
}

// ---- surfaces ----
enum { RK_PRIMARY, RK_TARGET, RK_ZBUF, RK_PLAIN, RK_TEXTURE };
typedef struct rd_surface rd_surface;
struct rd_surface {
    void **vt;
    LONG refs;
    int kind, fmt, level, levels;   // levels: the chain's length (the top's)
    DDSURFACEDESC2 desc;            // as the game sees it
    uint8_t *mem;                   // CPU pixels (desc.lPitch); a target's: what the last lock read
    rd_surface *top, *next, *zbuf;  // mip chain (the top owns the GPU texture), attached depth buffer
    int dirty;                      // CPU pixels newer than the GPU texture (on the top for a chain)
    int gpu_newer;                  // the reverse: a copy from the target went into the texture only (rd_sf_blt)
    LONG rf_used;                   // the frame's list it was last recorded into (g_rd_epoch)
    int keyed;                      // the GPU copy has alpha 0 where the colour key matches
    DDCOLORKEY key;
    int has_key;
    int fix_alpha;                  // a texture of texfix.eeai's list (tf_hook_load): its alpha scaled to reach 255 at its upload
    int glass;                      // see-through over much of it, not only at an edge (render_oit.c oit_glass, at its upload)
    int locked, lock_ro;
    RECT lock_rect;
    ID3D11Texture2D *tex;
    ID3D11ShaderResourceView *srv;
    ID3D11RenderTargetView *rtv;
    ID3D11DepthStencilView *dsv;
    UINT tw, th;                    // a target's and depth buffer's real size (g_uis); else desc's
    float sx, sy;                   // ... over desc's
    HDC dc;                         // GetDC's (rd_sf_get_dc): a 32-bit bitmap of its pixels while the surface is locked
    HBITMAP dib, dib_old;
    uint32_t *dib_px;
};
// THE INTERFACE LARGER THAN ITS RESOLUTION ([editor] editor_uiscale): the game is told another size (lw x lh: its layout,
// its mouse, its surfaces' coordinates) and the picture is drawn at rw x rh. The target and its depth buffer are made
// that size and everything that draws on them - the viewports (rs_port, at the frame's replay), a blit's rectangle, the
// text (display_text.c through a scaling transform of GDI's) - scales to it, so the shapes and the letters are sharp at
// the picture's size, the game's art as sharp as the art is.
internal struct { int on, lw, lh, rw, rh; float sx, sy; ID3D11RenderTargetView *rtv; } g_uis;
internal void rd_scale_set(int lw, int lh, int rw, int rh) {
    g_uis.on = lw > 0 && (lw != rw || lh != rh);
    g_uis.lw = lw, g_uis.lh = lh, g_uis.rw = rw, g_uis.rh = rh;
    g_uis.sx = lw > 0 ? (float)rw / (float)lw : 1, g_uis.sy = lh > 0 ? (float)rh / (float)lh : 1;
}
// the picture's pixels per one of the interface's, across and down: 1 but where it is drawn larger (the editor's
// editor_uiscale, the menus' view rd_menu_view) - a line of the interface's whole pixels is drawn a pixel thicker or
// thinner by where it falls (the mod's screens put theirs on the picture's pixels: screens/screen.c scr_rect)
internal float rd_ui_px_x(void) { return g_uis.sx > 0 ? g_uis.sx : 1; }
internal float rd_ui_px_y(void) { return g_uis.sy > 0 ? g_uis.sy : 1; }
internal int rd_is_surface(const void *p) { return p && *(void *const *)p == (void *)g_rd_vt[RDI_SURF]; }

internal ULONG __stdcall rd_sf_release(rd_surface *s);
internal void rd3_flush(void);
internal void rd3_submit(void);   // render_frame.c: the 3D draws recorded so far, drawn before anything else uses the context
internal LONG g_rd_epoch;         // the frame's lists drawn: a surface whose rf_used is this one is in the list
internal void (*g_cur_forget)(rd_surface *s);   // the mouse cursor's notes of a surface going (below)
internal void rd3_surface_gone(rd_surface *s);   // render_3d.c: the textures set and kept to draw with it forgotten
internal void rf_target_gone(ID3D11RenderTargetView *rtv, ID3D11DepthStencilView *dsv);   // render_frame.c
internal void rd_mv_forget(rd_surface *s);   // below: the menu view
internal void rd_surface_free(rd_surface *s) {
    rd3_submit();   // the list may draw with it
    rd3_surface_gone(s);   // (its mip levels still there: they are looked for too)
    for (rd_surface *l = s->next, *nx; l; l = nx) { nx = l->next; free(l->mem); free(l); }
    rd_mv_forget(s);
    rf_target_gone(s->rtv, s->dsv);   // and what is kept to be drawn again in a frame during a step
    if (s->rtv && g_uis.rtv == s->rtv) g_uis.rtv = NULL;
    if (g_cur_forget) g_cur_forget(s);
    if (s->dc) { SelectObject(s->dc, s->dib_old); DeleteDC(s->dc); DeleteObject(s->dib); }
    D3D_RELEASE(s->srv); D3D_RELEASE(s->rtv); D3D_RELEASE(s->dsv); D3D_RELEASE(s->tex);
    free(s->mem);
    if (s->zbuf) rd_sf_release(s->zbuf);
    free(s);
}

internal void rd_read_back(rd_surface *s);
internal uint8_t *rd_mem(rd_surface *s) {
    if (!s->mem) s->mem = calloc((size_t)s->desc.lPitch, s->desc.dwHeight ? s->desc.dwHeight : 1);
    if (s->gpu_newer && s->mem) rd_read_back(s);
    return s->mem;
}

internal HRESULT rd_fail(const char *what, HRESULT hr) {
    log_locked("# render: %s failed (hr %08lx)\n", what, (unsigned long)hr);
    return hr;
}

// the GPU side of a target / depth buffer (made with the surface)
internal HRESULT rd_gpu_target(rd_surface *s) {
    D3D11_TEXTURE2D_DESC td = { 0 };
    td.Width = s->tw; td.Height = s->th; td.MipLevels = 1; td.ArraySize = 1;
    td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT;
    HRESULT hr;
    if (s->kind == RK_ZBUF) {
        td.Format = DXGI_FORMAT_D32_FLOAT; td.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &s->tex);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateDepthStencilView(g_d3d.dev, (ID3D11Resource *)s->tex, NULL, &s->dsv);
        if (SUCCEEDED(hr)) ID3D11DeviceContext_ClearDepthStencilView(g_d3d.ctx, s->dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        return SUCCEEDED(hr) ? hr : rd_fail("depth buffer", hr);
    }
    td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &s->tex);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRenderTargetView(g_d3d.dev, (ID3D11Resource *)s->tex, NULL, &s->rtv);
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)s->tex, NULL, &s->srv);
    if (SUCCEEDED(hr)) {
        static const float black[4] = { 0, 0, 0, 1 };
        ID3D11DeviceContext_ClearRenderTargetView(g_d3d.ctx, s->rtv, black);
        if (s->tw != s->desc.dwWidth || s->th != s->desc.dwHeight) g_uis.rtv = s->rtv;
    }
    return SUCCEEDED(hr) ? hr : rd_fail("render target", hr);
}

// THE MENU VIEW (display.c: the game's own menu screens in a game, [display] menus_sharp). A screen laid out for the menus'
// size (lw x lh, at the top left of the game's coordinates) is shown alone, as large as the target holds it 4:3: the
// target and its depth buffer draw on textures of that size meanwhile, whose scale is that size over lw x lh - the game's
// coordinates times it, so the screen fills them and everything else of the frame falls off their edge - with the
// interface's sharp drawing of a larger target (g_uis: its viewports, rectangles, lines and text). The game's own
// textures are kept as they are, nothing of the game's is made again (the game keeps its resolution and its picture),
// and put back after; the menu's are kept for the next time.
internal struct {
    int on;
    rd_surface *t, *z;                     // the target shown that way and its depth buffer
    ID3D11Texture2D *gtex, *gztex;         // the game's own, kept meanwhile
    ID3D11ShaderResourceView *gsrv;
    ID3D11RenderTargetView *grtv;
    ID3D11DepthStencilView *gdsv;
    UINT gtw, gth, gztw, gzth;
    float gsx, gsy, gzsx, gzsy;
    ID3D11Texture2D *mtex, *mztex;         // the menu's, kept for the next time (made for mw x mh)
    ID3D11ShaderResourceView *msrv;
    ID3D11RenderTargetView *mrtv;
    ID3D11DepthStencilView *mdsv;
    UINT mw, mh;
    ID3D11RenderTargetView *uis_rtv;       // g_uis as it was
    float uis_sx, uis_sy;
} g_mvw;
internal rd_surface *g_rd_shown;   // the target the last frame presented (render_present)
internal void rd_mv_drop_menu(void) {
    D3D_RELEASE(g_mvw.msrv); D3D_RELEASE(g_mvw.mrtv); D3D_RELEASE(g_mvw.mtex);
    D3D_RELEASE(g_mvw.mdsv); D3D_RELEASE(g_mvw.mztex);
    g_mvw.mw = g_mvw.mh = 0;
}
// on: the shown target at the menus' size lw x lh; 1 done, 0 not (no target, none larger to gain). A target drawn larger
// already (the scenario editor's, at the picture's size: display.c editor_size) gets the menu's textures all the same -
// its own scale is kept with the rest and put back.
internal int rd_menu_view(int lw, int lh) {
    RD_LOCK();
    rd_surface *s = g_rd_shown, *z = s ? s->zbuf : NULL;
    int ok = 0;
    if (g_mvw.on || !s || s->kind != RK_TARGET || !s->rtv || lw <= 0 || lh <= 0) goto out;
    UINT rh = s->th, rw = (UINT)((unsigned long long)rh * (unsigned)lw / (unsigned)lh);
    if (rw > s->tw) rw = s->tw, rh = (UINT)((unsigned long long)rw * (unsigned)lh / (unsigned)lw);
    if (rw <= (UINT)lw) goto out;   // (a target no larger than the menus: as the game draws it)
    rd3_submit();
    g_mvw.t = s, g_mvw.z = z;
    g_mvw.gtex = s->tex, g_mvw.gsrv = s->srv, g_mvw.grtv = s->rtv, g_mvw.gtw = s->tw, g_mvw.gth = s->th, g_mvw.gsx = s->sx, g_mvw.gsy = s->sy;
    if (z) g_mvw.gztex = z->tex, g_mvw.gdsv = z->dsv, g_mvw.gztw = z->tw, g_mvw.gzth = z->th, g_mvw.gzsx = z->sx, g_mvw.gzsy = z->sy;
    g_mvw.uis_rtv = g_uis.rtv, g_mvw.uis_sx = g_uis.sx, g_mvw.uis_sy = g_uis.sy;
    float sx = (float)rw / (float)lw, sy = (float)rh / (float)lh;
    if (g_mvw.mw != rw || g_mvw.mh != rh || !g_mvw.mrtv || (z && !g_mvw.mdsv)) {
        rd_mv_drop_menu();
        s->tex = NULL, s->srv = NULL, s->rtv = NULL, s->tw = rw, s->th = rh;
        HRESULT hr = rd_gpu_target(s);
        if (SUCCEEDED(hr) && z) z->tex = NULL, z->dsv = NULL, z->tw = rw, z->th = rh, hr = rd_gpu_target(z);
        g_mvw.mtex = s->tex, g_mvw.msrv = s->srv, g_mvw.mrtv = s->rtv, g_mvw.mw = rw, g_mvw.mh = rh;
        if (z) g_mvw.mztex = z->tex, g_mvw.mdsv = z->dsv;
        if (FAILED(hr)) {   // the game's back as they were
            rd_mv_drop_menu();
            s->tex = g_mvw.gtex, s->srv = g_mvw.gsrv, s->rtv = g_mvw.grtv, s->tw = g_mvw.gtw, s->th = g_mvw.gth;
            if (z) z->tex = g_mvw.gztex, z->dsv = g_mvw.gdsv, z->tw = g_mvw.gztw, z->th = g_mvw.gzth;
            g_uis.rtv = g_mvw.uis_rtv;
            goto out;
        }
    } else {
        static const float black[4] = { 0, 0, 0, 1 };
        s->tex = g_mvw.mtex, s->srv = g_mvw.msrv, s->rtv = g_mvw.mrtv, s->tw = rw, s->th = rh;
        if (z) z->tex = g_mvw.mztex, z->dsv = g_mvw.mdsv, z->tw = rw, z->th = rh;
        ID3D11DeviceContext_ClearRenderTargetView(g_d3d.ctx, s->rtv, black);
        if (z) ID3D11DeviceContext_ClearDepthStencilView(g_d3d.ctx, z->dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
    }
    s->sx = sx, s->sy = sy;
    if (z) z->sx = sx, z->sy = sy;
    rf_target_gone(g_mvw.grtv, g_mvw.gdsv);   // what a frame during a step would draw again
    g_uis.rtv = s->rtv, g_uis.sx = sx, g_uis.sy = sy;
    g_mvw.on = 1;
    ok = 1;
out:
    RD_UNLOCK();
    return ok;
}
// off: the game's own textures back
internal void rd_menu_view_off(void) {
    RD_LOCK();
    if (g_mvw.on) {
        rd_surface *s = g_mvw.t, *z = g_mvw.z;
        rd3_submit();
        rf_target_gone(s ? s->rtv : NULL, z ? z->dsv : NULL);
        if (s) s->tex = g_mvw.gtex, s->srv = g_mvw.gsrv, s->rtv = g_mvw.grtv, s->tw = g_mvw.gtw, s->th = g_mvw.gth, s->sx = g_mvw.gsx, s->sy = g_mvw.gsy;
        if (z) z->tex = g_mvw.gztex, z->dsv = g_mvw.gdsv, z->tw = g_mvw.gztw, z->th = g_mvw.gzth, z->sx = g_mvw.gzsx, z->sy = g_mvw.gzsy;
        g_uis.rtv = g_mvw.uis_rtv, g_uis.sx = g_mvw.uis_sx, g_uis.sy = g_mvw.uis_sy;
        g_mvw.on = 0, g_mvw.t = g_mvw.z = NULL;
    }
    RD_UNLOCK();
}
// a surface freed (rd_surface_free, under the lock): the menu view's target or depth buffer goes with the menu's textures
// it draws on now (released with it), its kept own ones are released here
internal void rd_mv_forget(rd_surface *s) {
    if (s == g_rd_shown) g_rd_shown = NULL;
    if (!g_mvw.on || (s != g_mvw.t && s != g_mvw.z)) return;
    if (s == g_mvw.t) {
        D3D_RELEASE(g_mvw.gsrv); D3D_RELEASE(g_mvw.grtv); D3D_RELEASE(g_mvw.gtex);
        g_mvw.msrv = NULL, g_mvw.mrtv = NULL, g_mvw.mtex = NULL;
        g_mvw.t = NULL;
        g_uis.rtv = g_mvw.uis_rtv == s->rtv ? NULL : g_mvw.uis_rtv, g_uis.sx = g_mvw.uis_sx, g_uis.sy = g_mvw.uis_sy;
    } else {
        D3D_RELEASE(g_mvw.gdsv); D3D_RELEASE(g_mvw.gztex);
        g_mvw.mdsv = NULL, g_mvw.mztex = NULL;
        g_mvw.z = NULL;
    }
    if (!g_mvw.t && !g_mvw.z) g_mvw.on = 0, g_mvw.mw = g_mvw.mh = 0;
}

// THE TEXTURES WHOSE ALPHA IS WRONG (texfix.eeai: base/texfix.c's list): the dark age's temple (bld_temple_04t) was painted at
// alpha 238 and never reaches solid. Drawn in two parts (rf_edges) all of it counted as soft edge, wrote no depth, and its
// floor came out over its roof (the player, 2026-11-09). By name, not by what the pixels look like: Art of Conquest's
// amb_carbon_3t looks the same and may be meant to be see-through (the player, 2026-11-09). The name is only known in the
// engine's GETextureManager::LoadTexture, so the surfaces made inside that call, on its thread, are the listed texture's.
typedef void *(__thiscall *tf_load_fn)(void *mgr, const ee_ustring *name, const void *desc);
internal tf_load_fn g_tf_load;
internal DWORD g_tf_thread;
internal void *__thiscall tf_hook_load(void *mgr, const ee_ustring *name, const void *desc) {
    if (!texfix_listed(ustring_get_text(name))) return g_tf_load(mgr, name, desc);
    DWORD was = g_tf_thread;
    g_tf_thread = GetCurrentThreadId();
    void *r = g_tf_load(mgr, name, desc);
    g_tf_thread = was;
    return r;
}
// the engine DLL's function hooked, once and only with a list: 1 hooked, 0 not (nothing listed, or another engine's code)
internal int tf_install(void) {
    static int done;
    if (done || !g_tf_n) return done;
    static const uint8_t ee[8] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x38, 0x53, 0x57 };   // push ebp; mov ebp, esp; sub esp, 0x38; push ebx; push edi
    static const uint8_t aoc[6] = { 0x55, 0x8B, 0xEC, 0x83, 0xEC, 0x70 };              // push ebp; mov ebp, esp; sub esp, 0x70
    HMODULE m = GetModuleHandleA("Low-Level Engine.dll");
    uintptr_t f = m ? (uintptr_t)GetProcAddress(m, "?LoadTexture@GETextureManager@@QAEPAVGETexture@@ABVUString@@ABUGETextureDescription@@@Z") : 0;
    void *o = NULL;
    if (!patch_entry(f, ee, 8, (void *)tf_hook_load, &o) && !patch_entry(f, aoc, 6, (void *)tf_hook_load, &o)) return 0;
    g_tf_load = (tf_load_fn)o;
    return done = 1;
}
// the highest alpha of a texture's pixels
internal uint32_t rd_alpha_top(const uint32_t *px, size_t n) {
    uint32_t top = 0;
    for (size_t i = 0; i < n; i++) if (px[i] >> 24 > top) top = px[i] >> 24;
    return top;
}
// a CPU surface's (a chain's) GPU texture, uploaded when its pixels changed; keyed: alpha 0 at the colour key
internal int oit_glass(const uint32_t *px, size_t n);   // render_oit.c
internal ID3D11ShaderResourceView *rd_gpu_texture(rd_surface *s, int keyed) {
    if (s->kind == RK_TARGET) return s->srv;
    rd_surface *t = s->top ? s->top : s;
    keyed = keyed && t->has_key;
    if (t->srv && !t->dirty && t->keyed == keyed) return t->srv;
    if (!t->tex) {
        D3D11_TEXTURE2D_DESC td = { 0 };
        td.Width = t->desc.dwWidth; td.Height = t->desc.dwHeight; td.MipLevels = (UINT)t->levels; td.ArraySize = 1;
        td.SampleDesc.Count = 1; td.Usage = D3D11_USAGE_DEFAULT; td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        td.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        HRESULT hr = ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &t->tex);
        if (SUCCEEDED(hr)) hr = ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)t->tex, NULL, &t->srv);
        if (FAILED(hr)) { rd_fail("texture", hr); return NULL; }
    }
    if (t->rf_used == g_rd_epoch) rd3_submit();   // the list may draw with its pixels as they were
    static uint32_t *row;
    static size_t row_cap;
    uint32_t body = 0;
    for (rd_surface *l = t; l; l = l->next) {
        int w = (int)l->desc.dwWidth, h = (int)l->desc.dwHeight;
        size_t need = (size_t)w * h;
        if (need > row_cap) { free(row); row = malloc(need * 4); row_cap = row ? need : 0; }
        if (!row) return NULL;
        uint8_t *m = rd_mem(l);
        for (int y = 0; y < h; y++)
            rf_to_bgra(l->fmt, m + (size_t)y * l->desc.lPitch, row + (size_t)y * w, w, keyed, t->key.dwColorSpaceLowValue);
        if (l == t && t->fix_alpha) {
            body = rd_alpha_top(row, need);
            log_locked("# texfix: a listed texture %dx%d: its highest alpha %lu%s\n", w, h, (unsigned long)body, body && body < 255 ? ", raised to 255" : "");
            if (body >= 255) body = 0;
        }
        if (body) for (size_t i = 0; i < need; i++) {
            uint32_t a = (row[i] >> 24) * 255 / body;
            row[i] = (row[i] & 0xFFFFFF) | (a > 255 ? 255 : a) << 24;
        }
        if (l == t) t->glass = oit_glass(row, need);
        ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)t->tex, (UINT)l->level, NULL, row, (UINT)w * 4, 0);
    }
    t->dirty = 0;
    t->keyed = keyed;
    return t->srv;
}

// the reads of a texture back from the GPU (a lock of the render target, rd_read_back) and the time in them - a read waits
// for the GPU to finish what it was given: the minute's line (render_3d.c)
internal LONG g_rd_reads;
internal LONGLONG g_rd_read_qpc;
// r of the game's coordinates in a target's real pixels, inside it
internal RECT rd_real_rect(const rd_surface *s, const RECT *r) {
    RECT q = { (LONG)((float)r->left * s->sx), (LONG)((float)r->top * s->sy), (LONG)ceilf((float)r->right * s->sx), (LONG)ceilf((float)r->bottom * s->sy) };
    if (q.left < 0) q.left = 0;
    if (q.top < 0) q.top = 0;
    if (q.right > (LONG)s->tw) q.right = (LONG)s->tw;
    if (q.bottom > (LONG)s->th) q.bottom = (LONG)s->th;
    return q;
}
// the render target's pixels in r into its memory (a staging copy of that rect); a larger target's each pixel the one at
// its middle. r clipped to the surface first: the Blt's CPU copy (rd_sf_blt) reads its source rectangle as the caller
// gave it, and the game's mouse cursor save (0x51078A) clamps its 32 x 32 at the right and bottom edge but not at the
// left and top - a cursor a pixel above the screen wrote its row -1 before the memory (GitHub issue 13: a crash in
// memcpy writing just below a 1920x1080 frame's memory)
internal int rd_read_target(rd_surface *s, const RECT *r0) {
    RECT c = *r0;
    if (c.left < 0) c.left = 0;
    if (c.top < 0) c.top = 0;
    if (c.right > (LONG)s->desc.dwWidth) c.right = (LONG)s->desc.dwWidth;
    if (c.bottom > (LONG)s->desc.dwHeight) c.bottom = (LONG)s->desc.dwHeight;
    if (c.right <= c.left || c.bottom <= c.top) return 0;
    const RECT *r = &c;
    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    rd3_submit();
    uint8_t *m = rd_mem(s);
    if (!m || !s->tex) return 0;
    if (s->tw != s->desc.dwWidth || s->th != s->desc.dwHeight) {
        RECT q = rd_real_rect(s, r);
        D3D11_TEXTURE2D_DESC sd = { (UINT)(q.right - q.left), (UINT)(q.bottom - q.top), 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0 };
        ID3D11Texture2D *big = NULL;
        if (q.right <= q.left || q.bottom <= q.top || FAILED(ID3D11Device_CreateTexture2D(g_d3d.dev, &sd, NULL, &big))) return 0;
        D3D11_BOX bb = { (UINT)q.left, (UINT)q.top, 0, (UINT)q.right, (UINT)q.bottom, 1 };
        ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)big, 0, 0, 0, 0, (ID3D11Resource *)s->tex, 0, &bb);
        D3D11_MAPPED_SUBRESOURCE bm;
        int done = SUCCEEDED(ID3D11DeviceContext_Map(g_d3d.ctx, (ID3D11Resource *)big, 0, D3D11_MAP_READ, 0, &bm));
        if (done) {
            int bytes = rf_bytes(s->fmt);
            for (LONG y = r->top; y < r->bottom; y++) {
                LONG ry = (LONG)(((float)y + 0.5f) * s->sy) - q.top;
                ry = ry < 0 ? 0 : ry >= q.bottom - q.top ? q.bottom - q.top - 1 : ry;
                const uint32_t *row = (const uint32_t *)((uint8_t *)bm.pData + (size_t)ry * bm.RowPitch);
                for (LONG x = r->left; x < r->right; x++) {
                    LONG rx = (LONG)(((float)x + 0.5f) * s->sx) - q.left;
                    rx = rx < 0 ? 0 : rx >= q.right - q.left ? q.right - q.left - 1 : rx;
                    rf_from_bgra(s->fmt, &row[rx], m + (size_t)y * s->desc.lPitch + (size_t)x * bytes, 1);
                }
            }
            ID3D11DeviceContext_Unmap(g_d3d.ctx, (ID3D11Resource *)big, 0);
        }
        big->lpVtbl->Release(big);
        QueryPerformanceCounter(&t1);
        g_rd_reads++;
        g_rd_read_qpc += t1.QuadPart - t0.QuadPart;
        return done;
    }
    D3D11_TEXTURE2D_DESC td = { 0 };
    td.Width = (UINT)(r->right - r->left); td.Height = (UINT)(r->bottom - r->top); td.MipLevels = 1; td.ArraySize = 1;
    td.SampleDesc.Count = 1; td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *st = NULL;
    if (FAILED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &st))) return 0;
    D3D11_BOX box = { (UINT)r->left, (UINT)r->top, 0, (UINT)r->right, (UINT)r->bottom, 1 };
    ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)st, 0, 0, 0, 0, (ID3D11Resource *)s->tex, 0, &box);
    D3D11_MAPPED_SUBRESOURCE ms;
    int ok = SUCCEEDED(ID3D11DeviceContext_Map(g_d3d.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &ms));
    if (ok) {
        int bpp = rf_bytes(s->fmt);
        for (int y = 0; y < (int)td.Height; y++)
            rf_from_bgra(s->fmt, (const uint32_t *)((uint8_t *)ms.pData + (size_t)y * ms.RowPitch),
                         m + (size_t)(r->top + y) * s->desc.lPitch + (size_t)r->left * bpp, (int)td.Width);
        ID3D11DeviceContext_Unmap(g_d3d.ctx, (ID3D11Resource *)st, 0);
    }
    st->lpVtbl->Release(st);
    QueryPerformanceCounter(&t1);
    g_rd_reads++;
    g_rd_read_qpc += t1.QuadPart - t0.QuadPart;
    return ok;
}
// a surface whose texture is newer than its memory (gpu_newer): the texture read into the memory, when the CPU wants
// its pixels (rd_mem)
internal void rd_read_back(rd_surface *s) {
    s->gpu_newer = 0;
    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    rd3_submit();
    D3D11_TEXTURE2D_DESC td = { 0 };
    td.Width = s->desc.dwWidth; td.Height = s->desc.dwHeight; td.MipLevels = 1; td.ArraySize = 1;
    td.SampleDesc.Count = 1; td.Format = DXGI_FORMAT_B8G8R8A8_UNORM; td.Usage = D3D11_USAGE_STAGING;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *st = NULL;
    if (!s->tex || FAILED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &st))) return;
    ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)st, 0, 0, 0, 0, (ID3D11Resource *)s->tex, 0, NULL);
    D3D11_MAPPED_SUBRESOURCE ms;
    if (SUCCEEDED(ID3D11DeviceContext_Map(g_d3d.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &ms))) {
        for (int y = 0; y < (int)td.Height; y++)
            rf_from_bgra(s->fmt, (const uint32_t *)((uint8_t *)ms.pData + (size_t)y * ms.RowPitch),
                         s->mem + (size_t)y * s->desc.lPitch, (int)td.Width);
        ID3D11DeviceContext_Unmap(g_d3d.ctx, (ID3D11Resource *)st, 0);
    }
    st->lpVtbl->Release(st);
    QueryPerformanceCounter(&t1);
    g_rd_reads++;
    g_rd_read_qpc += t1.QuadPart - t0.QuadPart;
}
// its memory in r back to the GPU (after a lock that wrote)
internal void rd_write_target(rd_surface *s, const RECT *r) {
    int w = r->right - r->left, h = r->bottom - r->top;
    if (w <= 0 || h <= 0 || !s->tex || !s->mem) return;
    rd3_submit();
    if (s->tw != s->desc.dwWidth || s->th != s->desc.dwHeight) {   // a larger target: each of its pixels the one over it
        RECT q = rd_real_rect(s, r);
        int qw = q.right - q.left, qh = q.bottom - q.top, bytes = rf_bytes(s->fmt);
        uint32_t *big = qw > 0 && qh > 0 ? malloc((size_t)qw * qh * 4) : NULL;
        if (!big) return;
        for (int y = 0; y < qh; y++) {
            LONG ly = (LONG)(((float)(q.top + y) + 0.5f) / s->sy);
            ly = ly < r->top ? r->top : ly >= r->bottom ? r->bottom - 1 : ly;
            for (int x = 0; x < qw; x++) {
                LONG lx = (LONG)(((float)(q.left + x) + 0.5f) / s->sx);
                lx = lx < r->left ? r->left : lx >= r->right ? r->right - 1 : lx;
                rf_to_bgra(s->fmt, s->mem + (size_t)ly * s->desc.lPitch + (size_t)lx * bytes, big + (size_t)y * qw + x, 1, 0, 0);
            }
        }
        D3D11_BOX bb = { (UINT)q.left, (UINT)q.top, 0, (UINT)q.right, (UINT)q.bottom, 1 };
        ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)s->tex, 0, &bb, big, (UINT)qw * 4, 0);
        free(big);
        return;
    }
    uint32_t *buf = malloc((size_t)w * h * 4);
    if (!buf) return;
    int bpp = rf_bytes(s->fmt);
    for (int y = 0; y < h; y++)
        rf_to_bgra(s->fmt, s->mem + (size_t)(r->top + y) * s->desc.lPitch + (size_t)r->left * bpp, buf + (size_t)y * w, w, 0, 0);
    D3D11_BOX box = { (UINT)r->left, (UINT)r->top, 0, (UINT)r->right, (UINT)r->bottom, 1 };
    ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)s->tex, 0, &box, buf, (UINT)w * 4, 0);
    free(buf);
}

// ---- the 2D pipeline: a textured or filled rectangle into a render target ----
internal struct {
    int ready;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11Buffer *cb;
    ID3D11BlendState *opaque;
    ID3D11BlendState *no_colour;            // a depth rect writes depth only
    ID3D11DepthStencilState *no_depth, *depth_set;
    ID3D11RasterizerState *raster;
    int smooth;                             // this draw's source filtered: enlarged to a larger target (rd_sf_blt)
} g_rd2;
internal const char k_rd2_shader[] =
    "cbuffer c : register(b0) { float4 dst; float4 uv; float4 col; float4 mode; };\n"   // dst: x0 y0 x1 y1 in NDC
    "Texture2D t : register(t0); SamplerState s : register(s0);\n"
    "struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };\n"
    "V vs(uint id : SV_VertexID) { V o; float2 k = float2(id & 1, id >> 1);"
    " o.p = float4(lerp(dst.xy, dst.zw, k), mode.z, 1); o.uv = lerp(uv.xy, uv.zw, k); return o; }\n"
    "float4 ps(V i) : SV_Target { if (mode.x > 0.5) return col;"   // fill
    " float4 c = t.Sample(s, i.uv); if (mode.y > 0.5 && c.a < 0.5) discard; return float4(c.rgb, 1); }\n";
internal int rd2_init(void) {
    if (g_rd2.ready) return g_rd2.ready > 0;
    g_rd2.ready = -1;
    ID3DBlob *code = d3d_compile(k_rd2_shader, sizeof k_rd2_shader - 1, "vs", "vs_4_0");
    HRESULT hr = code ? ID3D11Device_CreateVertexShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rd2.vs) : E_FAIL;
    D3D_RELEASE(code);
    code = SUCCEEDED(hr) ? d3d_compile(k_rd2_shader, sizeof k_rd2_shader - 1, "ps", "ps_4_0") : NULL;
    hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rd2.ps) : E_FAIL;
    D3D_RELEASE(code);
    D3D11_BUFFER_DESC bd = { 64, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBuffer(g_d3d.dev, &bd, NULL, &g_rd2.cb);
    D3D11_BLEND_DESC bl = { 0 };
    bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBlendState(g_d3d.dev, &bl, &g_rd2.opaque);
    bl.RenderTarget[0].RenderTargetWriteMask = 0;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBlendState(g_d3d.dev, &bl, &g_rd2.no_colour);
    D3D11_DEPTH_STENCIL_DESC ds = { 0 };
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateDepthStencilState(g_d3d.dev, &ds, &g_rd2.no_depth);
    ds.DepthEnable = TRUE; ds.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; ds.DepthFunc = D3D11_COMPARISON_ALWAYS;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateDepthStencilState(g_d3d.dev, &ds, &g_rd2.depth_set);
    D3D11_RASTERIZER_DESC rs = { 0 };
    rs.FillMode = D3D11_FILL_SOLID; rs.CullMode = D3D11_CULL_NONE; rs.ScissorEnable = TRUE;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateRasterizerState(g_d3d.dev, &rs, &g_rd2.raster);
    if (FAILED(hr)) return rd_fail("the 2D pipeline", hr), 0;
    g_rd2.ready = 1;
    return 1;
}
typedef struct { float dst[4], uv[4], col[4], mode[4]; } rd2_consts;   // mode: fill, keyed, depth
internal void rd2_draw(rd_surface *dst, const rd2_consts *c, ID3D11ShaderResourceView *src, int depth);
// A rect's edges on the target as drawn. On a larger target (render.c g_uis: [display] menus_sharp, [editor]
// editor_uiscale) an edge at the game's pixel e starts the picture's pixel e times the scale falls in, as the
// interface's faces and lines do (render_3d.c rd3_ui_snap) - left to Direct3D's rule (the nearest pixel edge) a
// redrawn region's copy of the background ended a row of the picture away from the panel drawn over it, where the
// scaled edge's fraction was over a half: lighter and darker lines through the setup screen's see-through panels
// (the player, 2026-11-29)
internal void rd2_dst(const rd_surface *dst, const RECT *r, float *out) {
    float sx = dst->sx, sy = dst->sy;   // (the menu view: its scale is the menu's, not the description's)
    float l = floorf((float)r->left * sx + 0.01f), t = floorf((float)r->top * sy + 0.01f);
    float rr = floorf((float)r->right * sx + 0.01f), b = floorf((float)r->bottom * sy + 0.01f);
    out[0] = l / (float)dst->tw * 2 - 1, out[1] = 1 - t / (float)dst->th * 2, out[2] = rr / (float)dst->tw * 2 - 1, out[3] = 1 - b / (float)dst->th * 2;
}
// src (NULL: fill with col) rect sr into dst's rect dr
internal void rd2_rect(rd_surface *dst, const RECT *dr, ID3D11ShaderResourceView *src, int sw, int sh, const RECT *sr,
                       const float col[4], int keyed) {
    if (!dst->rtv || !rd2_init()) return;
    rd2_consts c = { { 0 }, { 0, 0, 1, 1 }, { 0, 0, 0, 1 }, { src ? 0.0f : 1.0f, keyed ? 1.0f : 0.0f, 0, 0 } };
    rd2_dst(dst, dr, c.dst);
    if (src && sr) {
        c.uv[0] = (float)sr->left / (float)sw; c.uv[1] = (float)sr->top / (float)sh;
        c.uv[2] = (float)sr->right / (float)sw; c.uv[3] = (float)sr->bottom / (float)sh;
    }
    if (col) memcpy(c.col, col, sizeof c.col);
    rd2_draw(dst, &c, src, 0);
}
// z into the rect r of dst's depth buffer (Clear with rects)
internal void rd2_depth_rect(rd_surface *dst, const RECT *r, float z) {
    if (!dst->rtv || !dst->zbuf || !dst->zbuf->dsv || !rd2_init()) return;
    rd2_consts c = { { 0 }, { 0, 0, 1, 1 }, { 0, 0, 0, 1 }, { 1, 0, z, 0 } };
    rd2_dst(dst, r, c.dst);
    rd2_draw(dst, &c, NULL, 1);
}
internal void rd2_draw_with(rd_surface *dst, const rd2_consts *c, ID3D11ShaderResourceView *src, int depth,
                            ID3D11PixelShader *ps, ID3D11BlendState *blend);
internal void rd2_draw(rd_surface *dst, const rd2_consts *c, ID3D11ShaderResourceView *src, int depth) {
    rd2_draw_with(dst, c, src, depth, g_rd2.ps, depth ? g_rd2.no_colour : g_rd2.opaque);
}
// TEXT ON THE TARGET (display_text.c): what a text phase of the game's drew with GDI, over black (b) and over white (w)
// - rows of pitch bytes, BGRX, for the rectangle r - blended onto the target: GDI's text over a background x is
// b + x * (w - b) for any colour, fill and smoothing that blends linearly (the second output of the pixel shader the
// factor of the target's colour). Without it each phase read its rectangle of the target back before and after the
// text (a lock of the target): each read waited for the graphics card to finish the frame so far - the frame's
// time and the card's added up (the 8000-unit save: 8 reads a frame, 6-7 ms in them, 32-37 ms a frame against 20).
internal struct { int ready, w, h; ID3D11PixelShader *ps; ID3D11BlendState *blend; ID3D11Texture2D *tex; ID3D11ShaderResourceView *srv; } g_rtl;
internal const char k_rtl_shader[] =
    "cbuffer c : register(b0) { float4 dst; float4 uv; float4 col; float4 mode; };\n"   // col: the rect's left, top, height
    "Texture2D t : register(t0);\n"
    "struct V { float4 p : SV_Position; float2 uv : TEXCOORD0; };\n"
    "struct O { float4 c : SV_Target0; float4 k : SV_Target1; };\n"
    "O ps(V i) { int2 q = int2(i.p.xy - col.xy); float3 b = t.Load(int3(q, 0)).rgb, w = t.Load(int3(q.x, q.y + (int)col.z, 0)).rgb;"
    " O o; o.c = float4(b, 0); o.k = float4(saturate(w - b), 1); return o; }\n";
internal int rd_text_target(const void *p) {   // a surface the text goes onto the GPU for: the own renderer's target
    return rd_is_surface(p) && ((const rd_surface *)p)->kind == RK_TARGET && ((const rd_surface *)p)->rtv;
}
// a target larger than the game's coordinates: 1 and how much; its text drawn at its real size (display_text.c)
internal int rd_text_scale(const void *p, float *sx, float *sy) {
    const rd_surface *s = p;
    if (!rd_is_surface(p) || s->kind != RK_TARGET || (s->tw == s->desc.dwWidth && s->th == s->desc.dwHeight)) return 0;
    *sx = s->sx, *sy = s->sy;
    return 1;
}
// what of a larger target's real size its text can reach: no more than the texture (the menu view's scale reaches past it)
internal void rd_text_room(const void *p, DWORD *w, DWORD *h) {
    const rd_surface *s = p;
    if (!rd_is_surface(p)) return;
    if (*w > s->tw) *w = s->tw;
    if (*h > s->th) *h = s->th;
}
internal int rtl_init(void) {
    if (g_rtl.ready) return g_rtl.ready > 0;
    g_rtl.ready = -1;
    ID3DBlob *code = d3d_compile(k_rtl_shader, sizeof k_rtl_shader - 1, "ps", "ps_4_0");
    HRESULT hr = code ? ID3D11Device_CreatePixelShader(g_d3d.dev, ID3D10Blob_GetBufferPointer(code), ID3D10Blob_GetBufferSize(code), NULL, &g_rtl.ps) : E_FAIL;
    D3D_RELEASE(code);
    D3D11_BLEND_DESC bl = { 0 };
    D3D11_RENDER_TARGET_BLEND_DESC *t = &bl.RenderTarget[0];
    t->BlendEnable = TRUE;
    t->SrcBlend = D3D11_BLEND_ONE; t->DestBlend = D3D11_BLEND_SRC1_COLOR; t->BlendOp = D3D11_BLEND_OP_ADD;
    t->SrcBlendAlpha = D3D11_BLEND_ONE; t->DestBlendAlpha = D3D11_BLEND_SRC1_ALPHA; t->BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (SUCCEEDED(hr)) hr = ID3D11Device_CreateBlendState(g_d3d.dev, &bl, &g_rtl.blend);
    if (FAILED(hr)) return rd_fail("the text on the target", hr), 0;
    g_rtl.ready = 1;
    return 1;
}
internal int rd_text_layer(void *p, const RECT *r, const uint8_t *b, const uint8_t *w, int pitch) {
    rd_surface *d = p;
    int bw = r->right - r->left, bh = r->bottom - r->top;
    if (bw <= 0 || bh <= 0) return 1;
    RD_LOCK();
    int ok = rd2_init() && rtl_init();
    if (ok && (bw > g_rtl.w || bh * 2 > g_rtl.h)) {   // its texture: the two pictures one over the other
        D3D_RELEASE(g_rtl.srv); D3D_RELEASE(g_rtl.tex);
        int nw = bw > g_rtl.w ? bw : g_rtl.w, nh = bh * 2 > g_rtl.h ? bh * 2 : g_rtl.h;
        D3D11_TEXTURE2D_DESC td = { (UINT)nw, (UINT)nh, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT,
                                    D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        ok = SUCCEEDED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_rtl.tex)) &&
             SUCCEEDED(ID3D11Device_CreateShaderResourceView(g_d3d.dev, (ID3D11Resource *)g_rtl.tex, NULL, &g_rtl.srv));
        g_rtl.w = ok ? nw : 0; g_rtl.h = ok ? nh : 0;
    }
    if (ok) {
        rd3_submit();
        D3D11_BOX bx = { 0, 0, 0, (UINT)bw, (UINT)bh, 1 };
        ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)g_rtl.tex, 0, &bx, b, (UINT)pitch, 0);
        bx.top = (UINT)bh; bx.bottom = (UINT)bh * 2;
        ID3D11DeviceContext_UpdateSubresource(g_d3d.ctx, (ID3D11Resource *)g_rtl.tex, 0, &bx, w, (UINT)pitch, 0);
        float W = (float)d->tw, H = (float)d->th;   // r in the target's real pixels
        rd2_consts c = { { r->left / W * 2 - 1, 1 - r->top / H * 2, r->right / W * 2 - 1, 1 - r->bottom / H * 2 },
                         { 0, 0, 1, 1 }, { (float)r->left, (float)r->top, (float)bh, 0 }, { 0, 0, 0, 0 } };
        rd2_draw_with(d, &c, g_rtl.srv, 0, g_rtl.ps, g_rtl.blend);
    }
    RD_UNLOCK();
    return ok;
}
internal void rd2_draw_with(rd_surface *dst, const rd2_consts *c, ID3D11ShaderResourceView *src, int depth,
                            ID3D11PixelShader *ps, ID3D11BlendState *blend) {
    float W = (float)dst->tw, H = (float)dst->th;
    ID3D11DeviceContext *x = g_d3d.ctx;
    rd3_submit();
    ID3D11DeviceContext_UpdateSubresource(x, (ID3D11Resource *)g_rd2.cb, 0, NULL, c, 0, 0);
    D3D11_VIEWPORT vp = { 0, 0, W, H, 0, 1 };
    D3D11_RECT sc = { 0, 0, (LONG)W, (LONG)H };
    ID3D11DeviceContext_OMSetRenderTargets(x, 1, &dst->rtv, depth ? dst->zbuf->dsv : NULL);
    ID3D11DeviceContext_OMSetBlendState(x, blend, NULL, 0xFFFFFFFF);
    ID3D11DeviceContext_OMSetDepthStencilState(x, depth ? g_rd2.depth_set : g_rd2.no_depth, 0);
    ID3D11DeviceContext_RSSetState(x, g_rd2.raster);
    ID3D11DeviceContext_RSSetViewports(x, 1, &vp);
    ID3D11DeviceContext_RSSetScissorRects(x, 1, &sc);
    ID3D11DeviceContext_IASetInputLayout(x, NULL);
    ID3D11DeviceContext_IASetPrimitiveTopology(x, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ID3D11DeviceContext_VSSetShader(x, g_rd2.vs, NULL, 0);
    ID3D11DeviceContext_VSSetConstantBuffers(x, 0, 1, &g_rd2.cb);
    ID3D11DeviceContext_PSSetShader(x, ps, NULL, 0);
    ID3D11DeviceContext_PSSetConstantBuffers(x, 0, 1, &g_rd2.cb);
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &src);
    ID3D11DeviceContext_PSSetSamplers(x, 0, 1, g_rd2.smooth ? &g_d3d.linear : &g_d3d.point);
    ID3D11DeviceContext_Draw(x, 4, 0);
    ID3D11ShaderResourceView *none = NULL;
    ID3D11DeviceContext_PSSetShaderResources(x, 0, 1, &none);
}

// ---- Surface7 ----
internal HRESULT __stdcall rd_sf_qi(rd_surface *s, const GUID *iid, void **out) {
    if (IsEqualGUID(iid, &IID_IDirectDrawSurface7) || IsEqualGUID(iid, &IID_IUnknown)) {
        InterlockedIncrement(&s->refs);
        *out = s;
        return S_OK;
    }
    log_locked("# render: Surface7.QueryInterface %08lx not implemented\n", (unsigned long)iid->Data1);
    *out = NULL;
    return E_NOINTERFACE;
}
internal ULONG __stdcall rd_sf_addref(rd_surface *s) { return (ULONG)InterlockedIncrement(&s->refs); }
// a reference for what keeps a surface the game may drop meanwhile (render_frame.c's kept interface): none once its last
// is gone (refs 0: rd_sf_release frees it, on this thread or waiting for the lock). rd_surface_free's submit flushes the
// batch drawing with the dying texture: the kept store took a reference to it there and held it freed (its clear then
// released freed memory - a double free; a frame during a step uploaded from it)
internal int rd_sf_addref_live(rd_surface *s) {
    for (LONG n = s->refs; n > 0; n = s->refs)
        if (InterlockedCompareExchange(&s->refs, n + 1, n) == n) return 1;
    return 0;
}
internal ULONG __stdcall rd_sf_release(rd_surface *s) {
    rd_surface *t = s->top ? s->top : s;   // a mip level lives as long as its chain
    if (s != t) { InterlockedDecrement(&s->refs); return 1; }
    LONG n = InterlockedDecrement(&s->refs);
    if (n > 0) return (ULONG)n;
    InterlockedIncrement(&g_rd_churn);
    RD_LOCK();
    rd_surface_free(s);
    RD_UNLOCK();
    return 0;
}
internal HRESULT __stdcall rd_sf_add_attached(rd_surface *s, rd_surface *z) {
    if (!rd_is_surface(z) || z->kind != RK_ZBUF) return DDERR_CANNOTATTACHSURFACE;
    InterlockedIncrement(&z->refs);
    if (s->zbuf) rd_sf_release(s->zbuf);
    s->zbuf = z;
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_get_attached(rd_surface *s, DDSCAPS2 *caps, rd_surface **out) {
    rd_surface *r = caps->dwCaps & DDSCAPS_MIPMAP ? s->next : caps->dwCaps & DDSCAPS_ZBUFFER ? s->zbuf : NULL;
    *out = r;
    if (!r) return DDERR_NOTFOUND;
    InterlockedIncrement(&r->refs);
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_get_caps(rd_surface *s, DDSCAPS2 *caps) { *caps = s->desc.ddsCaps; return DD_OK; }
internal HRESULT __stdcall rd_sf_get_pixel_format(rd_surface *s, DDPIXELFORMAT *pf) { *pf = s->desc.ddpfPixelFormat; return DD_OK; }
internal HRESULT __stdcall rd_sf_get_desc(rd_surface *s, DDSURFACEDESC2 *d) {
    DWORD size = d->dwSize;
    *d = s->desc;
    d->dwSize = size;
    d->lpSurface = NULL;
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_ok(rd_surface *s) { (void)s; return DD_OK; }   // IsLost, Restore
internal HRESULT __stdcall rd_sf_get_colorkey(rd_surface *s, DWORD flags, DDCOLORKEY *k) {
    if (!(flags & DDCKEY_SRCBLT) || !s->has_key) return DDERR_NOCOLORKEY;
    *k = s->key;
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_set_colorkey(rd_surface *s, DWORD flags, DDCOLORKEY *k) {
    if (!(flags & DDCKEY_SRCBLT)) return DD_OK;   // only the source key is used by the game
    rd_surface *t = s->top ? s->top : s;
    t->has_key = k != NULL;
    if (k) t->key = *k;
    t->dirty = 1;
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_lock(rd_surface *s, RECT *rect, DDSURFACEDESC2 *d, DWORD flags, HANDLE ev) {
    (void)ev;
    RECT all = { 0, 0, (LONG)s->desc.dwWidth, (LONG)s->desc.dwHeight }, r = rect ? *rect : all;
    if (r.left < 0) r.left = 0;
    if (r.top < 0) r.top = 0;
    if (r.right > all.right) r.right = all.right;
    if (r.bottom > all.bottom) r.bottom = all.bottom;
    RD_LOCK();
    uint8_t *m = rd_mem(s);
    if (m && s->kind == RK_TARGET) rd_read_target(s, &r);
    RD_UNLOCK();
    if (!m) return DDERR_OUTOFMEMORY;
    s->locked = 1;
    s->lock_ro = (flags & DDLOCK_READONLY) != 0;
    s->lock_rect = r;
    DWORD size = d->dwSize;
    *d = s->desc;
    d->dwSize = size;
    d->dwFlags |= DDSD_LPSURFACE | DDSD_PITCH;
    d->lpSurface = m + (size_t)r.top * s->desc.lPitch + (size_t)r.left * rf_bytes(s->fmt);
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_unlock(rd_surface *s, RECT *rect) {
    (void)rect;
    if (!s->locked) return DDERR_NOTLOCKED;
    s->locked = 0;
    if (s->lock_ro) return DD_OK;
    RD_LOCK();
    if (s->kind == RK_TARGET) rd_write_target(s, &s->lock_rect);
    else (s->top ? s->top : s)->dirty = 1;
    RD_UNLOCK();
    return DD_OK;
}
// GetDC / ReleaseDC: GDI on a surface - dreXmod 3.4 (NeoEE) writes its HUD's text into a texture so (then drawn with
// DrawPrimitive: render_3d.c rd_dev_draw_prim). As DirectDraw does, the surface is locked while the DC is out; the DC
// holds a top-down 32-bit bitmap of its pixels (rf_to_bgra: a 32-bit surface's bytes as they are, so GDI's writes -
// alpha 0 where it draws - land as they would in the surface itself), copied back at ReleaseDC and the lock ended (the
// texture uploaded anew at its next use, a target's rectangle written to the card)
internal HRESULT __stdcall rd_sf_get_dc(rd_surface *s, HDC *out) {
    if (!out) return DDERR_INVALIDPARAMS;
    *out = NULL;
    if (s->dc) return DDERR_DCALREADYCREATED;
    if (s->locked) return DDERR_SURFACEBUSY;
    int w = (int)s->desc.dwWidth, h = (int)s->desc.dwHeight;
    if (w <= 0 || h <= 0 || s->fmt == RF_NONE || s->kind == RK_ZBUF) return DDERR_INVALIDPIXELFORMAT;
    DDSURFACEDESC2 d = { 0 };
    d.dwSize = sizeof d;
    HRESULT hr = rd_sf_lock(s, NULL, &d, 0, NULL);
    if (FAILED(hr)) return hr;
    BITMAPINFO bi = { 0 };
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w, bi.bmiHeader.biHeight = -h, bi.bmiHeader.biPlanes = 1, bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void *px = NULL;
    HDC dc = CreateCompatibleDC(NULL);
    HBITMAP dib = dc ? CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &px, NULL, 0) : NULL;
    if (!dib || !px) {
        if (dc) DeleteDC(dc);
        rd_sf_unlock(s, NULL);
        return DDERR_OUTOFMEMORY;
    }
    for (int y = 0; y < h; y++)
        rf_to_bgra(s->fmt, (const uint8_t *)d.lpSurface + (size_t)y * d.lPitch, (uint32_t *)px + (size_t)y * w, w, 0, 0);
    s->dib_old = SelectObject(dc, dib);
    s->dc = dc, s->dib = dib, s->dib_px = px;
    *out = dc;
    return DD_OK;
}
internal HRESULT __stdcall rd_sf_release_dc(rd_surface *s, HDC dc) {
    if (!s->dc || (dc && dc != s->dc)) return DDERR_NODC;
    GdiFlush();
    int w = (int)s->desc.dwWidth, h = (int)s->desc.dwHeight;
    uint8_t *m = s->mem;
    uint16_t amask = s->fmt == RF_ARGB4444 ? 0xF000 : s->fmt == RF_ARGB1555 ? 0x8000 : 0;   // a 16-bit surface keeps its alpha (GDI knows none)
    uint16_t *keep = amask ? malloc((size_t)w * 2) : NULL;
    if (m && (!amask || keep))
        for (int y = 0; y < h; y++) {
            uint8_t *row = m + (size_t)y * s->desc.lPitch;
            if (keep) memcpy(keep, row, (size_t)w * 2);
            rf_from_bgra(s->fmt, s->dib_px + (size_t)y * w, row, w);
            if (keep) for (int i = 0; i < w; i++) ((uint16_t *)row)[i] = (uint16_t)((((uint16_t *)row)[i] & ~amask) | (keep[i] & amask));
        }
    free(keep);
    SelectObject(s->dc, s->dib_old);
    DeleteDC(s->dc);
    DeleteObject(s->dib);
    s->dc = NULL, s->dib = NULL, s->dib_old = NULL, s->dib_px = NULL;
    return rd_sf_unlock(s, NULL);
}
internal float rd_unit(uint32_t v, uint32_t mask) {
    if (!mask) return 1.0f;
    unsigned shift = (unsigned)__builtin_ctz(mask);
    return (float)((v & mask) >> shift) / (float)(mask >> shift);
}
// THE MOUSE CURSOR ON A LARGER TARGET: each frame the game saves the 32 x 32 pixels under it (0x51078A), draws it (a colour
// keyed blit) and after the present puts them back (0x5108EE) - the panels aren't redrawn every frame. On a target larger
// than the game's coordinates the three are only noted and the cursor drawn at the present (rd_cursor_draw), the target's
// own pixels under it copied away and back around that present: nothing of a saved copy's size or place can stay behind
// on the panels.
internal struct { rd_surface *save, *sprite; RECT at, dr, sr, q; int pending; ID3D11Texture2D *tex; UINT w, h; } g_cur;
internal void rd_cursor_forget(rd_surface *s) {
    if (g_cur.save == s) g_cur.save = NULL;
    if (g_cur.sprite == s) g_cur.sprite = NULL, g_cur.pending = 0;
}
internal int rd_larger(const rd_surface *s) { return s->tw != s->desc.dwWidth || s->th != s->desc.dwHeight; }
internal int rd_cursor_draw(rd_surface *s) {
    if (!g_cur.pending || !g_cur.sprite || !rd_larger(s) || !s->tex) return 0;
    RECT q = rd_real_rect(s, &g_cur.dr);
    UINT w = (UINT)(q.right - q.left), h = (UINT)(q.bottom - q.top);
    if (q.right <= q.left || q.bottom <= q.top) return 0;
    if (!g_cur.tex || g_cur.w < w || g_cur.h < h) {
        D3D_RELEASE(g_cur.tex);
        D3D11_TEXTURE2D_DESC td = { w, h, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0 };
        if (FAILED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &g_cur.tex))) { g_cur.tex = NULL; return 0; }
        g_cur.w = w, g_cur.h = h;
    }
    ID3D11ShaderResourceView *v = rd_gpu_texture(g_cur.sprite, 1);
    if (!v) return 0;
    rd3_submit();
    D3D11_BOX box = { (UINT)q.left, (UINT)q.top, 0, (UINT)q.right, (UINT)q.bottom, 1 };
    ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)g_cur.tex, 0, 0, 0, 0, (ID3D11Resource *)s->tex, 0, &box);
    rd2_rect(s, &g_cur.dr, v, (int)g_cur.sprite->desc.dwWidth, (int)g_cur.sprite->desc.dwHeight, &g_cur.sr, NULL, 1);
    g_cur.q = q;
    return 1;
}
internal void rd_cursor_undo(rd_surface *s) {
    D3D11_BOX box = { 0, 0, 0, (UINT)(g_cur.q.right - g_cur.q.left), (UINT)(g_cur.q.bottom - g_cur.q.top), 1 };
    ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)s->tex, 0, (UINT)g_cur.q.left, (UINT)g_cur.q.top, 0, (ID3D11Resource *)g_cur.tex, 0, &box);
}
// a colour fill or a copy (stretched, keyed) - CPU to CPU in memory, anything into a target on the GPU
internal HRESULT __stdcall rd_sf_blt(rd_surface *d, RECT *dr0, rd_surface *s, RECT *sr0, DWORD flags, DDBLTFX *fx) {
    RECT dr = dr0 ? *dr0 : (RECT){ 0, 0, (LONG)d->desc.dwWidth, (LONG)d->desc.dwHeight };
    if (dr.right <= dr.left || dr.bottom <= dr.top) return DD_OK;
    RD_LOCK();
    HRESULT r = DD_OK;
    if (flags & DDBLT_COLORFILL) {
        uint32_t c = fx ? fx->dwFillColor : 0;
        const DDPIXELFORMAT *pf = &d->desc.ddpfPixelFormat;
        if (d->kind == RK_TARGET) {
            float col[4] = { rd_unit(c, pf->dwRBitMask), rd_unit(c, pf->dwGBitMask), rd_unit(c, pf->dwBBitMask), 1 };
            rd2_rect(d, &dr, NULL, 0, 0, NULL, col, 0);
        } else if (d->kind != RK_ZBUF) {
            uint8_t *m = rd_mem(d);
            int bpp = rf_bytes(d->fmt);
            for (LONG y = dr.top < 0 ? 0 : dr.top; m && y < dr.bottom && y < (LONG)d->desc.dwHeight; y++)
                for (LONG x = dr.left < 0 ? 0 : dr.left; x < dr.right && x < (LONG)d->desc.dwWidth; x++) {
                    uint8_t *p = m + (size_t)y * d->desc.lPitch + (size_t)x * bpp;
                    if (bpp == 4) *(uint32_t *)p = c; else *(uint16_t *)p = (uint16_t)c;
                }
            (d->top ? d->top : d)->dirty = 1;
        }
        RD_UNLOCK();
        return DD_OK;
    }
    if (!rd_is_surface(s)) { RD_UNLOCK(); return DDERR_INVALIDPARAMS; }
    RECT sr = sr0 ? *sr0 : (RECT){ 0, 0, (LONG)s->desc.dwWidth, (LONG)s->desc.dwHeight };
    int keyed = (flags & DDBLT_KEYSRC) != 0;
    if (d->kind == RK_TARGET) {
        if (rd_larger(d) && s->kind != RK_TARGET) {   // the mouse cursor's drawing and its pixels put back (g_cur)
            if (keyed && g_cur.save && dr.left == g_cur.at.left && dr.top == g_cur.at.top && dr.right == g_cur.at.right && dr.bottom == g_cur.at.bottom) {
                g_cur.sprite = s, g_cur.dr = dr, g_cur.sr = sr, g_cur.pending = 1;
                g_cur_forget = rd_cursor_forget;
                RD_UNLOCK();
                return DD_OK;
            }
            if (!keyed && s == g_cur.save) { g_cur.pending = 0; RD_UNLOCK(); return DD_OK; }
        }
        ID3D11ShaderResourceView *v = rd_gpu_texture(s, keyed);
        // enlarged to a larger target: filtered, but a colour-keyed sprite (its key's colour would bleed into its edge)
        g_rd2.smooth = !keyed && s->kind != RK_TARGET && rd_larger(d);
        if (v) rd2_rect(d, &dr, v, (int)s->desc.dwWidth, (int)s->desc.dwHeight, &sr, NULL, keyed);
        g_rd2.smooth = 0;
    } else if (d->kind == RK_PLAIN && s->kind == RK_TARGET && !keyed && rd_larger(s) && d->desc.dwWidth == 32 && d->desc.dwHeight == 32) {
        g_cur.save = d, g_cur.at = sr;   // the mouse cursor's save (g_cur)
        g_cur_forget = rd_cursor_forget;
    } else if (d->kind != RK_ZBUF && d->kind != RK_PRIMARY && s->kind == RK_TARGET && !keyed && !d->top && !d->next &&
               s->tw == s->desc.dwWidth && s->th == s->desc.dwHeight && dr.right - dr.left == sr.right - sr.left && dr.bottom - dr.top == sr.bottom - sr.top && dr.left >= 0 &&
               dr.top >= 0 && dr.right <= (LONG)d->desc.dwWidth && dr.bottom <= (LONG)d->desc.dwHeight && sr.left >= 0 &&
               sr.top >= 0 && sr.right <= (LONG)s->desc.dwWidth && sr.bottom <= (LONG)s->desc.dwHeight && s->tex &&
               rd_gpu_texture(d, 0) && d->tex) {
        // The target into a surface in memory, the same size: the game's mouse cursor saves the 32 x 32 pixels under
        // it every frame and puts them back before the next (0x51078A, 0x5108EE). Read back, it made the frame wait for
        // the graphics card (a fifth of the drawing thread's time on the 8000 save, paused): copied on the GPU into the
        // surface's texture instead - its memory reads it back only when the CPU asks for its pixels.
        rd3_submit();
        D3D11_BOX box = { (UINT)sr.left, (UINT)sr.top, 0, (UINT)sr.right, (UINT)sr.bottom, 1 };
        ID3D11DeviceContext_CopySubresourceRegion(g_d3d.ctx, (ID3D11Resource *)d->tex, 0, (UINT)dr.left, (UINT)dr.top, 0,
                                                  (ID3D11Resource *)s->tex, 0, &box);
        d->gpu_newer = 1;
    } else if (d->kind != RK_ZBUF && d->kind != RK_PRIMARY) {
        // CPU: nearest neighbour, a target source read back first
        if (s->kind == RK_TARGET) rd_read_target(s, &sr);
        uint8_t *dm = rd_mem(d), *sm = rd_mem(s);
        int db = rf_bytes(d->fmt), sb = rf_bytes(s->fmt), same = d->fmt == s->fmt;
        int dw = dr.right - dr.left, dh = dr.bottom - dr.top, sw = sr.right - sr.left, sh = sr.bottom - sr.top;
        uint32_t key = s->has_key ? s->key.dwColorSpaceLowValue : 0, px;
        for (int y = 0; dm && sm && y < dh; y++) {
            int dy = dr.top + y, sy = sr.top + y * sh / dh;
            if (dy < 0 || dy >= (int)d->desc.dwHeight || sy < 0 || sy >= (int)s->desc.dwHeight) continue;
            for (int x = 0; x < dw; x++) {
                int dx = dr.left + x, sx = sr.left + x * sw / dw;
                if (dx < 0 || dx >= (int)d->desc.dwWidth || sx < 0 || sx >= (int)s->desc.dwWidth) continue;
                const uint8_t *sp = sm + (size_t)sy * s->desc.lPitch + (size_t)sx * sb;
                uint8_t *dp = dm + (size_t)dy * d->desc.lPitch + (size_t)dx * db;
                uint32_t raw = sb == 4 ? *(const uint32_t *)sp : *(const uint16_t *)sp;
                if (keyed && s->has_key && ((raw ^ key) & rf_key_mask(s->fmt)) == 0) continue;
                if (same) px = raw;
                else { uint32_t bgra; rf_to_bgra(s->fmt, sp, &bgra, 1, 0, 0); rf_from_bgra(d->fmt, &bgra, &px, 1); }
                if (db == 4) *(uint32_t *)dp = px; else *(uint16_t *)dp = (uint16_t)px;
            }
        }
        (d->top ? d->top : d)->dirty = 1;
    }
    RD_UNLOCK();
    return r;
}
internal HRESULT __stdcall rd_sf_bltfast(rd_surface *d, DWORD x, DWORD y, rd_surface *s, RECT *sr0, DWORD trans) {
    if (!rd_is_surface(s)) return DDERR_INVALIDPARAMS;
    RECT sr = sr0 ? *sr0 : (RECT){ 0, 0, (LONG)s->desc.dwWidth, (LONG)s->desc.dwHeight };
    RECT dr = { (LONG)x, (LONG)y, (LONG)x + sr.right - sr.left, (LONG)y + sr.bottom - sr.top };
    return rd_sf_blt(d, &dr, s, &sr, trans & DDBLTFAST_SRCCOLORKEY ? DDBLT_KEYSRC : 0, NULL);
}
internal HRESULT __stdcall rd_sf_flip(rd_surface *s, rd_surface *target, DWORD flags) { (void)s; (void)target; (void)flags; return DD_OK; }

// a surface of the game's description: its kind, format and pitch; a mipmapped texture with its chain
internal rd_surface *rd_surface_new(const DDSURFACEDESC2 *d, int fmt, int kind, int w, int h) {
    rd_surface *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->vt = g_rd_vt[RDI_SURF];
    s->refs = 1;
    s->kind = kind;
    s->fmt = fmt;
    s->levels = 1;
    s->desc = *d;
    s->desc.dwSize = sizeof s->desc;
    s->desc.dwFlags |= DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_CAPS;
    s->desc.dwWidth = (DWORD)w;
    s->desc.dwHeight = (DWORD)h;
    s->tw = (UINT)w, s->th = (UINT)h, s->sx = s->sy = 1;
    s->desc.lPitch = (LONG)((w * rf_bytes(fmt) + 3) & ~3);
    rf_pixel_format(fmt, &s->desc.ddpfPixelFormat);
    s->desc.lpSurface = NULL;
    DWORD caps = s->desc.ddsCaps.dwCaps;
    if (!(caps & DDSCAPS_SYSTEMMEMORY)) caps |= DDSCAPS_VIDEOMEMORY | DDSCAPS_LOCALVIDMEM;
    s->desc.ddsCaps.dwCaps = caps;
    return s;
}
internal HRESULT rd_create_surface(DDSURFACEDESC2 *d, rd_surface **out) {
    *out = NULL;
    DWORD caps = d->ddsCaps.dwCaps;
    int kind = caps & DDSCAPS_PRIMARYSURFACE ? RK_PRIMARY : caps & DDSCAPS_ZBUFFER ? RK_ZBUF
             : caps & DDSCAPS_3DDEVICE ? RK_TARGET : caps & DDSCAPS_TEXTURE ? RK_TEXTURE : RK_PLAIN;
    int w = d->dwFlags & DDSD_WIDTH ? (int)d->dwWidth : 0, h = d->dwFlags & DDSD_HEIGHT ? (int)d->dwHeight : 0;
    if (kind == RK_PRIMARY) { w = GetSystemMetrics(SM_CXSCREEN); h = GetSystemMetrics(SM_CYSCREEN); }
    int fmt = d->dwFlags & DDSD_PIXELFORMAT ? rf_from(&d->ddpfPixelFormat) : kind == RK_ZBUF ? RF_Z32 : RF_XRGB8888;
    if (fmt == RF_NONE || w <= 0 || h <= 0) {
        log_locked("# render: CreateSurface caps %08lx %lux%lu, pixel format flags %08lx %lu bits: not implemented\n",
                   (unsigned long)caps, (unsigned long)d->dwWidth, (unsigned long)d->dwHeight,
                   (unsigned long)d->ddpfPixelFormat.dwFlags, (unsigned long)d->ddpfPixelFormat.dwRGBBitCount);
        return DDERR_INVALIDPIXELFORMAT;
    }
    rd_surface *s = rd_surface_new(d, fmt, kind, w, h);
    if (!s) return DDERR_OUTOFMEMORY;
    if (d->dwFlags & DDSD_CKSRCBLT) { s->has_key = 1; s->key = d->ddckCKSrcBlt; }
    s->fix_alpha = kind == RK_TEXTURE && g_tf_thread && g_tf_thread == GetCurrentThreadId();
    if ((kind == RK_TARGET || kind == RK_ZBUF) && g_uis.on && w == g_uis.lw && h == g_uis.lh)
        s->tw = (UINT)g_uis.rw, s->th = (UINT)g_uis.rh, s->sx = g_uis.sx, s->sy = g_uis.sy;
    if ((kind == RK_TARGET || kind == RK_ZBUF) && FAILED(rd_gpu_target(s))) { rd_surface_free(s); return DDERR_GENERIC; }
    if (kind == RK_TEXTURE && (caps & DDSCAPS_MIPMAP)) {
        int n = d->dwFlags & DDSD_MIPMAPCOUNT ? (int)d->dwMipMapCount : 1;
        rd_surface *prev = s;
        for (int l = 1; l < n && (w > 1 || h > 1); l++) {
            w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1;
            DDSURFACEDESC2 ld = s->desc;
            ld.ddsCaps.dwCaps2 |= DDSCAPS2_MIPMAPSUBLEVEL;
            rd_surface *m = rd_surface_new(&ld, fmt, kind, w, h);
            if (!m) break;
            m->top = s;
            m->level = l;
            prev->next = m;
            prev = m;
            s->levels = l + 1;
        }
        s->desc.dwMipMapCount = (DWORD)s->levels;
    }
    *out = s;
    return DD_OK;
}

// ---- DirectDraw7 ----
typedef struct { void **vt; LONG refs; HWND hwnd; } rd_dd;
internal rd_dd g_rd_dd;   // one: the display DLLs make and release it again for each probe
internal void *rd_d3d_new(void);   // render_3d.c
internal HRESULT __stdcall rd_dd_qi(rd_dd *o, const GUID *iid, void **out) {
    if (IsEqualGUID(iid, &IID_IDirect3D7)) { *out = rd_d3d_new(); return *out ? S_OK : E_OUTOFMEMORY; }
    if (IsEqualGUID(iid, &IID_IDirectDraw7) || IsEqualGUID(iid, &IID_IUnknown)) {
        InterlockedIncrement(&o->refs);
        *out = o;
        return S_OK;
    }
    log_locked("# render: DirectDraw7.QueryInterface %08lx not implemented\n", (unsigned long)iid->Data1);
    *out = NULL;
    return E_NOINTERFACE;
}
internal ULONG __stdcall rd_dd_addref(rd_dd *o) { return (ULONG)InterlockedIncrement(&o->refs); }
internal ULONG __stdcall rd_dd_release(rd_dd *o) { LONG n = InterlockedDecrement(&o->refs); return n > 0 ? (ULONG)n : 0; }
// No Direct3D 11 device (a driver without feature level 10.0, Wine without its 32-bit OpenGL, a phone's driver): the
// own renderer has nothing else to draw with, and the game quits at its first surface - exit code 3, no word of why
// (found under Wine, 2026-11-23). The player is told why and what to set instead, once; outside the renderer's lock,
// as the box pumps the window's messages. A headless test has nobody to click it: the notice only.
internal void rd_no_device(void) {
    static LONG told;
    if (InterlockedExchange(&told, 1)) return;
    notice("no Direct3D 11", "the own renderer got no device (%s): the game closes - renderer = wrapper draws through DirectDraw", g_d3d.err);
    if (g_autotest) return;
    char msg[900];
    snprintf(msg, sizeof msg,
             "Empire Earth: Age of AI draws the game with its own renderer, on Direct3D 11, and this PC gave it no "
             "Direct3D 11 device: %s.\n\n"
             "The graphics driver doesn't offer Direct3D 11 (feature level 10.0 or above) to a 32-bit game - under Wine: "
             "its Direct3D, on Linux the 32-bit OpenGL or Vulkan libraries, on Android the app's graphics driver.\n\n"
             "To play anyway, let the game draw through DirectDraw: in ageofai_config.exe (Display) or in "
             "ageofai\\ageofai.ini [display] set renderer = wrapper - or play fullscreen. A newer graphics driver may "
             "also help.\n\nEmpire Earth will close now.", g_d3d.err);
    MessageBoxA(NULL, msg, "Empire Earth: Age of AI - no Direct3D 11", MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);
}
internal HRESULT __stdcall rd_dd_create_surface(rd_dd *o, DDSURFACEDESC2 *d, rd_surface **out, IUnknown *outer) {
    (void)o; (void)outer;
    if (!d || !out) return DDERR_INVALIDPARAMS;
    InterlockedIncrement(&g_rd_churn);
    RD_LOCK();
    int dev = d3d_device();
    HRESULT r = dev ? rd_create_surface(d, out) : DDERR_GENERIC;
    RD_UNLOCK();
    if (!dev) rd_no_device();
    return r;
}
// the display's modes, each in 32 and in 16 bits (DirectDraw emulates 16-bit modes the display no longer lists, and
// the display DLL's Test32BitSupport looks for 800x600x16 - without it, it reads past its mode list)
internal void rd_mode_desc(DDSURFACEDESC2 *d, int w, int h, int bpp, int hz) {
    memset(d, 0, sizeof *d);
    d->dwSize = sizeof *d;
    d->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_PIXELFORMAT | DDSD_REFRESHRATE;
    d->dwWidth = (DWORD)w; d->dwHeight = (DWORD)h;
    d->dwRefreshRate = (DWORD)hz;
    rf_pixel_format(bpp == 16 ? RF_RGB565 : RF_XRGB8888, &d->ddpfPixelFormat);
    d->lPitch = w * (bpp / 8);
}
// The monitor's modes, then the usual sizes it may not list: Wine lists only the screen's own size where its X server
// has one (Xvfb; Android's Wine apps likely too) - no 800x600, and the display DLL's CreateSurface read its pixel format
// table at a garbage index: a crash at the first start (DX7HRDisplay.dll+c7d1, 2026-11-22). The own renderer draws only
// into a window, where any size is scaled to it, so a size the monitor hasn't got is as good as its own.
internal const short k_rd_std_modes[][2] = {
    { 640, 480 }, { 800, 600 }, { 1024, 768 }, { 1152, 864 }, { 1280, 720 }, { 1280, 960 }, { 1280, 1024 },
    { 1600, 900 }, { 1600, 1200 }, { 1920, 1080 },
};
internal HRESULT __stdcall rd_dd_enum_modes(rd_dd *o, DWORD flags, DDSURFACEDESC2 *filter, void *ctx,
                                            HRESULT (WINAPI *cb)(DDSURFACEDESC2 *, void *)) {
    (void)o; (void)flags; (void)filter;
    static struct { short w, h, bpp; } seen[256];
    int n = 0, std = 0, listed = 1;
    DEVMODEA dm = { .dmSize = sizeof dm };
    for (DWORD i = 0;; i++) {
        int w, h;
        if (listed && (listed = EnumDisplaySettingsA(NULL, i, &dm)) != 0) {
            if (dm.dmBitsPerPel != 32 && dm.dmBitsPerPel != 16) continue;
            w = (int)dm.dmPelsWidth; h = (int)dm.dmPelsHeight;
        } else if (std < (int)(sizeof k_rd_std_modes / sizeof k_rd_std_modes[0])) {
            w = k_rd_std_modes[std][0]; h = k_rd_std_modes[std++][1];
        } else break;
        for (int bpp = 32; bpp >= 16; bpp -= 16) {
            int dup = 0;
            for (int k = 0; k < n; k++) dup |= seen[k].w == (short)w && seen[k].h == (short)h && seen[k].bpp == bpp;
            if (dup || n == 256) continue;
            seen[n].w = (short)w; seen[n].h = (short)h; seen[n++].bpp = (short)bpp;
            DDSURFACEDESC2 d;
            rd_mode_desc(&d, w, h, bpp, 0);
            if (cb(&d, ctx) == DDENUMRET_CANCEL) return DD_OK;
        }
    }
    // the size editor_uiscale tells the game is no mode of the monitor's: the game quits at a switch to a size it wasn't offered
    int lw = 0, lh = 0, known = 0;
    if (g_editor_ui) editor_size(&lw, &lh);
    for (int k = 0; k < n; k++) known |= seen[k].w == (short)lw && seen[k].h == (short)lh;
    for (int bpp = 32; lw > 0 && !known && bpp >= 16; bpp -= 16) {
        DDSURFACEDESC2 d;
        rd_mode_desc(&d, lw, lh, bpp, 0);
        if (cb(&d, ctx) == DDENUMRET_CANCEL) return DD_OK;
    }
    if (g_log && g_editor_ui) log_locked("# editor: uiscale's mode %dx%d offered to the game (%s)\n", lw, lh, known ? "the monitor has it" : "added");
    return DD_OK;
}
internal HRESULT __stdcall rd_dd_get_display_mode(rd_dd *o, DDSURFACEDESC2 *d) {
    (void)o;
    DEVMODEA dm = { .dmSize = sizeof dm };
    EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm);
    DWORD size = d->dwSize;
    rd_mode_desc(d, (int)dm.dmPelsWidth, (int)dm.dmPelsHeight, 32, (int)dm.dmDisplayFrequency);
    d->dwSize = size;
    return DD_OK;
}
#define RD_VIDMEM (512u << 20)
internal void rd_caps(DDCAPS *c) {
    DWORD size = c->dwSize;
    memset(c, 0, size);
    c->dwSize = size;
    c->dwCaps = DDCAPS_3D | DDCAPS_BLT | DDCAPS_BLTCOLORFILL | DDCAPS_BLTSTRETCH | DDCAPS_COLORKEY | DDCAPS_CANBLTSYSMEM;
    c->dwCaps2 = DDCAPS2_WIDESURFACES | DDCAPS2_CANRENDERWINDOWED | DDCAPS2_FLIPNOVSYNC;
    c->dwCKeyCaps = DDCKEYCAPS_SRCBLT;
    c->dwVidMemTotal = c->dwVidMemFree = RD_VIDMEM;
    c->ddsCaps.dwCaps = DDSCAPS_3DDEVICE | DDSCAPS_TEXTURE | DDSCAPS_ZBUFFER | DDSCAPS_MIPMAP | DDSCAPS_VIDEOMEMORY |
        DDSCAPS_LOCALVIDMEM | DDSCAPS_PRIMARYSURFACE | DDSCAPS_OFFSCREENPLAIN | DDSCAPS_FLIP | DDSCAPS_BACKBUFFER |
        DDSCAPS_COMPLEX | DDSCAPS_SYSTEMMEMORY;
}
internal HRESULT __stdcall rd_dd_get_caps(rd_dd *o, DDCAPS *drv, DDCAPS *hel) {
    (void)o;
    if (drv) rd_caps(drv);
    if (hel) rd_caps(hel);
    return DD_OK;
}
internal HRESULT __stdcall rd_dd_set_coop(rd_dd *o, HWND h, DWORD flags) { (void)flags; o->hwnd = h; return DD_OK; }
internal HRESULT __stdcall rd_dd_set_mode(rd_dd *o, DWORD w, DWORD h, DWORD bpp, DWORD hz, DWORD flags) {
    (void)o; (void)w; (void)h; (void)bpp; (void)hz; (void)flags;
    return DD_OK;   // windowed only: the desktop stays as it is
}
internal HRESULT __stdcall rd_dd_ok(rd_dd *o) { (void)o; return DD_OK; }   // RestoreDisplayMode, RestoreAllSurfaces, TestCooperativeLevel, FlipToGDISurface
internal HRESULT __stdcall rd_dd_wait_vb(rd_dd *o, DWORD flags, HANDLE ev) { (void)o; (void)flags; (void)ev; return DD_OK; }
internal HRESULT __stdcall rd_dd_vidmem(rd_dd *o, DDSCAPS2 *caps, DWORD *total, DWORD *free_) {
    (void)o; (void)caps;
    if (total) *total = RD_VIDMEM;
    if (free_) *free_ = RD_VIDMEM;
    return DD_OK;
}
internal HRESULT __stdcall rd_dd_monitor_freq(rd_dd *o, DWORD *hz) {
    (void)o;
    DEVMODEA dm = { .dmSize = sizeof dm };
    EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &dm);
    *hz = dm.dmDisplayFrequency;
    return DD_OK;
}
internal HRESULT __stdcall rd_dd_fourcc(rd_dd *o, DWORD *n, DWORD *codes) { (void)o; (void)codes; *n = 0; return DD_OK; }
internal HRESULT __stdcall rd_dd_identifier(rd_dd *o, DDDEVICEIDENTIFIER2 *id, DWORD flags) {
    (void)o; (void)flags;
    memset(id, 0, sizeof *id);
    lstrcpyA(id->szDriver, "ageofai.dll");
    lstrcpyA(id->szDescription, "Empire Earth: Age of AI renderer (Direct3D 11)");
    return DD_OK;
}

// the display DLLs' imports
typedef BOOL (WINAPI *dd_enum_cb)(GUID *, LPSTR, LPSTR, void *);
typedef BOOL (WINAPI *dd_enum_ex_cb)(GUID *, LPSTR, LPSTR, void *, HMONITOR);
internal HRESULT WINAPI rd_create_ex(GUID *guid, void **out, REFIID iid, IUnknown *outer) {
    (void)guid; (void)outer;
    if (!IsEqualGUID(iid, &IID_IDirectDraw7)) return DDERR_INVALIDPARAMS;
    InterlockedIncrement(&g_rd_dd.refs);
    *out = &g_rd_dd;
    return DD_OK;
}
internal HRESULT WINAPI rd_enumerate(dd_enum_cb cb, void *ctx) {
    cb(NULL, "Primary Display Driver", "display", ctx);
    return DD_OK;
}
internal HRESULT WINAPI rd_enumerate_ex(dd_enum_ex_cb cb, void *ctx, DWORD flags) {
    (void)flags;
    cb(NULL, "Primary Display Driver", "display", ctx, NULL);
    return DD_OK;
}
#endif

#include "render_3d.c"

#ifdef _WIN32
// the mod's ShowScene hook, windowed: the target into the window (shot: read back for the pipe's "shot")
internal int render_present(IDirectDrawSurface7 *back, HWND hwnd) {
    rd_surface *s = (rd_surface *)back;
    if (!rd_is_surface(s) || !s->srv) return 0;
    RD_LOCK();
    rd3_submit();
    g_rd_shown = s;
    g_ku_text = 0;   // the interface's text ends here: the mouse cursor isn't kept (render_frame.c)
    int cursor = rd_cursor_draw(s);
    if (cursor) rd3_submit();
    if (g_shot_req == 1 && (s->tw != s->desc.dwWidth || s->th != s->desc.dwHeight)) {   // a larger target: the picture as it is drawn
        D3D11_TEXTURE2D_DESC td = { s->tw, s->th, 1, 1, DXGI_FORMAT_B8G8R8A8_UNORM, { 1, 0 }, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0 };
        ID3D11Texture2D *st = NULL;
        if (SUCCEEDED(ID3D11Device_CreateTexture2D(g_d3d.dev, &td, NULL, &st))) {
            ID3D11DeviceContext_CopyResource(g_d3d.ctx, (ID3D11Resource *)st, (ID3D11Resource *)s->tex);
            D3D11_MAPPED_SUBRESOURCE ms;
            if (SUCCEEDED(ID3D11DeviceContext_Map(g_d3d.ctx, (ID3D11Resource *)st, 0, D3D11_MAP_READ, 0, &ms))) {
                DDSURFACEDESC2 d = s->desc;
                d.dwWidth = s->tw, d.dwHeight = s->th, d.lPitch = (LONG)ms.RowPitch, d.lpSurface = ms.pData;
                rf_pixel_format(RF_XRGB8888, &d.ddpfPixelFormat);
                write_desc_bmp(&d, g_shot_path);
                ID3D11DeviceContext_Unmap(g_d3d.ctx, (ID3D11Resource *)st, 0);
            }
            st->lpVtbl->Release(st);
        }
        g_shot_req = 0;
        InterlockedIncrement(&g_shot_done);
    }
    if (g_shot_req == 1) {
        RECT all = { 0, 0, (LONG)s->desc.dwWidth, (LONG)s->desc.dwHeight };
        if (rd_read_target(s, &all)) {
            DDSURFACEDESC2 d = s->desc;
            d.lpSurface = s->mem;
            write_desc_bmp(&d, g_shot_path);
        }
        g_shot_req = 0;
        InterlockedIncrement(&g_shot_done);
    }
    rec_frame(s);   // the pipe's record (render_record.c)
    window_hook(hwnd);
    void *dpi = dpi_enter(hwnd);
    RECT cr;
    GetClientRect(hwnd, &cr);
    RECT v = view_rect(&cr, (int)s->tw, (int)s->th);   // the picture as drawn: a larger target's and the menu view's 4:3
    // The present waits for the screen with vsync on, under this lock (the immediate context is the lock's): every other
    // thread that wants the renderer waits with it, the loader for each of the thousands of textures it makes and fills -
    // a save of 1.2 s of work took 8.8 s, once 50.7 s (the player, 2026-11-08, vsync=1; 1.5 s now). While the world's lock
    // has been held for a while by anything but a simulation step - a load - and after a frame in which surfaces were
    // made or freed - the way out of a game frees thousands, one a frame behind this wait, without the world's lock -
    // the frames don't wait for the screen. Nothing of that happens in the frames of a game being played.
    static LONG churn_seen;
    LONG churn = g_rd_churn;
    LONGLONG w = g_rwl_write_at;
    g_present_no_wait = churn != churn_seen ||
                        (w && g_rwl_write_ret != (uintptr_t)engine_display_step_write_return_at() && qpc_ticks() - w > rd_qpc_ms(100));
    churn_seen = churn;
    int ok = d3d_window_ready(hwnd, &cr) && d3d_draw_srv(s->srv, (int)s->tw, (int)s->th, &cr, &v);
    dpi_leave(dpi);
    if (cursor) rd_cursor_undo(s);
    RD_UNLOCK();
    if (ok) {
        ValidateRect(hwnd, NULL);
        InterlockedIncrement(&g_present_frames);
    }
    return ok;
}

// [display] renderer = own: the vtables, and the display DLLs' DirectDraw imports at their load (display.c's
// show_loaded calls it for each). Their LockVB starts the vertex buffer anew at our buffers' room: at its own 2442
// (AoC 2400) a ground material of the margin's region with more than that set the buffer's place past it, the
// unsigned room left wrapped, and the place grew with every draw until a model's copy wrote past our buffer (the
// player's game, 21 minutes in: DX7HRTnLDisplay.dll's CopyAndSmoothStdVertices).
internal void render_display_loaded(HMODULE m, const char *name) {
    if (!g_rd_on) return;
    int n = patch_iat(m, "ddraw.dll", "DirectDrawCreateEx", (void *)rd_create_ex) +
            patch_iat(m, "ddraw.dll", "DirectDrawEnumerateA", (void *)rd_enumerate) +
            patch_iat(m, "ddraw.dll", "DirectDrawEnumerateExA", (void *)rd_enumerate_ex);
    log_locked("# render: %s's DirectDraw imports %d/3 to the mod's renderer; its model test %d/2 (the shadows' casters off"
               " the screen); its ground's clipping %d/1 (the ground's margin); its vertex buffer's room %d/1; its animation's"
               " copies %d/2 (the GPU blends them)\n", name, n, shadow_reach_display(m), rf_ground_display_loaded(m, name),
               display_lock_vb_room(m, RD_VB_ROOM), mo_display_loaded(m, name));
    log_locked("# render: %s's ground from the map %d/1\n", name, rg_display_loaded(m, name));
    log_locked("# silhouettes: the units' and the trees' draws hooked %d/4\n", sil_install());
    log_locked("# render: %s's model draw as instances %d/1\n", name, in_display_loaded(m, name));
    log_locked("# texfix: %d textures listed, the engine's loading %s\n", g_tf_n, tf_install() ? "hooked" : "not hooked");
}
// autotest render_trace=N: the first N calls of the renderer's methods logged ("# render call", caller and thread) - a
// stub in front of each slot, as the probe's
internal volatile LONG g_rd_trace;
internal void *g_rd_traced[RDI_N][49];
internal void __cdecl rd_trace_call(uint32_t id, uintptr_t ret) {
    if (InterlockedDecrement(&g_rd_trace) < 0) return;
    int i = (int)(id >> 8), s = (int)(id & 0xFF);
    char at[160];
    crash_addr(at, sizeof at, ret);
    log_locked("# render call %s.%s from %s thread %lu\n", k_rd_iface[i], k_rd_names[i][s], at, GetCurrentThreadId());
}
internal void rd_trace_install(void) {
    uint8_t *code = VirtualAlloc(NULL, 8192, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
    if (!code) return;
    uint8_t *p = code;
    for (int i = 0; i < RDI_N; i++)
        for (int s = 0; s < k_rd_slots[i]; s++) {   // push [esp]; push id; call rd_trace_call; add esp, 8; jmp [the method]
            g_rd_traced[i][s] = g_rd_vt[i][s];
            p[0] = 0xFF, p[1] = 0x34, p[2] = 0x24;
            p[3] = 0x68; *(uint32_t *)(p + 4) = (uint32_t)(i << 8 | s);
            p[8] = 0xE8; *(int32_t *)(p + 9) = (int32_t)((uintptr_t)rd_trace_call - (uintptr_t)(p + 13));
            p[13] = 0x83, p[14] = 0xC4, p[15] = 0x08;
            p[16] = 0xFF, p[17] = 0x25; *(void ***)(p + 18) = &g_rd_traced[i][s];
            g_rd_vt[i][s] = p;
            p += 24;
        }
    FlushInstructionCache(GetCurrentProcess(), code, 8192);
}
// THE GAME FOLDER'S ddraw.dll KEPT OUT ([display] renderer = own): GOG and NeoEE ship a wrapper there (dgVoodoo), and a
// player who once set up DDrawCompat has one too - before 2026-11-18 its mere presence made the default take the wrapper,
// and the player never knew what the own renderer gives. The display DLLs' DirectDraw goes to the mod at their load
// anyway (render_display_loaded), but a wrapper does its own work as it loads (DDrawCompat hooks the window and GDI),
// so it must not load at all: Windows' own ddraw.dll is loaded first - the display DLLs' imports of ddraw.dll bind to
// the module of that name loaded already (no KnownDLL) - and the engine's DLL scan, which LoadLibrary()s every DLL of
// the folder, gets Windows' too for that file (its LoadLibraryA / LoadLibraryExA imports; it frees what isn't a
// plugin, the count stays even). A wrapper loaded before the mod (the scan reached it first) can't be undone: it
// draws then, and the log says so.
internal char g_rd_sys_ddraw[MAX_PATH];
internal uintptr_t *g_rd_scan_slot[2], g_rd_scan_real[2];
internal int rd_is_ddraw(const char *name) {   // a path or name whose file is ddraw.dll
    if (!name) return 0;
    const char *a = strrchr(name, '\\'), *s = strrchr(name, '/');
    if (s > a) a = s;
    return !lstrcmpiA(a ? a + 1 : name, "ddraw.dll");
}
internal HMODULE WINAPI rd_scan_load(LPCSTR name) {
    return ((HMODULE (WINAPI *)(LPCSTR))g_rd_scan_real[0])(rd_is_ddraw(name) ? g_rd_sys_ddraw : name);
}
internal HMODULE WINAPI rd_scan_load_ex(LPCSTR name, HANDLE file, DWORD flags) {
    return ((HMODULE (WINAPI *)(LPCSTR, HANDLE, DWORD))g_rd_scan_real[1])(rd_is_ddraw(name) ? g_rd_sys_ddraw : name, file, flags);
}
// 1: the own renderer may go on - Windows' ddraw.dll is the one loaded; 0: a wrapper from the game folder is in already
internal int rd_wrapper_kept_out(void) {
    char folder[MAX_PATH], had[MAX_PATH];
    DWORD n = GetModuleFileNameA(NULL, folder, MAX_PATH);
    char *slash = n && n < MAX_PATH ? strrchr(folder, '\\') : NULL;
    if (!slash || (size_t)(slash - folder) + sizeof "\\ddraw.dll" > MAX_PATH) return 1;
    lstrcpyA(slash, "\\ddraw.dll");
    int there = GetFileAttributesA(folder) != INVALID_FILE_ATTRIBUTES;
    HMODULE in = GetModuleHandleA("ddraw.dll");
    // Loaded before the mod: NeoEE's exe imports DirectDrawCreate from it (dgVoodoo; only its copy protection's stub calls
    // it, at the start), so it is in before any DLL of the game folder. That costs nothing: the display DLLs import
    // only the three functions render_display_loaded takes over, and dgVoodoo does its work only in the DirectDraw it
    // creates. DDrawCompat is another thing - it hooks the window and GDI as it loads: it draws then.
    if (in && GetModuleFileNameA(in, had, MAX_PATH) && !lstrcmpiA(had, folder)) {
        if (ddrawcompat_loaded()) {
            if (g_log) fprintf(g_log, "# render: the game folder's ddraw.dll (DDrawCompat) was loaded before the mod - it draws;"
                                      " the own renderer needs it moved out of the folder\n");
            return 0;
        }
        if (g_log) fprintf(g_log, "# render: the game folder's ddraw.dll (a wrapper, not DDrawCompat) was loaded before the mod"
                                  " (NeoEE's exe imports it) - left unused: the display DLLs' DirectDraw is the mod's\n");
    }
    UINT s = GetSystemDirectoryA(g_rd_sys_ddraw, MAX_PATH);
    if (!s || s + sizeof "\\ddraw.dll" > MAX_PATH) return 1;
    lstrcatA(g_rd_sys_ddraw, "\\ddraw.dll");
    HMODULE sys = LoadLibraryA(g_rd_sys_ddraw);   // kept for the game's life
    HMODULE lle = GetModuleHandleA("Low-Level Engine.dll");
    static const char *const k_fn[2] = { "LoadLibraryA", "LoadLibraryExA" };
    static void *const k_hook[2] = { (void *)rd_scan_load, (void *)rd_scan_load_ex };
    int put = 0;
    for (int i = 0; i < 2 && lle && sys; i++) {
        g_rd_scan_slot[i] = gs_iat_slot(lle, "KERNEL32.dll", k_fn[i]);
        if (!g_rd_scan_slot[i]) continue;
        g_rd_scan_real[i] = *g_rd_scan_slot[i];   // whatever is there (another program's hook too): called on
        put += gs_slot_write(g_rd_scan_slot[i], (uintptr_t)k_hook[i]);
    }
    if (g_log) fprintf(g_log, "# render: Windows' ddraw.dll %s%s, the engine's DLL scan given it %d/2\n", sys ? "loaded" : "NOT loaded",
                       there ? " - the game folder's ddraw.dll (a wrapper) stays out; renderer = wrapper draws with it" : "", put);
    return 1;
}
// [display] renderer: wrapper 0, own 1 (rows.h)
internal int render_wanted(void) {
    return g_set.renderer == 1 && rd_wrapper_kept_out();
}
// autotest wrapper_dll=<path>: a ddraw.dll from outside the game folder (DDrawCompat for the picture compare - the
// player's folder holds none). Loaded before the display DLLs, their imports of ddraw.dll bind to it: a module of that
// name is loaded already and ddraw.dll is no KnownDLL. The renderer is the wrapper then.
internal int render_wrapper_dll(const char *autotest_ini) {
    char path[MAX_PATH];
    if (!autotest_ini || !ini_raw("autotest", "wrapper_dll", autotest_ini, path, sizeof path)) return 0;
    char full[MAX_PATH];
    if (!GetFullPathNameA(path, sizeof full, full, NULL)) lstrcpynA(full, path, sizeof full);
    HMODULE m = LoadLibraryA(full);
    if (g_log) fprintf(g_log, "# render: wrapper_dll %s: %s\n", full, m ? "loaded - the display DLLs draw through it" : "not loaded");
    return m != NULL;
}
// A TEST'S LEAN PICTURE ([autotest] lean_graphics, on by default): a headless test game draws without the effects that
// hold the graphics card's memory - the dynamic shadows' maps, the ambient occlusion, the transparency's lists, the
// water's reflection, the silhouettes, the smoothing - until the pipe first asks for a picture (shot, record, camtrace,
// picture, shadows, water: rd_lean_end). With them a test game held 918 MB of the card, without them 260; twelve
// test games filled the player's 10 GB card, it moved buffers out to the system's memory and back, and the player's
// game fell to 10 fps - its own frames waiting while the card idled at 12 - 23% (the player, 2026-12-06: "i found a
// catastropic spot, 9fps"; "maybe test games should run in a reduced fidelithy mode? most are are about logic and could
// disable most of our graphic features"). The pipe's toggles are those effects' own forces: what a test switches
// after the end stays as it set it.
internal volatile LONG g_rd_lean;   // 1 while lean
internal void rd_lean_start(void) {
    g_rd_lean = 1;
    g_ao.force = g_oit.force = g_sl.force = g_wa.mirror = 0;
    g_sh.on = 0;
    g_fx.on = 0;
}
// the effects as the settings have them; 1 if they were lean until now (the caller lets a few frames pass before a
// picture: the shadows' maps, the lists' room take their first frames)
internal int rd_lean_end(void) {
    if (!InterlockedExchange(&g_rd_lean, 0)) return 0;
    g_ao.force = g_oit.force = g_sl.force = g_wa.mirror = -1;
    g_sh.on = g_set.shadows == 1;
    g_fx.on = g_set.antialias;
    log_locked("# render: the test's lean picture ended - the effects as the settings have them\n");
    return 1;
}
// The ground's polygon pools moved where the game's DirectDraw draws too (render_frame.c rf_ground_pools_install): the
// mod's camera sees further and wider than the game's, and a region past the game's 12000 ground and 5000 water
// polygons ran into the vertex grids behind them - the display DLL's TransformToCamera read a polygon's vertex at 0x14
// (NeoEE, its wrapper loaded before the mod: the scenario editor, a 512-tile map; GitHub issue 12, 2026-12-10)
internal void rd_wrapper_pools(void) {
    int pools = rf_ground_pools_install();
    if (g_log) fprintf(g_log, "# render: the ground's polygon pools %d/2 the mod's (the game's DirectDraw draws)\n", pools);
}
internal void render_install(const char *autotest_ini) {
    if (render_wrapper_dll(autotest_ini) || !render_wanted()) { rd_wrapper_pools(); return; }
    if (g_fullscreen) {
        if (g_log) fprintf(g_log, "# render: own renderer needs [display] display_mode windowed or borderless - the game's ddraw.dll\n");
        rd_wrapper_pools();
        return;
    }
    InitializeCriticalSection(&g_rd_cs);
    if (!rd_vtables()) return;
    void **v = g_rd_vt[RDI_DD];
    v[0] = (void *)rd_dd_qi; v[1] = (void *)rd_dd_addref; v[2] = (void *)rd_dd_release;
    v[6] = (void *)rd_dd_create_surface; v[8] = (void *)rd_dd_enum_modes; v[10] = (void *)rd_dd_ok;
    v[11] = (void *)rd_dd_get_caps; v[12] = (void *)rd_dd_get_display_mode; v[13] = (void *)rd_dd_fourcc;
    v[15] = (void *)rd_dd_monitor_freq; v[19] = (void *)rd_dd_ok; v[20] = (void *)rd_dd_set_coop;
    v[21] = (void *)rd_dd_set_mode; v[22] = (void *)rd_dd_wait_vb; v[23] = (void *)rd_dd_vidmem; v[25] = (void *)rd_dd_ok;
    v[26] = (void *)rd_dd_ok; v[27] = (void *)rd_dd_identifier;
    v = g_rd_vt[RDI_SURF];
    v[0] = (void *)rd_sf_qi; v[1] = (void *)rd_sf_addref; v[2] = (void *)rd_sf_release; v[3] = (void *)rd_sf_add_attached;
    v[5] = (void *)rd_sf_blt; v[7] = (void *)rd_sf_bltfast; v[11] = (void *)rd_sf_flip; v[12] = (void *)rd_sf_get_attached;
    v[14] = (void *)rd_sf_get_caps; v[16] = (void *)rd_sf_get_colorkey; v[17] = (void *)rd_sf_get_dc; v[21] = (void *)rd_sf_get_pixel_format;
    v[22] = (void *)rd_sf_get_desc; v[24] = (void *)rd_sf_ok; v[25] = (void *)rd_sf_lock; v[26] = (void *)rd_sf_release_dc; v[27] = (void *)rd_sf_ok;
    v[29] = (void *)rd_sf_set_colorkey; v[32] = (void *)rd_sf_unlock;
    rd3_vtables();
    if (autotest_ini && (g_rd_trace = ini_int("autotest", "render_trace", 0, autotest_ini)) > 0) rd_trace_install();
    g_rd_dd.vt = g_rd_vt[RDI_DD];
    g_rd_on = 1;
    char layers[128];   // [display] overlay: the layers of the AI's plans drawn on the map (a FLAGS row, as its text)
    setting_text(&k_settings[SETTING_overlay], (const uint8_t *)&g_set.overlay, layers, sizeof layers);
    overlay_show(layers);
    g_sh.on = g_set.shadows == 1;   // [display] shadows = dynamic (render_shadows.c)
    g_fx.on = g_set.antialias;      // [display] antialias, anisotropy (render_fxaa.c)
    g_fx.depth = g_set.antialias_depth;
    if (g_headless && g_set.lean_graphics) {
        rd_lean_start();
        log_locked("# render: a test's lean picture: shadows, ambient occlusion, transparency, reflection, silhouettes and smoothing off"
                   " until the pipe asks for a picture (autotest lean_graphics)\n");
    }
    g_fx.aniso = 1 << g_set.anisotropy;   // the CHOICE's index: 0 (off) is 1 sample ... 4 (x16) is 16
    g_rwl_free = g_set.draw_during_steps;   // [display] draw_during_steps, step_handoff_ms (render_3d.c)
    g_rwl_handoff_after = g_set.step_handoff_ms;
    g_mo.on = g_set.gpu_animation;          // [display] gpu_animation (render_morph.c)
    g_rg.on = 1;
    log_locked("# ground: the mesh's changes hooked %d/4\n", rg_changes_install());
    g_gm_margin = g_set.ground_margin;      // [display] ground_margin, object_margin (render_frame.c)
    g_om_margin = g_set.object_margin;
    tnl_pick_install();   // display.c: the T&L rasterizer, whatever the game's setting
    int pools = rf_ground_pools_install();   // before the ground's first update (render_frame.c)
    rf_view_install();   // render_frame.c: the units' draw's own projections with the camera now
    rf_follow_install();   // render_frame.c: the camera on a unit on the frame's time
    int locks = rd_world_lock_install(), parts = rd_render_objects_install();   // the minute line's wait and parts
    if (g_log) fprintf(g_log, "# render: own renderer on (Direct3D 11) - the display DLLs' DirectDraw at their load%s; world lock hooks %d/10,"
                       " render object hooks %d/5, the ground's polygon pools %d/2; shadows %s\n", g_rd_trace > 0 ? ", calls traced" : "",
                       locks, parts, pools, g_sh.on ? "dynamic" : "the game's");
}

// THE SHADERS KEPT (present_d3d.c): every shader the renderer compiles, warmed by a thread of its own at the device's
// start - each read from the folder or compiled into it, then the folder's other files not written for a week removed
// (a source changed since; test games share the folder, their builds' shaders are others').
// A shader not listed here is compiled at its first use, and the log says so ("at its use")
struct rd_warm { const char *src; size_t n; const char *entry, *target; };
#define RD_WARM(s, e, t) { s, sizeof s - 1, e, t }
internal const struct rd_warm k_rd_warm[] = {
    RD_WARM(k_shader, "vs", "vs_4_0"), RD_WARM(k_shader, "ps", "ps_4_0"), RD_WARM(k_crt_shader, "ps", "ps_4_0"),
    RD_WARM(k_rd2_shader, "vs", "vs_4_0"), RD_WARM(k_rd2_shader, "ps", "ps_4_0"), RD_WARM(k_rtl_shader, "ps", "ps_4_0"),
    RD_WARM(k_rd3_shader, "vs", "vs_4_0"), RD_WARM(k_rd3_shader, "ps", "ps_4_0"),
    RD_WARM(k_sh_shader, "vs", "vs_4_0"), RD_WARM(k_sh_mix, "ps", "ps_4_0"), RD_WARM(k_sh_shader, "ps", "ps_4_0"),
    RD_WARM(k_rd3_shader, "wfog", "ps_4_0"), RD_WARM(k_rd3_shader, "wund", "ps_4_0"), RD_WARM(k_rd3_shader, "gsq", "gs_4_0"),
    RD_WARM(k_rd3_shader, "pwel", "ps_4_0"), RD_WARM(k_rd3_shader, "skrow", "ps_4_0"), RD_WARM(k_rd3_shader, "pswel", "ps_4_0"),
    RD_WARM(k_rd3_shader, "psoit", "ps_5_0"), RD_WARM(k_rd3_shader, "psoitt", "ps_5_0"), RD_WARM(k_rd3_shader, "poitc", "ps_5_0"),
    RD_WARM(k_rd3_shader, "vsil", "vs_4_0"), RD_WARM(k_rd3_shader, "psil", "ps_4_0"), RD_WARM(k_rd3_shader, "pslc", "ps_4_0"), RD_WARM(k_rd3_shader, "psbd", "ps_4_0"),
    RD_WARM(k_fx_shader, "ps", "ps_4_0"), RD_WARM(k_fx_shader, "fxd", "ps_4_0"),
    RD_WARM(k_ao_shader, "ao", "ps_4_0"), RD_WARM(k_ao_shader, "bx", "ps_4_0"), RD_WARM(k_ao_shader, "by", "ps_4_0"), RD_WARM(k_ao_shader, "bv", "ps_4_0"),
    RD_WARM(k_ro_shader, "vs", "vs_4_0"), RD_WARM(k_ro_shader, "ps", "ps_4_0"), RD_WARM(k_ro_shader, "pst", "ps_4_0"),
};
#define RD_WARM_N ((int)(sizeof k_rd_warm / sizeof k_rd_warm[0]))
internal DWORD WINAPI rd_shaders_warm(void *arg) {
    (void)arg;
    g_shc_warm_thread = GetCurrentThreadId();
    LARGE_INTEGER t0, t1, fq;
    QueryPerformanceCounter(&t0);
    LONG read0 = g_shc.read, made0 = g_shc.made;
    uint64_t keys[RD_WARM_N];
    for (int i = 0; i < RD_WARM_N; i++) {
        const struct rd_warm *w = &k_rd_warm[i];
        keys[i] = shc_key(w->src, w->n, w->entry, w->target);
        ID3DBlob *b = d3d_compile(w->src, w->n, w->entry, w->target);
        D3D_RELEASE(b);
    }
    int gone = 0;   // the folder's files of no listed shader, a week old
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    uint64_t old = (((uint64_t)now.dwHighDateTime << 32) | now.dwLowDateTime) - 7ULL * 24 * 3600 * 10000000;
    char pat[MAX_PATH], name[MAX_PATH];
    wsprintfA(pat, "%s*.cso", g_shc.dir);
    WIN32_FIND_DATAA fd;
    HANDLE h = g_shc.dir[0] ? FindFirstFileA(pat, &fd) : INVALID_HANDLE_VALUE;
    if (h != INVALID_HANDLE_VALUE) {
        do {
            int ours = 0;
            for (int i = 0; i < RD_WARM_N && !ours; i++) { shc_path(name, keys[i]); ours = !lstrcmpiA(name + lstrlenA(g_shc.dir), fd.cFileName); }
            if (!ours && (((uint64_t)fd.ftLastWriteTime.dwHighDateTime << 32) | fd.ftLastWriteTime.dwLowDateTime) < old) { wsprintfA(name, "%s%s", g_shc.dir, fd.cFileName); gone += DeleteFileA(name) != 0; }
        } while (FindNextFileA(h, &fd));
        FindClose(h);
    }
    QueryPerformanceCounter(&t1);
    QueryPerformanceFrequency(&fq);
    if (g_log) log_locked("# display: shaders warmed in %.0f ms: %ld read back, %ld compiled, %d old ones removed (%s)\n",
                          (double)(t1.QuadPart - t0.QuadPart) * 1000.0 / (double)fq.QuadPart, g_shc.read - read0, g_shc.made - made0, gone,
                          g_shc.dir[0] ? g_shc.dir : "no folder: compiled, not kept");
    g_shc_warm_thread = 0;
    return 0;
}
internal void rd_shaders_warm_start(void) {
    if (!g_rd_on) return;   // the present's own three only (compiled at the device's start)
    HANDLE t = CreateThread(NULL, 0, rd_shaders_warm, NULL, 0, NULL);
    if (t) { SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL); CloseHandle(t); }
}
#else
// Linux, macOS: no own renderer (g_rd_on stays 0) - nothing to install, no target, the menus at their own size.
// render_present takes a DirectDraw surface: its caller is Windows only. inline: no warning where a caller is left out.
internal inline void render_install(const char *autotest_ini) { (void)autotest_ini; }
internal inline void render_display_loaded(HMODULE m, const char *name) { (void)m; (void)name; }
internal inline void rd_scale_set(int lw, int lh, int rw, int rh) { (void)(lw | lh | rw | rh); }
internal inline int rd_menu_view(int lw, int lh) { (void)lw; (void)lh; return 0; }
internal inline void rd_menu_view_off(void) {}
internal inline int rd_text_target(const void *p) { (void)p; return 0; }
internal inline int rd_text_scale(const void *p, float *sx, float *sy) { (void)p; (void)sx; (void)sy; return 0; }
internal inline void rd_text_room(const void *p, DWORD *w, DWORD *h) { (void)p; (void)w; (void)h; }
internal inline int rd_text_layer(void *p, const RECT *r, const uint8_t *b, const uint8_t *w, int pitch) {
    (void)p; (void)r; (void)b; (void)w; (void)pitch;
    return 0;
}
internal inline void rd_shaders_warm_start(void) {}
#endif
