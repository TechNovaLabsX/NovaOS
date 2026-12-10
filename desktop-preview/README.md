# Nova OS native desktop preview

An original keyboard-controlled, 32-bit legacy BIOS GUI that boots from its own disk image. This is a prototype, built and exercised with the v86 emulator. Keep using the separate boot console release if you prefer the serial console.

| Key | Action |
| --- | --- |
| F1 | Open Files. Use arrow keys or 1–3 to select, Enter to read, and Backspace to return. |
| F2 | Open Terminal. Type `help`, `ls`, `info`, or `clear`. |
| F3 | Open Settings. Press 1 or 2 to change the session accent. |
| Esc | Return to the desktop. |

Files exposes three small built-in read-only documents stored in the image. There is no mounting, disk editing or general filesystem. Terminal implements only the indicated built-in commands. The accent resets on reboot. This build has a single foreground window, keyboard-only navigation, and no application loader or networking. This is not a hard real-time system. No mouse, physical hardware, VirtualBox, UEFI, Secure Boot or 64-bit validation is claimed. Never attach a host disk.

## Build and test

From this directory, run `python tools/build.py` using Python 3.10+, the GNU x86 toolchain and binutils. Run `python tools/package_preview.py` for a ZIP and checksum in `build/`. The indexed VGA frame is checked in; builds do not need Pillow.

`qa-emulator/desktop.py` boots the raw image, compares actual VGA pixels against the packed boot logo, sends virtual PS/2 keyboard scan codes, verifies Files and Terminal results and accent changes, and saves actual screenshots. For the test only, place an independently obtained matching v86 `libv86.js` and `v86.wasm` in `qa-emulator/build/`, SeaBIOS and VGA BIOS in `qa-emulator/bios/`, install Playwright and Pillow, set `CHROMIUM_EXECUTABLE`, and run `python qa-emulator/desktop.py`. Those emulator/firmware tools are not part of the image.
