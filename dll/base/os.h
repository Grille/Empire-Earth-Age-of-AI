// THE OPERATING SYSTEM: the services every part asks of it - locks, atomics, the clock, threads, events, files and
// folders, the ini files, the environment - by names of the DLL's own (included after lang.h, before every part -
// eeaimod.c). On Windows each name is the Win32 call itself, word for word (a macro: the retail DLL's machine code is
// what it was, scripts/build/code_same.py); on Linux and macOS (OpenEE64's builds there, EE_MOD_NATIVE) each is the
// POSIX way to the same meaning, below. What has no meaning off Windows - the DLL's Win32 dialogs and windows, its
// Direct3D renderer, patching the retail exe, the crash handler - stays Win32 in its own file, under #ifdef _WIN32.
// A path's separator is OS_SEP ("\\" on Windows, "/" elsewhere), a char OS_SEP_C: "ageofai" OS_SEP "ageofai.ini".
// What a multiplayer game's PCs must see alike is one rule on every OpenEE64 build, Windows' too (EE_MOD_NATIVE, at
// the end): texts compared without their case (chars.h), a folder's names in one order, the ini files read by one
// parser - the retail DLL keeps Windows' own calls for them. On Linux and macOS every file function takes the
// mod's paths as Windows writes them (C:\..\Mods\ageofai\x.ini) and resolves them through OpenEE64's platform layer.

#ifdef EE_MOD_NATIVE
#include <string.h>
#include <stdlib.h>
#endif
#include "chars.h"     // a letter, a digit, a text's case alike everywhere (OpenEE64's builds; retail: the C runtime)
#include "simsort.h"   // a sort and a lookup alike everywhere (OpenEE64's builds; retail: qsort and bsearch)

// a game object deleted by its virtual destructor (its class's first virtual function): Microsoft's C++ ABI gives
// it slot 0, with 1 for "free it too"; Itanium's (Linux, macOS) slot 1 is the one that frees, slot 0 only
// destroys. The object is named twice: pass a variable.
#ifdef _WIN32
#define OBJ_DELETE(p) ((void (__thiscall *)(void *, int))(*(void ***)p)[0])(p, 1)
#else
#define OBJ_DELETE(p) ((void (*)(void *))(*(void ***)p)[1])(p)
#endif

#ifdef _WIN32

#define OS_SEP "\\"
#define OS_SEP_C '\\'

// a lock a thread may take again while it holds it (a critical section)
typedef CRITICAL_SECTION os_lock;
#define os_lock_init(l) InitializeCriticalSection(l)
#define os_lock_enter(l) EnterCriticalSection(l)
#define os_lock_leave(l) LeaveCriticalSection(l)

// atomics on a volatile LONG (the 64 ones on a LONG64): inc/dec/add64 give the new value, the others the old
#define os_atomic_inc(p) InterlockedIncrement(p)
#define os_atomic_dec(p) InterlockedDecrement(p)
#define os_atomic_xchg(p, v) InterlockedExchange(p, v)
#define os_atomic_cas(p, v, cmp) InterlockedCompareExchange(p, v, cmp)   // v stored when *p was cmp; the old *p
#define os_atomic_add(p, v) InterlockedExchangeAdd(p, v)
#define os_atomic_or(p, v) InterlockedOr(p, v)
#define os_atomic_and(p, v) InterlockedAnd(p, v)
#define os_atomic_add64(p, v) InterlockedAdd64(p, v)
#define os_atomic_xadd64(p, v) InterlockedExchangeAdd64(p, v)
#define os_atomic_xchg64(p, v) InterlockedExchange64(p, v)
#define os_barrier() MemoryBarrier()
#define os_pause() YieldProcessor()

// the clock: milliseconds since the PC started (wraps after 49 days), a nap, the fine counter and its rate a second,
// the local date and time
#define os_ticks() GetTickCount()
#define os_sleep(ms) Sleep(ms)
#define os_perf_count(li) QueryPerformanceCounter(li)
#define os_perf_freq(li) QueryPerformanceFrequency(li)
#define os_local_time(st) GetLocalTime(st)

// threads: OS_THREAD(name, arg) heads a thread's function (it returns 0); one started (a stack of its own size: the
// bytes reserved), waited for, let go
typedef HANDLE os_thread;
#define OS_THREAD(name, arg) DWORD WINAPI name(LPVOID arg)
#define os_thread_new(fn, arg) CreateThread(NULL, 0, fn, arg, 0, NULL)
#define os_thread_new_stack(fn, arg, bytes) CreateThread(NULL, bytes, fn, arg, STACK_SIZE_PARAM_IS_A_RESERVATION, NULL)
#define os_thread_join(t) (WaitForSingleObject(t, INFINITE), CloseHandle(t))   // waited for and let go
#define os_thread_close(t) CloseHandle(t)
#define os_thread_id() GetCurrentThreadId()

// events: set wakes the waiters (a manual one stays set until reset); wait gives WAIT_OBJECT_0, else WAIT_TIMEOUT
typedef HANDLE os_event;
#define os_event_new(manual, set) CreateEventA(NULL, manual, set, NULL)
#define os_event_set(e) SetEvent(e)
#define os_event_reset(e) ResetEvent(e)
#define os_event_wait(e, ms) WaitForSingleObject(e, ms)
#define os_event_close(e) CloseHandle(e)

// text: the Windows meanings (strcpyn copies at most cap - 1 characters and ends them; strlen of NULL is 0;
// sprintf has no floats)
#define os_strcpyn(d, s, cap) lstrcpynA(d, s, cap)
#define os_strcpy(d, s) lstrcpyA(d, s)
#define os_strcat(d, s) lstrcatA(d, s)
#define os_strlen(s) lstrlenA(s)
#define os_strcmp(a, b) lstrcmpA(a, b)
#define os_sprintf wsprintfA
#define os_strdup(s) _strdup(s)
#ifdef EE_MOD_NATIVE   // the case folded by one rule on every system (chars.h)
#define os_strcmpi(a, b) fold_icmp(a, b)
#define os_stricmp(a, b) fold_icmp_ascii(a, b)
#define os_strnicmp(a, b, n) fold_nicmp_ascii(a, b, n)
#else
#define os_strcmpi(a, b) lstrcmpiA(a, b)
#define os_stricmp(a, b) _stricmp(a, b)
#define os_strnicmp(a, b, n) _strnicmp(a, b, n)
#endif

