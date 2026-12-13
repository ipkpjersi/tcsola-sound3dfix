/*
 * Sound3DFix: makes True Crime: Streets of LA's positional sounds (gunshots, fights, most effects) audible under Wine.
 *
 * The game gives every 3D sound a minimum distance of 0 (clamped by its own code to about 7e-37) and a maximum
 * distance of 46.875, 93.75 or 187.5. Wine's DirectSound fades a 3D sound by (distance / minimum distance)^2, so
 * with that minimum anything not exactly at the listener gets a volume of minus infinity, i.e. silence.
 *
 * The game sets both distances in one function (TrueCrime.exe 0x661d40: handle, minimum, maximum), called from one
 * place (0x5f272b). This plugin, loaded by the Fusion Fix's ASI loader, points that call at SetDistances below, which
 * raises the minimum distance to MinDistancePercent of the maximum (Sound3DFix.ini next to this file) and calls the
 * game's function. A sound then plays at full volume up to that distance and fades by 6 dB per doubling beyond it,
 * down to -20 dB at the maximum distance with the default of 10; 100 means no fading by DirectSound at all.
 * Nothing is patched unless the game's code is exactly as expected.
 */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CALL_SITE   0x5f272b  /* call 0x661d40, in the function that sets a sound's distances */
#define SET_DIST_FN 0x661d40

typedef void (__cdecl *SetDistancesFn)(DWORD handle, float minDistance, float maxDistance);

static SetDistancesFn gameSetDistances;
static float minPercent = 10.0f;

static void __cdecl SetDistances(DWORD handle, float minDistance, float maxDistance) {
    const float floor = maxDistance * minPercent / 100.0f;
    if (minDistance < floor)
        minDistance = floor;
    gameSetDistances(handle, minDistance, maxDistance);
}

static void Log(const char *text) {
    char line[256];
    snprintf(line, sizeof line, "Sound3DFix: %s\n", text);
    OutputDebugStringA(line);
}

static void ReadSettings(HMODULE self) {
    char path[MAX_PATH], value[32];
    DWORD n = GetModuleFileNameA(self, path, MAX_PATH);
    if (n == 0 || n >= MAX_PATH)
        return;
    char *dot = strrchr(path, '.');
    char *slash = strrchr(path, '\\');
    if (!dot || (slash && dot < slash) || (size_t)(dot - path) + 5 > sizeof path)
        return;
    strcpy(dot, ".ini");
    GetPrivateProfileStringA("Sound3DFix", "MinDistancePercent", "10", value, sizeof value, path);
    float percent = (float)atof(value);
    if (percent > 0.0f && percent <= 100.0f)
        minPercent = percent;
}

static void Patch(void) {
    /* movss [esp],xmm2; push edx; call 0x661d40; add esp,0xc; ret */
    static const unsigned char site[] = {0xF3, 0x0F, 0x11, 0x14, 0x24, 0x52, 0xE8};
    static const unsigned char after[] = {0x83, 0xC4, 0x0C, 0xC3};
    /* mov eax,[esp+4]; mov edx,eax; shr edx,0x10 */
    static const unsigned char fn[] = {0x8B, 0x44, 0x24, 0x04, 0x8B, 0xD0, 0xC1, 0xEA, 0x10};
    unsigned char *call = (unsigned char *)CALL_SITE;
    MEMORY_BASIC_INFORMATION mbi;

    if ((ULONG_PTR)GetModuleHandleA(NULL) != 0x400000 ||
        !VirtualQuery(call - sizeof site + 1, &mbi, sizeof mbi) || mbi.State != MEM_COMMIT ||
        memcmp(call - sizeof site + 1, site, sizeof site) != 0 || memcmp(call + 5, after, sizeof after) != 0 ||
        *(LONG *)(call + 1) != (LONG)(SET_DIST_FN - (CALL_SITE + 5)) ||
        memcmp((void *)SET_DIST_FN, fn, sizeof fn) != 0) {
        Log("the game's code is not as expected (another exe version?); nothing patched");
        return;
    }
    DWORD old;
    if (!VirtualProtect(call + 1, 4, PAGE_EXECUTE_READWRITE, &old)) {
        Log("VirtualProtect failed; nothing patched");
        return;
    }
    gameSetDistances = (SetDistancesFn)SET_DIST_FN;
    *(LONG *)(call + 1) = (LONG)((ULONG_PTR)SetDistances - (CALL_SITE + 5));
    VirtualProtect(call + 1, 4, old, &old);
    FlushInstructionCache(GetCurrentProcess(), call, 5);

    char text[96];
    snprintf(text, sizeof text, "patched; minimum distance is at least %g %% of the maximum", (double)minPercent);
    Log(text);
}

BOOL WINAPI DllMain(HINSTANCE self, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(self);
        ReadSettings(self);
        Patch();
    }
    return TRUE;
}
