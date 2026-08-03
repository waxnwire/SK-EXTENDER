#include <Arduino.h>
#include "debug.h"
/*
=========================================================
Casio SK Matrix Duplicate Select Line
Data OUT  = Data IN

Select lines:
PF0-PF7 = S0-S7 (INPUTS from Casio)
PA4-7 (data INPUTS from keyboard) => PC4-7 (data OUT to casio CPU)
*/
/*
struct MatrixNote
{
    const char *name;
    uint8_t midi;
};


// [Select][Data 4-7]
MatrixNote matrixNotes[8][4] =
{
    {
        {"F3",  53},
        {"F#3", 54},
        {"G3",  55},
        {"G#3", 56}
    },

    {
        {"A3",  57},
        {"A#3", 58},
        {"B3",  59},
        {"C4",  60}
    },

    {
        {"C#4", 61},
        {"D4",  62},
        {"D#4", 63},
        {"E4",  64}
    },

    {
        {"F4",  65},
        {"F#4", 66},
        {"G4",  67},
        {"G#4",68}
    },

    {
        {"A4",  69},
        {"A#4", 70},
        {"B4",  71},
        {"C5",  72}
    },

    {
        {"C#5", 73},
        {"D5",  74},
        {"D#5",75},
        {"E5",  76}
    },

    {
        {"F5",  77},
        {"F#5",78},
        {"G5", 79},
        {"G#5",80}
    },

    {
        {"A5",  81},
        {"A#5",82},
        {"B5", 83},
        {"C6",  84}
    }
};

void scanMatrixNotes()
{
    uint8_t selectState = PINF;
    uint8_t dataState   = PINA & 0xF0;


    // -------------------------------------------------
    // Check each Select Line
    // -------------------------------------------------

    for (uint8_t select = 0; select < 8; select++)
    {
        bool selectHigh =
            selectState & (1 << select);


        bool selectChanged =
            (selectState & (1 << select)) !=
            (previousSelectState & (1 << select));


        // -------------------------------------------------
        // Only inspect Data Lines when this Select Line
        // is HIGH.
        //
        // A Select Line going LOW does NOT release notes.
        // -------------------------------------------------

        if (selectHigh)
        {
            for (uint8_t dataIndex = 0; dataIndex < 4; dataIndex++)
            {
                uint8_t dataPin = dataIndex + 4;

                bool dataHigh =
                    dataState & (1 << dataPin);


                // -----------------------------------------
                // NOTE ON
                //
                // Only trigger when the Select Line has
                // just gone HIGH and the Data Line is HIGH.
                // -----------------------------------------

                if (selectChanged &&
                    dataHigh &&
                    !noteActive[select][dataIndex])
                {
                    noteActive[select][dataIndex] = true;


                    Serial.print("NOTE ON  | ");

                    Serial.print("SL");
                    Serial.print(select);

                    Serial.print(" + DL");
                    Serial.print(dataPin);

                    Serial.print(" | ");
                    Serial.print(matrixNotes[select][dataIndex].name);

                    Serial.print(" | MIDI ");
                    Serial.println(
                        matrixNotes[select][dataIndex].midi
                    );
                }


                // -----------------------------------------
                // NOTE OFF
                //
                // The Select Line is HIGH, but the Data
                // Line has now gone LOW.
                //
                // This is the important difference:
                // a Select Line going LOW does NOT cause
                // a NOTE OFF.
                // -----------------------------------------

                if (!dataHigh &&
                    noteActive[select][dataIndex])
                {
                    noteActive[select][dataIndex] = false;


                    Serial.print("NOTE OFF | ");

                    Serial.print("SL");
                    Serial.print(select);

                    Serial.print(" + DL");
                    Serial.print(dataPin);

                    Serial.print(" | ");
                    Serial.print(matrixNotes[select][dataIndex].name);

                    Serial.print(" | MIDI ");
                    Serial.println(
                        matrixNotes[select][dataIndex].midi
                    );
                }
            }
        }
    }


    // -------------------------------------------------
    // Store states for next scan
    // -------------------------------------------------

    previousSelectState = selectState;
    previousDataState   = dataState;
}
*/

