# The menus

What the panel of a Sentinel Kinetic High Flow 408449 (V143/06) showed on 26 and 27 December 2026, next to Vent-Axia's installation manual 439817. Values are from our unit, except where it says default.

## Home screen

| Top line | When |
|---|---|
| `Normal Airflow`, `Low Airflow`, `Boost Airflow` | The running mode, with the airflow below it. Boost adds the minutes left, for example `60%       30m` |
| `Purge` | Boost button held for about 5 seconds: full speed for 120 minutes |
| `Summer Bypass On` | Alternates with the mode every 3 seconds while the bypass is open *(manual)* |
| `Check Filter` | The unit's own filter reminder *(manual)* |

**Boost button:** one press 30 minutes, two 60 minutes, three continuous, four back to Normal *(manual)*. On our unit, a press some seconds after the last one goes straight back to Normal.

## User menu

Down from the home screen, Up to go back. It closes by itself after 2 minutes. The fans are not affected.

| Screen | Choices | Notes |
|---|---|---|
| `Set Clock` | Day, hour, minutes | Set moves from one to the next, and the last Set saves. No summer time |
| `Summer Bypass` | Off, Normal, Evening Purge, Night-time Purge | In this order, without wrapping round. **Both purge modes run at boost** *(manual)* |
| `Indoor Temp` | 16 to 40 C, default 25 | Room temperature above which the bypass may open |
| `Outdoor Temp` | 5 to 20 C, default 14 | Lowest outside temperature for the bypass. **A sub-screen: confirming Indoor Temp always opens it, already blinking.** Down does not reach it |

A blinking value is open for changing: Up and Down then change it. That is why the code never presses Up or Down while anything blinks, unless it is changing that value on purpose.

## Commissioning menu

Down, Up and Set held together for about 5 seconds. To leave, go back to `Boost Supply` and hold Up for about 5 seconds. The fans run at the speed shown on the first screens.

| # | Screen | Our unit | Range or choices | Difference from the manual |
|---|---|---|---|---|
| 1, 2 | `Boost Supply`, `Boost Extract` | 60%, 60% | Not below Normal | |
| 3, 4 | `Normal Supply`, `Normal Extract` | 40%, 35% | Between Low and Boost | |
| 5, 6 | `Low Supply`, `Low Extract` | set to taste | 1% up to Normal | |
| 7, 8 | `Ckr Hood Supply`, `Ckr Hood Extract` | 30%, 100% | | |
| 9 | `Comfort Mode` | Off | On, Off | Not in the manual's overview |
| 10 | `Boost Overrun` | 15 m | 0 to 25 m | |
| 11 | `Boost Delay` | 00 m | 0 to 10 m | |
| 12 | `Boost On    Off` | Mon1 00:00 00:00 | Three periods a day | Equal times mean not used |
| 13 | `Normal On    Off` | Mon 07:00 23:00 | One period a day; Low outside it | |
| 14 | `Set Service No` | blank | 16 digits | |
| 15 | `Humidity Sensor` | 70 % | Off, or a trigger point | |
| 16 | `RH RR Overrun` | Off | | **Not in the manual** |
| 17, 18 | `Proportional   1`, `Proportional   2` | Humidity, CO2 | Also Temperature; sub-screens for the limits | |
| 19 | `SW4 Momentary` | 25 m | Off, 15 to 30 m | |
| 20 | `SW5 Flow` | Boost Airflow | Boost or Low | Not in the manual's overview |
| 21 | `Boost Button` | On | On, Off | |
| 22 | `Summer Bypass` | Fitted | Fitted, Not Fitted | Same name as the user screen |
| 23 | `Anti Frost` | Airflow Mode | Airflow or Bypass Mode | |
| 24 | `Preheater` | Off | On, Off | |
| 25 | `Dryout` | Off | **On runs the fans flat out for a week** | |
| 26 | `Running Time` | hours | Read only | |
| 27 | `Filter Service` | Rural | Urban 6, Suburban 12, Rural 18 months | |
| 28 | `BMS Mode` | Off | Off is right for a wired remote | With Off, no separate BMS screen |
| 29 | `Security PIN?` | blank | Four digits | |
| 30 | `Restore Defaults` | No | **Yes resets every setting** | |

**The menu does not open** while the unit shows Antifrost Active, Room Too Cold or a fault code *(manual)*.

This component only visits screens 1 to 7 and the user menu. It opens only Low Supply, Low Extract, Summer Bypass and Indoor Temp for changing, and closes Outdoor Temp unchanged.

**Not looked at on our unit:** Outdoor Temp's own range, the limit screens under Proportional 1 and 2, the schedules of the days after Monday, Purge, and the notices marked *(manual)*.
