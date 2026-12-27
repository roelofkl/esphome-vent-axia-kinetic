# ESPHome control for the Vent-Axia Sentinel Kinetic MVHR

An [ESPHome](https://esphome.io) external component that puts a **Vent-Axia Sentinel Kinetic** heat-recovery unit into Home Assistant, through the RS-232 line of its **wired remote panel**. It was written for the [Home Assistant Connect AUX-2](https://www.nabucasa.com/hardware/aux-2/), which has two RS-232 ports.

The panel keeps working. The box sits between the panel and the MVHR, passes every press on unchanged, and adds Home Assistant's own.

**You get**

- the panel's display, airflow (%) and whether data is arriving
- buttons for Boost, Up, Down and Set
- **Low Supply**, **Low Extract**, **Indoor Temp** and **Summer Bypass** as settings. The box goes through the menus like a person would: it checks the display after every press and reads the value back once saved
- what was pressed on the panel, as raw data

> **Not a Vent-Axia product, and not supported by them.** It changes the settings of your ventilation. Use it at your own risk.

## Tested on

One installation, since 27 December 2026: Sentinel Kinetic High Flow 408449 (display shows V143/06), wired remote 442899 (V06), Connect AUX-2 with ESPHome 2026.12.2. **Other units may have other menus or panel messages**, so do the listening step first. [docs/menus.md](docs/menus.md) lists every screen we saw, next to the manual.

Tested on the simulator only: changing settings while the display alternates with `Summer Bypass On` or `Check Filter`.

## Wiring

> **Low voltage only.** Everything here is at the wall panel. Do not open the MVHR for it: there is mains inside. Switch the MVHR and the AUX-2 off before touching any wire.

Panel terminals on our unit. Check yours with a meter; do not trust the colours.

| Pin | Colour | Signal | Idle voltage to pin 4 |
|---|---|---|---|
| 1 | Yellow | **+5 V supply. Never connect this** | +4.8 V |
| 2 | Green | Display data, MVHR to panel | changing, negative |
| 3 | Red | Button presses, panel to MVHR | about -6 V |
| 4 | Black | Ground | 0 V |

You need two 3.5 mm stereo leads with bare ends and a few connectors. On each lead, measure to the shield with the lead in its AUX-2 port: the wire near **0 V is receive**, the one near **-5.75 V is transmit**. Two leads can have their colours the opposite way round; ours did.

| From | To |
|---|---|
| Lead 1 (Port 1) **receive** | Pin 2, next to the wire already there |
| Lead 1 (Port 1) **transmit** | The MVHR cable's **pin 3 wire**, taken off the panel |
| Lead 2 (Port 2) **receive** | The panel's pin 3, where that wire was |
| Lead 2 (Port 2) **transmit** | Not used. Insulate the end |
| Both shields | Pin 4 |

**Never join a transmit wire to pin 3 while the panel is still on it.** The panel holds that line at about -6 V all the time, so the two would fight.

**The trade-off:** the panel's buttons only work while the box is running. The MVHR itself does not need it.

**To undo it:** both off, MVHR pin 3 wire back on the panel.

## Installation

Start from [`examples/connect-aux-2.yaml`](examples/connect-aux-2.yaml).

1. **Listen first.** Leave the MVHR's pin 3 wire on the panel, add lead 2's receive wire beside it, and leave both transmit wires insulated. Remove `forward_to`, the four buttons and the whole `vent_axia_set` block, then install.
2. Press each panel button and look at **MVHR panel last press**. The code sends `04 06 5F FB F6 <key> <checksum>`, with keys 01 Down, 02 Up, 04 Set and 08 Boost. **If your panel sends something else, stop here** and change `send_press_()` first.
3. Install the full configuration, then move the pin 3 wire.
4. Check the panel's own buttons, then press Boost from Home Assistant.
5. Press **MVHR read settings** and compare with the panel before you change anything.

## Good to know

- **Low Supply and Low Extract** are in the commissioning menu. A change takes about 25 seconds, and the fans run at each speed on the way, **including Boost**. Don't automate it for the night.
- It only starts from Normal or Low Airflow. If somebody uses the panel, it stops at once and leaves the panel to them.
- The settings are for occasional changes. Don't adjust them continuously.
- On our unit, fault code 32 flashes on the panel when buttons are held for about 5 seconds, which is how the menu is opened. It does that without this box too.
- Both purge modes of the summer bypass run the fans at boost, Night-time Purge all night.
- Outdoor Temp cannot be set from Home Assistant yet. Confirming Indoor Temp opens it, and the component closes it unchanged.
- A menu PIN is not supported.
- The unit does not follow summer time. [`examples/home-assistant-clock.yaml`](examples/home-assistant-clock.yaml) sets the clock and checks it every Sunday.

## Tests

`tests/simulated_mvhr.cpp` is a simulated MVHR with the menus, blinking and quirks seen on the real unit. It runs fixed cases and 12,000 random changes, some with a quarter of the presses lost.

```sh
cd tests && g++ -O2 -std=c++20 simulated_mvhr.cpp -o simulated_mvhr && ./simulated_mvhr
```

## Credits

- [alextrical/ESPHome-Vent-Axia-Sentinel-Kinetic](https://github.com/alextrical/ESPHome-Vent-Axia-Sentinel-Kinetic) (MIT): the display frame and button format
- [aelias-eu/vent-axia-remote](https://github.com/aelias-eu/vent-axia-remote) (MIT): the first analysis of the wired remote's protocol
- [NabuCasa/aux-2](https://github.com/NabuCasa/aux-2): the AUX-2 firmware this builds on

Written with Claude (Anthropic).

## Licence

MIT; see [LICENSE](LICENSE).
