#include "settings.h"
/*
 * Store and retrieve settings from EEPROM
 * The first 8 bytes of EEPROM are the 64 samples, each sample has a bit to indicate if it has been written to or not.
 * The next byte (byte 8) is for the settings:
 * 0 = Auto Power Off (0=off, 1=on)
 * 1 = RAM Written (0=not written, 1=written)
 * 2 = Keyboard Through (0=off, 1=on)
 * 3 = Clock (0=internal, 1=external) -- NOTE it starts internal while turning on, then switches to stored value after
 * 4 = Write Protect (0=off, 1=on) -- NOTE WP is on for the first time you record a sample so you "wake up" the SK CPU to the fact that there is a sample then
 * BYTE 9 = MIDI IN Channel (0-15)
 * BYTE 10 = MIDI OUT Channel (0-15)
*/
void setupEEPROM() {
  // Initialize EEPROM settings here
}

void storeAutoPowerOff(bool value) {
    // Store the Auto Power Off setting in EEPROM
    // BIT 0 of byte 8 is for Auto Power Off
    uint8_t byte = EEPROM.read(8);
    byte = (byte & 0xFE) | (value & 0x01);
    EEPROM.update(8, byte);
}

bool getAutoPowerOffSetting() {
  return EEPROM.read(8) & 0x01;
}
void storeKeyboardThrough(bool value) {
    // Store the Keyboard Through setting in EEPROM
    // BIT 2 of byte 8 is for Keyboard Through
    uint8_t byte = EEPROM.read(8);
    byte = (byte & 0xFB) | ((value & 0x01) << 2);
    EEPROM.update(8, byte);
}
bool getKeyboardThroughSetting() {
  return (EEPROM.read(8) >> 2) & 0x01;
}
void storeClock(bool value) {
    // Store the Clock setting in EEPROM
    // BIT 3 of byte 8 is for Clock
    uint8_t byte = EEPROM.read(8);
    byte = (byte & 0xF7) | ((value & 0x01) << 3);
    EEPROM.update(8, byte);
}
bool getClockSetting() {
  return (EEPROM.read(8) >> 3) & 0x01;
}
void storeWriteProtect(bool value) {
    // Store the Write Protect setting in EEPROM
    // BIT 4 of byte 8 is for Write Protect
    uint8_t byte = EEPROM.read(8);
    byte = (byte & 0xEF) | ((value & 0x01) << 4);
    EEPROM.update(8, byte);
}
bool getWriteProtectSetting() {
  return (EEPROM.read(8) >> 4) & 0x01;
}

void storeRAMWritten(int sample, bool written) {
    // Store the RAM Written status for a specific sample in EEPROM
    // Each sample has a bit in the first 8 bytes of EEPROM
    if (sample < 0 || sample >= 64) return; // Ensure sample is within range
    uint8_t byteIndex = sample / 8;
    uint8_t bitIndex = sample % 8;
    uint8_t byte = EEPROM.read(byteIndex);
    if (written) {
        byte |= (1 << bitIndex); // Set the bit
    } else {
        byte &= ~(1 << bitIndex); // Clear the bit
    }
    EEPROM.update(byteIndex, byte);
}
bool getRAMWritten(int sample) {
    // Retrieve the RAM Written status for a specific sample from EEPROM
    if (sample < 0 || sample >= 64) return false; // Ensure sample is within range
    uint8_t byteIndex = sample / 8;
    uint8_t bitIndex = sample % 8;
    uint8_t byte = EEPROM.read(byteIndex);
    return (byte & (1 << bitIndex)) != 0; // Return true if the bit is set
}
void storeMIDIInChannel(int channel) {
    // Store the MIDI IN Channel in EEPROM
    // BYTE 9 is for MIDI IN Channel
    if (channel < 0 || channel > 15) return; // Ensure channel is within range
    EEPROM.update(9, channel);
}
int getMIDIInChannelSetting() {
    return EEPROM.read(9) & 0x0F; // Return the MIDI IN Channel (0-15)
}
void storeMIDIOutChannel(int channel) {
    // Store the MIDI OUT Channel in EEPROM
    // BYTE 10 is for MIDI OUT Channel
    if (channel < 0 || channel > 15) return; // Ensure channel is within range
    EEPROM.update(10, channel);
}
int getMIDIOutChannelSetting() {
    return EEPROM.read(10) & 0x0F; // Return the MIDI OUT Channel (0-15)
}