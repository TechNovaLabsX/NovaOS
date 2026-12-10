# Nova OS

An experimental operating system by TechNova Labs. The first build uses an original 32-bit x86 bootloader and freestanding kernel. It does not include code from a Linux, Windows or Unix system.

## Downloads and compatibility

Use the [project download page](https://novaos-six-beta.vercel.app/web/) for the legacy BIOS raw-image ZIP, VirtualBox candidate ZIP, and SHA-256 checksums. The raw image boots in the v86 emulator. The candidate VMDK descriptor references the exact same raw disk and has been verified as a package, but actual VirtualBox boot and physical hardware remain untested. Extract the two candidate disk files together, and try them only in a new isolated VM with legacy BIOS mode and no host disks. Do not overwrite an internal disk. UEFI/Secure Boot and 64-bit are not yet supported.

This is a boot console, not a complete OS or a real-time scheduling system. There is no filesystem, installation, networking, desktop, or program compatibility layer.

## Build with permitted development tools

Python 3.10+, GCC with x86 32-bit output, and GNU Binutils. These are build tools only, not part of the shipped system.

    python tools/build.py
    python tools/package.py
    cd web/downloads
    sha256sum -c SHA256SUMS.txt

The raw file listed by the checksum manifest is written by the packager and is inside the USB ZIP on the site. Extract it before verifying all three checksums from downloaded packages.

## Boot workflow

1. The BIOS loads the original boot sector, which uses BIOS extended disk reads to load a bounded kernel image.
2. The bootloader enters protected mode and jumps to the freestanding 32-bit entry point. The kernel clears its own uninitialized data.
3. The kernel initializes VGA memory and serial, displays its boot banner, and accepts bounded console commands. Type `help`, `info`, `files`, or `clear`.

The source is under `src/`. The kernel does not link a hosted C runtime and does not write disks. [The emulator screenshot](web/emulator-console.png) shows the actual boot test and output. The downloaded v86 runtime and test BIOS are not shipped. VirtualBox packaging is based on [Oracle VirtualBox storage documentation](https://docs.oracle.com/en/virtualization/virtualbox/7.1/user/storage.html).

## Milestone verification

Observed the exact 32-bit boot banner and attributed credit, then executed `help`, `info`, and `files` through the test emulator serial channel. The boot signature, raw asset, package contents, and checksum were checked independently. Package verification does not prove host or VirtualBox compatibility.
