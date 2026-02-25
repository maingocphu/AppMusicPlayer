#ifndef FAKE_SDL_H
#define FAKE_SDL_H

#include <cstdint>

typedef uint32_t SDL_AudioDeviceID;
typedef uint8_t Uint8;
typedef uint16_t Uint16; // Likely used
typedef uint32_t Uint32;

typedef struct SDL_AudioSpec {
    int freq;
    Uint16 format;
    Uint8 channels;
    Uint8 silence;
    Uint16 samples;
    Uint16 padding;
    Uint32 size;
    void (*callback)(void *userdata, Uint8 *stream, int len);
    void *userdata;
} SDL_AudioSpec;

#define AUDIO_S16SYS 0x8010
#define SDL_zero(x) memset(&(x), 0, sizeof(x))
#include <cstring>
#include <algorithm> // for std::min/max if needed in headers? No.

// Function declarations
#ifdef __cplusplus
extern "C" {
#endif

SDL_AudioDeviceID SDL_OpenAudioDevice(const char *device, int iscapture,
                                      const SDL_AudioSpec *desired,
                                      SDL_AudioSpec *obtained,
                                      int allowed_changes);
void SDL_PauseAudioDevice(SDL_AudioDeviceID dev, int pause_on);
void SDL_CloseAudioDevice(SDL_AudioDeviceID dev);
int SDL_QueueAudio(SDL_AudioDeviceID dev, const void *data, Uint32 len);
const char *SDL_GetError(void);

// Helper for testing
void FakeSDL_TriggerAudioCallback(Uint8 *stream, int len);
void FakeSDL_SetNextOpenResult(SDL_AudioDeviceID result);

#ifdef __cplusplus
}
#endif


#endif
