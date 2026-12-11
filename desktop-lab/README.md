# Nova OS i386 desktop lab

This is a native, independently written Nova OS kernel and boot pipeline, not a browser UI. The tested target is the v86 x86 legacy BIOS emulator. The lab is not a physical PC release, Android APK, UEFI image, or VirtualBox certification.

## New desktop design

The high-resolution Nova OS preview draws directly at 3840 × 2160 on QEMU 10.0.13's standard VGA with 64 MiB of video RAM. On unsupported displays it retains the native 800 × 600 mode. It uses an original dark aurora backdrop, floating Apps window, clickable shortcuts, F9 theme switch, and a bottom panel. The mobile/reference images are not embedded. No login, account storage, biometrics, hardware validation, or actual KDE components are provided.

## Run the 4K preview

Use an isolated x86 QEMU emulator with stock SeaBIOS and standard VGA. Do not flash the image or attach physical disks. Example from a directory containing the unpacked image:

    qemu-system-i386 -m 128 -vga none -device VGA,vgamem_mb=64 -drive file=Nova-OS-32-bit-4K.img,format=raw,if=ide,snapshot=on -nic none

Run `qa-emulator/native_4k.py` with Pillow and the paths `NOVA_QEMU`, `NOVA_QEMU_SHARE`, and `NOVA_SEABIOS` set. It verifies the QEMU screendump dimensions, native keyboard/mouse workflows and 800 × 600 fallback without changing the input disk.

## What runs

- Original multi-stage boot animation, drawn by its BIOS loader: glint trail, emblem, separate text reveal, loading dots. Two short startup notes use a compatible PC speaker.
- 800 × 600 native desktop on a compatible 32-bit VBE framebuffer; a tested 320 × 200 VGA fall-back keeps the first three keyboard apps available. Window actions switch one foreground app at a time.
- F1 Files: browse and open sample built-in documents, read-only. F2 Terminal: `help`, `ls`, `info`, `clear`. F3 Settings: choose a session accent. Esc returns home.
- F4 Text Editor: type the supported Latin keyboard characters, use Left/Right, Enter and Backspace. F6 keeps a RAM copy and F7 restores that copy, replacing current editor contents. Browsing other windows does not clear it. No disk save or export.
- F5 Sketch: choose cyan, violet or amber, then hold and drag the left mouse button in the canvas. Two consecutive clicks on **Clear sketch** clear the current canvas. The picture remains only during the current boot; no file export.
- The desktop supports the virtual PS/2 mouse and keyboard. No host disk is opened, shared or written. Reboot clears the editor and sketch.

- F8 or Calculator in the dock opens the Calculator. Use whole numbers with +, -, ×, and ÷. Division truncates towards zero; C clears; Enter or = evaluates. Supports magnitude up to 99,999,999 and visibly rejects division by zero/overflow. Calculator state is session-only.

## Build and test

Run `python tools/build.py` from this directory with Python 3.10+, GNU GCC/Binutils with x86-32 output available. The image and component build outputs are written only to `build/`. Build once with `NOVA_LEGACY_DISPLAY=1` to force the smaller VGA test path, then without that variable to rebuild the normal lab image. `tools/package_preview.py` creates a local ZIP and checksum if needed.

Place a matching local v86 test build in `qa-emulator/build/` and SeaBIOS plus VGA BIOS in `qa-emulator/bios/`. These emulator components are not part of the Nova OS image. With Chromium and Python Playwright plus Pillow installed for tests, set `CHROMIUM_EXECUTABLE` and run these from the lab source root:

    python qa-emulator/desktop.py
    python qa-emulator/animation.py
    python qa-emulator/mouse.py
    python qa-emulator/workspace.py
    python qa-emulator/calculator.py
    python qa-emulator/desktop_ui.py

The test runner uses localhost, feeds real virtual keyboard/mouse events, checks rendered framebuffer changes, and writes screenshots and test logs into the build folder. The optional keyboard fallback handles the base three apps, not the new 800 × 600 editor or sketch.

## Deliberate limits

This is a lab, not the complete OS. No disk persistence, concurrent or movable windows, process isolation, general filesystem, outside app loader, Firefox, network, Linux/Windows application compatibility or hard real-time guarantee is provided. No actual VirtualBox, Secure Boot, USB-on-hardware or Android validation is claimed.

### Emulator evidence

![Actual native Text Editor showing a sample after the in-memory copy command](docs/editor.png)

![Actual native Sketch drawing a short test stroke using virtual mouse input](docs/sketch.png)
