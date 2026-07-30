#include "playScale.h"
#include <Arduino.h>

// -------------------------------------------------------
// Keyboard definition
// -------------------------------------------------------

struct Key
{
    uint8_t select;
    uint8_t data;
    uint8_t midi;
    const char *name;
};

struct Instrument
{
    uint8_t select;
    uint8_t data;
    uint8_t midi;
    const char *name;
};
Key keys[] ={
    //S,D,MIDI,Name
    {0,4,53,"F3"},
    {0,5,54,"F#3"},
    {0,6,55,"G3"},
    {0,7,56,"G#3"},

    {1,4,57,"A3"},
    {1,5,58,"A#3"},
    {1,6,59,"B3"},
    {1,7,60,"C4"},

    {2,4,61,"C#4"},
    {2,5,62,"D4"},
    {2,6,63,"D#4"},
    {2,7,64,"E4"},

    {3,4,65,"F4"},
    {3,5,66,"F#4"},
    {3,6,67,"G4"},
    {3,7,68,"G#4"},

    {4,4,69,"A4"},
    {4,5,70,"A#4"},
    {4,6,71,"B4"},
    {4,7,72,"C5"},

    {5,4,73,"C#5"},
    {5,5,74,"D5"},
    {5,6,75,"D#5"},
    {5,7,76,"E5"},

    {6,4,77,"F5"},
    {6,5,78,"F#5"},
    {6,6,79,"G5"},
    {6,7,80,"G#5"},

    {7,4,81,"A5"},
    {7,5,82,"A#5"},
    {7,6,83,"B5"},
    {7,7,84,"C6"}
};

Instrument instruments[] =
{
    //S,D,MIDI,Name
    {6,3,1,"Piano"},
    {6,2,1,"Brass Ensemble"},
    {6,1,2,"Trumpet"},
    {6,0,3,"Synth Drums"},
    {5,3,4,"Jazz Organ"},
    {5,2,5,"Pipe Organ"},
    {5,1,6,"Flute"},
    {5,0,7,"Voice"},
};
const uint8_t NUM_KEYS =
sizeof(keys) / sizeof(keys[0]);
void releaseData(){
    PORTC = 0x00;
}
void pressKey(uint8_t select, uint8_t data){
    uint8_t selects = PINF & 0xFF;

    // Casio currently scanning this row
    // If the select line is HIGH, set the corresponding data line HIGH
    if (selects & (1 << select))
    {
        PORTC |= (1 << data);
    }
    else
    {
        PORTC &= ~(1 << data);
    }
}