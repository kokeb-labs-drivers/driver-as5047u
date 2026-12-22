---
description: Start here to learn how driver-as5047u works, from the chip to your code, one step at a time.
---

# Learn the AS5047U driver

Start here: what the AS5047U does, how the driver is built, one call followed step by step, and the pages to read next.

## The chip in one paragraph

<!-- generated: chip-summary -->
The **AS5047U** is a magnetic rotary position sensor: it measures the absolute angle of a rotating magnet over a full
360 degrees in 14 bits and gives it over SPI with a CRC, and as incremental ABI, UVW commutation or PWM signals (General
Description, p. 1).
<!-- /generated -->

<!-- figure: chip-hero -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/chip-hero.dark.svg">
  <img src="diagrams/chip-hero.svg"
    alt="Overview of the AS5047U, a magnetic rotary position sensor: it measures the absolute angle of a
    rotating magnet over a full 360 degrees in 14 bits and gives it over SPI with a CRC, and as
    incremental ABI, UVW commutation or PWM signals. A MCU talks to it over SPI with CRC-8; it drives
    Motor controller; it reads back Magnet on the shaft. Headline figures: 14 bits angle resolution,
    16384 counts per turn; 28000 rpm maximum speed; 10 MHz SPI clock, mode 1; 4096 ppr ABI pulses per
    revolution, at most; 3.3 or 5 V supply; 5 V through the on-chip LDO; 5 x 4.4 mm TSSOP-14 body.">
</picture>
<!-- /figure -->

[More about the chip](index.md){ .md-button }

## How the driver is built

The driver is three layers, and only one of them is yours. The driver core knows the AS5047U: its registers, its timing
and its checks. The port contract names the few functions it needs from your board, and your port class supplies them
with your MCU's SDK. The core never calls an SDK itself, so the same code runs on any MCU and on your computer, where
the tests run against a model of the AS5047U.

<!-- figure: driver-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/driver-layers.dark.svg">
  <img src="diagrams/driver-layers.svg"
    alt="Layer diagram: your application calls the AS5047U core, which sends register reads and writes
    through the SPI port contract to the port class you write, which drives the chip; the core and the
    contract are the same on every MCU.">
</picture>
<!-- /figure -->

[Read the architecture](architecture.md){ .md-button }

## Follow one call

One call through the layers: your code calls ReadAngleDegrees(), the core exchanges frames with the chip through your
port and returns the result to your code. Open **Step through this figure** under the drawing to follow it one message
at a time; the participant each step involves lights up.

<!-- figure: one-call-through-the-layers -->
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="diagrams/one-call-through-the-layers.dark.svg">
  <img src="diagrams/one-call-through-the-layers.svg"
    alt="One call through the layers: your code calls ReadAngleDegrees(), the core exchanges frames with the
    chip through your port and returns the result to your code.">
</picture>
<!-- /figure -->

## A reading path

Read these in order the first time; each one builds on the one before.

<div class="kb-steps" markdown>

1. **Run it.** [Quickstart](quickstart.md) builds the host example on your computer and shows what a working start looks
   like, before you wire anything.
2. **Wire the chip.** [Hardware](hardware.md) has the pins, the reference circuit and the parts, each tied to the
   datasheet.
3. **See the bytes.** [On the bus](bus.md) shows the frames the driver sends and the timing the chip needs.
4. **Understand the layers.** [Architecture](architecture.md) maps each layer to its files and explains the design
   choices.
5. **Know your part.** [Contract](contract.md) lists exactly what your port must do, and what the driver promises in
   return.
6. **Write your port.** [Porting](porting.md) walks through a port for your MCU and how to check it.
7. **Use the API.** [API guide](api-guide.md) shows the calls for each task, with code that compiles.
8. **Fix what goes wrong.** [Troubleshooting](troubleshooting.md) goes from symptom to cause, cheapest check first.

</div>

## How far it has been checked

<span class="kb-badge kb-badge--amber">H0</span>

Level H0: tested against a model of the AS5047U written from its datasheet, not yet checked on a real chip. The
[hardware validation levels](https://kokeb-labs.github.io/principles/#hardware-validation-levels) explain what moves a
driver to the next level.

## Words this site uses

Type a word to filter the list. The [Kokeb Labs glossary](https://kokeb-labs.github.io/learn/glossary/) has the rest.

<div class="kb-filter" data-label="Filter the words" data-placeholder="a word, such as port" markdown>

Config
:   The settings the driver applies to the chip when it starts.

Host model
:   Code that behaves like the AS5047U, written from the datasheet, so the tests run on a computer with no hardware.

Port
:   Your class that moves bytes for the driver on your MCU. It is the only part of a driver-as5047u build that calls
    your SDK.

Port contract
:   The functions your port must have. The compiler checks them, so a missing or wrong one is a build error, not a fault
    on the bench.

Register
:   A numbered location inside the chip that holds a setting or a result. The driver reads and writes them for you.

Release candidate
:   A version tagged before its release. It becomes the release once it has been checked on real hardware.

Result
:   What every driver call returns: the value, or an error code that says what went wrong. The driver never throws.

SPI
:   A four-wire bus: a clock, a line each way and a chip-select. The MCU drives the clock, so it decides when every bit
    moves.

</div>

## Where it fits

driver-as5047u is one of the Kokeb Labs chip drivers. [How the system fits
together](https://kokeb-labs.github.io/learn/system/) shows where drivers sit between your firmware, kb-core and the MCU
ports.
