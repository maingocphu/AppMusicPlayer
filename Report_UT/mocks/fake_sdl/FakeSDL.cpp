#include "SDL.h"

extern "C" {
static SDL_AudioSpec g_storedSpec;
static SDL_AudioDeviceID g_nextOpenResult = 1;

SDL_AudioDeviceID SDL_OpenAudioDevice(const char*, int,
                                      const SDL_AudioSpec* desired,
                                      SDL_AudioSpec* obtained,
                                      int) {
    if (g_nextOpenResult == 0) return 0;

    if (desired) {
        g_storedSpec = *desired;
    }
    if (obtained) {
        *obtained = *desired; // Copy desired to obtained for inspection
    }
    return g_nextOpenResult;
}

void SDL_PauseAudioDevice(SDL_AudioDeviceID, int) {}

void SDL_CloseAudioDevice(SDL_AudioDeviceID) {
    memset(&g_storedSpec, 0, sizeof(g_storedSpec));
}

int SDL_QueueAudio(SDL_AudioDeviceID, const void*, Uint32) {
    return 0; // Success
}

const char *SDL_GetError(void) {
    return "No Error";
}

void FakeSDL_TriggerAudioCallback(Uint8 *stream, int len) {
    if (g_storedSpec.callback) {
        g_storedSpec.callback(g_storedSpec.userdata, stream, len);
    }
}

void FakeSDL_SetNextOpenResult(SDL_AudioDeviceID result) {
    g_nextOpenResult = result;
}

}
