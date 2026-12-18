/*
 * LegoHarryPotterYears57Tweaks: fixes for LEGO Harry Potter: Years 5-7 (GOG, harry2.exe, PE stamp 0x4EA05B7A).
 *
 * Stutter fix. The game's frame limiter (the code around 0x4B4310) aims at the chosen frame rate, but while the loader
 * is busy (a flag at [0xF150B4]) it switches its target to 60 fps (30 when a detail level at [0x10300A4] is below 6),
 * halved when another flag ([0xF178F2]) is set: in practice 30 fps. The game loads something every few seconds while
 * you play, so above 30 fps it keeps dropping to 30 and back. The jump that skips the loader branch is made
 * unconditional (`je` -> `jmp`), so loading no longer changes the target.
 *
 * Shader stutter fix. The game compiles its shaders from source while you play, the first time each one is needed, on
 * up to 8 worker threads ("NuUbershaderBytecodeCache::WorkerThreadFunc", created around 0x5922EC), and keeps them in
 * CachedShaders for the next sessions. At start-up (0x588F0F) it also ties its main thread to the first processor
 * with SetThreadAffinityMask(thread, 1). When the workers fill the processors, the main thread cannot move to a free
 * one and waits: frames of 12 to 35 ms with only about 3 ms of work in them. The fix keeps them apart: the workers
 * only use the upper half of the processors and the main thread only the lower half. (Lowering the priority of the
 * workers was tried first: not enough, on Linux the system may set the priorities itself.)
 *
 * The frame limiter is found by its shape, not a fixed address, so other builds (Steam...) work if the code is the same:
 *   39 1D ?? ?? ?? ??   cmp [loader_busy], ebx (0)
 *   74 ??               je  <keep the normal target>      <- patched to EB (jmp)
 *   83 3D ?? ?? ?? ?? 06  cmp [detail], 6
 *   7C 08               jl
 *   D9 05 <60.0f>       fld dword [60.0]
 *   EB 06               jmp
 *   D9 05 <30.0f>       fld dword [30.0]
 * and the two constants must be 60 and 30. Exactly one match is required.
 */
#include <windows.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define VERSION "0.1"

static FILE *g_log;
static char g_ini[MAX_PATH + 48];
static int g_fix_stutter = 1;
static int g_fix_shaders = 1;

static void Log(const char *fmt, ...)
{
    va_list ap;

    if (!g_log)
        return;
    va_start(ap, fmt);
    vfprintf(g_log, fmt, ap);
    va_end(ap);
    fputc('\n', g_log);
    fflush(g_log);
}

static int Write(uintptr_t addr, const void *bytes, size_t len)
{
    DWORD old;

    if (!VirtualProtect((void *)addr, len, PAGE_EXECUTE_READWRITE, &old))
        return 0;
    memcpy((void *)addr, bytes, len);
    VirtualProtect((void *)addr, len, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)addr, len);
    return 1;
}

static const short k_sig[] = {   /* -1 = any byte */
    0x39, 0x1d, -1, -1, -1, -1,
    0x74, -1,
    0x83, 0x3d, -1, -1, -1, -1, 0x06,
    0x7c, 0x08,
    0xd9, 0x05, -1, -1, -1, -1,
    0xeb, 0x06,
    0xd9, 0x05, -1, -1, -1, -1,
};
#define SIG_JE     6      /* offset of the je */
#define SIG_FAST   19     /* address of the 60.0 constant */
#define SIG_SLOW   27     /* address of the 30.0 constant */

static int ReadableFloat(const void *p, float lo, float hi)
{
    MEMORY_BASIC_INFORMATION mi;
    float v;
    if (!VirtualQuery(p, &mi, sizeof mi) || mi.State != MEM_COMMIT || (mi.Protect & (PAGE_NOACCESS | PAGE_GUARD)))
        return 0;
    v = *(const float *)p;
    return v >= lo && v <= hi;
}

static uintptr_t FindLimiter(void)
{
    const unsigned char *base = (const unsigned char *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    const size_t n = sizeof k_sig / sizeof k_sig[0];
    uintptr_t found = 0;
    int count = 0;

    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++, sec++) {
        const unsigned char *p, *end;
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE) || memcmp(sec->Name, ".text", 5))
            continue;
        p = base + sec->VirtualAddress;
        end = p + sec->Misc.VirtualSize - n;
        for (; p < end; p++) {
            size_t i;
            if (p[0] != 0x39 || p[1] != 0x1d)
                continue;
            for (i = 0; i < n && (k_sig[i] < 0 || p[i] == (unsigned char)k_sig[i]); i++)
                ;
            if (i < n)
                continue;
            if (!ReadableFloat(*(const void *const *)(p + SIG_FAST), 59.9f, 60.1f) ||
                !ReadableFloat(*(const void *const *)(p + SIG_SLOW), 29.9f, 30.1f))
                continue;
            found = (uintptr_t)p;
            count++;
        }
    }
    return count == 1 ? found : 0;
}

