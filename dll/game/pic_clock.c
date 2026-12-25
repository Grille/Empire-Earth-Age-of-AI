// THE PICTURE'S CLOCK (the pipe's `record ... fps N`, engine/render_record.c; the player 2026-12-25, of a video made with
// the recorder: "the games lag is sometimes visible, the recorder should sync with the sim steps"). What is drawn runs on
// the real time: the units between the last two steps, the camera's ride, the water, the game's own animations - and the
// steps come by a timer. A step that took long, or a picture that did, stood and leapt in the recording. While this clock
// is on, time is made instead: each picture moves it on by its share of a second, the steps due by then run - each at the
// very time it is due - and the picture waits for them (pic_clock_picture on the render thread, pic_clock_hold on the
// simulation's). However long either takes, every picture shows what a PC that never falls behind would have shown.
// Everything drawn asks pic_ticks(); the game's own code asks TMGetTime (Low-Level Engine), whose counter is this clock
// too from the first recording on (pclk_engine_clock). Off, it is the real time less what the recordings ran behind it: it
// never jumps, and the lockstep server's next tick, reckoned with TMGetTime, stays due when it was.
#define PC_TICK_MS 350      // the lockstep server's time between its ticks, each of rate x this / 1000 steps
#define PC_STEP_MS 10000    // a picture waits this long for its steps, then goes without them (counted: late)
#define PC_LOST_MS 20000    // no sign of a picture for this long (the game left, the window closed): the clock ends itself
internal struct {
    volatile LONG on, hooked;    // hooked: the simulation's wait asks pic_clock_hold (test/control.c, voice/chat.c)
    volatile LONG left, idle;    // the steps due that haven't run; the simulation waits for the next
    volatile LONGLONG now, behind;
    double pic;                  // the picture's time, in the counter's ticks (now, unrounded)
    double due, period;          // when the next step is due, the time between two
    volatile LONG speed;         // steps in the time of one (voice/chat.c: the speeds above 2.5)
    volatile DWORD asked;        // the last sign of a picture, os_ticks (pic_clock_alive)
    LONG late;                   // the pictures that went without their steps, and the clock's starts within a recording
    os_event go, done;
    float step_ms;               // the game time before the step under way
} g_pclk;
internal int pic_clock_on(void) { return g_pclk.on != 0; }
internal double pclk_per_ms(void) {
    static double per;
    if (!(per > 0)) { LARGE_INTEGER f; os_perf_freq(&f); per = (double)f.QuadPart / 1000.0; }
    return per;
}
internal LONGLONG pic_ticks(void) {   // as qpc_ticks, of what is drawn
    if (g_pclk.on) return os_atomic_xadd64(&g_pclk.now, 0);
    return qpc_ticks() - os_atomic_xadd64(&g_pclk.behind, 0);
}

// The engine's clock: TMGetTime reads the performance counter, or timeGetTime where there is none - the engine DLL's own
// two imports, so its water's frames, its timers and the exe's calls all read the same.
#ifdef _WIN32
internal LONGLONG g_pclk_t0;
internal DWORD g_pclk_ms0;
internal BOOL WINAPI pclk_counter(LARGE_INTEGER *t) { t->QuadPart = pic_ticks(); return TRUE; }
internal DWORD WINAPI pclk_time(void) { return g_pclk_ms0 + (DWORD)(LONGLONG)((double)(pic_ticks() - g_pclk_t0) / pclk_per_ms()); }
internal int pclk_engine_clock(void) {
    static int done;
    if (done) return done > 0;
    void *was;
    HMODULE m = GetModuleHandleA("Low-Level Engine.dll"), mm = GetModuleHandleA("winmm.dll");
    typedef DWORD (WINAPI *ms_fn)(void);
    ms_fn ms = mm ? (ms_fn)(void *)GetProcAddress(mm, "timeGetTime") : NULL;
    uintptr_t a = module_import_slot(m, "KERNEL32.dll", "QueryPerformanceCounter"), b = module_import_slot(m, "WINMM.dll", "timeGetTime");
    if (ms) g_pclk_t0 = pic_ticks(), g_pclk_ms0 = ms();
    int ok = a && b && ms && iat_hook(a, "KERNEL32.dll", "QueryPerformanceCounter", (void *)pclk_counter, &was);
    if (ok && !iat_hook(b, "WINMM.dll", "timeGetTime", (void *)pclk_time, &was)) ok = 0;
    log_locked("# picture clock: the engine's time %s\n", ok ? "hooked" : "NOT hooked");
    done = ok ? 1 : -1;
    return ok;
}
#else
internal int pclk_engine_clock(void) { return 0; }
#endif

