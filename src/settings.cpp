#include "settings.h"
/*
 * Store and retrieve settings from EEPROM
 * The first 8 bytes of EEPROM are the 64 samples, each sample has a bit to indicate if it has been written to or not.
 * The next byte (byte 8) is for the settings:
 * 0 = Auto Power Off (0=off, 1=on)
 * 1 = (unused - RAM written is stored per sample in bytes 0-7)
 * 2 = Keyboard Through (0=off, 1=on)
 * 3 = Clock (0=internal, 1=external) -- NOTE it starts internal while turning on, then switches to stored value after
 * 4 = Write Protect (0=off, 1=on) -- NOTE WP is on for the first time you record a sample so you "wake up" the SK CPU to the fact that there is a sample then
 * BYTE 9  = MIDI IN Channel (0-15)
 * BYTE 10 = MIDI OUT Channel (0-15)
 * BYTE 11 = "signature" byte (EEPROM_SIGNATURE) - says this EEPROM has been set up by this firmware
*/
static const uint8_t EEPROM_SIGNATURE = 0xA5;
static const int EEPROM_SIGNATURE_ADDR = 11;

void setupEEPROM() {
  /*
   * A brand new ATmega128 has every EEPROM byte = 0xFF, which would be read as
   * "all 64 samples written" and "every setting on". If bytes 0-10 are ALL 0xFF
   * this is a fresh chip, so put sensible defaults in. If there is already data
   * in there (an older version of this firmware) leave it alone and just add the
   * signature byte so your existing "sample written" flags are kept.
   */
  if (EEPROM.read(EEPROM_SIGNATURE_ADDR) == EEPROM_SIGNATURE) return; // already set up

  bool blank = true;
  for (int i = 0; i < EEPROM_SIGNATURE_ADDR; i++) {
    if (EEPROM.read(i) != 0xFF) { blank = false; break; }
  }
  if (blank) {
    for (int i = 0; i < 8; i++) EEPROM.update(i, 0x00); // no samples written
    EEPROM.update(8, 0x01);                             // auto power off on, everything else off
    EEPROM.update(9, 0);                                // MIDI IN channel 1
    EEPROM.update(10, 0);                               // MIDI OUT channel 1
  }
  EEPROM.update(EEPROM_SIGNATURE_ADDR, EEPROM_SIGNATURE);
}

// Change one bit of the settings byte (byte 8). EEPROM.update() only writes if the value
// actually changed, which saves wear on the EEPROM.
static void storeSettingBit(uint8_t bitIndex, bool value) {
  uint8_t current = EEPROM.read(8);
  if (value) current |= (1 << bitIndex);
  else       current &= ~(1 << bitIndex);
  EEPROM.update(8, current);
}
static bool getSettingBit(uint8_t bitIndex) {
  return (EEPROM.read(8) >> bitIndex) & 0x01;
}

void storeAutoPowerOff(bool value)    { storeSettingBit(0, value); }
bool getAutoPowerOffSetting()         { return getSettingBit(0); }
void storeKeyboardThrough(bool value) { storeSettingBit(2, value); }
bool getKeyboardThroughSetting()      { return getSettingBit(2); }
void storeClock(bool value)           { storeSettingBit(3, value); }
bool getClockSetting()                { return getSettingBit(3); }
void storeWriteProtect(bool value)    { storeSettingBit(4, value); }
bool getWriteProtectSetting()         { return getSettingBit(4); }

void storeRAMWritten(int sample, bool written) {
    // Each sample has a bit in the first 8 bytes of EEPROM
    if (sample < 0 || sample >= 64) return; // Ensure sample is within range
    uint8_t byteIndex = sample / 8;
    uint8_t bitIndex = sample % 8;
    uint8_t b = EEPROM.read(byteIndex);
    if (written) {
        b |= (1 << bitIndex); // Set the bit
    } else {
        b &= ~(1 << bitIndex); // Clear the bit
    }
    EEPROM.update(byteIndex, b);
}
bool getRAMWrittenSetting(int sample) {
    // Retrieve the RAM Written status for a specific sample from EEPROM
    if (sample < 0 || sample >= 64) return false; // Ensure sample is within range
    uint8_t byteIndex = sample / 8;
    uint8_t bitIndex = sample % 8;
    uint8_t b = EEPROM.read(byteIndex);
    return (b & (1 << bitIndex)) != 0; // Return true if the bit is set
}
void storeMIDIInChannel(int channel) {
    if (channel < 0 || channel > 15) return; // Ensure channel is within range
    EEPROM.update(9, channel);
}
int getMIDIInChannelSetting() {
    return EEPROM.read(9) & 0x0F; // Return the MIDI IN Channel (0-15)
}
void storeMIDIOutChannel(int channel) {
    if (channel < 0 || channel > 15) return; // Ensure channel is within range
    EEPROM.update(10, channel);
}
int getMIDIOutChannelSetting() {
    return EEPROM.read(10) & 0x0F; // Return the MIDI OUT Channel (0-15)
}
