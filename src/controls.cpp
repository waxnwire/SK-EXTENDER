// controls.cpp
/*
 * ATMEGA128
 * PORTS
 * PE7 = Encoder SW
 * PG3 = EN_CLK
 * PG4 = EN_DT
*/
#include "controls.h"
#include "segmentDisplay.h"

// Rotary Encoder Pins for ATMEGA128

#define ENCODER_SW_PIN   5  // PE5
#define ENCODER_CLK_PIN  6  // PE7
#define ENCODER_DT_PIN   7  // PE6

#define ENCODER_SW_READ   (PINE & (1 << ENCODER_SW_PIN))
#define ENCODER_CLK_READ  (PINE & (1 << ENCODER_CLK_PIN))
#define ENCODER_DT_READ   (PINE & (1 << ENCODER_DT_PIN))



/* Rotary Encoder Pins for A MEGA
#define ENCODER_SW_PIN   4  // D7 = PH4
#define ENCODER_CLK_PIN  5  // D3 = PE5
#define ENCODER_DT_PIN   5  // D4 = PG5

#define ENCODER_SW_READ   (PINH & (1 << ENCODER_SW_PIN))
#define ENCODER_CLK_READ  (PINE & (1 << ENCODER_CLK_PIN))
#define ENCODER_DT_READ   (PING & (1 << ENCODER_DT_PIN))
*/
// Timers
unsigned long lastEncoderTime = 0;
unsigned long lastButtonTime = 0;
const int debounceDelay = 50;  // Button debounce time
const int mediumPressTime = 300; // Button held for 0.5 seconds before release is a medium hold
const int longPressTime = 700; // Button held for 1 second before release is a long hold
//return values;
int encoderStep;
bool encoderPressed = false;
bool lastClk;

void initButtons(){
  DDRE &= ~(1 << ENCODER_SW_PIN); // PE6 input
  DDRE &= ~(1 << ENCODER_CLK_PIN); // PG3 input
  DDRE &= ~(1 << ENCODER_DT_PIN);  // PG4 input
  PORTE |= (1 << ENCODER_SW_PIN); // Enable pull-up on PE6
  PORTE |= (1 << ENCODER_CLK_PIN); // Enable pull-up on PG3
  PORTE |= (1 << ENCODER_DT_PIN);  // Enable pull-up on PG4
  encoderPressed=false;
  Serial.println("initButtons");
}

void handleEncoder() {
    bool clk = ENCODER_CLK_READ;
    bool dt  = ENCODER_DT_READ;

    if (clk != lastClk) {

        if (clk == HIGH) {  // rising edge only

            //Serial.print("CLK=");
            //Serial.print(clk);
            //Serial.print(" DT=");
            //Serial.println(dt);

            if (dt == HIGH) {
                Serial.println("CW");
                receiveEncoderChange(1);
            } else {
                Serial.println("CCW");
                receiveEncoderChange(-1);
            }
        }

        lastClk = clk;
    }
}

// Handle button press using millis() instead of delay()
void handleEncoderSwitch() {
    bool btn = ENCODER_SW_READ;
    if (!btn){
      //Serial.println("button down");
      //button is down
        if(!encoderPressed){
          encoderPressed=true;
          lastButtonTime=millis();
        }       
        return;
    }else{
      //S
      // Button is up
        if (encoderPressed) {
          //Serial.println("button up");
            unsigned long pressDuration = millis() - lastButtonTime;
            if (pressDuration >= longPressTime) {
                encoderPressed = false;
                receiveEncoderLongRelease();
            } else if (pressDuration >= mediumPressTime) {
                encoderPressed = false;
                receiveEncoderMediumRelease();
            } else if (pressDuration >= debounceDelay) {
                encoderPressed = false;
                receiveEncoderShortRelease();
            } else {
                // Too short — treat as bounce/noise
                encoderPressed = false;
            }
        }
    }
}
int encoderMoved(){
  return encoderStep;
}

