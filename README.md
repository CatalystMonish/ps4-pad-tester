<p align="center">
  <img src="assets/icon0.png" width="160" alt="PS4 Pad Tester icon">
</p>

<h1 align="center">PS4 Pad Tester: DualShock 4 Controller Tester Homebrew</h1>

<p align="center">
  A free, open source <b>PS4 controller tester</b> that runs on the console itself.<br>
  Check <b>stick drift</b>, <b>dead zones</b>, <b>stick circularity</b>, <b>L2/R2 trigger travel</b>, every button,
  the <b>touchpad</b>, <b>motion sensors</b>, <b>rumble</b> and the <b>light bar</b> on a jailbroken PS4 (GoldHEN).
</p>

<p align="center">
  <a href="../../releases/latest"><img alt="Download latest pkg" src="https://img.shields.io/github/v/release/CatalystMonish/ps4-pad-tester?label=download%20pkg"></a>
  <img alt="Platform: PS4" src="https://img.shields.io/badge/platform-PS4-0070d1">
  <img alt="Works with GoldHEN" src="https://img.shields.io/badge/works%20with-GoldHEN-d4a017">
  <img alt="Built with OpenOrbis" src="https://img.shields.io/badge/built%20with-OpenOrbis-6f42c1">
  <a href="LICENSE"><img alt="License: GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-green"></a>
</p>

---

## Why

PC and phone gamepad testers can only see a DualShock 4 through Bluetooth or USB drivers on another device.
**PS4 Pad Tester reads the controller through the PS4's own pad library**, so you see exactly what games on
your console see. It is useful for diagnosing **DS4 stick drift**, checking a controller after a **thumbstick or
potentiometer replacement**, confirming a **trigger or button repair**, or testing a used controller before you buy it.

## Features

| Test | What you see |
|---|---|
| **Left and right analog sticks** | Live position dot with motion trail, raw X/Y values (0 to 255), offset from centre, system dead zone ring |
| **Stick drift test** | `REST DRIFT` reading: largest offset seen while the stick is released. Green under 6%, yellow under 12%, red above |
| **Stick circularity test** | Spin a stick around its edge and the app draws the outline it reaches, with an average outer radius score |
| **L2 / R2 analog triggers** | Pressure bars 0 to 255, turning green at full travel |
| **Button test checklist** | All 16 inputs (D-pad, face buttons, L1/R1/L2/R2, L3/R3, OPTIONS, touchpad click) light while held and stay marked once tested, with an `n/16 TESTED` counter |
| **Touchpad test** | Up to two finger positions with raw coordinates, click highlight |
| **Motion sensors** | Accelerometer, gyroscope and orientation quaternion readouts |
| **Rumble / vibration test** | Hold L1 + R1, then squeeze L2 for the large motor and R2 for the small motor |
| **Light bar test** | Cycles through colours, or follows your finger across the touchpad |
| **Connection info** | Connected state, connection type, dead zone values and touchpad resolution reported by the system |

Hold **OPTIONS** for 2 seconds to reset the checklist, trails and circularity. Press the **PS button** to leave.

## Install on PS4

1. Download `IV0000-PADT00001_00-PADTESTER0000000.pkg` from the [latest release](../../releases/latest).
2. Copy it to the console, for example over FTP to `/data/pkg/` (GoldHEN FTP runs on port 2121) or on a USB drive formatted exFAT.
3. Install it with **GoldHEN > Package Installer** (or Itemzflow / Debug Settings > Package Installer).
4. Launch **Pad Tester** from the home screen.

Requires a PS4 running a homebrew enabler such as **GoldHEN**. Tested on real PS4 hardware with an official
DualShock 4. It reads the controller of the user who launched the app.

## Build from source

Requirements: the [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) (v0.5.4 or newer),
LLVM `clang` and `ld.lld`.

```bash
# macOS (Apple silicon or Intel; toolchain tools run under Rosetta)
brew install llvm lld
export OO_PS4_TOOLCHAIN="$HOME/OpenOrbis/PS4Toolchain"
make
```

```bash
# Linux
sudo apt install clang lld
export OO_PS4_TOOLCHAIN="$HOME/OpenOrbis/PS4Toolchain"
make
```

The package is written to `build/IV0000-PADT00001_00-PADTESTER0000000.pkg`.
Sony system modules (`libc.prx`, `libSceFios2.prx`, `right.sprx`) are not stored in this repository; the Makefile
copies them from the toolchain's samples folder at build time.

### Project layout

```
src/main.cpp            tester UI, input handling, rumble and light bar
src/openorbis/          2D framebuffer helper from the OpenOrbis samples (GPL-3.0)
assets/icon0.png        home screen icon
Makefile                compile, fself, param.sfo and pkg build
```

## FAQ

**Is this an official Sony app?** No. It is independent homebrew and is not affiliated with or endorsed by Sony
Interactive Entertainment. PlayStation, PS4 and DualShock are trademarks of Sony Interactive Entertainment.

**Does it work on an unmodded PS4?** No. Unsigned homebrew packages need a homebrew enabler such as GoldHEN.

**Does it support third party or USB HID controllers?** It uses the standard system pad API, so it shows whatever
the PS4 reports for the active user's controller. Controllers the PS4 itself does not recognise will not appear.

**How do I read the stick drift number?** Let go of the stick and watch `REST DRIFT`. A healthy DualShock 4 usually
sits under a few percent. Values that stay yellow or red while the stick is released point to worn stick modules.

## Contributing

Issues and pull requests are welcome, especially screenshots, firmware compatibility reports and support for
multiple controllers at once.

## License

[GPL-3.0](LICENSE). Includes the `Scene2D` framebuffer helper from the
[OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) samples, also GPL-3.0.

<sub>Keywords: PS4 controller tester, DualShock 4 tester, DS4 stick drift test, PS4 gamepad test app, PS4 homebrew,
GoldHEN homebrew pkg, OpenOrbis homebrew, PS4 fpkg, joystick dead zone test, analog stick circularity, PS4 button tester.</sub>
