<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- switching xDrive on and off while parked, over the head unit's own car render -->

# xDrive

**Vehicle information > xDrive** switches the transfer case function in DSC on and off and shows the axles that are
driven. The car is the head unit's own x-ray render of the F10 saloon. The texts, the separator and the On and Off
buttons are iDrive's own, in its own font; the page brings only the blue light.

![The xDrive page on the head unit, all-wheel drive: the car render with the driven axles lit](../../docs/images/xdrive.png)

> [!WARNING]
> With xDrive off, only the rear wheels are driven and stability control may be reduced. Owners of similar cars
> report a stability warning in the instrument cluster and the stored DSC fault `480684` (emergency controller active
> or transfer case inactive). Nobody has shown which DSC functions stay available or what long drives with xDrive off
> do to the drivetrain. Drive accordingly, and switch xDrive on again when the road is wet or cold.

## Switching

1. Stop, select **P** and leave the engine idling. A plug-in hybrid has to show READY instead. In a car with a manual
   gearbox, set the parking brake instead of P.
2. **Off:** press **Off**. The page asks **Switch xDrive off?** and names the warning above; the knob starts on
   **Cancel**. Press **Switch off** to go on. The question closes without a change after two minutes, when the car
   moves and with Back.
   **On:** press **On**. It asks nothing.
3. **Please wait** stays until the page has read the new state. When nothing changed, a last screen gives the reason.
4. Look at the state below the buttons. It always comes from new readings of the car, never from the command.

The program `nbt_xdrive` sends the change once and never repeats it. Before that it asks the control units itself,
each question once. One failed check or missing answer means that nothing is sent:

| Check | Off | On |
| --- | --- | --- |
| Known DSC and, except in a manual car, gearbox (below) | yes | yes |
| Known transfer case | yes | not asked |
| 0 km/h, and selector in P except in a manual car | yes | yes |
| Engine between 400 and 2000 rpm, or READY in the plug-in hybrid | yes | yes |
| DSC reports the function as on (Off) or off (On) | yes | yes |
| Transfer case follows DSC and reports no emergency controller, unknown position or protection | yes | not asked |
| Every measurement at most 2 seconds old, speed read last | yes | yes |
| Less than 5 seconds since the program was started | yes | yes |

Leaving the page, closing the wait, a fault of the page, a road speed above zero or, in a manual car, a parking brake
that is released or no longer reported cancels a change that has not left yet; one that has left cannot be called back. Unless DSC refuses it, the program then waits 0.7 seconds and reads DSC
and the transfer case once. If the result is uncertain, the page shows **Change not confirmed.** until fresh readings
confirm either drive or a later switch succeeds. Look at the state before trying again.

When a control unit does not name itself, the program ends before it has sent anything, and the page starts it once
more under the same **Please wait**. **On** does without the transfer case: DSC alone takes the car back to all-wheel
drive, so a silent transfer case can leave **Change not confirmed.** but never keeps xDrive off.

The table describes the function as valid for the **current ignition cycle**, so xDrive should be on again after the
ignition was off. This has not been confirmed on a car. The state on the page tells.

The Manager reads the function before it uninstalls the app. While xDrive is off it refuses, because the page is what
switches it on again, and when the car gives no answer, for example with the ignition off, it says so. Either way the
next **Uninstall** goes ahead. From then on the page refuses **Off** until the restart that ends the removal; **On** keeps
working.

## Supported cars

The app accepts the control units for which the table describes the same function in the same way, whatever the model.
They are recognised by their software index (DID `F150`). A shared description is no proof that switching works in
every combination.

| Unit | Index | Table |
| --- | --- | --- |
| DSC | `0F1060` | DSC_01 |
| DSC | `0F1620`, `0F1860`, `0F18F0`, `0F1F30` | DSC_25, DSC_20 |
| DSC | `0F1BD0` | DSC_10 |
| DSC | `0F1970`, `0F1C50`, `0F1CE0` | DSC_I1 |
| Transfer case | `0F1480` | LMV_01 |
| Gearbox | `0F1270`, `0F14B0`, `0F14B8`, `0F1890`, `0F1F20` | GS100A, GSB231, GKEB23TU, GKEHY23, GKEG3HY |
| Plug-in hybrid | `0F1DE0`, only with gearbox `0F1F20` | EME_F18 |

Owners report switching both ways with DSC `0F1BD0`, `0F1860` and `0F1620` and gearbox `0F14B0`, `0F14B8` and
`0F1F20`: F10, F11, F15, F25, F32 and F34. The other indices rest on the table's description alone. For `0F18F0`, `0F1F30`,
`0F1970`, `0F1C50`, `0F1CE0`, `0F14B8` and `0F1F20` the table name comes from NBTxDrive's list.

Cars with a double-clutch gearbox, front-wheel based models and cars with a different transfer case show
**Not supported in this car.**

## Manual gearbox

A manual gearbox has no control unit and no P. The page takes a car for a manual only when the CDS property `engine.info`
says so: `gearboxType` 0 with 4 to 8 for `numberOfGears`. The [Sport page](../../platform/sport-page/README.md) describes
the check. Everything else counts as an automatic, so a car that says nothing still shows **No answer: gearbox.**

The property alone is not enough: the gearbox is asked as well, once per start of the head unit. Only when it stays silent
for four seconds after DSC and the transfer case have answered is the car a manual. While the transfer case is silent too,
it takes 13 seconds. Until then the page shows **Checking...** A gearbox that answers, also with a refusal, outweighs the
property.

