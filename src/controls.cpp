// controls.cpp
/*
 * ATMEGA128
 * PORTS (all on PORTE, pull-ups enabled, active LOW)
 * PE5 = Encoder SW (push button)
 * PE6 = Encoder CLK
 * PE7 = Encoder DT
 * (If turning clockwise goes backwards, swap the two pin numbers below, or change
 *  the 'false' to 'true' in the encoderBegin() call in initButtons().)
*/
#include "controls.h"
#include "segmentDisplay.h"

// Rotary Encoder Pins for ATMEGA128

#define ENCODER_SW_PIN   5  // PE5
#define ENCODER_CLK_PIN  6  // PE6
#define ENCODER_DT_PIN   7  // PE7

#define ENCODER_SW_READ   (PINE & (1 << ENCODER_SW_PIN))
#define ENCODER_CLK_READ  (PINE & (1 << ENCODER_CLK_PIN))
#define ENCODER_DT_READ   (PINE & (1 << ENCODER_DT_PIN))

// Button timing (milliseconds)
static unsigned long lastButtonTime = 0;  // when the button went down
static unsigned long releaseTime = 0;     // when the button FIRST went up (before the release was confirmed)
static const uint16_t debounceDelay = 50;    // a press shorter than this is treated as noise
static const uint16_t releaseDebounce = 20;  // the button must stay up this long to count as released
static const uint16_t mediumPressTime = 300; // released after 300 ms or more = medium press
static const uint16_t longPressTime = 700;   // released after 700 ms or more = long press
static bool encoderPressed = false;
static bool encoderHold = false;      // true once receiveEncoderHold() has been sent for this press
static bool encoderReleasing = false; // button has gone up but we are still checking it is not a bounce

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

static void encoderBegin(EncoderMode mode = ENC_FULL, bool reversed = false,
                         uint8_t restState = 0b11) {
    encMode = mode;
    encReversed = reversed;
    encRestState = restState & 3;
    encPrev = ((ENCODER_CLK_READ ? 1 : 0) << 1) | (ENCODER_DT_READ ? 1 : 0);
    encAcc = 0;
    encPending = 0;
}
void initButtons(){
  DDRE &= ~(1 << ENCODER_SW_PIN);  // SW input
  DDRE &= ~(1 << ENCODER_CLK_PIN); // CLK input
  DDRE &= ~(1 << ENCODER_DT_PIN);  // DT input
  PORTE |= (1 << ENCODER_SW_PIN);  // Enable pull-up on SW
  PORTE |= (1 << ENCODER_CLK_PIN); // Enable pull-up on CLK
  PORTE |= (1 << ENCODER_DT_PIN);  // Enable pull-up on DT
  encoderPressed=false;
  encoderReleasing=false;
  encoderHold=false;
  encoderBegin(ENC_FULL, false, 0b11);
}

// ISR-safe. Call from a fast poll or from CHANGE interrupts on both pins.
static void encoderUpdate() {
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
        // Button is down
        encoderReleasing = false;   // if we were checking a release, it was only a bounce - cancel it
        if(!encoderPressed){        // first moment the button went down
          encoderPressed = true;
          encoderHold = false;
          lastButtonTime = millis();
        }
        // Still down: after the medium-press time, tell the menu (it changes the flash rate)
        if(!encoderHold){
            unsigned long pressDuration = millis() - lastButtonTime;
            if (pressDuration >= mediumPressTime) {
                receiveEncoderHold();
                encoderHold = true;
            }
        }
        return;
    }

    // Button is up
    if (!encoderPressed) return;     // nothing was pressed

    if (!encoderReleasing) {         // first moment it went up: start the release check
        encoderReleasing = true;
        releaseTime = millis();
        return;
    }
    if (millis() - releaseTime < releaseDebounce) return; // not up for long enough yet - might be a bounce

    // The button has stayed up: this is a real release. Time the press up to the FIRST up edge.
    unsigned long pressDuration = releaseTime - lastButtonTime;
    encoderPressed = false;
    encoderReleasing = false;
    encoderHold = false;
    if (pressDuration >= longPressTime) {
        receiveEncoderLongRelease();
    } else if (pressDuration >= mediumPressTime) {
        receiveEncoderMediumRelease();
    } else if (pressDuration >= debounceDelay) {
        receiveEncoderShortRelease();
    }
    // else: too short - treat as noise
}
