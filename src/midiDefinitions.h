#pragma once

#include <stdint.h>


// ==================================================
// MIDI Definitions
// ==================================================

#define MIDI_NOTE_ON        0x90
#define MIDI_NOTE_OFF       0x80
#define MIDI_CONTROL_CHANGE 0xB0
#define MIDI_PROGRAM_CHANGE 0xC0


// ==================================================
// MIDI Program Numbers
// ==================================================

// INSTRUMENTS
#define PROGRAM_PIANO           0   // SK1,5,8
#define PROGRAM_BRASS_ENSEMBLE  1   // SK1
#define PROGRAM_TRUMPET         2   // SK1,5,8
#define PROGRAM_SYNTH_DRUMS     3   // SK1
#define PROGRAM_JAZZ_ORGAN      4   // SK1
#define PROGRAM_PIPE_ORGAN      5   // SK1,5,8
#define PROGRAM_FLUTE           6   // SK1,5,8
#define PROGRAM_HUMAN_VOICE     7   // SK1
#define PROGRAM_HARMONIC_SYNTH  8   // SK1
#define PROGRAM_DOG_BARK        10  // SK5
#define PROGRAM_SURF            11  // SK5
#define PROGRAM_CHORUS          12  // SK5
#define PROGRAM_GUITAR          13  // SK8
#define PROGRAM_VIOLIN          14  // SK8
#define PROGRAM_CLARINET        15  // SK8
#define PROGRAM_VIBRAPHONE      16  // SK5,8


// RHYTHMS
#define PROGRAM_RHYTHM_ROCK1    21  // SK5,8
#define PROGRAM_RHYTHM_ROCK2    22  // SK5,8
#define PROGRAM_RHYTHM_DISCO1   23  // SK5,8
#define PROGRAM_RHYTHM_DISCO2   24  // SK5,8
#define PROGRAM_RHYTHM_16BEAT   25  // SK5,8
#define PROGRAM_RHYTHM_MARCH    26  // SK5,8
#define PROGRAM_RHYTHM_BOSSA    27  // SK5,8
#define PROGRAM_RHYTHM_SAMBA    28  // SK5,8
#define PROGRAM_RHYTHM_SLOWROCK 29  // SK8
#define PROGRAM_RHYTHM_WALTZ    30  // SK8


#define PROGRAM_SAMPLE_SOUND_1  17
#define PROGRAM_SAMPLE_SOUND_2  18
#define PROGRAM_SAMPLE_SOUND_3  19
#define PROGRAM_SAMPLE_SOUND_4  20


#define PROGRAM_SAMPLE_TUNE_UP   51
#define PROGRAM_SAMPLE_TUNE_DOWN 52


// Playing sample pads
#define PLAY_SAMPLE_PAD_1       0
#define PLAY_SAMPLE_PAD_2       1
#define PLAY_SAMPLE_PAD_3       2
#define PLAY_SAMPLE_PAD_4       3

#define PLAY_PERCUSSION_PAD_1   4
#define PLAY_PERCUSSION_PAD_2   5
#define PLAY_PERCUSSION_PAD_3   6
#define PLAY_PERCUSSION_PAD_4   7


// SPECIAL SK1
#define PROGRAM_HARMONIC_SYNTH_TIMBRE 31
#define PROGRAM_VIBRATO               38
#define PROGRAM_PORTAMENTO            39

#define PROGRAM_SAMPLING_NORMAL       32
#define PROGRAM_SAMPLING_LOOP         33
#define PROGRAM_SAMPLING_LONG         34
#define PROGRAM_ENVELOPE_SELECT       35
#define PROGRAM_RHYTHM_SELECT         36
#define PROGRAM_EFFECT_SELECT         37


#define PROGRAM_CLEAR           40
#define PROGRAM_DELETE          41
#define PROGRAM_ONE_KEY_PLAY_L  43
#define PROGRAM_ONE_KEY_PLAY_R  44
#define PROGRAM_MEMORY_PLAY     45
#define PROGRAM_MEMORY_RECORD   46
#define PROGRAM_MEMORY_CLEAR    47
#define PROGRAM_MEMORY_START    48
#define PROGRAM_MEMORY_STOP     49
#define PROGRAM_FILL_IN         50

#define PROGRAM_TEMPO_UP        57
#define PROGRAM_TEMPO_DOWN      58
#define PROGRAM_RESET           59
#define PROGRAM_EDIT            60


// MODES
#define MODE_RECORD             72
#define MODE_DEMO               73
#define MODE_POWER_OFF          74
#define MODE_POWER_ON           75

#define MODE_NORMAL             76
#define MODE_SOLO1              77
#define MODE_SOLO2              78
#define MODE_CHORD              79

#define MODE_ACCOMP             80
#define MODE_OBLIGATO           81
#define MODE_MELODY             82


#define SAMPLE_CC 20


// ==================================================
// Casio Models
// ==================================================

enum CasioModel : uint8_t
{
    CASIO_SK1 = 1,
    CASIO_SK5 = 5,
    CASIO_SK8 = 8
};
extern CasioModel casioModel;

// ==================================================
// Matrix Button Definition
// ==================================================

struct MatrixButton
{
    const char* name;

    uint8_t midiProgram;

    CasioModel casioModel;

    int8_t select;
    int8_t data;
};


// ==================================================
// Button definitions
// ==================================================

extern MatrixButton matrixButtons[];

extern const uint16_t MATRIX_BUTTON_COUNT;


// ==================================================
// Fast matrix lookup
//
// lookup index:
//   0 = SK1
//   1 = SK5
//   2 = SK8
//
// lookup[model][select][data]
// ==================================================

extern int16_t buttonLookup[3][12][8];


// Build the lookup table.
// Call once from setup().
void buildButtonLookup();


// Convert CasioModel to lookup-table index.
int8_t casioModelToLookupIndex(CasioModel model);