// files and folders: GetFileAttributesA's bits (INVALID_FILE_ATTRIBUTES: none there), a folder made, a file deleted,
// copied (fail: not over one there), moved over one there, its size and time (WIN32_FILE_ATTRIBUTE_DATA's fields),
// a path made whole
#define os_file_attr(p) GetFileAttributesA(p)
#define os_mkdir(p) CreateDirectoryA(p, NULL)
#define os_file_delete(p) DeleteFileA(p)
#define os_file_copy(from, to, fail) CopyFileA(from, to, fail)
#define os_file_move(from, to) MoveFileExA(from, to, MOVEFILE_REPLACE_EXISTING)
typedef WIN32_FILE_ATTRIBUTE_DATA os_file_data;
#define os_file_info(p, fa) GetFileAttributesExA(p, GetFileExInfoStandard, fa)
#define os_full_path(p, cap, out) GetFullPathNameA(p, cap, out, NULL)
#define os_fopen(p, mode) fopen(p, mode)   // a file opened (the mod's fopen: on Linux and macOS its path resolved)

#ifndef EE_MOD_NATIVE   // (OpenEE64's builds: the folders and the ini files by the mod's own rules, at the end)
// a folder's files: a pattern ("dir\\*.eeai"), the first one (INVALID_HANDLE_VALUE: none), the next (0: no more)
typedef WIN32_FIND_DATAA os_find_data;
typedef HANDLE os_find;
#define os_find_first(pat, fd) FindFirstFileA(pat, fd)
#define os_find_next(h, fd) FindNextFileA(h, fd)
#define os_find_close(h) FindClose(h)

// the ini files: a key's text (sec or key NULL: the names, each ended, the list ended twice), a whole number, a key
// written (val NULL: deleted)
#define os_ini_get(sec, key, def, out, cap, file) GetPrivateProfileStringA(sec, key, def, out, cap, file)
#define os_ini_int(sec, key, def, file) GetPrivateProfileIntA(sec, key, def, file)
#define os_ini_set(sec, key, val, file) WritePrivateProfileStringA(sec, key, val, file)
#endif

// the environment, the command line, the program's end now
#define os_getenv(name, out, cap) GetEnvironmentVariableA(name, out, cap)
#define os_setenv(name, val) SetEnvironmentVariableA(name, val)
#define os_command_line() GetCommandLineA()
#define os_exit_now(code) TerminateProcess(GetCurrentProcess(), code)

#else   // Linux, macOS

#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <wchar.h>
#include <strings.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/time.h>

#define OS_SEP "/"
#define OS_SEP_C '/'

#define __thiscall   // (Windows' x86 convention: none on x64 and arm64)
#ifndef WHEEL_DELTA
#define WHEEL_DELTA 120   // a mouse wheel's notch, in Windows' units
#endif

typedef int64_t LONG64;
typedef uint64_t UINT64;
#ifndef INVALID_FILE_ATTRIBUTES
#define INVALID_FILE_ATTRIBUTES ((DWORD)-1)
#endif
#ifndef FILE_ATTRIBUTE_DIRECTORY
#define FILE_ATTRIBUTE_DIRECTORY 0x10
#define FILE_ATTRIBUTE_NORMAL 0x80
#endif
#ifndef WAIT_OBJECT_0
#define WAIT_OBJECT_0 0u
#define WAIT_TIMEOUT 258u
#endif
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE ((HANDLE)(intptr_t)-1)
#endif

typedef pthread_mutex_t os_lock;
internal inline void os_lock_init(os_lock *l) {
    pthread_mutexattr_t a;
    pthread_mutexattr_init(&a);
    pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);   // a critical section's: its holder may take it again
    pthread_mutex_init(l, &a);
    pthread_mutexattr_destroy(&a);
}
#define os_lock_enter(l) pthread_mutex_lock(l)
#define os_lock_leave(l) pthread_mutex_unlock(l)

#define os_atomic_inc(p) __atomic_add_fetch(p, 1, __ATOMIC_SEQ_CST)
#define os_atomic_dec(p) __atomic_sub_fetch(p, 1, __ATOMIC_SEQ_CST)
#define os_atomic_xchg(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_cas(p, v, cmp) __extension__({ __typeof__(*(p) + 0) os_old_ = (cmp); \
    __atomic_compare_exchange_n(p, &os_old_, v, 0, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST); os_old_; })
#define os_atomic_add(p, v) __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_or(p, v) __atomic_fetch_or(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_and(p, v) __atomic_fetch_and(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_add64(p, v) __atomic_add_fetch(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_xadd64(p, v) __atomic_fetch_add(p, v, __ATOMIC_SEQ_CST)
#define os_atomic_xchg64(p, v) __atomic_exchange_n(p, v, __ATOMIC_SEQ_CST)
#define os_barrier() __atomic_thread_fence(__ATOMIC_SEQ_CST)
#if defined(__x86_64__) || defined(__i386__)
#define os_pause() __builtin_ia32_pause()
#elif defined(__aarch64__)
#define os_pause() __asm__ volatile ("yield")
#else
#define os_pause() ((void)0)
#endif