static DWORD WINAPI StutterFixThread(void *arg)
{
    static const unsigned char jmp = 0xeb;
    uintptr_t at = 0;
    (void)arg;
    /* the Steam exe's code is decrypted (SteamStub) after the DLLs are loaded: look again for up to 60 s */
    for (int i = 0; i < 600 && !(at = FindLimiter()); i++)
        Sleep(100);
    if (!at) {
        Log("Stutter fix: NOT installed (the frame limiter was not found: different game code?)");
        return 0;
    }
    if (Write(at + SIG_JE, &jmp, 1))
        Log("Stutter fix: on (frame limiter found at 0x%08lX)", (unsigned long)at);
    else
        Log("Stutter fix: NOT installed (VirtualProtect failed)");
    return 0;
}

/* ---- shader stutter ---- */

typedef DWORD_PTR (WINAPI *SetAffinityFn)(HANDLE, DWORD_PTR);
typedef HANDLE (WINAPI *CreateThreadFn)(LPSECURITY_ATTRIBUTES, SIZE_T, LPTHREAD_START_ROUTINE, LPVOID, DWORD, LPDWORD);
static SetAffinityFn g_real_affinity;
static CreateThreadFn g_real_create;
static uintptr_t g_worker;                /* WorkerThreadFunc of the shader compiler */
static DWORD_PTR g_cpu_main, g_cpu_work;  /* lower and upper half of the processors */

static DWORD_PTR WINAPI MySetThreadAffinityMask(HANDLE thread, DWORD_PTR mask)
{
    /* the only use in the game: the main thread ties itself to the first processor */
    if (thread == GetCurrentThread() && mask == 1) {
        DWORD_PTR old = g_real_affinity(thread, g_cpu_main);
        Log("Shader stutter fix: main thread on processors 0x%lX%s", (unsigned long)g_cpu_main, old ? "" : " FAILED");
        return old;
    }
    return g_real_affinity(thread, mask);
}

static HANDLE WINAPI MyCreateThread(LPSECURITY_ATTRIBUTES sa, SIZE_T stack, LPTHREAD_START_ROUTINE start, LPVOID arg,
                                    DWORD flags, LPDWORD tid)
{
    HANDLE h = g_real_create(sa, stack, start, arg, flags, tid);

    /* the engine starts its threads (suspended) through one function; its argument begins with the real function */
    if (h && arg && (flags & CREATE_SUSPENDED) && *(const uintptr_t *)arg == g_worker)
        Log("Shader stutter fix: shader worker on processors 0x%lX%s", (unsigned long)g_cpu_work,
            g_real_affinity(h, g_cpu_work) ? "" : " FAILED");
    return h;
}

