<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- one page of engine, temperature and fuel values, with buttons for the exhaust flap and the AWD mode -->

# Petrol Dashboard

**Vehicle information > Petrol Dashboard** shows boost, rail pressure, lambda, oil pressure, temperatures, fuel and battery
on one page. By [Elektrik1](https://github.com/Elektrik1).

![The Petrol Dashboard page with sample values and its three buttons](../../docs/images/my-dash.png)

> [!IMPORTANT]
> **Petrol engines only.** Do not install it on a diesel: the scales are a petrol engine's, and there is no MHD+ for
> diesels. Tested only on an N55 (F30 335i xDrive); other petrol engines are untested.
>
> The buttons work only with tuning tools that are already flashed to the car. The values need neither tool.
>
> | Button | Needs | Steps through |
> | --- | --- | --- |
> | Exhaust flap | **MHD+** in the engine control unit | open, closed, automatic |
> | AWD mode | **xDelete Live** in the transfer case | 4WD, Sport, 2WD |
> | MultiMap | **TBD**: a placeholder that sends nothing | |

> [!WARNING]
> The AWD button also works while driving, as xDelete Live does. In 2WD only the rear wheels are driven and stability
> control may be reduced. Try both buttons with the car parked first.

## Installing

1. Connect in the Apps Manager and let it detect the control units.
2. Under **Control unit tables and buttons**, choose **MHD+ is flashed** and **xDelete Live is flashed** if your car has
   them. Both are off by default. A button that is off shows **NOT SET UP** and sends nothing.
3. For a manual car, set **Gearbox** to **Manual**. A manual gearbox reports no temperature, so charge air takes its
   place with a bar of 0 to 90 °C, red from 65 °C, and the cabin temperature moves to where charge air was.
4. Install, then restart the head unit.

To change a choice later, install the app again with the other one.

Before you uninstall the app, set the flap to automatic and the drive to 4WD. MHD+ shows that a flap setting stays
active after the engine was restarted, and without the page only MHD+ and xDelete Live can change them back.

## Buttons

A press picks the next setting; the page sends it 1.5 seconds after the last press, so two quick presses skip one. The
icons above the boost bar show the setting on its way with an arrow and then the result:

- **Drive:** what the transfer case reports. A change is sent only with the engine running and a known mode, and counts
  as done once the transfer case reports the new mode.
- **Flap:** the engine control unit reports open or closed but not who set it. **FORCED** means that the unit took the
  command of this page. A flap set with MHD+ itself shows as plain open or closed.
- **FAILED** and **ENGINE OFF** stay for six seconds. The reason is in the app's log.

The program `nbt_switch` sends one command and does not repeat it. The values pause for a few seconds meanwhile.

| Command | Control unit | Request |
| --- | --- | --- |
| Flap automatic, open, closed | engine, `12` | `2F 02 00`, `2F 02 01`, `2F 02 02` |
| 4WD, 2WD, Sport | transfer case, `19` | `31 01 F0 0A 09 C4`, `C5`, `C6` |
| Read the mode | transfer case, `19` | `22 40 0B`, byte 10 of 20: 0 4WD, 1 2WD, 2 Sport |

## Values

Boost and lambda are read in every round, the others every few seconds up to once a minute. The mark on the boost bar
that stays for two seconds is the peak.

| Value | Source |
| --- | --- |
| Boost, rail pressure, lambda and their targets, charge air, oil | engine control unit, from the detected table |
| Gearbox oil, automatic only | gearbox control unit, from the detected table |
| Oil pressure and its target, coolant target, battery voltage, exhaust flap | engine control unit, only with the table `MEVD172Y` (N55) |
| Coolant, cabin, tank, range, consumption, battery charge | iDrive's car data (CDS) |

A value the car does not have shows a dash. The page is metric only, and its fuel bar covers 60 litres.