internal inline DWORD os_ticks(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (DWORD)((uint64_t)t.tv_sec * 1000u + (uint64_t)t.tv_nsec / 1000000u);
}
internal inline void os_sleep(DWORD ms) {
    struct timespec t = { (time_t)(ms / 1000u), (long)(ms % 1000u) * 1000000L };
    while (nanosleep(&t, &t) && errno == EINTR) {}
}
internal inline BOOL os_perf_count(LARGE_INTEGER *li) {   // nanoseconds
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    li->QuadPart = (LONGLONG)t.tv_sec * 1000000000LL + t.tv_nsec;
    return 1;
}
internal inline BOOL os_perf_freq(LARGE_INTEGER *li) { li->QuadPart = 1000000000LL; return 1; }
internal inline void os_local_time(SYSTEMTIME *st) {
    struct timeval tv;
    struct tm tm;
    gettimeofday(&tv, NULL);
    time_t s = tv.tv_sec;
    localtime_r(&s, &tm);
    st->wYear = (WORD)(tm.tm_year + 1900);
    st->wMonth = (WORD)(tm.tm_mon + 1);
    st->wDayOfWeek = (WORD)tm.tm_wday;
    st->wDay = (WORD)tm.tm_mday;
    st->wHour = (WORD)tm.tm_hour;
    st->wMinute = (WORD)tm.tm_min;
    st->wSecond = (WORD)tm.tm_sec;
    st->wMilliseconds = (WORD)(tv.tv_usec / 1000);
}

typedef pthread_t os_thread;
#define OS_THREAD(name, arg) void *name(void *arg)
internal inline os_thread os_thread_new_stack(void *(*fn)(void *), void *arg, size_t bytes) {
    pthread_t t;
    pthread_attr_t a;
    pthread_attr_init(&a);
    if (bytes) pthread_attr_setstacksize(&a, bytes);
    int bad = pthread_create(&t, &a, fn, arg);
    pthread_attr_destroy(&a);
    return bad ? (os_thread)0 : t;
}
#define os_thread_new(fn, arg) os_thread_new_stack(fn, arg, 0)
#define os_thread_join(t) pthread_join(t, NULL)
#define os_thread_close(t) pthread_detach(t)
internal inline DWORD os_thread_id(void) {
    static __thread DWORD id;
    static DWORD next;
    if (!id) id = __atomic_add_fetch(&next, 1, __ATOMIC_SEQ_CST);   // a number of its own for each thread, never 0
    return id;
}

struct os_event_posix { pthread_mutex_t m; pthread_cond_t c; int manual, set; };
typedef struct os_event_posix *os_event;
internal inline os_event os_event_new(int manual, int set) {
    os_event e = (os_event)calloc(1, sizeof *e);
    if (!e) return NULL;
    pthread_mutex_init(&e->m, NULL);
    pthread_cond_init(&e->c, NULL);
    e->manual = manual;
    e->set = set;
    return e;
}
internal inline BOOL os_event_set(os_event e) {
    pthread_mutex_lock(&e->m);
    e->set = 1;
    pthread_cond_broadcast(&e->c);
    pthread_mutex_unlock(&e->m);
    return 1;
}
internal inline BOOL os_event_reset(os_event e) {
    pthread_mutex_lock(&e->m);
    e->set = 0;
    pthread_mutex_unlock(&e->m);
    return 1;
}
internal inline DWORD os_event_wait(os_event e, DWORD ms) {
    struct timespec until;
    clock_gettime(CLOCK_REALTIME, &until);
    until.tv_sec += ms / 1000u;
    until.tv_nsec += (long)(ms % 1000u) * 1000000L;
    if (until.tv_nsec >= 1000000000L) { until.tv_sec++; until.tv_nsec -= 1000000000L; }
    int late = 0;
    pthread_mutex_lock(&e->m);
    while (!e->set && !late)
        late = ms == INFINITE ? pthread_cond_wait(&e->c, &e->m) != 0
                              : pthread_cond_timedwait(&e->c, &e->m, &until) != 0;
    int got = e->set;
    if (got && !e->manual) e->set = 0;   // an auto-reset event wakes one wait
    pthread_mutex_unlock(&e->m);
    return got ? WAIT_OBJECT_0 : WAIT_TIMEOUT;
}
internal inline BOOL os_event_close(os_event e) {
    if (!e) return 0;
    pthread_cond_destroy(&e->c);
    pthread_mutex_destroy(&e->m);
    free(e);
    return 1;
}

internal inline char *os_strcpyn(char *d, const char *s, int cap) {
    if (cap <= 0) return d;
    int i = 0;
    for (; i < cap - 1 && s[i]; i++) d[i] = s[i];
    d[i] = 0;
    return d;
}
#define os_strcpy(d, s) strcpy(d, s)
#define os_strcat(d, s) strcat(d, s)
#define os_strlen(s) __extension__({ const char *os_s_ = (s); os_s_ ? (int)strlen(os_s_) : 0; })
#define os_strcmp(a, b) strcmp(a, b)
#define os_strcmpi(a, b) fold_icmp(a, b)   // the case folded by one rule on every system (chars.h)
#define os_sprintf sprintf
#define os_stricmp(a, b) fold_icmp_ascii(a, b)
#define os_strnicmp(a, b, n) fold_nicmp_ascii(a, b, n)
#define os_strdup(s) strdup(s)