static int HookImport(const void *real, const void *hook)
{
    unsigned char *base = (unsigned char *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_DATA_DIRECTORY *dir = &nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

    if (!real || !dir->VirtualAddress)
        return 0;
    for (const IMAGE_IMPORT_DESCRIPTOR *d = (const IMAGE_IMPORT_DESCRIPTOR *)(base + dir->VirtualAddress); d->Name; d++) {
        const void **slot = (const void **)(base + d->FirstThunk);
        for (; *slot; slot++)
            if (*slot == real)
                return Write((uintptr_t)slot, &hook, sizeof hook);
    }
    return 0;
}

/* push 1 / push 0 / push <name> / push 0 / setge cl / push esi / push <WorkerThreadFunc>: returns that function */
static uintptr_t FindShaderWorker(void)
{
    static const char name[] = "NuUbershaderBytecodeCache::WorkerThreadFunc";
    const unsigned char *base = (const unsigned char *)GetModuleHandleA(NULL);
    const IMAGE_NT_HEADERS *nt = (const IMAGE_NT_HEADERS *)(base + ((const IMAGE_DOS_HEADER *)base)->e_lfanew);
    const IMAGE_SECTION_HEADER *sec = IMAGE_FIRST_SECTION(nt);
    const uintptr_t lo = (uintptr_t)base, hi = lo + nt->OptionalHeader.SizeOfImage - sizeof name;
    uintptr_t found = 0;
    int count = 0;

    for (int s = 0; s < nt->FileHeader.NumberOfSections; s++, sec++) {
        const unsigned char *p, *end;
        if (!(sec->Characteristics & IMAGE_SCN_MEM_EXECUTE) || memcmp(sec->Name, ".text", 5))
            continue;
        p = base + sec->VirtualAddress;
        end = p + sec->Misc.VirtualSize - 20;
        for (; p < end; p++) {
            uintptr_t str;
            if (p[0] != 0x6a || p[1] != 0x01 || p[2] != 0x6a || p[3] != 0x00 || p[4] != 0x68 || p[9] != 0x6a ||
                p[10] != 0x00 || p[15] != 0x68)
                continue;
            str = *(const uintptr_t *)(p + 5);
            if (str < lo || str >= hi || memcmp((const void *)str, name, sizeof name))
                continue;
            found = *(const uintptr_t *)(p + 16);
            count++;
        }
    }
    return count == 1 ? found : 0;
}

/* Splits the processors in two halves. The process may have been limited to some of them (GameMode on Linux does it):
 * ask for all of them first, so that the workers get processors of their own. */
static int SplitProcessors(void)
{
    DWORD_PTR proc, sys, rest;
    int n = 0, i = 0;

    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys))
        return 0;
    if (proc != sys && SetProcessAffinityMask(GetCurrentProcess(), sys))
        Log("Shader stutter fix: processors 0x%lX -> 0x%lX", (unsigned long)proc, (unsigned long)sys);
    if (!GetProcessAffinityMask(GetCurrentProcess(), &proc, &sys))
        return 0;
    for (rest = proc; rest; rest &= rest - 1)
        n++;
    for (rest = proc; rest; rest &= rest - 1, i++) {
        if (i < n / 2)
            g_cpu_main |= rest & -rest;
        else
            g_cpu_work |= rest & -rest;
    }
    return n >= 4;
}

static void InstallShaderFix(void)
{
    HMODULE k32 = GetModuleHandleA("kernel32.dll");

    g_real_affinity = (SetAffinityFn)(void *)GetProcAddress(k32, "SetThreadAffinityMask");
    g_real_create = (CreateThreadFn)(void *)GetProcAddress(k32, "CreateThread");
    g_worker = FindShaderWorker();
    if (!g_worker) {
        Log("Shader stutter fix: NOT installed (shader workers not found: different game code?)");
        return;
    }
    if (!SplitProcessors()) {
        Log("Shader stutter fix: NOT installed (it needs at least 4 processors)");
        return;
    }
    if (HookImport((const void *)g_real_create, (const void *)MyCreateThread) &&
        HookImport((const void *)g_real_affinity, (const void *)MySetThreadAffinityMask))
        Log("Shader stutter fix: on (workers: 0x%08lX)", (unsigned long)g_worker);
    else
        Log("Shader stutter fix: NOT installed (imports not found)");
}

static int IniOn(const char *key)
{
    char buf[32];

    GetPrivateProfileStringA("LegoHarryPotterYears57Tweaks", key, "on", buf, sizeof buf, g_ini);
    return !(buf[0] == '0' || !_strnicmp(buf, "off", 3) || !_strnicmp(buf, "no", 2) || !_strnicmp(buf, "false", 5));
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    char path[MAX_PATH], *slash;
    (void)reserved;

    if (reason != DLL_PROCESS_ATTACH)
        return TRUE;
    DisableThreadLibraryCalls(inst);
    GetModuleFileNameA(inst, path, MAX_PATH);
    slash = strrchr(path, '\\');
    if (slash)
        *slash = '\0';
    snprintf(g_ini, sizeof g_ini, "%s\\LegoHarryPotterYears57Tweaks.ini", path);
    {
        char logp[MAX_PATH + 48];
        snprintf(logp, sizeof logp, "%s\\LegoHarryPotterYears57Tweaks.log", path);
        g_log = fopen(logp, "w");
    }
    Log("LegoHarryPotterYears57Tweaks %s", VERSION);
    g_fix_stutter = IniOn("FixStutter");
    g_fix_shaders = IniOn("FixShaderStutter");
    if (g_fix_stutter)
        CloseHandle(CreateThread(NULL, 0, StutterFixThread, NULL, 0, NULL));
    else
        Log("Stutter fix: off (FixStutter = off)");
    /* now, not in a thread: the game sets its affinity right after start-up */
    if (g_fix_shaders)
        InstallShaderFix();
    else
        Log("Shader stutter fix: off (FixShaderStutter = off)");
    return TRUE;
}
