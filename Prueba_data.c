#include <SDL2/SDL.h>
#include <math.h>

const int AMPLITUDE = 28000;
const int FREQUENCY = 44100;

void audio_callback(void* userdata, Uint8* stream, int len) {
    static double phase = 0.0;
    Sint16* buffer = (Sint16*)stream;
    int length = len / 2; // 2 bytes per sample for AUDIO_S16SYS
    double frequency = *(double*)userdata;

    for (int i = 0; i < length; i++, phase += 1.0) {
        double time = phase / FREQUENCY;
        buffer[i] = (Sint16)(AMPLITUDE * sin(2.0 * M_PI * frequency * time));  // Simple sine wave
        if (phase >= FREQUENCY) phase -= FREQUENCY;
    }
}

int main() {
    SDL_Init(SDL_INIT_AUDIO);

    SDL_AudioSpec spec;
    double frequency = 440.0; // A tone, 440Hz

    SDL_zero(spec);
    spec.freq = FREQUENCY;
    spec.format = AUDIO_S16SYS;
    spec.channels = 1;
    spec.samples = 2048;
    spec.callback = audio_callback;
    spec.userdata = &frequency;

    SDL_AudioDeviceID device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    SDL_PauseAudioDevice(device, 0); // Start audio
    SDL_Delay(1000); // Play for 1 second
    SDL_PauseAudioDevice(device, 1); // Stop audio

    SDL_CloseAudioDevice(device);
    SDL_Quit();

    return 0;
}
