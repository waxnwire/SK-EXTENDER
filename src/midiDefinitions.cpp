#include "midiDefinitions.h"


// ==================================================
// Matrix Button Definitions
//
// Each entry is:
//
//   name
//   MIDI program
//   Casio model
//   Select line
//   Data line
//
// These mappings are taken from the existing
// readMatrix() implementation.
// ==================================================

MatrixButton matrixButtons[] =
{

    // ==================================================
    // DATA 0
    // ==================================================

    { "Portamento",      PROGRAM_PORTAMENTO,
                         CASIO_SK1, 0, 0 },

    { "Memory Play",     PROGRAM_MEMORY_PLAY,
                         CASIO_SK1, 1, 0 },

    { "Piano",           PROGRAM_PIANO,
                         CASIO_SK5, 1, 0 },

    { "Piano",           PROGRAM_PIANO,
                         CASIO_SK8, 1, 0 },


    { "Tempo Up",        PROGRAM_TEMPO_UP,
                         CASIO_SK1, 2, 0 },

    { "Trumpet",         PROGRAM_TRUMPET,
                         CASIO_SK5, 2, 0 },

    { "Trumpet",         PROGRAM_TRUMPET,
                         CASIO_SK8, 2, 0 },


    { "Sample Sound 1", PROGRAM_SAMPLE_SOUND_1,
                         CASIO_SK1, 3, 0 },

    { "Tempo Up",        PROGRAM_TEMPO_UP,
                         CASIO_SK5, 3, 0 },

    { "Sample Sound 1", PROGRAM_SAMPLE_SOUND_1,
                         CASIO_SK8, 3, 0 },


    { "Memory Stop",     PROGRAM_MEMORY_STOP,
                         CASIO_SK5, 4, 0 },

    { "Memory Stop",     PROGRAM_MEMORY_STOP,
                         CASIO_SK8, 4, 0 },


    { "Jazz Organ",      PROGRAM_JAZZ_ORGAN,
                         CASIO_SK1, 5, 0 },

    { "Sample Normal",   PROGRAM_SAMPLING_NORMAL,
                         CASIO_SK5, 5, 0 },

    { "Sample Normal",   PROGRAM_SAMPLING_NORMAL,
                         CASIO_SK8, 5, 0 },


    { "Synth Drums",     PROGRAM_SYNTH_DRUMS,
                         CASIO_SK1, 6, 0 },

    { "Rock 1",          PROGRAM_RHYTHM_ROCK1,
                         CASIO_SK5, 6, 0 },

    { "Rock 1",          PROGRAM_RHYTHM_ROCK1,
                         CASIO_SK8, 6, 0 },


    { "Normal",          MODE_NORMAL,
                         CASIO_SK1, 7, 0 },

    { "16 Beat",         PROGRAM_RHYTHM_16BEAT,
                         CASIO_SK5, 7, 0 },

    { "16 Beat",         PROGRAM_RHYTHM_16BEAT,
                         CASIO_SK8, 7, 0 },


    { "Sampling",        PROGRAM_SAMPLING_NORMAL,
                         CASIO_SK1, 8, 0 },

    { "Slow Rock",       PROGRAM_RHYTHM_SLOWROCK,
                         CASIO_SK5, 8, 0 },

    { "Slow Rock",       PROGRAM_RHYTHM_SLOWROCK,
                         CASIO_SK8, 8, 0 },


    { "Play",            MODE_POWER_ON,
                         CASIO_SK1, 9, 0 },

    { "Play",            MODE_POWER_ON,
                         CASIO_SK5, 9, 0 },

    { "Play",            MODE_POWER_ON,
                         CASIO_SK8, 9, 0 },


    // ==================================================
    // DATA 1
    // ==================================================

    { "Harmonic Synth",  PROGRAM_HARMONIC_SYNTH,
                         CASIO_SK1, 0, 1 },

    { "Reset",           PROGRAM_RESET,
                         CASIO_SK1, 1, 1 },

    { "Vibraphone",      PROGRAM_VIBRAPHONE,
                         CASIO_SK5, 1, 1 },

    { "Vibraphone",      PROGRAM_VIBRAPHONE,
                         CASIO_SK8, 1, 1 },


    { "Tempo Down",      PROGRAM_TEMPO_DOWN,
                         CASIO_SK1, 2, 1 },

    { "Pipe Organ",      PROGRAM_PIPE_ORGAN,
                         CASIO_SK5, 2, 1 },

    { "Violin",          PROGRAM_VIOLIN,
                         CASIO_SK8, 2, 1 },


    { "Harmonic Synth Timbre",
                         PROGRAM_HARMONIC_SYNTH_TIMBRE,
                         CASIO_SK1, 3, 1 },

    { "Sample Sound 2",  PROGRAM_SAMPLE_SOUND_2,
                         CASIO_SK5, 3, 1 },

    { "Sample Sound 2",  PROGRAM_SAMPLE_SOUND_2,
                         CASIO_SK8, 3, 1 },


    { "Memory Start",    PROGRAM_MEMORY_START,
                         CASIO_SK5, 4, 1 },

    { "Memory Start",    PROGRAM_MEMORY_START,
                         CASIO_SK8, 4, 1 },


    { "Pipe Organ",      PROGRAM_PIPE_ORGAN,
                         CASIO_SK1, 5, 1 },

    { "Sample Long",     PROGRAM_SAMPLING_LONG,
                         CASIO_SK5, 5, 1 },

    { "Sample Long",     PROGRAM_SAMPLING_LONG,
                         CASIO_SK8, 5, 1 },


    { "Trumpet",         PROGRAM_TRUMPET,
                         CASIO_SK1, 6, 1 },

    { "Rock 2",          PROGRAM_RHYTHM_ROCK2,
                         CASIO_SK5, 6, 1 },

    { "Rock 2",          PROGRAM_RHYTHM_ROCK2,
                         CASIO_SK8, 6, 1 },


    { "Solo 1",          MODE_SOLO1,
                         CASIO_SK1, 7, 1 },

    { "March",           PROGRAM_RHYTHM_MARCH,
                         CASIO_SK5, 7, 1 },

    { "March",           PROGRAM_RHYTHM_MARCH,
                         CASIO_SK8, 7, 1 },


    { "Sampling Loop",   PROGRAM_SAMPLING_LOOP,
                         CASIO_SK1, 8, 1 },

    { "Waltz",           PROGRAM_RHYTHM_WALTZ,
                         CASIO_SK5, 8, 1 },

    { "Waltz",           PROGRAM_RHYTHM_WALTZ,
                         CASIO_SK8, 8, 1 },


    { "Record",          MODE_RECORD,
                         CASIO_SK1, 9, 1 },

    { "Record",          MODE_RECORD,
                         CASIO_SK5, 9, 1 },

    { "Record",          MODE_RECORD,
                         CASIO_SK8, 9, 1 },


    { "Accomp",          MODE_ACCOMP,
                         CASIO_SK5, 11, 1 },

    { "Accomp",          MODE_ACCOMP,
                         CASIO_SK8, 11, 1 },


    // ==================================================
    // DATA 2
    // ==================================================

    { "Envelope Select", PROGRAM_ENVELOPE_SELECT,
                         CASIO_SK1, 0, 2 },

    { "Rhythm Select",   PROGRAM_RHYTHM_SELECT,
                         CASIO_SK1, 1, 2 },

    { "Dog Bark",        PROGRAM_DOG_BARK,
                         CASIO_SK5, 1, 2 },

    { "Guitar",          PROGRAM_GUITAR,
                         CASIO_SK8, 1, 2 },


    { "Delete",          PROGRAM_DELETE,
                         CASIO_SK1, 2, 2 },

    { "Chorus",          PROGRAM_CHORUS,
                         CASIO_SK5, 2, 2 },

    { "Flute",           PROGRAM_FLUTE,
                         CASIO_SK8, 2, 2 },


    { "Sample Sound 3",  PROGRAM_SAMPLE_SOUND_3,
                         CASIO_SK5, 3, 2 },

    { "Sample Sound 3",  PROGRAM_SAMPLE_SOUND_3,
                         CASIO_SK8, 3, 2 },


    { "Flute",           PROGRAM_FLUTE,
                         CASIO_SK1, 5, 2 },


    { "Brass Ensemble",  PROGRAM_BRASS_ENSEMBLE,
                         CASIO_SK1, 6, 2 },

    { "Disco 1",         PROGRAM_RHYTHM_DISCO1,
                         CASIO_SK5, 6, 2 },

    { "Disco 1",         PROGRAM_RHYTHM_DISCO1,
                         CASIO_SK8, 6, 2 },


    { "Solo 2",          MODE_SOLO2,
                         CASIO_SK1, 7, 2 },

    { "Bossa Nova",      PROGRAM_RHYTHM_BOSSA,
                         CASIO_SK5, 7, 2 },

    { "Bossa Nova",      PROGRAM_RHYTHM_BOSSA,
                         CASIO_SK8, 7, 2 },


    { "Record",          MODE_RECORD,
                         CASIO_SK1, 9, 2 },

    { "Demo",            MODE_DEMO,
                         CASIO_SK5, 9, 2 },

    { "Demo",            MODE_DEMO,
                         CASIO_SK8, 9, 2 },


    { "Obligato",        MODE_OBLIGATO,
                         CASIO_SK5, 11, 2 },

    { "Obligato",        MODE_OBLIGATO,
                         CASIO_SK8, 11, 2 },


    // ==================================================
    // DATA 3
    // ==================================================

    { "Vibrato",         PROGRAM_VIBRATO,
                         CASIO_SK1, 0, 3 },


    { "Fill In",         PROGRAM_FILL_IN,
                         CASIO_SK1, 1, 3 },

    { "Surf",            PROGRAM_SURF,
                         CASIO_SK5, 1, 3 },

    { "Pipe Organ",      PROGRAM_PIPE_ORGAN,
                         CASIO_SK8, 1, 3 },


    { "Chord",           MODE_CHORD,
                         CASIO_SK1, 2, 3 },

    { "Flute",           PROGRAM_FLUTE,
                         CASIO_SK5, 2, 3 },

    { "Flute",           PROGRAM_FLUTE,
                         CASIO_SK8, 2, 3 },


    { "Sample Sound 4",  PROGRAM_SAMPLE_SOUND_4,
                         CASIO_SK5, 3, 3 },

    { "Sample Sound 4",  PROGRAM_SAMPLE_SOUND_4,
                         CASIO_SK8, 3, 3 },


    { "Edit",            PROGRAM_EDIT,
                         CASIO_SK5, 4, 3 },

    { "Edit",            PROGRAM_EDIT,
                         CASIO_SK8, 4, 3 },


    { "Human Voice",     PROGRAM_HUMAN_VOICE,
                         CASIO_SK1, 5, 3 },


    { "Piano",           PROGRAM_PIANO,
                         CASIO_SK1, 6, 3 },

    { "Disco 2",         PROGRAM_RHYTHM_DISCO2,
                         CASIO_SK5, 6, 3 },

    { "Disco 2",         PROGRAM_RHYTHM_DISCO2,
                         CASIO_SK8, 6, 3 },


    { "Chord",           MODE_CHORD,
                         CASIO_SK1, 7, 3 },

    { "Samba",           PROGRAM_RHYTHM_SAMBA,
                         CASIO_SK5, 7, 3 },

    { "Samba",           PROGRAM_RHYTHM_SAMBA,
                         CASIO_SK8, 7, 3 },


    { "Demo",            MODE_DEMO,
                         CASIO_SK1, 8, 3 },


    { "Melody",          MODE_MELODY,
                         CASIO_SK5, 11, 3 },

    { "Melody",          MODE_MELODY,
                         CASIO_SK8, 11, 3 },


    // ==================================================
    // DATA 4
    // ==================================================

    { "One Key Play R",  PROGRAM_ONE_KEY_PLAY_R,
                         CASIO_SK1, 8, 4 },

    { "Sample Pad 1",    PLAY_SAMPLE_PAD_1,
                         CASIO_SK5, 8, 4 },

    { "Sample Pad 1",    PLAY_SAMPLE_PAD_1,
                         CASIO_SK8, 8, 4 },


    { "Tempo Down",      PROGRAM_TEMPO_DOWN,
                         CASIO_SK5, 10, 4 },

    { "Tempo Down",      PROGRAM_TEMPO_DOWN,
                         CASIO_SK8, 10, 4 },


    { "Hi-Bongo",        PLAY_PERCUSSION_PAD_1,
                         CASIO_SK5, 11, 4 },


    // ==================================================
    // DATA 5
    // ==================================================

    { "One Key Play L",  PROGRAM_ONE_KEY_PLAY_L,
                         CASIO_SK1, 8, 5 },

    { "Sample Pad 2",    PLAY_SAMPLE_PAD_2,
                         CASIO_SK5, 8, 5 },

    { "Sample Pad 2",    PLAY_SAMPLE_PAD_2,
                         CASIO_SK8, 8, 5 },


    { "Tempo Up",        PROGRAM_TEMPO_UP,
                         CASIO_SK5, 10, 5 },

    { "Tempo Up",        PROGRAM_TEMPO_UP,
                         CASIO_SK8, 10, 5 },


    { "Low-Bongo",       PLAY_PERCUSSION_PAD_2,
                         CASIO_SK5, 11, 5 },


    // ==================================================
    // DATA 6
    // ==================================================

    { "Sample Pad 3",    PLAY_SAMPLE_PAD_3,
                         CASIO_SK5, 8, 6 },

    { "Sample Pad 3",    PLAY_SAMPLE_PAD_3,
                         CASIO_SK8, 8, 6 },


    { "Tune Down",       PROGRAM_SAMPLE_TUNE_DOWN,
                         CASIO_SK5, 10, 6 },

    { "Tune Down",       PROGRAM_SAMPLE_TUNE_DOWN,
                         CASIO_SK8, 10, 6 },


    // ==================================================
    // DATA 7
    // ==================================================

    { "Sample Pad 4",    PLAY_SAMPLE_PAD_4,
                         CASIO_SK5, 8, 7 },

    { "Sample Pad 4",    PLAY_SAMPLE_PAD_4,
                         CASIO_SK8, 8, 7 },


    { "Power Off",       MODE_POWER_OFF,
                         CASIO_SK5, 9, 7 },

    { "Power Off",       MODE_POWER_OFF,
                         CASIO_SK8, 9, 7 },


    { "Tune Up",         PROGRAM_SAMPLE_TUNE_UP,
                         CASIO_SK5, 10, 7 },

    { "Tune Up",         PROGRAM_SAMPLE_TUNE_UP,
                         CASIO_SK8, 10, 7 }
};


