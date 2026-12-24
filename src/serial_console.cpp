#include "serial_console.hpp"
#include "smc.hpp"
#include "hal.hpp"

#include <cstring>

namespace SMC {
namespace SerialConsole {

constexpr size_t line_size = 16;  // Longer lines are cut off and refused
static char      line[line_size];
static size_t    length = 0;

// The Xbox has power: still true while it shuts down
static bool xboxOn() {
  return SMI::flags.system_running || hal::get_power_ok();
}

static int hexDigit(const char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

// Seconds after "led RG ": 1 to external_seconds_max, -1 if it isn't
static int holdSeconds(const char* text) {
  int seconds = 0;
  for (const char* at = text; *at != '\0'; at++) {
    if (*at < '0' || *at > '9') {
      return -1;
    }
    seconds = seconds * 10 + (*at - '0');
    if (seconds > Led::external_seconds_max) {
      return -1;
    }
  }
  return seconds > 0 ? seconds : -1;
}

// "led auto" or "led <red><green> [seconds]": one hex digit of blink phases per colour.
// Replies to the commands a device waits on use debug::line, so the log level
// can't hide them.
static void ledCommand(const char* arg) {
  if (strcmp(arg, "auto") == 0) {
    Led::clearExternal();
    debug::line("SERIAL: LED auto");
    return;
  }
  const size_t size = strlen(arg);
  const int    red = size >= 2 ? hexDigit(arg[0]) : -1;
  const int    green = size >= 2 ? hexDigit(arg[1]) : -1;
  int          seconds = Led::external_seconds_default;
  if (size > 2) {
    seconds = arg[2] == ' ' ? holdSeconds(arg + 3) : -1;
  }
  if (red < 0 || green < 0 || seconds < 0) {
    debug::line("SERIAL: Use led <red><green> (hex) [seconds] or led auto");
    return;
  }
  Led::setExternal(static_cast<uint8_t>(red), static_cast<uint8_t>(green), static_cast<uint16_t>(seconds));
  debug::line("SERIAL: LED %X%X", static_cast<unsigned>(red), static_cast<unsigned>(green));
}

static void command(const char* text) {
  if (strcmp(text, "power") == 0) {
    if (FrontPanelSW::pressPower()) {
      debug::print(debug::Level::Info, "SERIAL: Power button");
    } else {
      debug::print(debug::Level::Info, "SERIAL: Power button ignored, the eject button is held");
    }
  } else if (strcmp(text, "eject") == 0) {
    if (FrontPanelSW::pressEject()) {
      debug::print(debug::Level::Info, "SERIAL: Eject button");
    } else {
      debug::print(debug::Level::Info, "SERIAL: Eject button ignored, the power button is held");
    }
  } else if (strcmp(text, "poweron") == 0) {
    // Checked here, so a device waking the Xbox can't switch a running one off
    if (xboxOn()) {
      debug::line("SERIAL: Already on");
    } else if (FrontPanelSW::pressPower()) {
      debug::line("SERIAL: Power on");
    } else {
      debug::line("SERIAL: Power button ignored, the eject button is held");
    }
  } else if (strcmp(text, "poweroff") == 0) {
    // The same the other way round: it can't switch a stopped one on
    if (!xboxOn()) {
      debug::line("SERIAL: Already off");
    } else if (FrontPanelSW::pressPower()) {
      debug::line("SERIAL: Power off");
    } else {
      debug::line("SERIAL: Power button ignored, the eject button is held");
    }
  } else if (strcmp(text, "status") == 0) {
    debug::line("SERIAL: Status %s led %s", xboxOn() ? "on" : "off", Led::externalActive() ? "external" : "auto");
  } else if (strncmp(text, "led ", 4) == 0) {
    ledCommand(text + 4);
  } else if (strcmp(text, "help") == 0) {
    debug::print(debug::Level::Info, "SERIAL: Commands: power (power button), eject (eject button)");
    debug::print(debug::Level::Info, "SERIAL: poweron, poweroff, status, led <red><green> [s], led auto");
  } else {
    debug::print(debug::Level::Info, "SERIAL: Unknown command '%s', try help", text);
  }
}

void service() {
  // A few characters per tick at most: the UART is slow, this never waits
  for (int count = 0; count < 32; count++) {
    const int c = hal::serial_read();
    if (c < 0) {
      return;
    }
    if (c == '\r' || c == '\n') {
      if (length == line_size) {
        debug::print(debug::Level::Info, "SERIAL: Line too long, ignored");
      } else if (length > 0) {
        line[length] = '\0';
        command(line);
      }
      length = 0;
    } else if (length < line_size - 1) {
      line[length++] = static_cast<char>(c);
    } else {
      length = line_size;  // Too long: refused at the end of the line
    }
  }
}

}  // namespace SerialConsole
}  // namespace SMC
