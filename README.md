![DESCENT StP](images/banner.png)

# DESCENT StP

An endless dungeon for the Razmasynth Telewizor 26', a black-and-white video synth module for eurorack. You see it through the explorer's eyes, wandering by itself through hallways, doors, stairs and spiral portals.

By SPIKE the Percussionist ([@SPIKE-the-Percussionist](https://github.com/SPIKE-the-Percussionist)). Telewizor hardware and original firmware by [Razmasynth](#credits).

**[How to install](#how-to-install)**

**[Read the manual (PDF)](DESCENT_StP_manual.pdf)**: the controls, the walls, and what you will meet.

## Controls

| Control | What it does |
|---|---|
| TRIG IN | something happens, picked at random: a door, stairs down, stairs up, a portal, or turning around |
| MENU | other walls |
| CV IN | the walking speed |
| FX held | black and white swapped |

## The dungeon

![Twelve views of the dungeon](images/patterns.png)

The maze is worked out while walking, so there is no map and no end. Stairs and portals lead to a new level.

|  | What you will meet |
|---|---|
| **Doors** | A door lifts by itself as you come near, and you walk under it. |
| **Stairs down** | An arch with steps going down. They take you to a new level, with other walls. |
| **Stairs up** | The same, going up. |
| **Spiral portals** | A spinning spiral in an arch. It pulls you in, and you come out on a new level. |

There are five kinds of walls: bricks, white bricks, big stones, planks, white stones.

On the TV every second line stays black, like the scanlines of an old picture tube. The pictures here leave those lines out.

## Files

| | |
|---|---|
| `DESCENT_StP.hex` | compiled and ready to upload |
| `SPIKE_Telewizor26_DESCENT/` | the full sketch, as it runs on my module |
| `DESCENT_StP_manual.pdf` | the manual |

## How to install

For the **Telewizor 26'**. Not for the older FR-4 Edition. You need a USB cable that fits the Arduino Nano on the module and carries data (some only charge).

> **First: rack power off. Then take the module out, and unplug the ribbon cable and every patch cable.** Never connect USB while the module has rack power. A patched cable can also make the upload fail.

### 1. Get ready

1. On this page, click **Code**, then **Download ZIP**, and unzip it.
2. Install the [Arduino IDE](https://www.arduino.cc/en/software) and open it.
3. In **Tools > Board > Boards Manager**, install **Arduino AVR Boards**.

The TVout library is already in the sketch, so there is nothing else to install.

### 2. Connect the module

1. Plug the module into your computer by USB.
2. Choose **Tools > Board > Arduino AVR Boards > Arduino Nano**.
3. Choose **Tools > Processor > ATmega328P**.
4. Choose the module in **Tools > Port**. Not sure which it is? It's the one that disappears when you unplug the cable.

### 3. Save the firmware that's on it now

Installing replaces the module's firmware, so make a copy first. This step uses `avrdude`, which comes with Arduino AVR Boards. It's in:

- **Mac:** `~/Library/Arduino15/packages/arduino/tools/avrdude/`
- **Windows:** `%LOCALAPPDATA%\Arduino15\packages\arduino\tools\avrdude\`

In there, open the version folder, then `bin`. Run it in a terminal, with your own port in place of `PORT`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -U flash:r:my_backup.hex:i
```

### 4. Install

1. In the Arduino IDE, open `SPIKE_Telewizor26_DESCENT/SPIKE_Telewizor26_DESCENT.ino`.
2. Click **Upload** (the arrow) and wait for it to say it's done.

Or skip the sketch and send the ready-made file with `avrdude`:

```
avrdude -c arduino -b 115200 -p atmega328p -P PORT -D -U flash:w:DESCENT_StP.hex:i
```

### 5. Put it back

Unplug USB **first**. Then reconnect the ribbon cable, the same way round as before, and turn the rack on. Our adventurer imp walks into a portal under a skull, and you are pulled in after him. Every power-up starts in a new dungeon. Nothing is saved.

### If it doesn't work

- **"not in sync" or it can't connect:** check that every patch cable is out, then try the other bootloader: **ATmega328P (Old Bootloader)** in the IDE, or `-b 57600` with `avrdude`.
- **No port shows up:** try another USB cable. Some Nano copies also need a CH340 driver.

## Building from the command line

```
arduino-cli compile -b arduino:avr:nano SPIKE_Telewizor26_DESCENT
```

30418 / 30720 bytes of flash, 330 bytes of RAM globals.

## Credits

- **Telewizor** hardware and original firmware: Razmasynth, (c) Benoit Bender & Kévin Tkac 2016/2026
- **TVout** library: (c) 2010 Myles Metzer, MIT-style licence. Included here in `src/TVout`, changed: every second TV line stays black
- **The imp and the skull** in the opening: from [pandemoNOIZium](https://github.com/SPIKE-the-Percussionist/pandemonoizium), SPIKE the Percussionist

## Licence

Shared with Razmasynth's permission under [Creative Commons Attribution 4.0 (CC BY 4.0)](https://creativecommons.org/licenses/by/4.0/): use it, change it and share it, as long as you give credit and say what you changed. Credit line:

> Telewizor by Razmasynth (Benoit Bender & Kévin Tkac), patterns by SPIKE the Percussionist

Other people's work keeps its own licence:

- the **TVout** library in `SPIKE_Telewizor26_DESCENT/src/TVout/` keeps its own MIT-style licence (it's at the top of its files)