// THE MOD'S PATHS: Windows' (C:\..\Mods\ageofai\x.ini, any separator, any letter case), as OpenEE64 hands them to a
// module and as the game writes its own; every file function below takes them so and opens the native file. The
// host - OpenEE64's C++ layer, by its platform's PlatPathToNative - maps one: the drive letter's folder, the
// separators, each existing name found in any letter case, a missing tail kept as written, a relative path from the
// working folder; out gets the native absolute path (cap bytes) -> its length, 0: none (too long, a \\server path).
int os_host_native_path(const char *in, char *out, int cap);
#define OS_NATIVE_CAP 4096
// p as a native path in buf (OS_NATIVE_CAP bytes): the host's, else p with its backslashes turned
internal inline const char *os_native(const char *p, char *buf) {
    if (os_host_native_path(p, buf, OS_NATIVE_CAP) > 0) return buf;
    int i = 0;
    for (; p[i] && i < OS_NATIVE_CAP - 1; i++) buf[i] = p[i] == '\\' ? '/' : p[i];
    buf[i] = 0;
    return buf;
}
internal inline FILE *os_fopen(const char *p, const char *mode) {
    char n[OS_NATIVE_CAP];
    return fopen(os_native(p, n), mode);
}
internal inline DWORD os_file_attr(const char *p) {
    char n[OS_NATIVE_CAP];
    struct stat s;
    if (stat(os_native(p, n), &s)) return INVALID_FILE_ATTRIBUTES;
    return S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
}
internal inline BOOL os_mkdir(const char *p) { char n[OS_NATIVE_CAP]; return mkdir(os_native(p, n), 0777) == 0; }
internal inline BOOL os_file_delete(const char *p) { char n[OS_NATIVE_CAP]; return unlink(os_native(p, n)) == 0; }
internal inline BOOL os_file_copy(const char *from, const char *to, BOOL fail) {
    char nf[OS_NATIVE_CAP], nt[OS_NATIVE_CAP];
    os_native(from, nf);
    os_native(to, nt);
    if (fail && !access(nt, F_OK)) return 0;
    FILE *a = fopen(nf, "rb"), *b = a ? fopen(nt, "wb") : NULL;
    char buf[65536];
    size_t n;
    int ok = a && b;
    while (ok && (n = fread(buf, 1, sizeof buf, a)) > 0) ok = fwrite(buf, 1, n, b) == n;
    if (a) fclose(a);
    if (b && fclose(b)) ok = 0;
    return ok;
}
internal inline BOOL os_file_move(const char *from, const char *to) {
    char nf[OS_NATIVE_CAP], nt[OS_NATIVE_CAP];
    return rename(os_native(from, nf), os_native(to, nt)) == 0;
}
typedef struct { DWORD dwFileAttributes; FILETIME ftLastWriteTime; DWORD nFileSizeHigh, nFileSizeLow; } os_file_data;
internal inline BOOL os_file_info(const char *p, os_file_data *fa) {
    char n[OS_NATIVE_CAP];
    struct stat s;
    if (stat(os_native(p, n), &s)) return 0;
    fa->dwFileAttributes = S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
#ifdef __APPLE__
    long ns = s.st_mtimespec.tv_nsec;
#else
    long ns = s.st_mtim.tv_nsec;
#endif
    // FILETIME's: 100 ns since 1601, as fine as NTFS keeps it (a file written twice in a second has two times)
    uint64_t t = ((uint64_t)s.st_mtime + 11644473600ull) * 10000000ull + (uint64_t)(ns / 100);
    fa->ftLastWriteTime.dwLowDateTime = (DWORD)t;
    fa->ftLastWriteTime.dwHighDateTime = (DWORD)(t >> 32);
    fa->nFileSizeHigh = (DWORD)((uint64_t)s.st_size >> 32);
    fa->nFileSizeLow = (DWORD)s.st_size;
    return 1;
}
// a path made whole and native: the host's mapping (absolute, its names as they are on the disk), "." and ".."
// taken out (the file need not be there), a separator at its end kept; -> its length, the bytes it needs when cap
// is too small, 0: none
internal inline DWORD os_full_path(const char *p, DWORD cap, char *out) {
    char nat[OS_NATIVE_CAP], w[PATH_MAX * 2] = "";
    os_native(p, nat);
    if (nat[0] != '/' && (!getcwd(w, PATH_MAX) || strlen(w) + 1 >= sizeof w)) return 0;
    char *seg[256], *keep = NULL;
    int n = 0;
    strncat(w, "/", sizeof w - strlen(w) - 1);
    strncat(w, nat, sizeof w - strlen(w) - 1);
    for (char *s = strtok_r(w, "/", &keep); s && n < 256; s = strtok_r(NULL, "/", &keep)) {
        if (!strcmp(s, ".")) continue;
        if (!strcmp(s, "..")) { if (n) n--; continue; }
        seg[n++] = s;
    }
    char r[PATH_MAX * 2] = "";
    size_t len = strlen(p);
    for (int i = 0; i < n; i++) {
        strncat(r, "/", sizeof r - strlen(r) - 1);
        strncat(r, seg[i], sizeof r - strlen(r) - 1);
    }
    if (!n) strcpy(r, "/");
    else if (len && (p[len - 1] == '/' || p[len - 1] == '\\')) strncat(r, "/", sizeof r - strlen(r) - 1);
    if (strlen(r) + 1 > cap) return (DWORD)strlen(r) + 1;
    strcpy(out, r);
    return (DWORD)strlen(r);
}

internal inline DWORD os_getenv(const char *name, char *out, DWORD cap) {
    const char *v = getenv(name);
    if (!v) { if (cap) out[0] = 0; return 0; }
    size_t n = strlen(v);
    if (n + 1 > cap) return (DWORD)n + 1;
    memcpy(out, v, n + 1);
    return (DWORD)n;
}
#define os_setenv(name, val) ((val) ? setenv(name, val, 1) == 0 : unsetenv(name) == 0)
#define os_command_line() ""
#define os_exit_now(code) _exit(code)

#endif

#ifdef EE_MOD_NATIVE   // OpenEE64's builds, Windows' too: what every PC of a game must see alike, one rule for all

