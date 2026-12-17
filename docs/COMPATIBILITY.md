# Compatibility

PocketLAB 2.0 runs on the **TrimUI Brick Pro (TG4040)** with TrimUI’s **stock OS** at 1024 × 768. Other models and custom firmware are unsupported.

## Choose a computer

| Computer | What you can do | Tested on hardware |
| --- | --- | --- |
| Apple Silicon Mac | Install, update, use Studio and build mini apps | Yes |
| Intel Mac | Same tools as Apple Silicon | Pending |
| Linux (x86-64 or ARM64) | Install, update, use Studio and build mini apps | Pending |
| Windows | [Copy the device ZIP](INSTALL.md#manual-installation-from-the-device-zip) for a first install | Pending |

The installer needs Python 3.9 or later. Studio and mini-app builds need Python 3.12 or later. USB control also needs ADB and a data cable in the Brick’s bottom USB-C port. The optional card formatting helper is macOS only. [Computer setup](INSTALL.md#computer-prerequisites)

Once installed, the built-in apps and all five starters run without a computer. Individual projects may need extra hardware or a network connection. The ESP32 detector’s board support depends on the USB bridge and the drivers in the stock OS.

## Firmware and SD-base versions

Stock **1.1.1** is the only firmware version recorded in [hardware testing](VALIDATION.md). The minimum compatible version is unknown. PocketLAB setup leaves firmware unchanged.

| Version | What it means |
| --- | --- |
| Stock firmware 1.1.1 | A prepared card booted and PocketLAB 1.1 opened from the Apps menu on this version. |
| SD-base package `v1.0.0-20260626` | Official card files downloaded for a [new card](INSTALL.md#new-card). Working cards skip this download. The tag describes card contents, so there’s no need to change firmware to match it. |
| Linux 4.9.191 and SDL 2.30.8 | Runtime versions observed during earlier Brick testing. |
| SDL 2.26.1 headers and GLIBC 2.17 | Build settings for the ARM64 executable. It uses the stock SDL2, libc, libm and pthread libraries. |

Tried another stock firmware version? [Report your results](VALIDATION.md#reporting-results) so others can see which combinations worked.
