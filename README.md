<p align="center">
  <img src="assets/logo.svg" alt="FlashPak logo" width="420" />
</p>

# FlashPak: How to flash

FlashPak is an open-source firmware flashing tool for Xiaomi, Oppo and Huawei phones.

## FlashPak Mod Manager (Windows only)

The **FlashPak Mod Manager** program is on the [releases page](https://github.com/Crepank/FlashPak/releases) and at the top of this repo (`FlashPak-Mod-Manager.exe`).
It works only on 64-bit Windows.

### Features

These features work now:

- Shows a list of Xiaomi devices: Redmi Note 8T and 15T Pro
- Opens the firmware `.img` download link in your browser for the selected device
- Lets you choose a firmware `.img` file and type a partition name
- Flashes the image with `fastboot` and shows the output in a log
- Opens the releases page from the program

Planned (coming soon):

- Oppo and Huawei firmware downloads
- Automatic device detection
- Automatic check for the newest release
- Download firmware inside the program
- Mod installer for extra features and tweaks
- Saved settings

### How to flash

1. Download `FlashPak-Mod-Manager.exe` from the [releases page](https://github.com/Crepank/FlashPak/releases).
2. Install Android platform-tools so `fastboot` is in your PATH.
3. Open FlashPak Mod Manager and select your device.
4. Click **Download firmware (.img)**, then save the image file.
5. Choose the image file, type the partition name (for example `boot`), and click **Flash image**.
6. Connect your phone in fastboot mode and wait for the log to say the flash finished.
7. Close the program and restart your phone.

## Downloads

- [Xiaomi Redmi Note 8T](https://github.com/Crepank/FlashPak/raw/refs/heads/main/Xiaomi/Redmi%20Note%208t.img)
- [Xiaomi 15T Pro](https://github.com/Crepank/FlashPak/raw/refs/heads/main/Xiaomi/Xiaomi%2015T%20Pro.img)
- Oppo (coming soon)
- Huawei (coming soon)

## Website

Open [index.html](index.html) for the step-by-step flashing guide.

## Build the program

The source is in [program/main.c](program/main.c).
Run `program/build.sh` with an llvm-mingw toolchain in PATH to make the exe again.

## Author

Made by [Crepank](https://github.com/Crepank).