// A FOLDER'S FILES: a pattern ("dir\\*.eeai", "dir/*" - * any run of characters, ? one, letters in any case; as
// Windows matches: ? none before a dot or at the end, "*.*" everything, x.* a name without an extension too), the
// names that start with a dot left out (Windows' "." and "..", Unix's hidden files), the first one
// (INVALID_HANDLE_VALUE: none), the next (0: no more). Listed whole at the first and sorted by one total order
// (fold_order: by the names in capitals, as NTFS lists a folder, then by their bytes), since what is listed is
// hashed and loaded in that order (the personalities) on every PC of a game alike - Windows' own listing order is
// its file system's, Linux's and macOS' none. Windows' entries are WIN32_FIND_DATAA whole; elsewhere the name and
// the attributes.
#ifdef _WIN32
typedef WIN32_FIND_DATAA os_find_data;
#else
typedef struct { DWORD dwFileAttributes; char cFileName[MAX_PATH]; } os_find_data;
#endif
struct os_find_list { os_find_data *items; int n, cap, at; };
typedef struct os_find_list *os_find;
internal inline int os_find_glob(const char *pat, const char *name) {
    const char *star = NULL, *back = NULL;
    while (*name) {
        if (*pat == '*') { star = ++pat; back = name; continue; }
        if (*pat == '?' && *name == '.') { while (*pat == '?') pat++; continue; }   // none left before a dot
        if (*pat && (*pat == '?' || fold_upper((unsigned char)*pat) == fold_upper((unsigned char)*name))) {
            pat++;
            name++;
            continue;
        }
        if (!star) return 0;
        pat = star;
        name = ++back;
    }
    while (*pat == '*' || *pat == '?') pat++;   // (nor at the name's end)
    return !*pat;
}
internal inline int os_find_match(const char *pat, const char *name) {
    if (!strcmp(pat, "*.*")) return 1;
    if (os_find_glob(pat, name)) return 1;
    size_t n = strlen(pat);   // x.*: x without an extension too, as Windows matches it
    char cut[MAX_PATH];
    if (n < 2 || n >= sizeof cut || strcmp(pat + n - 2, ".*") || strchr(name, '.')) return 0;
    memcpy(cut, pat, n - 2);
    cut[n - 2] = 0;
    return os_find_glob(cut, name);
}
// A name with a byte past ASCII is left out of every listing: Windows gives it in the ANSI code page of the PC
// (another on a Russian Windows than on a German one, "?" where it has none), Linux and macOS as UTF-8 bytes - the
// same file would be listed, sorted and hashed differently from PC to PC. A "?" too: Windows's stand-in for a letter
// its code page lacks, never in a Windows name. Told in the log (base/log.c).
internal PRINTF_LIKE(1, 2) void log_locked(const char *fmt, ...);
internal inline int os_find_nonascii(const char *name) {
    for (const unsigned char *c = (const unsigned char *)name; *c; c++)
        if (*c >= 0x80 || *c == '?') {
            log_locked("# files: %s left out of a folder's listing - a name with letters past ASCII\n", name);
            return 1;
        }
    return 0;
}
internal inline int os_find_order(const void *a, const void *b) {
    return fold_order(((const os_find_data *)a)->cFileName, ((const os_find_data *)b)->cFileName);
}
internal inline int os_find_add(os_find h, const os_find_data *fd) {   // 0: no memory
    if (h->n == h->cap) {
        int cap = h->cap ? h->cap * 2 : 64;
        void *more = realloc(h->items, (size_t)cap * sizeof *h->items);
        if (!more) return 0;
        h->items = (os_find_data *)more;
        h->cap = cap;
    }
    h->items[h->n++] = *fd;
    return 1;
}

