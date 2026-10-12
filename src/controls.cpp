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
unsigned long lastButtonTime = 0;
const int debounceDelay = 50;  // Button debounce time
const int mediumPressTime = 300; // Button held for 0.5 seconds before release is a medium hold
const int longPressTime = 700; // Button held for 1 second before release is a long hold
//return values;
int encoderStep;
bool encoderPressed = false;
bool encoderHold = false;

enum EncoderMode : int8_t { ENC_QUARTER = 1, ENC_HALF = 2, ENC_FULL = 4 };

static uint8_t          encPrev      = 0b11;   // (clk<<1)|dt
static int8_t           encAcc       = 0;
static volatile int16_t encPending   = 0;
static EncoderMode      encMode      = ENC_FULL;
static bool             encReversed  = false;
static uint8_t          encRestState = 0b11;   // pin state at a detent (pull-ups: 3)

// idx = (prev<<2)|curr.  CW: 3>2>0>1>3 (+1)   CCW: 3>1>0>2>3 (-1)
static const int8_t ENC_TABLE[16] = {
//  to:  0   1   2   3
         0, +1, -1,  0,   // from 0
        -1,  0,  0, +1,   // from 1
        +1,  0,  0, -1,   // from 2
         0, -1, +1,  0    // from 3
};

void encoderBegin(EncoderMode mode = ENC_FULL, bool reversed = false,
                  uint8_t restState = 0b11) {
    encMode = mode;
    encReversed = reversed;
    encRestState = restState & 3;
    encPrev = ((ENCODER_CLK_READ ? 1 : 0) << 1) | (ENCODER_DT_READ ? 1 : 0);
    encAcc = 0;
    encPending = 0;
}
void initButtons(){
  DDRE &= ~(1 << ENCODER_SW_PIN); // PE6 input
  DDRE &= ~(1 << ENCODER_CLK_PIN); // PG3 input
  DDRE &= ~(1 << ENCODER_DT_PIN);  // PG4 input
  PORTE |= (1 << ENCODER_SW_PIN); // Enable pull-up on PE6
  PORTE |= (1 << ENCODER_CLK_PIN); // Enable pull-up on PG3
  PORTE |= (1 << ENCODER_DT_PIN);  // Enable pull-up on PG4
  encoderPressed=false;
  //Serial.println("initButtons");
  encoderBegin(ENC_FULL, false, 0b11);
}

// ISR-safe. Call from a fast poll or from CHANGE interrupts on both pins.
void encoderUpdate() {
    uint8_t cur = (ENCODER_CLK_READ ? 2 : 0) | (ENCODER_DT_READ ? 1 : 0);
    if (cur == encPrev) return;
    int8_t step = ENC_TABLE[(encPrev << 2) | cur];
    encPrev = cur;
    if (encReversed) step = -step;
    encAcc += step;
    if (encAcc >= (int8_t)encMode)       { encAcc = 0; encPending++; }
    else if (encAcc <= -(int8_t)encMode) { encAcc = 0; encPending--; }
    else if (encMode == ENC_FULL && cur == encRestState) encAcc = 0;  // resync at rest
}

void handleEncoder() {
    encoderUpdate();                    // remove this line if using interrupts
    noInterrupts();
    int16_t d = encPending;
    encPending = 0;
    interrupts();
    if (d) {
        //Serial.println(d > 0 ? "CW" : "CCW");
        receiveEncoderChange(d);        // d can be >1 or <-1 on a fast spin
    }
}

// Handle button press using millis() instead of delay()
void handleEncoderSwitch() {
    bool btn = ENCODER_SW_READ;
    if (!btn){
        //button is down
        //ignore if already pressed
        if(!encoderPressed){
          encoderPressed=true;
          lastButtonTime=millis();
        }
        // button is still down
        // change the flash rate to show a long press is about to happen
        if(encoderPressed && !encoderHold){
            unsigned long pressDuration = millis() - lastButtonTime;
            if (pressDuration >= mediumPressTime) {
                receiveEncoderHold();
                encoderHold = true;
            }
        }
        return;
    }else{
      // Button is up
      encoderHold = false;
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

