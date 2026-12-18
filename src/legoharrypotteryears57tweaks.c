/*
 * LegoHarryPotterYears57Tweaks: fixes for LEGO Harry Potter: Years 5-7 (GOG, harry2.exe, PE stamp 0x4EA05B7A).
 *
 * Stutter fix. The game's frame limiter (the code around 0x4B4310) aims at the chosen frame rate, but while the loader
 * is busy (a flag at [0xF150B4]) it switches its target to 60 fps (30 when a detail level at [0x10300A4] is below 6),
 * halved when another flag ([0xF178F2]) is set: in practice 30 fps. The game loads something every few seconds while
 * you play, so above 30 fps it keeps dropping to 30 and back. The jump that skips the loader branch is made
 * unconditional (`je` -> `jmp`), so loading no longer changes the target.
 *
 * The code is found by its shape, not a fixed address, so other builds (Steam...) work if the code is the same:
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

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    char path[MAX_PATH], *slash, buf[32];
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
    GetPrivateProfileStringA("LegoHarryPotterYears57Tweaks", "FixStutter", "on", buf, sizeof buf, g_ini);
    g_fix_stutter = !(buf[0] == '0' || !_strnicmp(buf, "off", 3) || !_strnicmp(buf, "no", 2) ||
                      !_strnicmp(buf, "false", 5));
    if (g_fix_stutter)
        CloseHandle(CreateThread(NULL, 0, StutterFixThread, NULL, 0, NULL));
    else
        Log("Stutter fix: off (FixStutter = off)");
    return TRUE;
}
