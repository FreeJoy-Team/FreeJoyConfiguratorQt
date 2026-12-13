# FreeJoy Configurator

FreeJoy Configurator is a desktop app for setting up [FreeJoy](https://github.com/FreeJoy-Team/FreeJoy) USB game controllers. Map pins, tune axis response and save a separate profile for each game.

[Download a release](https://github.com/FreeJoy-Team/FreeJoyConfiguratorQt/releases) · [FreeJoy Wiki](https://github.com/FreeJoy-Team/FreeJoyWiki) · [Build from source](#build-from-source)

![Pin Config showing a Blue Pill flight stick profile with four analog axes, a button matrix, a rotary encoder and LEDs](src/Images/main.png)

## Configure a controller

1. Connect your controller, select it in the top bar and click **Read from device**.
2. In **Pin Config**, select your board and assign the pins to match your wiring. **Current Config** shows the input and LED counts.
3. Configure buttons and encoders, calibrate axes or adjust response curves. After a successful read, **Write to device** turns turquoise when your settings differ from the controller's.
4. Click **Write to device** to apply your changes.

Use **Save** in the sidebar to store a profile as a `.cfg` file. To switch profiles, select one from the list or click **Open**. Loading a profile changes the settings in the editor. Click **Write to device** to apply that profile to the controller.

## Features

- Map individual buttons, switches, button matrices, shift registers and rotary encoders.
- Calibrate analog axes, adjust smoothing and response curves, and map axis ranges to buttons.
- Configure single-color LEDs, PWM outputs and addressable RGB LEDs.
- Update device firmware in **Advanced Settings**.
- Monitor button events and USB packet statistics in the debug panel.

## Installation

Choose a [release](https://github.com/FreeJoy-Team/FreeJoyConfiguratorQt/releases) compatible with your device firmware. Prebuilt packages do not require the Qt SDK.

**Windows** — Run the installer or extract the portable archive and start `FreeJoyQt.exe`.

**Linux** — Extract the release archive and make the AppImage executable. Before the first run, install the [udev rule](src/linux/99-hid-FreeJoy.rules) so the app can access your device. The default rule grants all local users read and write access to devices with USB ID `0483:5757`. Review the permissions and adjust the IDs if you changed them in your firmware.

Run these commands from the directory containing the rule file, then reconnect the controller and launch the AppImage.

```sh
sudo install -m 644 99-hid-FreeJoy.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

**macOS** — Follow the [build instructions](#build-from-source) below.

## Automated test builds

[Build FreeJoy](.github/workflows/build.yml) builds the app on Windows, Linux and macOS with each platform's minimum Qt version and Qt 6.12.1. It runs on pushes to `dev` and `master`, on pull requests and on manual runs.

Open [GitHub Actions](https://github.com/FreeJoy-Team/FreeJoyConfiguratorQt/actions), select **Build FreeJoy**, then open a run. Under **Artifacts**, download the ZIP for your OS and Qt version. Each successful job keeps its build for seven days.

- **Windows x64** — Extract the ZIP and run `FreeJoyQt.exe` from the extracted folder.
- **Linux x64** — Extract the ZIP and the enclosed `.tar.gz` archive. Follow the [udev instructions](#installation), then run `./run.sh` in the extracted folder. The build targets Ubuntu 24.04 with X11 or XWayland.
- **macOS Apple silicon** — Extract the ZIP and the enclosed `.tar.gz` archive. The app has an ad hoc signature and is not notarized.

The workflow checks compilation and packaging. It does not test a physical controller or publish a release.

## Build from source

Use a [Qt 6 desktop kit](https://www.qt.io/download) with **qmake**, **Qt Core**, **Qt GUI**, **Qt Widgets** and **Qt SVG**, plus a C++17 compiler. **Qt 6.12 is recommended.**

| Platform | Minimum Qt version | Build tools |
| --- | --- | --- |
| Windows | 6.6.0 | Visual Studio 2022 with Desktop development with C++ and the matching MSVC 2022 Qt kit |
| Linux | 6.6.0 | GCC or Clang, Make and the libudev development headers (`libudev-dev` on Debian and Ubuntu) |
| macOS | 6.9.0 | Xcode command line tools and the Qt macOS kit |

qmake checks the [minimum Qt version](qtversion.pri) before generating the build files.

### Qt Creator

Open [FreeJoyQt.pro](FreeJoyQt.pro), select your Qt 6 desktop kit, choose **Release** and click **Run**.

### Command line

Start in the repository root with the Qt kit's `bin` directory on your `PATH`. Check that `qmake -v` reports the intended Qt version. Some Linux distributions call the Qt 6 executable `qmake6`.

On Windows, use the **x64 Native Tools Command Prompt for VS 2022**.

```bat
mkdir build
cd build
qmake ..\FreeJoyQt.pro "CONFIG+=release"
nmake release
```

On Linux and macOS, use a terminal.

```sh
mkdir -p build
cd build
qmake ../FreeJoyQt.pro "CONFIG+=release"
make
```

The build produces `build/src/release/FreeJoyQt.exe` on Windows, `build/src/FreeJoyQt` on Linux or `build/src/FreeJoyQt.app` on macOS.

## Regenerate the wiki screenshots

The [screenshot generator](tools/screenshots.cpp) renders the actual widgets with sample configurations, temporary settings and simulated controller states. It runs without a controller. All three guides share the English images. For consistent results, use the same OS, fonts and Qt kit as the previous capture (Windows, Qt 6.12.1, 100% scaling).

Use a separate build directory and a desktop kit with Qt Test. From the repository root on Windows, run the following in the developer command prompt.

```bat
mkdir build\screenshots
cd build\screenshots
qmake ..\..\src\src.pro "CONFIG+=release wiki_screenshots"
nmake release
release\FreeJoyScreenshots.exe images\ui
```

On Linux or macOS, run these commands from the repository root.

```sh
mkdir -p build/screenshots
cd build/screenshots
qmake ../../src/src.pro "CONFIG+=release wiki_screenshots"
make
./FreeJoyScreenshots images/ui
```

The last command creates the output directory and replaces matching PNGs. Review the images, then copy them to `images/ui/` in your FreeJoyWiki checkout. Keep the example pin numbers and settings in sync with the guides. Hardware diagrams and photographs live outside that folder.
