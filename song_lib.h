#ifndef SONG_LIB_H_
#define SONG_LIB_H_

// Sample songs for the Assessment 3 music player. You may use one of them, adapt them,
// or write your own song (at least 8 notes, at least two different durations).
//
// Each note is {name, frequency, duration}: the name as text, the frequency in Hz from
// tone_pitch.h, and the duration in milliseconds.
// Your music.h must include tone_pitch.h and provide the Note type and the duration
// constants (WHOLE = 1000 ms, HALF, QUARTER).
// If your design stores notes differently, edit the entries to match it.
// Include this file from one .c file only (it defines the arrays).

#include "music.h"

// Mary Had a Little Lamb (4/4): 26 notes; quarter, half and whole notes.
const Note MaryHadALittleLamb[] = {
    {"E4", NOTE_E4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"E4", NOTE_E4, HALF},
    {"D4", NOTE_D4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"D4", NOTE_D4, HALF},
    {"E4", NOTE_E4, QUARTER},
    {"G4", NOTE_G4, QUARTER},
    {"G4", NOTE_G4, HALF},
    {"E4", NOTE_E4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"C4", NOTE_C4, WHOLE}
};

// Happy Birthday (F major): 25 notes, quarter and half notes. Each "Hap-py" is two
// quarter notes (simplified from a dotted eighth and a sixteenth); the phrase ends are half notes.
const Note HappyBirthday[] = {
    // Hap-py birth-day to you
    {"C4", NOTE_C4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"F4", NOTE_F4, QUARTER},
    {"E4", NOTE_E4, HALF},
    // Hap-py birth-day to you
    {"C4", NOTE_C4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"G4", NOTE_G4, QUARTER},
    {"F4", NOTE_F4, HALF},
    // Hap-py birth-day dear [name]
    {"C4", NOTE_C4, QUARTER},
    {"C4", NOTE_C4, QUARTER},
    {"C5", NOTE_C5, QUARTER},
    {"A4", NOTE_A4, QUARTER},
    {"F4", NOTE_F4, QUARTER},
    {"E4", NOTE_E4, QUARTER},
    {"D4", NOTE_D4, QUARTER},
    // Hap-py birth-day to you
    {"AS4", NOTE_AS4, QUARTER},
    {"AS4", NOTE_AS4, QUARTER},
    {"A4", NOTE_A4, QUARTER},
    {"F4", NOTE_F4, QUARTER},
    {"G4", NOTE_G4, QUARTER},
    {"F4", NOTE_F4, HALF}
};

const Note merryChristmas[] = { // sheet music from MuseScore.com and wrote from those notes to our used notes myself.
    {"D4", NOTE_D4, QUARTER}, // we
    {"G4", NOTE_G4, QUARTER}, // wish
    {"G4", NOTE_G4, EIGHTH},  // you
    {"A4", NOTE_A4, EIGHTH},  // a
    {"G4", NOTE_G4, EIGHTH},  // mer-
    {"FS4", NOTE_FS4, EIGHTH},  // ry
    {"E4", NOTE_E4, QUARTER}, // Christ- 
    {"E4", NOTE_E4, QUARTER}, // mas
    {"E4", NOTE_E4, QUARTER}, // we
    {"A4", NOTE_A4, QUARTER}, // wish
    {"A4", NOTE_A4, EIGHTH},  // you
    {"B4", NOTE_B4, EIGHTH},  // a
    {"A4", NOTE_A4, EIGHTH},  // mer-
    {"G4", NOTE_G4, EIGHTH},  // ry
    {"FS4", NOTE_FS4, QUARTER}, // Christ-
    {"D4", NOTE_D4, QUARTER}, // mas
    {"D4", NOTE_D4, QUARTER}, // we 
    {"B4", NOTE_B4, QUARTER}, // wish
    {"B4", NOTE_B4, EIGHTH},  // you
    {"C5", NOTE_C5, EIGHTH},  // a
    {"B4", NOTE_B4, EIGHTH},  // mer-
    {"A4", NOTE_A4, EIGHTH},  // ry
    {"G4", NOTE_G4, QUARTER}, // Christ-
    {"E4", NOTE_E4, QUARTER}, // mas-
    {"D4", NOTE_D4, EIGHTH},  // and
    {"D4", NOTE_D4, EIGHTH},  // a
    {"E4", NOTE_E4, QUARTER}, // hap-
    {"A4", NOTE_A4, QUARTER}, // py
    {"FS4", NOTE_FS4, QUARTER}, // new
    {"G4", NOTE_G4, HALF},    // year
    {"D4", NOTE_D4, QUARTER}, // Good
    {"G4", NOTE_G4, QUARTER}, // tid-
    {"G4", NOTE_G4, QUARTER}, // ings
    {"G4", NOTE_G4, QUARTER}, // to
    {"FS4", NOTE_FS4, HALF},    // you
    {"FS4", NOTE_FS4, QUARTER}, // to
    {"G4", NOTE_G4, QUARTER}, // you
    {"FS4", NOTE_FS4, QUARTER}, // and
    {"E4", NOTE_E4, QUARTER}, // your
    {"D4", NOTE_D4, HALF},    // kin
    {"A4", NOTE_A4, QUARTER}, // Good
    {"B4", NOTE_B4, QUARTER}, // tid-
    {"A4", NOTE_A4, QUARTER}, // ings
    {"G4", NOTE_G4, QUARTER}, // for
    {"D5", NOTE_D5, QUARTER}, // Christ-
    {"D4", NOTE_D4, QUARTER}, // mas
    {"D4", NOTE_D4, EIGHTH},  // and 
    {"D4", NOTE_D4, EIGHTH},  // a
    {"E4", NOTE_E4, QUARTER}, // hap-
    {"A4", NOTE_A4, QUARTER}, // py
    {"FS4", NOTE_FS4, QUARTER}, // new
    {"G4", NOTE_G4, QUARTER}, // year
};

#endif