// MOUNTED FOLDERS: files in memory standing for the files of given folders - a game's synced files (OpenEE64's
// ee/EEModSync.h: the host's in a multiplayer game, the same on every PC), mounted where the mod reads its own
// (eeaimod.c game_synced_personalities). While a folder is mounted, a listing of it (os_find_first) holds its mounted
// files alone, by the rules and in the order of a folder's on the disk, and a reader asks os_mount_file before the
// disk: the folder's disk and whatever lies below it are not read meanwhile - a mounted folder of no files lists none,
// a name it lacks is no file. Paths compare with either separator and ASCII's letters in any case (Windows' paths
// as the mod writes them; the engine's names of a set are unique so). A set is put together (os_mount_begin,
// os_mount_dir, os_mount_add) and mounted whole in place of the last (os_mount_end); its bytes are copies the mount
// owns, freed with it.
struct os_mounted { char *path, *bytes; size_t size; };
struct os_mount_set { char (*dir)[MAX_PATH]; int ndir, cdir; struct os_mounted *file; int nfile, cfile; };
internal struct os_mount_set g_os_mount, g_os_mount_new;   // the mounted set, the one being put together
// whether path starts with the n characters of dir, either separator alike and ASCII's letters in any case
internal inline int os_mount_prefix(const char *path, const char *dir, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char a = path[i], b = dir[i];
        int seps = (a == '/' || a == '\\') && (b == '/' || b == '\\');
        if (!a || (!seps && (a >= 'A' && a <= 'Z' ? a + 32 : a) != (b >= 'A' && b <= 'Z' ? b + 32 : b))) return 0;
    }
    return 1;
}
internal inline void os_mount_free(struct os_mount_set *s) {
    for (int i = 0; i < s->nfile; i++) { free(s->file[i].path); free(s->file[i].bytes); }
    free(s->file);
    free(s->dir);
    memset(s, 0, sizeof *s);
}
internal inline void os_mount_begin(void) { os_mount_free(&g_os_mount_new); }
// a folder of the set (its path, a separator at its end), mounted with no files too -> 0: no memory, no such path
internal inline int os_mount_dir(const char *dir) {
    struct os_mount_set *s = &g_os_mount_new;
    size_t n = strlen(dir);
    if (!n || n >= MAX_PATH || (dir[n - 1] != '/' && dir[n - 1] != '\\')) return 0;
    for (int i = 0; i < s->ndir; i++) if (strlen(s->dir[i]) == n && os_mount_prefix(dir, s->dir[i], n)) return 1;
    if (s->ndir == s->cdir) {
        int cap = s->cdir ? s->cdir * 2 : 4;
        void *more = realloc(s->dir, (size_t)cap * sizeof *s->dir);
        if (!more) return 0;
        s->dir = (char (*)[MAX_PATH])more;
        s->cdir = cap;
    }
    memcpy(s->dir[s->ndir++], dir, n + 1);
    return 1;
}
// a file of the set: its path (its folder mounted too) and a copy of its size bytes -> 0: no memory, no such path
internal inline int os_mount_add(const char *path, const void *bytes, size_t size) {
    struct os_mount_set *s = &g_os_mount_new;
    const char *cut = NULL;
    for (const char *c = path; *c; c++) if (*c == '/' || *c == '\\') cut = c;
    char dir[MAX_PATH];
    size_t dl = cut ? (size_t)(cut - path) + 1 : 0;
    if (!dl || !cut[1] || strlen(path) >= MAX_PATH) return 0;
    memcpy(dir, path, dl);
    dir[dl] = 0;
    if (!os_mount_dir(dir)) return 0;
    if (s->nfile == s->cfile) {
        int cap = s->cfile ? s->cfile * 2 : 64;
        void *more = realloc(s->file, (size_t)cap * sizeof *s->file);
        if (!more) return 0;
        s->file = (struct os_mounted *)more;
        s->cfile = cap;
    }
    struct os_mounted f = { os_strdup(path), (char *)malloc(size ? size : 1), size };
    if (!f.path || !f.bytes) { free(f.path); free(f.bytes); return 0; }
    if (size) memcpy(f.bytes, bytes, size);
    s->file[s->nfile++] = f;
    return 1;
}
// the set put together mounted in place of the last, which is freed -> 1 when it differs from it: a folder, a file,
// a path or a byte (the first set always)
internal inline int os_mount_end(void) {
    struct os_mount_set *a = &g_os_mount, *b = &g_os_mount_new;
    int same = a->ndir && a->ndir == b->ndir && a->nfile == b->nfile;
    for (int i = 0; same && i < a->ndir; i++) same = !strcmp(a->dir[i], b->dir[i]);
    for (int i = 0; same && i < a->nfile; i++)
        same = a->file[i].size == b->file[i].size && !strcmp(a->file[i].path, b->file[i].path)
               && !memcmp(a->file[i].bytes, b->file[i].bytes, a->file[i].size);
    os_mount_free(a);
    *a = *b;
    memset(b, 0, sizeof *b);
    return !same;
}
internal inline void os_unmount(void) { os_mount_free(&g_os_mount); os_mount_free(&g_os_mount_new); }
// path in the mount: 1 a mounted file (*bytes, *size: the mount's, until it is mounted anew), 0 in or below a mounted
// folder but none of its files (no file: the disk is not read), -1 in no mounted folder (the disk's)
internal inline int os_mount_file(const char *path, const char **bytes, size_t *size) {
    const struct os_mount_set *s = &g_os_mount;
    int in = 0;
    for (int i = 0; i < s->ndir && !in; i++) in = os_mount_prefix(path, s->dir[i], strlen(s->dir[i]));
    if (!in) return -1;
    size_t n = strlen(path);
    for (int i = 0; i < s->nfile; i++)
        if (strlen(s->file[i].path) == n && os_mount_prefix(path, s->file[i].path, n)) {
            *bytes = s->file[i].bytes;
            *size = s->file[i].size;
            return 1;
        }
    return 0;
}
// a listing of the pattern pat, its folder dl characters (its separator the last): in or below a mounted folder, the
// files of the mount in that folder that want matches, left out as a folder's on the disk are, into h -> 1 so listed
// (none too), 0 in no mounted folder (the disk's)
internal inline int os_mount_list(os_find h, const char *pat, int dl, const char *want) {
    const struct os_mount_set *s = &g_os_mount;
    int in = 0;
    for (int i = 0; i < s->ndir && !in; i++) {
        size_t n = strlen(s->dir[i]);
        in = (size_t)dl >= n && os_mount_prefix(pat, s->dir[i], n);
    }
    if (!in) return 0;
    for (int i = 0; i < s->nfile; i++) {
        const char *p = s->file[i].path, *name = p + dl;
        if (strlen(p) <= (size_t)dl || !os_mount_prefix(p, pat, (size_t)dl) || strchr(name, '/') || strchr(name, '\\'))
            continue;   // (another folder's)
        if (name[0] == '.' || strlen(name) >= MAX_PATH || !os_find_match(want, name) || os_find_nonascii(name))
            continue;
        os_find_data one;
        memset(&one, 0, sizeof one);
        one.dwFileAttributes = FILE_ATTRIBUTE_NORMAL;
#ifdef _WIN32
        one.nFileSizeLow = (DWORD)s->file[i].size;
#endif
        os_strcpyn(one.cFileName, name, MAX_PATH);
        if (!os_find_add(h, &one)) break;
    }
    return 1;
}

internal inline BOOL os_find_next(os_find h, os_find_data *fd) {
    if (!h || h == (os_find)INVALID_HANDLE_VALUE || h->at >= h->n) return 0;
    *fd = h->items[h->at++];
    return 1;
}
internal inline BOOL os_find_close(os_find h) {
    if (!h || h == (os_find)INVALID_HANDLE_VALUE) return 0;
    free(h->items);
    free(h);
    return 1;
}
internal inline os_find os_find_first(const char *pat, os_find_data *fd) {
    os_find h = (os_find)calloc(1, sizeof *h);
    if (!h) return (os_find)INVALID_HANDLE_VALUE;
    const char *cut = NULL;
    for (const char *c = pat; *c; c++) if (*c == '/' || *c == '\\') cut = c;
    int dl = cut ? (int)(cut - pat) + 1 : 0;   // the folder with its separator
    const char *want = pat + dl;
    if (!os_mount_list(h, pat, dl, want)) {   // (a mounted folder: its mounted files alone, never the disk's)
#ifdef _WIN32
        char all[MAX_PATH * 2];
        snprintf(all, sizeof all, "%.*s*", dl, pat);
        WIN32_FIND_DATAA e;
        HANDLE f = FindFirstFileA(all, &e);
        if (f != INVALID_HANDLE_VALUE) {
            do if (e.cFileName[0] != '.' && os_find_match(want, e.cFileName) && !os_find_nonascii(e.cFileName)
                   && !os_find_add(h, &e)) break;
            while (FindNextFileA(f, &e));
            FindClose(f);
        }
#else
        char dir[MAX_PATH * 2], nat[OS_NATIVE_CAP], full[OS_NATIVE_CAP + MAX_PATH];
        snprintf(dir, sizeof dir, "%.*s", dl, pat);
        os_native(dl ? dir : ".", nat);
        DIR *d = opendir(nat);
        for (struct dirent *e; d && (e = readdir(d)); ) {
            if (e->d_name[0] == '.' || strlen(e->d_name) >= MAX_PATH || !os_find_match(want, e->d_name)
                || os_find_nonascii(e->d_name)) continue;
            os_find_data one;
            struct stat s;
            snprintf(full, sizeof full, "%s/%s", nat, e->d_name);
            one.dwFileAttributes = stat(full, &s) ? INVALID_FILE_ATTRIBUTES
                                 : S_ISDIR(s.st_mode) ? FILE_ATTRIBUTE_DIRECTORY : FILE_ATTRIBUTE_NORMAL;
            os_strcpyn(one.cFileName, e->d_name, MAX_PATH);
            if (!os_find_add(h, &one)) break;
        }
        if (d) closedir(d);
#endif
    }
    sim_sort(h->items, (size_t)h->n, sizeof *h->items, os_find_order);
    if (!os_find_next(h, fd)) {
        os_find_close(h);
        return (os_find)INVALID_HANDLE_VALUE;
    }
    return h;
}

