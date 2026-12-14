#include "sound.h"
#include <math.h>
#include <stdlib.h>

static Sound sounds[SPILL+1];
static bool ready;
enum { RATE = 24000 };

// Tiny plucked bells, thuds and descending groans. Generate once at launch.
static Sound phrase(const int *notes, int n, float beat, float decay) {
    int length=(int)(RATE*beat), count=length*n;
    short *samples=calloc(count,sizeof *samples);
    if (!samples) return (Sound){0};
    for (int i=0;i<n;i++) {
        float hz=440*powf(2,(notes[i]-69)/12.f);
        for (int j=0;j<length;j++) {
            float t=(float)j/RATE;
            float phase=2*PI*hz*t;
            float envelope=fminf(1,t*220)*expf(-decay*t)*fminf(1,(length-j)/300.f);
            samples[i*length+j]=(short)(5500*envelope*(sinf(phase)+.23f*sinf(phase*2.01f)+.14f*sinf(phase*3)));
        }
    }
    Sound sound=LoadSoundFromWave((Wave){count,RATE,16,1,samples});
    free(samples);
    return sound;
}

// A short, soft exhale. Filter the noise and let the pitch fall with the chest.
static Sound pant(void) {
    enum { length = RATE*2/5 };
    short samples[length];
    unsigned seed=42;
    float air=0;
    for (int i=0;i<length;i++) {
        float t=(float)i/RATE;
        seed=seed*1664525u+1013904223u;
        air+=.28f*((seed>>16)/32768.f-1-air);
        float voice=sinf(2*PI*t*(218-98*t));
        float envelope=sinf(PI*i/length);
        samples[i]=(short)(envelope*envelope*(5400*air+950*voice));
    }
    return LoadSoundFromWave((Wave){length,RATE,16,1,samples});
}

void sound_init(void) {
    InitAudioDevice();
    ready=IsAudioDeviceReady();
    if (!ready) return;
    sounds[PANT]=pant();
    sounds[PICK]=phrase((int[]){76,83},2,.085f,18);
    sounds[CRUNCH]=phrase((int[]){46,52,40,35},4,.042f,38);
    sounds[COIN]=phrase((int[]){76,79,84},3,.12f,13);
    sounds[TRIUMPH]=phrase((int[]){60,64,67,72,76,79,84,0,61},9,.19f,9);
    sounds[SPLASH]=phrase((int[]){69,61,54,46,41},5,.075f,14);
    sounds[BUMP]=phrase((int[]){39},1,.12f,34);
    sounds[HOP]=phrase((int[]){55,62},2,.065f,22);
    sounds[GROWL]=phrase((int[]){37,36,31,30,25},5,.22f,5);
    sounds[PAGE]=phrase((int[]){62},1,.07f,48);
    sounds[SPILL]=phrase((int[]){51,68,53,64,47,60,44,52},8,.07f,21);
}

void sound_update(Game *g) {
    if (ready && !g->muted && g->cue!=SILENT && IsSoundValid(sounds[g->cue])) PlaySound(sounds[g->cue]);
    g->cue=SILENT;
}

void sound_close(void) {
    if (!ready) return;
    for (int i=1;i<=SPILL;i++) if (IsSoundValid(sounds[i])) UnloadSound(sounds[i]);
    CloseAudioDevice();
}
