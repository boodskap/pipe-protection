# Pipe Protection Probe

A small solar box that you can print and build yourself. It watches the **rust protection of a buried steel pipe or tank**: the voltage between the steel and a reference electrode in the soil, also called the pipe-to-soil potential. It warns when the protection gets too weak or too strong. It sends by LoRa to a [receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

**Who it is for:** the operators of buried steel that has cathodic protection: water and irrigation mains, city gas networks, oil and fuel lines, district heating, fire water mains of factories and ports, and underground tanks. Today somebody often walks from test post to test post with a meter, a few times a year.

> [!WARNING]
> **What it must not be used for**
> - **By anyone but the operator's own trained staff.** Pipes beside power lines or railways can carry a dangerous alternating voltage, and lightning far away can travel along a pipe. **Both can kill.** Only people whom the pipe's operator has trained for it, with the operator's written permission, may touch a test point.
> - **Explosive areas.** Never fit it, its cable or its junction box in a gas valve pit, a pumping or regulator station, a tank's manhole, or anywhere else where gas or vapour could collect. The operator decides which places are free of that.
> - **Protecting people or machines.** Reports take minutes and can get lost. Never use it for an emergency stop, for finding leaks, or in place of a certified alarm.
> - **Proving that a pipe meets a standard.** It gives an early hint between surveys. It does not replace the survey of a qualified corrosion engineer: see [What the number can and cannot say](#what-the-number-can-and-cannot-say).
> - **Mains, or an electrode or rectifier that is part of the protection system.** Join it to the pipe's test point and its own reference electrode, and to nothing else.

## What it does

- **Measures from −4.5 to +4.5 V** with an input resistance of 12 MΩ, so that dry soil shifts the reading little.
- **Checks its own contact** at every look, with a test current of less than 0.1 µA. It tells a dry electrode or a broken wire from a real reading, and never shows an all-clear while it cannot measure.
- **Warns on both sides.** Too weak lets the pipe rust. Too strong can loosen its coating.
- **Filters out mains hum,** which long pipes pick up.
- **Runs on sunlight.** A small panel on top charges a 500 mAh battery inside. Nothing is joined to mains or to earth.
- **Two ways to send.** The [LoRa Receiver](https://github.com/boodskap/lora-receiver) or a LoRaWAN gateway. You can switch later without opening the case.

```mermaid
flowchart LR
  E[Reference electrode in the soil] --> J[Junction box]
  P[Test point of the pipe] --> J
  J -- cable --> A[Solar case on a pole or wall]
  A -- LoRa --> R[Receiver]
  A -. or LoRaWAN .-> G[Gateway and network server]
  R --> D[Display and web page]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

## Contents

[How it fits together](#how-it-fits-together) · [How it works](#how-it-works) · [What the number can and cannot say](#what-the-number-can-and-cannot-say) · [Choosing the electrode](#choosing-the-electrode) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Check it on the table](#check-it-on-the-table) · [Fitting it](#fitting-it) · [Setting it up](#setting-it-up) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery-life) · [Limits](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the probe on a pole beside a buried pipe: the solar case, the junction box, the reference electrode in the soil and the wire on the pipe](docs/images/cutaway.png)

![Exploded view of the pipe protection probe with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. The soil, the pipe, the electrode and the cables are not to scale: in the ground they are much further apart. They show the [circuit board](#circuit-board); a hand-wired unit has loose parts instead. Small details on the bought parts are simplified, and yours may look different.

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

## How it works

Buried steel rusts where current leaves it into the soil. Cathodic protection pushes a small current the other way, from a rectifier or from blocks of zinc or magnesium. How well that works shows in the voltage between the steel and a copper rod in copper sulphate solution, set in the soil beside it. As a rule of thumb, bare steel without protection reads around −500 to −600 mV. A common mark for protected steel is **−850 mV or more negative**.

Every 10 minutes the probe looks for about 20 seconds:

1. **It reads the voltage** 16 times in 2.5 seconds and takes the mean. A filter in front of it holds back 50 Hz hum.
2. **It turns a tiny test current round and reads again,** and then once more the first way. The middle of these readings is the pipe's voltage. The difference shows the resistance of the electrode, the soil and the wires.
3. **It judges the contact.** Up to 500 kΩ it corrects for its own load. Above that, or with a wire broken, it counts the look as failed. After three failed looks in a row it reports `sensor_fault`.

The whole unit floats: battery, panel and electronics are joined to nothing but the pipe and the electrode. That keeps it out of the protection system.

**That ends when you plug in USB.** A computer would join the pipe to the mains earth. That upsets the protection, and a fault on the pipe could reach you and the computer. **Always take both wires off in the junction box before you connect USB.**

## What the number can and cannot say

Ask the operator's corrosion engineer which limits to set, and why. The first settings are only a common starting point.

- **It measures while the protection current flows** (the "on" potential). Part of that voltage is lost in the soil and is not at the steel, so the pipe can be less protected than the number says. Surveys therefore also read just after the current is switched off. This probe cannot do that. [A comparison of five standards](https://pgjonline.com/magazine/2011/december-2011-vol-238-no-12/features/review-of-cp-criteria-in-five-standards) describes how differently they treat it.
- **Use it to see a change.** A rectifier that failed, a cut cable, a used-up anode or a new contact with other metal shows as a step. For that, the exact value matters less.
- **Too negative is bad too.** Coatings can come loose, and some strong steels turn brittle. Limits for that are usually given without the loss in the soil, so your engineer has to translate them.
- **It sees one place.** The pipe can be well protected here and rust a hundred metres on.
- **Stray current from trains or welding** makes the voltage swing within seconds. The probe sees 20 seconds out of every 10 minutes.

## Choosing the electrode

Buy a **permanent copper / copper sulphate (Cu/CuSO₄, "CSE") reference electrode made for burying**, with a tail wire long enough to reach the junction box without a joint. In India, [Caltech](https://caltechindia.com/product/cathodic-protection/reference-electrodes/permanent-reference-cells-fontana-102-cu-cuso4/) lists one, for example; ask for the price. The small hand-held kind for surveys dries out within days and is no good here.

- Other kinds, such as zinc or silver chloride, give other numbers. All limits here are for copper sulphate. If yours is another kind, let the engineer change the limits.
- Follow the maker's rules for soaking, filling round it and depth. It must stay in moist soil, close to the pipe but not touching it, and out of the sun.
- **It gets used up.** Ask the maker how many years it lasts, and compare it with a survey electrode every year.
- Copper sulphate harms eyes, skin and water life. Wear gloves and eye protection, and do not pour it into soil or drains.

If the test post already has a permanent electrode, the operator may let you use that one, but not while another instrument is joined to it.

## Parts and cost

Without the reference electrode it costs about **₹2,950**. Prices are before delivery, seen in December 2026, so check them before you order. Those marked "est." are our estimates. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves many sensors.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,300** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 1 | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| ADS1115 converter board, 16 bits (Quartz Components, Robocraze) | 1 | 149 |
| MCP6042-I/P double amplifier, DIP-8. We saw no Indian price. An MCP6002 has the same legs and is easy to find, but uses about 0.2 mA more all the time | 1 | 110 (est.) |
| P6KE33CA surge diode, **both ways (CA)** | 1 | 6 (est.) |
| Resistors 10 kΩ **1 W** (2), and small ones, 1%: 10 MΩ (5), 1 MΩ (2), 1 kΩ (3) | | 30 (est.) |
| Ceramic capacitors 100 nF (3), 1 µF (2) | | 15 (est.) |
| Screw terminal, 2 ways, 5 mm apart, such as Phoenix PT 1,5/2-5,0-H | 1 | 15 (est.) |
| **Cable and fixing** | | **250** |
| PG9 nylon cable gland with its nut, for 4 to 8 mm ([Flyrobo](https://www.flyrobo.in/pg9-waterproof-ip68-nylon-plastic-cable-gland-connector)) | 1 | 14 |
| Outdoor cable, 2 × 1 mm², round, 5 to 8 mm thick | 1 m | 40 (est.) |
| Junction box, plastic, IP65, with glands and a 2-way terminal with levers or screws | 1 | 150 (est.) |
| Two outdoor cable ties up to 7.5 mm wide, or four 4 × 40 mm pan head screws with wall plugs | | 46 (est.) |
| **Printing and assembly** | | **400 (est.)** |
| ASA filament, about 160 g; small screws as below; clear varnish for circuit boards; neutral-cure silicone, foam tape and soft foam that do not conduct, thin wire, heat-shrink | | 400 |
| **Permanent Cu/CuSO₄ electrode** | 1 | Ask for the price. It can cost more than all the rest: another kind of permanent cell was listed at ₹4,000 |

**Screws**, all stainless steel:

| Screw | Qty | For |
|---|---|---|
| **M2.5 × 14 mm** pan head | 3 | Tray to base. Do not use 10 mm here: they barely grip, and the boards could shift onto the battery |
| M2.5 × 10 mm pan head | 4 | Hood |
| M2.5 × 12 mm countersunk, with plain nuts | 4 | Sunshade to hood |
| M2.5 × 14 mm pan head | 4 | Shelf to base, from below. Longer ones can come through beside the battery |

## Printing

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and by our check none needs supports. [The 3MF file](hardware/printed_parts_plates.3mf) holds everything, with the settings below. [The STEP file](hardware/pipe_protection.step) is there for changes in CAD, and [`hardware/source`](hardware/source) has the design in text form.

| File | Copies | Walls, infill | |
|---|---|---|---|
| `shelf_mount` | 1 | **6, 50%** | Carries the case and holds the cable's gland. For an upright pole of 15 to 34 mm, or a wall. Prints upside down. Other sensors' shelves can look the same but have no hole for the gland |
| `base`, `sunshade` | 1 each | 4, 30% | The solar case, shared with other sensors. This base has an 8.5 mm cable hole, so do not take one from another sensor |
| `hood` | 1 | 4, 20% | |
| `tray` | 1 | 3, 40% | |
| `spacer_print_4` | 4 | solid | |
| `wire_sleeve` | 1 | solid | |

Use a 0.4 mm nozzle, 0.2 mm layers and ASA, which stands the sun. Do not print the shelf with fewer walls or less infill, and do not use one whose layers come apart.

## Wiring

There are two ways to build it: wire it by hand as shown here, or use the [circuit board](#circuit-board). **We suggest the circuit board.** It keeps the sensitive corner clean, and only that version was checked for its fit in the case. The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

### First cut the D0 pin

Do this **before you join the XIAO and the radio board**. By Seeed's board files, the radio board has a 10 kΩ resistor from D0 to 3V3 and a button from D0 to GND. They would spoil the reading.

1. Hold the XIAO with its USB socket at the top. D0 is the first pin on the left. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered yet, pull that pin out of it instead.
2. Solder the battery socket's lead to the BAT pads under the XIAO, because the radio board will cover them. Solder a wire to D0 on the XIAO itself.
3. Join the two boards. With no battery, no USB and nothing else on the D0 wire, measure between D0 and 3V3. **The meter must not show about 10 kΩ.** If it does, the pin still touches.

If the pin is not cut, the test current should still work, by our calculation, but the resistor drains the battery during every look, and the button could spoil a reading.

### Connections

Two points have names of their own. **MID** is half the supply, about 1.65 V. **POINT** is where the amplifier looks.

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery + and −, through the plug | XIAO BAT+ and BAT− pads |
| ADS1115 VDD, and MCP6042 leg 8 | XIAO 3V3 |
| ADS1115 GND and ADDR, and MCP6042 leg 4 | GND |
| ADS1115 SCL | XIAO D6 |
| ADS1115 SDA | XIAO D7 |
| 100 nF | Between MCP6042 legs 8 and 4, close to it |
| MCP6042 legs 1 and 2, joined | 1 kΩ, then ADS1115 A0 |
| MCP6042 legs 6 and 7, joined | **MID** |
| **MID** | 1 kΩ, then ADS1115 A1 |
| 1 µF (2) | One between A0 and GND, one between A1 and GND |
| 1 MΩ | Between 3V3 and MCP6042 leg 5 |
| 1 MΩ and 100 nF | Both between leg 5 and GND |
| Terminal **REF** | 10 kΩ 1 W, then point R |
| Terminal **PIPE** | 10 kΩ 1 W, then point P |
| P6KE33CA | Between R and P, either way round |
| P | 1 kΩ, then **MID** |
| R | Two 10 MΩ in a row, then **POINT** |
| **POINT** | MCP6042 leg 3 |
| 10 MΩ and 100 nF | Both between **POINT** and **MID** |
| D0, on the XIAO itself | Two 10 MΩ in a row, then R |

> [!CAUTION]
> **Never leave out the two 10 kΩ 1 W resistors.** They are the only thing that limits the current when a surge comes along the pipe. And never let battery +, 3V3 or 5V touch REF or PIPE.

**The megohm corner must stay clean and dry.** Fingerprints or damp across it can shift the reading by tens of millivolts. Do not touch those parts after soldering. Wash the flux off with isopropyl alcohol, let it dry for a day, and coat R, POINT and all the 10 MΩ resistors with clear varnish for circuit boards, on both sides.

The radio board uses D1 to D5 and D8 to D10, so leave those free.

## Circuit board

The pictures of the board are [further up, beside the other pictures of the product](#how-it-fits-together).

The board replaces the wiring above. The radio boards are the same bought ones, and the program does not change. The pictures of the radio boards are simplified.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it. This is version 0.1.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/pipe_protection_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What is different from the hand wiring**

- The converter is on the board as a chip (U4) and not as a module.
- There is no ground copper round the megohm resistors, so that a damp board leaks less.
- The D0 pin does not have to be cut, because D0 is not joined to the LoRa board here.
- A transistor (AO3401A) is meant to keep a reversed battery away from the XIAO. Still check the polarity with a meter.
- The surge diode is an SMAJ33CA (D3), and the two 10 kΩ 1 W resistors are flat ones of size 2512. Take a kind made for pulses.
- The battery, panel and heat switch have plugs of their own size or number of pins.

**Files**, all in [`hardware/pcb`](hardware/pcb):

| File | For |
|---|---|
| `pipe_protection.kicad_pro`, `.kicad_sch`, `.kicad_pcb` | Editing in KiCad 9 |
| [`fabrication/pipe_protection_gerbers.zip`](hardware/pcb/fabrication/pipe_protection_gerbers.zip) | The board maker |
| [`pipe_protection_parts_list.csv`](hardware/pcb/fabrication/pipe_protection_parts_list.csv), [`pipe_protection_placement.csv`](hardware/pcb/fabrication/pipe_protection_placement.csv) | Assembly. Whoever orders fills in the shop's part numbers and looks at each part's direction in the maker's preview |
| [`pipe_protection_schematic.pdf`](hardware/pcb/fabrication/pipe_protection_schematic.pdf), [`pipe_protection_assembly_drawing.pdf`](hardware/pcb/fabrication/pipe_protection_assembly_drawing.pdf) | Reviewing and building |
| `pipe_protection.step` | The board in 3D |
| `board.py`, `fit.json` | How the board was made and checked against the case |

**To order:** 2 layers, 1.6 mm thick, lead-free finish. The maker can fit the small parts. The plugs and the two radio boards are soldered by hand.

**Plugs:**

| Plug | Type | For |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | The battery. Its + and − are printed beside it |
| J2 SOLAR | JST XH, 2 pins | The panel |
| J3 HEAT SW | JST XH, 3 pins | The heat switch, on the two outer pins |
| J4 PROBE | Screw terminal, 2 ways | **PIPE** and **REF**, as printed |

**Putting it together**

1. Solder the small parts, or have the board maker do it, then the sockets and the terminal. Wash off the flux and let the board dry.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, solder the 14 pins and then the two wires, and cut them to 2 mm or less.
3. Solder two 1 × 7 pin rows for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Coat the megohm resistors R4 to R8 with the parts round them (C3, R2, R3, D3) with clear varnish. Keep it out of the plugs and off the terminal. Let it dry.
6. With nothing in the terminal, power it by USB first, without the battery, and load the program. Then unplug the USB, check the battery's polarity with a meter, and plug the battery in.

**In the case:** use no screws for the board, because the battery is right below. The tray's cable tie slots cannot hold it either: use tape and a foam pad.

1. **Cut every pin under the board to 2 mm or less, and the two of the screw terminal too.** Uncut, its pins can be longer and press on the tray. Put insulating tape over the heads of the tray's three steel screws. Two of them lie right under the board, and a long pin that touches one could cause a short.
2. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. The wires come up through the opening in the corner that the board leaves free.
3. Stick a pad of soft foam that does not conduct, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board. It goes between the two rows of pin tips, at the end away from the button. In our 3D model the gap from there to the hood's roof is 5.7 mm. Measure yours, and take foam that is 1 to 1.5 mm thicker than your gap.
4. Close the hood. It should touch the pad lightly and so keep the board down. If you have to press the hood to close it, the pad is too thick.

In [Assembly](#assembly), leave out step 1.

**Not confirmed from a maker's drawing:** the height of the LoRa board's sockets (we took 8.5 mm), the thickness of both radio boards (1.2 mm), and the size of the screw terminal if yours is another make. Compare them with your parts before you order.

## Loading the firmware

**Take both wires off in the junction box first.** The program loads from the Arduino IDE over USB-C. **On a hand-wired unit, cut the [D0 pin](#first-cut-the-d0-pin) before you join the boards. Always fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/pipe_protection`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

A green light on the XIAO blinks once when it starts. Five red blinks mean that the radio was not found.

## Assembly

On a hand-wired unit, first [cut the D0 pin](#first-cut-the-d0-pin). Load the firmware. **Do all of this on a table.** Finish all soldering before the battery goes into the case. If the battery's plug is the wrong way round for yours, change it **one wire at a time**, so that the two bare ends can never touch.

1. **Hand wiring only:** solder the converter and amplifier part on a small piece of board, wash it, dry it and varnish the megohm corner. Then join it to the XIAO.
2. Put the gland through the shelf from below, with its nut in the pocket on top, and tighten it. Screw the shelf to the base from below with four **M2.5 × 14 mm** screws, snug and no further.
3. Take the outer jacket off the last 120 mm of the 1 m cable. Push it up through the gland until the jacket ends just above the nut, and lead **only the two thin wires** through the base and up through the tray's corner opening. Tighten the gland's cap, and pull on the cable by hand: it must not slip.
4. Tape the battery to the base with the heat switch touching it. Screw the tray over them with **three M2.5 × 14 mm** screws. No wire may be pinched, or lie across the battery.
5. Join the wires to **REF** and **PIPE**, and write down which colour goes where. Put a ferrule on each wire, or twist it tight.
6. Lay the circuit board on the tray [as described above](#circuit-board). For a hand-wired unit, lay the boards side by side on 2.5 mm foam tape that does not conduct, and hold them with pads of soft foam under the hood's roof. If they do not fit without pressing, use the circuit board. Do not put cable ties round the tray.
7. Stick the LoRa antenna flat inside the hood's long wall.
8. Screw the sunshade to the hood through the four spacers with the M2.5 × 12 mm screws and nuts. Bond in the panel, and seal its edge, the wire sleeve, the screws and the cable's hole in the base with neutral-cure silicone. Let it dry for a day.
9. Put the free ends of the cable into the junction box's terminal, and label them **PIPE** and **REF**.
10. Check the battery's + and − with a meter, plug it in, and close the hood with four M2.5 × 10 mm screws.

## Check it on the table

Do this before it goes outside. [Set up](#setting-it-up) the receiver first. Set `period_s` to 60 for the test, and back afterwards.

1. **Zero.** Join PIPE and REF with a piece of wire. The reading should be within about ±15 mV of zero. Set `offset` to the reading with its sign turned round: for +6 mV set −6.
2. **A known voltage.** Join a 1.5 V battery cell: its **+ to REF and its − to PIPE**. The reading should be **negative**, and within about 1% of what a good meter shows on the cell. If it is positive, the wires are swapped.
3. **A poor contact.** Put a 100 kΩ resistor in the REF wire. The reading should stay within 1 or 2%. With 1 MΩ there should be no reading.
4. **A broken wire.** Take REF off. After three failed looks `sensor_fault` should be yes, and `pipe_potential_mv` should be gone. That takes a few minutes with `period_s` at 60, and about half an hour in normal use.
5. **A warning.** Join PIPE and REF again. After the delay of 30 minutes, `alarm` should be yes, because 0 mV is no protection.

If one of these fails, stop and find the reason. Do not take the unit to a pipe.

## Fitting it

> [!CAUTION]
> **For the operator's trained staff only, with a written permit and at least two people.** Nobody touches the pipe, the test post or the cable during a thunderstorm or while one is near.

**Before the visit,** the operator confirms that the place is free of explosive gas, that no cables or pipes are in the way of digging, and that nobody will work on the rectifier or the power line meanwhile.

1. **Measure first for alternating voltage,** between the test point and the soil, with a meter and leads rated for it. **At 15 V AC or more, stop:** above about that mark pipelines are commonly treated as a shock hazard ([slides of a pipeline safety seminar](https://kcc.ks.gov/images/PDFs/pipeline/2015-seminar/ac_corrosion_andi-mitigation.pdf); the standard behind it is NACE SP0177). The operator has to deal with it before anybody goes on. Below that, still treat the pipe as live.
2. Measure the DC voltage between the pipe and a survey electrode, with a meter of at least 10 MΩ. Write it down.
3. Bury the electrode by its maker's rules. Digging near the pipe is the operator's work. Water it, and let it settle for a day or more.
4. Strap the shelf to an upright pole of 15 to 34 mm with two outdoor cable ties, or put four 4 mm **pan head** screws with wall plugs into a wall. Countersunk heads can split the print. Choose a place where the sun reaches the panel, out of the reach of cattle, vehicles and passers-by, and where it cannot fall on somebody. Do not use a pole that carries a power line, or one that belongs to somebody else.
5. Fix the junction box below it. Let the cables hang in a loop below their glands, so that rain drips off. Keep the whole run short, a few metres at most.
6. **Join the electrode's wire to REF first, and then the pipe's test point to PIPE.** Use the test wire that the operator has already fixed to the pipe. **Never weld, drill, file or clamp anything onto the pipe for this,** and never undo a wire that is part of the protection.
7. Cover all bare metal. Lock the junction box, so that nobody can touch the pipe's wire. **Never open the case while the pipe is joined:** everything inside, the battery and the solar panel's wires too, is then at the pipe's voltage.
8. **Compare** `pipe_potential_mv` with your meter, with the survey electrode held in moist soil close to the buried one. Remember that the two electrodes can differ by some millivolts. Look for the reason if it is more than about 20 mV.
9. Check that the pipe's voltage is the same as in step 2.

**To take it off,** measure for alternating voltage again as in step 1. Undo PIPE first, then REF, and cover the ends.

**Twice a year,** compare again, water the electrode if the soil is dry, and look at the ties or screws, the glands and the print. Replace a shelf that has cracked, bent or turned chalky.

## Setting it up

1. Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) with its **current firmware**: versions from before 26 December 2026 do not know this product. The probe gets its own card on the receiver's web page.
2. Open the card's settings, give it a name, and set these. **The operator's corrosion engineer decides the two limits.**

| Setting | At first | What it does |
|---|---|---|
| `protected_mv` | −850 | Warn when the pipe is less negative than this |
| `overprotected_mv` | 0 | Warn when it is more negative than this. **0 means that there is no such warning** |
| `alarm_delay_min` | 30 | How many minutes it has to stay outside |
| `offset` | 0 | Millivolts added to the reading. See [Check it on the table](#check-it-on-the-table) |
| `period_s` | 3600 | Seconds between reports. Warnings come sooner |

A warning ends when the voltage is back inside by 10 mV.

It reports:

| Name | Meaning |
|---|---|
| `pipe_potential_mv` | The pipe's voltage against the electrode, in millivolts. A protected pipe is negative |
| `alarm` | The protection has been too weak or too strong. Left out during a fault |
| `sensor_fault` | It cannot measure: a broken wire, a dry electrode (more than 500 kΩ), a voltage beyond ±4.5 V, or a broken converter. The value is then left out |
| `battery_mv`, `charging`, `battery_low` | Its battery |

**What a reading can mean**

| Reading | Look at |
|---|---|
| About 0 mV | The two wires touch each other |
| Positive, a few hundred mV | The wires are swapped |
| A jump towards −500 mV | Rectifier off, a cut cable, or a contact with other metal |
| Slowly less negative over months | Used-up anodes, damaged coating, or an electrode at the end of its life |
| `sensor_fault` in the dry season | A dry electrode. Water it |

### Settings over USB

**First take both wires off in the junction box.** That too is work for the operator's trained staff, so it is easier to change settings from the receiver's page. Then connect the probe by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set protected_mv -900`. Close the Serial Monitor and the probe starts again with them. After 15 minutes it starts again by itself. Settings that were answered with OK are kept.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the sensor by USB as [above](#settings-over-usb) and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. To pass readings on to Boodskap, follow the LoRaWAN steps in your Boodskap Space.

A sensor that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

Settings can be changed with a downlink on port 1. The sensor takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"period_minutes": 30}` | `00 01 90 1C` | Minutes between reports, 1 to 720 |
| `{"protected_mv": -900}` | `00 5B 87 0E` | Warn above −900 mV |
| `{"overprotected_mv": -1200}` | `00 5C DF 12` | Warn below −1200 mV |
| `{"alarm_delay_min": 60}` | `00 1A 78` | But only after 60 minutes |
| `{"offset": -6}` | `00 05 0B` | Take 6 mV off the reading |
| `{"link": "receiver"}` | `02` | Go back to the receiver |

The probe keeps within 30 seconds of sending a day, which is The Things Network's fair use limit. On a slow link it therefore reports less often than you asked.

## Battery life

**These are estimates. Nothing has been measured.** For a 500 mAh cell **without any sun**, with a report every hour to the receiver and the [D0 pin cut](#first-cut-the-d0-pin), we expect the probe to use 4 to 6 mAh a day and to last about **2 to 3 months**.

In direct sun the panel should refill a day's use within an hour or so. In deep shade it may not keep up, so look at `battery_mv` in the first weeks. LoRaWAN over a long distance uses more.

Below 3.55 V it reports only once an hour, but still sends warnings. Below 3.3 V it no longer measures, **sends nothing and gives no warnings** until the sun has charged it. So look into it when the receiver has not heard from it for a while. To charge by USB, take both wires off in the junction box, take the unit to a dry place and take the hood off. The heat switch stops charging by the sun above 40 °C, but not charging by USB.

If the program hangs, a watchdog in the chip restarts it within 15 minutes.

## Limits and cautions

- **Not a safety device,** not for explosive areas, and only for the operator's trained staff: see [the top of this page](#pipe-protection-probe).
- **Take the wires off before you connect USB.** See [How it works](#how-it-works).
- **It does not see alternating voltage.** The filter removes it. A normal reading says nothing about whether the pipe is safe to touch.
- **Lightning and power line faults.** The surge parts are meant for static and distant lightning only. A strike nearby, or a fault on a power line beside the pipe, can destroy the unit and put a deadly voltage on its wires. Do not fit it where the operator expects that.
- **No answer is not good news.** An empty battery, a broken radio or a stolen unit all look the same: silence. Let the receiver or Boodskap warn you when no report comes.
- **Accuracy.** By calculation, and after the check on the table, we expect about 1% plus a few millivolts with a moist electrode. We have not measured it. Damp on the circuit board, a dry or old electrode, and heat (more current leaks through the surge diode) add to that. The error from the voltage lost in the soil is far larger, often 100 mV and more.
- **Rain.** The case sheds rain but is not sealed. No test for its rating was made.
- **Strength is only simulated,** for the shelf printed in ASA at 60 °C with the settings above, and for brief loads. Our goal was an estimated margin of 2. A push or pull of 100 N (about 10 kg) at the top of the case gave 3.2 to 5.7 on a wall and 4.1 to 4.8 strapped to a pole. A sudden tug of 200 N on the cable gave **2.0, just the goal**. No print was tested, and one with badly bonded layers can break at about 60% of that. Screws, plugs, ties, the gland's grip and the case were left out. Do not lean on it or use it as a handle.
- **Battery.** Do not use a swollen, dented or unprotected cell.
- **Privacy.** Readings to the receiver are signed, so they cannot be forged without your key, but anybody in range can read them. Where a pipe's state is confidential, use LoRaWAN, which encrypts them.
- **Radio rules.** The link to the receiver uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the pipe protection probe and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 240 x 225 x 135 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

This design is free to take and improve. What we would do next:

**Test what is untested**

- The reading against a calibrator from −3 to +1 V, with 0 to 500 kΩ in the wire, from −10 to 60 °C, and on a damp board.
- 50 Hz hum of up to 15 V on top of the voltage. We tried that only with a pretend circuit on a computer.
- Surges of the usual test shapes, and how hot the two 1 W resistors get when alternating voltage stays on for hours.
- A year beside a survey electrode on a real pipe, through a dry season and a monsoon.
- The shelf, printed, loaded until it breaks. The cable's pull in a real gland. Battery life and radio range.

**Improve**

- Measure the "instant off" voltage: a switch in the rectifier's circuit and an exact common clock, or a steel test plate (coupon) that the probe itself disconnects for a moment.
- Measure alternating voltage too, and warn above the operator's limit.
- Use a gas discharge arrester and a guard ring round the measuring point, and isolate USB.
- Report the contact resistance, so that a drying electrode shows long before it fails.
- Report the highest and lowest value between reports, for places with stray current from trains.
- Mould the case with a seal (IP66 or better), and fit it inside a lockable steel test post.
- Certify a version for explosive areas. That is a new design from the start and not an add-on.
- Make one board with its own certified radio module, in place of the carrier board and the two bought ones. Give every unit its own radio key at the factory.

**Standards and approvals to look at** (a starting point: we have not checked the design against them)

| Subject | Where to look |
|---|---|
| Cathodic protection of pipelines | ISO 15589-1, EN 12954, NACE/AMPP SP0169 |
| How to measure it | EN 13509, NACE/AMPP TM0497 |
| Alternating voltage on pipes | NACE/AMPP SP0177, EN 50443, ISO 18086 |
| Pipelines in India | OISD-STD-138, and the rules of PNGRB for gas and petroleum lines |
| Explosive areas | IEC 60079 series, ATEX in Europe, PESO in India |
| Safety of measuring equipment | IEC 61010-1 |
| EMC and surges | IEC 61326-1, IEC 61000-4-5, EN 301 489 |
| Water and dust | IEC 60529 (IP rating) |
| Radio | Equipment type approval from the WPC wing in India, EN 300 220 in Europe, FCC Part 15 in the USA, which uses another band |
| Battery | IS 16046 / IEC 62133-2 and India's BIS registration, UN 38.3 for transport |
| Materials and waste | RoHS, India's e-waste and battery waste rules |
| Connected products | IEC 62443 for plants, ETSI EN 303 645, LoRaWAN certification by the LoRa Alliance |

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/pipe_protection`](firmware/pipe_protection) | The program. `pipe_protection.ino`, `pipe_math.h` and `ads1115.h` are about the pipe. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the source of the 3D model, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has an MIT license too.