void setupPortF() {
  // Disable interrupts to ensure the two writes are consecutive
  uint8_t sreg = SREG;
  cli();
  MCUCSR |= (1 << JTD);
  MCUCSR |= (1 << JTD);  // must write twice within 4 cycles
  SREG = sreg;

  // Configure PF as input with no pull-ups
  DDRF = 0x00;
  PORTF = 0x00;

  delay(50); // let lines settle
  Serial.println("--- PORTF & system status ---");
  Serial.print("MCUCSR = ");
  Serial.println(MCUCSR, BIN);
  Serial.print("MCUCR  = ");
  Serial.println(MCUCR, BIN);


  Serial.print("DDRF = "); Serial.println(DDRF, BIN);
  Serial.print("PORTF = "); Serial.println(PORTF, BIN);
  Serial.print("PINF = "); Serial.println(PINF, BIN);
  Serial.println("=== SINGLE PIN DEBUG START ===");
  Serial.print("JTD bit = ");
  Serial.println((MCUCSR & (1 << JTD)) ? "SET" : "CLEAR");
  Serial.print("ASSR=");
  Serial.println(ASSR, BIN);

  Serial.print("TCCR2=");
  Serial.println(TCCR2, BIN);

}
void setupPorts(){
   /*
    * PORT SETUP - SELECT LINES (READ)
    * PA0-7 = Data Lines (0-3 CC [read & write]/ 4-7 notes [read & write if keyboardDataLineActive is FALSE, read only if TRUE])
    * PC0-3 = Select 8-11 (read only)
    * PF0-7 = Select 0-7 (read only)
    * PC4-7 = Data CPU 4-7 (DATA OUT to CPU)
    */ 
  setupPortF();
  // PORTA is input for data lines
  DDRA = 0x00;
  PORTA = 0x00;  // no pull-ups

  DDRC = 0b11110000; // Set PC4-PC7 as outputs for data lines to CPU, PC0-PC3 as inputs for select lines 8-11
  PORTC = 0b00000000; // No pull-ups on PC0-PC3, outputs low on PC4-PC7
  DDRC |= 0b11110000; // Configure PC4..PC7 as outputs
  /*
   * MIDI SETUP
  */
  DDRD |= (1 << PD3); // Set PD3 (TX) as output
  DDRD &= ~(1 << PD2); // Set PD2 (RX) as input
  //PORTD |= (1 << PD2); // Enable pull-up resistor on PD2 (RX)
  //PORTD &= ~(1 << PD3); // Ensure PD3 (TX) is low
  //UCSR1B = (1 << RXEN1) | (1 << TXEN1);  // Enable RX, TX

  Serial1.begin(31250);
  Serial.println("MIDI Serial started");
}
void setup()
{
    Serial.begin(115200);

    Serial.println();
    Serial.println("==========================");
    Serial.println("CASIO SK DUPLICATE DATA LINES");
    Serial.println("INCLUDES DEBUGGING");
    Serial.println("lines - prints 30 select & data lines to serial");
    Serial.println("scale - plays a chromatic scale on the keyboard & midi");
    Serial.println("==========================");


    // Select inputs
    setupPorts();

    Serial.println("Starting in 0.5 SECS...");
    delay(500);
}
void duplicateDataLines(){
    uint8_t data = PINA & (0b1111 << 4); // Mask out everything except bits 4-7

    // Clear PC4..PC7 before writing
    PORTC &= ~(0b1111 << 4);

    // Write the bits to PC4..PC7
    PORTC |= data;
}
void loop(){
    debugLoop();
    if (getSelectLine() != -1) {
        duplicateDataLines();
    }
}