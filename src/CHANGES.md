# SK Extender - revision notes

Built and linked for the ATmega128 with avr-gcc 7.3 + the MegaCore Arduino core. It compiles with **zero warnings**
under `-Wall -Wextra` (the original needed `-fpermissive` and gave 4 errors without it). It has **not** been run on
your hardware - see "Please check on the real keyboard" at the bottom.

| | Original | Now |
|---|---|---|
| RAM (4096 bytes available) | 3961 bytes (96.7 %) | **1185 bytes (28.9 %)** |
| Flash | 20968 bytes | 19574 bytes |

The original left only ~135 bytes for the stack. Almost all of the saving is `F("...")` on the serial strings plus the
removed tables. That is a big safety margin gained.

## JTAG
* `midiControl.cpp` `setupPortF()`: the two JTD writes now compile to two back-to-back `out` instructions
  (checked in the disassembly). Before, each was a separate read-modify-write.
* **Do the fuse as well** (software can't do this): un-programme **JTAGEN** (high fuse byte, bit 6 -> 1). With the factory
  high fuse `0x99` that gives `0xD9`. Read your fuses first and only change that one bit. Leave SPIEN alone.
  Then JTAG is off from the first instruction after reset, not just once `setupPortF()` runs.

## MIDI IN parser (`midiControl.cpp`, `checkMIDI()`)
* Non-blocking state machine - never waits for a byte, so a half-sent message or noisy cable can't freeze key scanning.
* Supports running status; ignores real-time bytes (clock, active sensing) without losing the message in progress;
  ignores SysEx and stray data bytes. Note On with velocity 0 = Note Off. Notes outside the 32-key range are ignored.
* The MIDI IN menu now works: until you pick a channel in the menu every channel is accepted (as before);
  after you pick one only that channel is used.

## Bug fixes
| File | What was wrong -> what it does now |
|---|---|
| `ram.cpp` `setRAMWritten` | Index was `currentRAMAddress*bank` - could write past the end of the 64-entry array in banks 2-4 and marked the wrong sample. Now `currentRAMAddress`, bounds-checked. |
| `segmentDisplay.cpp` encoder | Turning down onto 0 jumped to the top (`<= 0`). All values, including 0 / "off" / sample 1, are reachable now. Wraps correctly for fast spins too. |
| `segmentDisplay.cpp` menu | Turning counter-clockwise moved FORWARD through the menu. Now direction-aware (both main and sub menu). |
| `segmentDisplay.cpp` | Leaving a value without confirming (medium/long press, or a MIDI/button change) left the unconfirmed number on the display looking confirmed. It now reverts to the real value. |
| `segmentDisplay.cpp` `checkFlashState` | `int now = millis()` overflowed every 32 s (glitchy flashing). Now `unsigned long`. |
| `debug.cpp` | Same `int`/`micros()` bug. Scale player rewritten (it compared the wrong variable, 1 ms per note); it now plays notes 0-31 at 0.5 s each and stops. Empty line from a CR+LF terminal no longer prints "Unknown command". |
| `midiControl.cpp` `handlePC` | `ONE_KEY_PLAY_L/R` and `HARMONIC_SYNTH` / `HARMONIC_SYNTH_TIMBRE` were swapped compared with `readMatrix`; now consistent. MEMORY_PLAY / RESET / NORMAL / CHORD / ONE_KEY now SK1-only (they were pressing Piano / Vibes / 16Beat / Samba on SK5/8); POWER_OFF SK5/8-only; DEMO uses the SK5/8 button (select 9, data 2) on those models. |
| `midiControl.cpp` `readMatrix` | SK8 select 2 / data 3 sent Flute (copy of SK5) - now Clarinet, matching `handlePC`. `MODE_OBLIGATO` now only on SK5/8. |
| `midiControl.cpp` CC | Envelope CC value 5 wrapped round to envelope 1 - now clamped to 4. Bank CC gave 0-3 but `setBank` wants 1-4 (bank 0 was rejected, bank 4 unreachable). Sample CC now scales by bank mode, and no longer resets you to bank 1 every time. Envelope / Octave CC now update the display. |
| `midiControl.cpp` | Values received from MIDI are no longer echoed straight back out as CCs. |
| `midiControl.cpp` | Debug print had `println(note); print(" ")` (space after the newline) - fixed. |
| `segmentDisplay.cpp` | MIDI IN / MIDI OUT menus only printed text. They now set the channels. |
| `envelope.cpp` | Starts DISABLED (it used to start enabled for ~300 ms). `getEnvelope()` now uses the same 0-4 numbering as `setEnvelope()`. Out-of-range values clamp instead of wrapping. |
| `octave.cpp` | `setOctave` clamps to 0-5 (output bits verified identical to the old `abs()` maths for 0-5). `octave.h` promised `getOctave()` but it didn't exist - added. `setupOctave()` is now called before the pins are driven. |
| `settings.cpp` / `.h` | Header declared `getRAMWrittenSetting` but the function was called `getRAMWritten` (defined in the wrong file); include guard `EEPROM_H` renamed `SETTINGS_H`; variable called `byte` renamed. Duplicate bit code merged into 2 helpers. A brand-new chip (EEPROM all 0xFF) now gets sensible defaults, using a signature byte at EEPROM address 11. If your EEPROM already has data it is left alone. |
| `segmentDisplay.cpp` | `#include "MenuItem.h"` didn't match the file `menuItem.h` (fails on Linux/macOS). |

## Cleaned up (no behaviour change)
* **Serial strings**: every `Serial.print("...")` is now `Serial.print(F("..."))` (stored in flash, not RAM).
* **config.h** (new): `DEBUG_VERBOSE` (default 0) compiles out the "Set X to Y" status prints in the time-critical paths
  (ram, menu, envelope). Serial prints can stall the sketch for milliseconds when the 64-byte TX buffer fills, and while
  stalled you miss select-line scans. Set it to 1 while debugging. The debug console and the `button`/`select`/`midi`
  debug flags still work as before.
* **Removed**: `values.cpp/.h` (nothing used it), the diagnostic code at the bottom of `main.cpp`, unused SPI/Wire includes,
  unused variables (`encoderStep`, `encoderMoved`, `menuFlash`, `valueFlash`, `menuValue`, `noteOnOff`,
  `polyphonyPriority`, `sampleIsActive`...), 14 function declarations that had no function, the duplicate `autoPowerOff()`.
* **Tables replaced by sums** (identical results, ~190 bytes less RAM): note lookup tables -> `noteSelectLine()`, `noteDataLine()`, `noteToMidi()`.
* **Types**: `uint8_t`/`int8_t` for small values, `const` for constants, `static` for file-private variables,
  `unsigned long` for times. `MenuItem` is smaller. `digits[]` is in flash (PROGMEM).
* **Readability**: menu numbers (0-8) and states (1-4) are now named (`MENU_SAMPLE`, `ACTIVE_MAIN_VALUE`...);
  `DISPLAY_*` defined once in `segmentDisplay.h`; `GHOST_MASK` is worked out once instead of every loop; `micros()` is only
  read when the debug log is on; three copies of the event-log code are one `logSelectEvent()`.
* **Renamed**: `setDefaultClock` -> `setOctaveBypass`, `clearRAM` -> `resetRAMAddress`, `setWriteProtect(writeEnable)` ->
  `setWriteProtect(protect)` (behaviour is identical - the old name and comment said the opposite of what it does).
  Debug commands `env1..env4` -> `env0` (off) and `env1..env4`.
* **controls.cpp**: stale pin comments fixed (the code is CLK = PE6, DT = PE7; `main.cpp` said the opposite). The button
  release is now debounced (must stay up 20 ms), so a bounce during a long press can't fire an early medium press.
* `libraries.txt`: removed the unused U8g2.

## Deliberately NOT changed (your call)
* `readMatrix` / `handlePC` are still two ~900-line `if` chains. One lookup table could drive both and would stop swaps
  like the ones fixed above from happening again - say the word and I'll build it.
* Outgoing CCs send the raw menu value (envelope 0-4, octave 0-4) while incoming CCs are scaled 0-127, so a CC looped back
  through a DAW won't land on the same step. Left alone in case your DAW mappings depend on it.
* `sampleRecordPressed(bool)` ignores its argument (long-record is not handled).
* The bank CC only stores the bank; it does not press the Casio's internal sample pad.
* No menu idle-timeout, no second cue at the long-press threshold, no persistence of the menu settings (the EEPROM
  functions exist but are still not called from the menu).

## Please check on the real keyboard
1. **Write protect polarity**: I kept the exact behaviour (PB0 high = protected, dot shown). Confirm that matches your RAM /WE.
2. **SPI.begin() was removed** - nothing used SPI, and enabling it overrides the direction of PB0-PB3 (MISO = PB3 is forced to
   input). Check sample selection still works on all models.
3. **The swapped buttons** (one-key L/R, harmonic synth/timbre, SK8 clarinet) were made to agree with `readMatrix`. Press the
   button and send the matching Program Change to confirm both directions agree.
4. SK1 only: the keep-awake feature presses "Clear" (select 2, data 3) every 100 s. Check this can't wipe a recorded sequence.
