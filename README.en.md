<p align="center"><img src="Docs/Assets/display-follow-logo.png" width="112" alt="Mac Display Volume"></p>

# Mac Display Volume · DisplayFollow

[简体中文](README.md)

Use the native macOS Control Center volume slider with a fixed-volume monitor. Select **GS27UK（可调音量）**, for example, and the Mac adjusts the audio samples before sending them to the GS27UK. The monitor’s own volume setting stays available for other sources.

This fork of [Mac Display Volume](https://github.com/boyan01/mac-display-volume) reuses its single virtual output. When you swap compatible monitors, the driver can change the playback target and give the proxy the new monitor’s name. The physical output also remains visible in Control Center.

## Try it on your Mac

The prototype installer upgrades an **existing Mac Display Volume driver**. You need an Apple silicon Mac, macOS 15 or later, and Apple command-line build tools with Swift and Clang. Automatic matching covers stereo outputs currently running at 48 kHz that Core Audio identifies as HDMI or DisplayPort and that lack writable volume controls. A USB-C connection qualifies when the audio transport is reported as DisplayPort.

**Direct installation:** Download the v0.2.0 or newer pkg from the [releases page](https://github.com/wangmancang520/mac-display-volume/releases/latest) and open it to install both the app and the driver. The build steps below are for source testing.

Run these commands from the root of your local checkout. Installation asks for administrator access, saves the existing driver, and briefly restarts Core Audio.

```sh
Prototype/build.sh
Build/DisplayFollow/install.command
```

Open **Control Center → Sound**, choose the entry ending in **（可调音量）**, play audio, and drag the slider. To see the active target, proxy UID, and left/right volume values, run:

```sh
Build/DisplayFollow/inspect
```

## Switch displays

Leave the proxy selected, unplug the first monitor, and connect another compatible one. Run `inspect` again. The physical target and displayed name should change while the proxy UID stays `tech.soit.MacDisplayVolume.Device`. With no eligible display connected, the driver withdraws its proxy.

If several displays qualify, the driver prefers the remembered target while it is online, then the currently selected physical display. Use the companion app to choose a target when the selection is ambiguous. Volume is saved by physical device UID when leaving a display. A different port or dock can change that UID.

## What has been tested

| Check | Result |
| --- | --- |
| Native slider on a GS27UK over DisplayPort | Verified on macOS 27.2.1. Dragging the slider changed audible volume. Core Audio reported 18.75% on both channels during playback. |
| Software attenuation | Step 1 is −37 dB. Steps increase by 2 dB through step 7, 2.5 dB through step 11, and 3 dB through step 16 (unity). The slider interpolates in dB between steps, with a linear amplitude fade from silence to step 1. Tests check stereo PCM at every step and midpoint. |
| Switching and renaming | Automated tests covered six target-selection cases and a simulated round trip between two display names with the same proxy UID. A physical swap between two monitors is pending. |

## Restore the original driver

```sh
Build/DisplayFollow/restore.command
```

This restores the backup from `/Library/Audio/DisplayFollow-Original.driver` and restarts Core Audio. [Apache License 2.0](LICENSE).