// ready to be started: "" or why not
internal const char *pic_clock_ready(void) {
    if (g_mp) return "not in a multiplayer game: its steps are every PC's";
    if (!g_pclk.hooked) return "the simulation's wait isn't hooked";
    if (!g_pclk.go) g_pclk.go = os_event_new(FALSE, FALSE), g_pclk.done = os_event_new(FALSE, FALSE);
    if (!g_pclk.go || !g_pclk.done || !pclk_engine_clock()) return "the engine's clock isn't hooked";
    return "";
}
internal double pclk_period(void) {   // the steps as the server grants them at the normal pace: so many a tick
    ee_server *srv = game_server();
    int rate = srv ? server_get_rate(srv) : 0, steps = rate * PC_TICK_MS / 1000, k = g_pclk.speed > 1 ? (int)g_pclk.speed : 1;
    return pclk_per_ms() * PC_TICK_MS / (steps > 0 ? steps : 15) / k;
}
// a picture still under way, waiting for something else: 5 s of a busy disk ended the clock within a recording, and the
// video leapt by them (four games writing at once, 2026-12-25)
internal void pic_clock_alive(void) { g_pclk.asked = os_ticks(); }
internal void pic_clock_start(void) {   // the render thread
    LONGLONG t = pic_ticks();
    os_atomic_xchg64(&g_pclk.now, t);
    g_pclk.pic = (double)t;
    g_pclk.period = pclk_period();
    g_pclk.due = g_pclk.pic + g_pclk.period;
    g_pclk.asked = os_ticks();
    os_atomic_xchg(&g_pclk.left, 0);
    os_atomic_xchg(&g_pclk.idle, 0);
    os_atomic_xchg(&g_pclk.on, 1);
}
internal void pic_clock_end(void) {   // either thread
    if (!g_pclk.on) return;
    os_atomic_xchg64(&g_pclk.behind, qpc_ticks() - os_atomic_xadd64(&g_pclk.now, 0));
    os_atomic_xchg(&g_pclk.on, 0);
    os_event_set(g_pclk.go);
}
// the simulation stands and its steps don't come: paused, stopped, no game
internal int pclk_no_steps(void) {
    ee_physics *ph = game_physics();
    return !ph || !physics_get_running(ph) || game_paused();
}
// After a shown picture (the render thread, no lock held): the clock on by ms, the steps due by then run first
internal void pic_clock_picture(double ms) {
    if (!g_pclk.on) return;
    g_pclk.asked = os_ticks();
    for (DWORD t0 = g_pclk.asked; !g_pclk.idle && !pclk_no_steps() && os_ticks() - t0 < PC_STEP_MS;) os_event_wait(g_pclk.done, 20);
    g_pclk.pic += ms * pclk_per_ms();
    g_pclk.period = pclk_period();
    if (pclk_no_steps()) g_pclk.due += ms * pclk_per_ms();
    else {
        LONG n = 0;
        for (double d = g_pclk.due; d <= g_pclk.pic; d += g_pclk.period) n++;
        if (n + g_pclk.left > 0) {
            os_atomic_add(&g_pclk.left, n);
            os_event_set(g_pclk.go);
            DWORD t0 = os_ticks();
            while ((g_pclk.left > 0 || !g_pclk.idle) && !pclk_no_steps() && os_ticks() - t0 < PC_STEP_MS) os_event_wait(g_pclk.done, 20);
            if (g_pclk.left > 0) {   // without them
                g_pclk.late++;
                os_atomic_xchg(&g_pclk.left, 0);
                g_pclk.due = g_pclk.pic + g_pclk.period;
            }
        }
    }
    os_atomic_xchg64(&g_pclk.now, (LONGLONG)g_pclk.pic);
    g_pclk.asked = os_ticks();
}
// The simulation's wait before its steps, while the clock is on: until one is due. 0 the clock ended meanwhile
internal int pic_clock_hold(void) {
    while (g_pclk.on && g_pclk.left <= 0) {
        os_atomic_xchg(&g_pclk.idle, 1);
        os_event_set(g_pclk.done);
        if (os_event_wait(g_pclk.go, 100) != 0 && os_ticks() - g_pclk.asked > PC_LOST_MS) pic_clock_end();
    }
    os_atomic_xchg(&g_pclk.idle, 0);   // before a step counts left down: at 0 with this set the last one is through, its lock let go
    return g_pclk.on != 0;
}
// round each step: at its own time; counted when the game time went on (a step not granted doesn't)
internal void pic_clock_step(ee_physics *ph, int after) {
    if (!g_pclk.on) return;
    if (!after) {
        g_pclk.step_ms = physics_get_time_ms(ph);
        os_atomic_xchg64(&g_pclk.now, (LONGLONG)g_pclk.due);
    } else if (physics_get_time_ms(ph) != g_pclk.step_ms) {
        g_pclk.due += g_pclk.period;
        os_atomic_dec(&g_pclk.left);
    }
}