In a manual car the parking brake takes the place of P, for **Off** and for **On**. It comes from the CDS property
`driving.parkingBrake`: 2, 8 and 32 mean set, 1, 4 and 16 released. Any other value, or none for three seconds, means
unknown. The page shows **Set the parking brake.** or **No parking brake signal.** and starts nothing. It goes on watching
the brake: once it is no longer set, the question closes with that reason and a change that has not left is cancelled at
once. Speed, engine speed, DSC and transfer case are checked as in any other car.

`nbt_xdrive` gets `manual` as its last argument and then asks the gearbox nothing. It cannot read the parking brake itself:
the known diagnostic readings of it differ from car to car.

> [!NOTE]
> No manual car has confirmed this yet. The numbers come from BMW's app interface and from other projects that read it.
> The page log has the first `engine.info` and `driving.parkingBrake` of each start, then `gearbox=` and `brake=` with
> every change, so **Save logs** after a try shows what the car reported.

## The car render

The render is image `58876` in the head unit's own `images-vehicle.db`. The page names it and iDrive shows it from
there; the app itself never bundles it, so the installed package holds only the blue light. The preview above is a frame
captured from the head unit, so it does show the render for illustration. The same render appears for every vehicle.
Software with another image under that number would show that image instead.

## Reading the display

| Text | DSC `DBE1` | Request qualifier in LMV `4002` | Light |
| --- | --- | --- | --- |
| **All-wheel drive.** | `01` | `20` carry out the request | both axles, the shafts and the transfer case |
| **Rear-wheel drive.** | `00` | `28` open the clutch quickly, `70` rear-wheel drive, `E8` | rear axle and shaft |
| **Start the engine.** | any | `E0` standby, or `60` to `62` with the engine off | none |
| **Transfer case fallback.** | any | `60` to `62` emergency controller | none |
| **State not confirmed.** | anything else, also `E0` with the engine running | | none |

In split screen the label beside the title shows **AWD** or **RWD**. If the switch program is interrupted after it
starts, **Not confirmed** stays visible across visits until the uncertainty clears.
The question, the wait and the reason are iDrive popups and look the same in both layouts.

The qualifier table `TAB_LMV_SOLLWERTQUALIFIER` does not name `E8`; an F11's transfer case reports it with the function off. The ticks follow `DBE1`.
While a change remains unconfirmed, a tick requires fresh readings from both units that agree on the drive.
The page does not use the torque on the front axle: it is often zero while all-wheel drive is on. No reading proves
that the clutch is mechanically open.

## Data path

While the page is visible, its [Sport reader](../../platform/sport-reader/README.md) reads the
[fixed channels](reader/files.cpp): the three software indices first (in a manual car the gearbox only once), then `DBE1` and `4002` in turn. It cannot write.
`DBE1` and `4002` expire after 1800 ms.
The transfer case can stay silent until the engine runs. The page then shows **Start the engine.** and keeps asking about
every eight seconds, so it has the car soon after the start. With the engine running a press names the unit that is
silent.

For a change the page ends its reader, which first waits for the answer it still expects, and then starts `nbt_xdrive
on|off <until_ms> <id>`, with `manual` at the end in a manual car. After a question without an answer the reader
keeps the tunnel for up to eight seconds; when it needs longer than nine, nothing is sent. Both take the lock that
every diagnostic reader uses. When a question got no answer, the program keeps the lock five seconds longer, as the
reader does. It leaves one line, `<id> <outcome>`, in `/fs/ram3/xdrive-outcome`, and the page starts its reader again
when the program has ended.

**Save logs** in the Manager collects the page log and the reader log. The reader log holds every question of a
change with its time and the first 32 bytes of the answer, and afterwards the torque, service and actuator state of
the transfer case. The fault memories are not read: DSC leaves that question open, and the tunnel is busy after it.
`none` in the page log means that nothing was read. No VIN is read.

## Build and check

From the repository root with the usual QNX toolchain, framework libraries and Pillow installed, run

```sh
python -B apps/xdrive/build.py
python -B apps/xdrive/panel/test_panel.py
node apps/xdrive/installer/stage.js
node tools/test/sport_package.js xdrive
npm test
```

The host suite checks the supported cars, every condition, whole changes against a pretend car, the handover of the
tunnel, the presses and the texts. The Manager's QNX suite checks installation and removal.

## References

- The diagnostic tables, exported by [ediabasx-docs-sgbd](https://github.com/emdzej/ediabasx-docs-sgbd):
  `LMV_FUNKTION` in the DSC tables, `STATUS_SOLLMOMENT` and `STATUS_KUPPLUNGSSTATUS` in LMV_01,
  `WAEHLHEBEL_ANZEIGE_STELLUNG` in the gearbox tables.
- The numbers of `engine.info` and `driving.parkingBrake`: BMW's `CDSPropertyDefinesEngine_Internal.h` and its
  neighbours, kept in [personalizeddrive](https://github.com/egflores/personalizeddrive), and the CDS notes of
  [BimmerGestalt](https://github.com/BimmerGestalt), whose AAIdrive takes 2, 8 and 32 for a set parking brake.
- [NBTxDrive](https://github.com/SFGtoha/NBTxDrive) by SFGtoha showed that the function can be switched from the head
  unit, and collected the owners' reports and logs this page relies on. The code here is written anew and contains
  none of it.
- [NBT Tool](https://github.com/mmsa-tech/nbt-tool) by MMSA TECH switches the same function on an X3 F25 from iDrive.
  Its simulated car gave the idea for the test with replies in parts.
