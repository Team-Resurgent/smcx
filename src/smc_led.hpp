#ifndef SMC_LED_HPP
#define SMC_LED_HPP

#include <cstdint>

namespace SMC {
namespace Led {

enum class led_state {
  initial,
  overheat,
  manual_control,
  quick_green_blink,
  solid_green,
  off,
  tick_update,
  set_gpios,
  resetPhaseCounter,
  quick_green_orange,
  boot_failure,
  external_control
};

// LED flags
struct flags_struct {
  bool led_override;  // SMBus 0x07: show the SMBus 0x08 pattern
};
extern flags_struct flags;

void init();
void update();
void resetPhaseCounter();
// LEDs off until the next pattern is picked
void clearPhases();
// Phases shown while LEDs are under manual control (SMBus 0x08, boot error codes)
void    setGreenPhases(const uint8_t);
void    setRedPhases(const uint8_t);
uint8_t getGreenPhases();
uint8_t getRedPhases();
void    setManualControl(const bool);
void    setOverheat(const bool);
void    setAvMissing(const bool);
void    setPowerOff(const bool);
// The LEDs are still fading out after power down started
bool isFadingOut();

// Fade in at power up and out at power down (saved setting, SMC_LED_FADE by
// default). Off: they switch at once, like the PIC. Not reset by init().
bool fadeEnabled();
void setFade(bool on);

// The front panel LEDs lit right now (blinking patterns change it each phase)
bool redLit();
bool greenLit();
void setQuickGreenBlink(const bool);
// A pattern asked for by a device beside the SMC: the UART's led command or
// SMBus 0x3C/0x3D.
// It lasts the seconds asked for unless sent again, then the normal patterns return.
// Shown only while the Xbox is on; boot failure, overheat and a missing AV
// cable win over it, the dashboard's SMBus override (0x07) doesn't.
constexpr uint16_t external_seconds_default = 10;
constexpr uint16_t external_seconds_max = 255;  // As a byte on SMBus 0x3D
void               setExternal(uint8_t red, uint8_t green, uint16_t seconds = external_seconds_default);
void               clearExternal();
bool               externalActive();
// Boot failure (FRAG) error code, shown above every other pattern
void setBootFailure(const bool);
void setBootFailurePattern(const uint8_t red, const uint8_t green);
void printState();

}  // namespace Led
}  // namespace SMC

#endif  // SMC_LED_HPP
