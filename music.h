#ifndef MUSIC_H
#define MUSIC_H

#include "tone_pitch.h"

#define WHOLE   1000
#define HALF    500
#define QUARTER 250
#define EIGHTH  125

 typedef struct {
    const char *noteName;
    uint32_t frequency;
    uint32_t duration;
} Note;


#endif