const uint16_t MATRIX_BUTTON_COUNT =
    sizeof(matrixButtons) / sizeof(matrixButtons[0]);


// ==================================================
// Fast Lookup Table
// ==================================================

int16_t buttonLookup[3][12][8];


// Convert model number (1/5/8) to lookup index
int8_t casioModelToLookupIndex(CasioModel model)
{
    switch (model)
    {
        case CASIO_SK1:
            return 0;

        case CASIO_SK5:
            return 1;

        case CASIO_SK8:
            return 2;

        default:
            return -1;
    }
}


// Build lookup table
void buildButtonLookup()
{
    // Start with every matrix position empty.
    for (uint8_t model = 0; model < 3; model++)
    {
        for (uint8_t select = 0; select < 12; select++)
        {
            for (uint8_t data = 0; data < 8; data++)
            {
                buttonLookup[model][select][data] = -1;
            }
        }
    }


    // Add every defined button to the lookup table.
    for (uint16_t i = 0; i < MATRIX_BUTTON_COUNT; i++)
    {
        int8_t modelIndex =
            casioModelToLookupIndex(
                matrixButtons[i].casioModel
            );

        if (modelIndex < 0)
            continue;

        if (matrixButtons[i].select < 0 ||
            matrixButtons[i].select >= 12)
            continue;

        if (matrixButtons[i].data < 0 ||
            matrixButtons[i].data >= 8)
            continue;


        buttonLookup
            [modelIndex]
            [matrixButtons[i].select]
            [matrixButtons[i].data] = i;
    }
}