// THE INI FILES, read as Windows' profile functions read them (measured on Windows 11: GetPrivateProfileStringA and
// GetPrivateProfileIntA against files that tried each case). A line ends at \r, \n or both; the blanks round a line,
// a name or a value (the space and the control characters) are no part of it. [name] heads a section (the name up
// to the first ] or the line's end); key=value (the key up to the first =, an empty one too). A line that starts
// with ; is nothing; # is a key's first letter, and a ; later on a line is the value's. Names compare in any case
// of ASCII's letters only (Windows' own: an umlaut's capital is another name), the asked name's blanks round it
// off too. The first section of a name is the one read (a second one of it is not), and its first key of a name.
// A value's one pair of quotes round it, " or ', is taken off. The lines before the first section belong to none.
internal inline int os_ini_blank(char c) { return (unsigned char)c - 1u < 0x20u; }   // 0x01 to the space
internal inline void os_ini_trim(const char **a, const char **b) {
    while (*a < *b && os_ini_blank(**a)) ++*a;
    while (*b > *a && os_ini_blank((*b)[-1])) --*b;
}
// the file's bytes, ended twice (NULL: none there); *len their count
internal inline char *os_ini_load(const char *file, long *len) {
    *len = 0;
    FILE *f = os_fopen(file, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *t = (char *)malloc((size_t)(n > 0 ? n : 0) + 2);
    if (t) { n = n > 0 ? (long)fread(t, 1, (size_t)n, f) : 0; t[n] = 0; t[n + 1] = 0; *len = n; }
    fclose(f);
    return t;
}
// the line at l (up to end): its end; *next the next line's start (past \r\n, \r or \n)
internal inline const char *os_ini_eol(const char *l, const char *end, const char **next) {
    const char *e = l;
    while (e < end && *e != '\r' && *e != '\n') e++;
    *next = e == end ? e : *e == '\r' && e + 1 < end && e[1] == '\n' ? e + 2 : e + 1;
    return e;
}
// the line [l, e): 1 a section (its name [*a, *b)), 2 a key (its name [*a, *b), its value [*va, *vb)), 0 neither
internal inline int os_ini_line(const char *l, const char *e, const char **a, const char **b, const char **va,
                                const char **vb) {
    while (l < e && os_ini_blank(*l)) l++;
    if (l == e || *l == ';') return 0;
    if (*l == '[') {
        const char *c = (const char *)memchr(l, ']', (size_t)(e - l));
        *a = l + 1;
        *b = c ? c : e;
        os_ini_trim(a, b);
        return 1;
    }
    const char *eq = (const char *)memchr(l, '=', (size_t)(e - l));
    if (!eq) return 0;
    *a = l;
    *b = eq;
    os_ini_trim(a, b);
    *va = eq + 1;
    *vb = e;
    os_ini_trim(va, vb);
    return 2;
}
internal inline int os_ini_is(const char *a, const char *b, const char *name) {
    const char *c = name, *d = name + strlen(name);
    os_ini_trim(&c, &d);
    if (b - a != d - c) return 0;
    for (; a < b; a++, c++) if (x_tolower((unsigned char)*a) != x_tolower((unsigned char)*c)) return 0;
    return 1;
}
// a list's next name at *o (each ended by a 0): its bytes kept as far as out holds them, *o counting on
internal inline void os_ini_name(char *out, DWORD cap, DWORD *o, const char *a, const char *b) {
    for (; a < b; a++, ++*o) if (*o < cap) out[*o] = *a;
    if (*o < cap) out[*o] = 0;
    ++*o;
}
// the list ended by another 0; one that does not fit with a byte to spare is cut to cap - 2 bytes and ended twice,
// -> cap - 2 (Windows')
internal inline DWORD os_ini_list_end(char *out, DWORD cap, DWORD o) {
    if (o + 1 < cap) {
        out[o] = 0;
        if (!o && cap > 1) out[1] = 0;
        return o;
    }
    if (cap < 2) { out[0] = 0; return 0; }
    out[cap - 2] = out[cap - 1] = 0;
    return cap - 2;
}
// the default given (NULL: none), its spaces at the end off, cut to cap - 1 bytes
internal inline DWORD os_ini_def(const char *def, char *out, DWORD cap) {
    size_t n = def ? strlen(def) : 0;
    while (n && def[n - 1] == ' ') n--;
    if (n > cap - 1) n = cap - 1;
    if (n) memcpy(out, def, n);
    out[n] = 0;
    return (DWORD)n;
}
// a key's text into out (cap bytes, cut to cap - 1), -> its length; sec NULL: the sections' names, key NULL: the
// section's keys' names (each ended, the list ended twice); not there (or no file): the default
internal inline DWORD os_ini_get(const char *sec, const char *key, const char *def, char *out, DWORD cap,
                                 const char *file) {
    if (!cap) return 0;
    long n;
    char *t = os_ini_load(file, &n);
    if (!t) return os_ini_def(def, out, cap);
    const char *end = t + n, *next, *a = t, *b = t, *va = t, *vb = t;
    DWORD o = 0;
    int in = 0, found = 0;   // in: inside the first section of the name asked for
    for (const char *l = t; l < end; l = next) {
        const char *e = os_ini_eol(l, end, &next);
        int k = os_ini_line(l, e, &a, &b, &va, &vb);
        if (k == 1 && !sec) os_ini_name(out, cap, &o, a, b);
        else if (k == 1) {
            if (in) break;   // its end
            in = found = os_ini_is(a, b, sec);
        } else if (k == 2 && in && !key) os_ini_name(out, cap, &o, a, b);
        else if (k == 2 && in && os_ini_is(a, b, key)) {
            if (vb - va >= 2 && (*va == '"' || *va == '\'') && vb[-1] == *va) { va++; vb--; }
            size_t m = (size_t)(vb - va) < cap - 1 ? (size_t)(vb - va) : cap - 1;
            memcpy(out, va, m);
            out[m] = 0;
            free(t);
            return (DWORD)m;
        }
    }
    free(t);
    if (!sec || (found && !key)) return os_ini_list_end(out, cap, o);
    return os_ini_def(def, out, cap);
}
// a whole number as GetPrivateProfileIntA reads one: the default when the key is missing or empty, else the text
// (its quotes off) as Windows' RtlCharToInteger takes it - control characters, spaces and 0xA0 before it skipped,
// one + or -, then 0x (hex), 0o (octal), 0b (binary) or decimal digits up to the first that is none (0x10 is 16, 0X10
// is 0, 12abc 12, 3.7 3), modulo 2^32
internal inline UINT os_ini_int(const char *sec, const char *key, int def, const char *file) {
    char v[512];
    if (!sec || !key || !os_ini_get(sec, key, "", v, sizeof v, file)) return (UINT)def;
    const unsigned char *s = (const unsigned char *)v;
    while (*s && (*s <= ' ' || *s == 0xA0)) s++;
    int neg = *s == '-';
    if (*s == '-' || *s == '+') s++;
    unsigned base = 10;
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'o' || s[1] == 'b')) {
        base = s[1] == 'x' ? 16 : s[1] == 'o' ? 8 : 2;
        s += 2;
    }
    uint32_t r = 0;
    for (;; s++) {
        unsigned c = *s, d = c - '0' < 10u ? c - '0' : (c | 32u) - 'a' < 6u ? (c | 32u) - 'a' + 10u : 99u;
        if (d >= base) break;
        r = r * base + d;
    }
    return neg ? 0u - r : r;
}
// a key written as Windows' WritePrivateProfileStringA writes it, so either reads the file back alike: into the
// first section of the name, the key's first line of the name (its name as it was written, then the value), a new
// key after the section's last key, a new section at the file's end; val NULL: the key's line deleted, key NULL:
// the section's header and lines (its blank and comment lines kept); the other lines as they were, new ones \r\n
internal inline BOOL os_ini_set(const char *sec, const char *key, const char *val, const char *file) {
    if (!sec) return 0;
    long n;
    char *t = os_ini_load(file, &n);
    const char *s = t ? t : "", *end = s + n, *next, *a = s, *b = s, *va = s, *vb = s;
    // the section's header, its end, the key's line (its =, its end, the next line), after its last key, \r\n before
    const char *hs = NULL, *se = end, *ks = NULL, *eq = NULL, *ke = NULL, *kn = NULL, *last = NULL;
    int last_nl = 1;
    for (const char *l = s; l < end; l = next) {
        const char *e = os_ini_eol(l, end, &next);
        int k = os_ini_line(l, e, &a, &b, &va, &vb);
        if (k == 1 && hs) { se = l; break; }
        if (k == 1 && os_ini_is(a, b, sec)) { hs = l; last = next; last_nl = next != e; }
        if (k == 2 && hs) {
            last = next;
            last_nl = next != e;
            if (!ks && key && os_ini_is(a, b, key)) {
                ks = l;
                eq = (const char *)memchr(l, '=', (size_t)(e - l));
                ke = e;
                kn = next;
            }
        }
    }
    if (!hs ? !key || !val : key && !val && !ks) { free(t); return 1; }   // nothing there to delete
    FILE *f = os_fopen(file, "wb");
    if (!f) { free(t); return 0; }
    const char *sn = sec, *sz = sec + strlen(sec), *kz = key ? key + strlen(key) : NULL, *kname = key;
    os_ini_trim(&sn, &sz);
    if (key) os_ini_trim(&kname, &kz);
    if (!key) {
        fwrite(s, 1, (size_t)(hs - s), f);
        for (const char *l = hs; l < se; l = next) {   // its blank and comment lines stay, as Windows keeps them
            const char *e = os_ini_eol(l, se, &next), *x = l, *y = e;
            os_ini_trim(&x, &y);
            if (x == y || *x == ';') fwrite(l, 1, (size_t)(next - l), f);
        }
        fwrite(se, 1, (size_t)(end - se), f);
    } else if (ks && !val) {
        fwrite(s, 1, (size_t)(ks - s), f);
        fwrite(kn, 1, (size_t)(end - kn), f);
    } else if (ks) {
        fwrite(s, 1, (size_t)(eq + 1 - s), f);
        fputs(val, f);
        fwrite(ke, 1, (size_t)(end - ke), f);
    } else if (hs) {
        fwrite(s, 1, (size_t)(last - s), f);
        fprintf(f, "%s%.*s=%s\r\n", last_nl ? "" : "\r\n", (int)(kz - kname), kname, val);
        fwrite(last, 1, (size_t)(end - last), f);
    } else {
        fwrite(s, 1, (size_t)n, f);
        int nl = n && end[-1] != '\n' && end[-1] != '\r';   // the last line ended first
        fprintf(f, "%s[%.*s]\r\n%.*s=%s\r\n", nl ? "\r\n" : "", (int)(sz - sn), sn, (int)(kz - kname), kname, val);
    }
    free(t);
    return fclose(f) == 0;
}

#endif
