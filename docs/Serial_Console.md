# Serial console

UART on GPIO0 (TX) and GPIO1 (RX), 115200 baud, 3.3 V. Connect TX to the other
device's RX, RX to its TX, and the grounds together. One command per line.

| Command | Does | Reply |
|---------|------|-------|
| `power` | Presses the power button | `SERIAL: Power button` |
| `eject` | Presses the eject button | `SERIAL: Eject button` |
| `poweron` | Presses the power button only if the Xbox is off | `SERIAL: Power on` or `SERIAL: Already on` |
| `poweroff` | Presses the power button only if the Xbox is on | `SERIAL: Power off` or `SERIAL: Already off` |
| `status` | Reports power and who drives the LEDs | `SERIAL: Status on\|off led auto\|external` |
| `led RG [seconds]` | Shows a pattern: one hex digit of blink phases for red, one for green | `SERIAL: LED RG` |
| `led auto` | Back to the normal patterns | `SERIAL: LED auto` |
| `help` | Lists the commands | |

The replies to `poweron`, `poweroff`, `status` and `led` are printed at every log level.
Log lines share the same UART, so look for `SERIAL: ` in a line.

`led` lasts 10 seconds, or the 1 to 255 given after the pattern: send it again
to keep it. It shows only while the Xbox
is on. A boot failure code, an overheat and a missing AV cable win over it; it
wins over the dashboard's SMBus LED override. For example `led f0` is solid
red, `led ff` solid orange, `led 0a` blinking green.
