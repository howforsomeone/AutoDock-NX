# AutoDock NX 0.5.6

AutoDock NX switches compatible games between Handheld and Docked modes based on the streaming status reported by Switch Frame Tap.

Download **AutoDock-NX-0.5.6-SD.zip** from [Releases](https://github.com/howforsomeone/AutoDock-NX/releases) for a fresh installation. Back up existing settings before extracting.

## Required software

**Install Switch Frame Tap and ReverseNX-RT before using AutoDock NX.** You also need SaltyNX. These dependencies are installed separately on a Switch running Atmosphère.

- [Switch Frame Tap](https://github.com/TomasUribe/switch-frame-tap/releases) reports stream status through the `sftap` service.
- [ReverseNX-RT](https://github.com/masagrator/ReverseNX-RT/releases) lets AutoDock change the game’s rendering mode.
- [SaltyNX](https://github.com/masagrator/SaltyNX/releases) provides the shared memory used by ReverseNX-RT.

Ultrahand is optional for the settings menu and notifications.

The maintainer reports successful use on one console. Compatibility across games and firmware versions is unverified. This version uses a protocol inferred from AutoDock 0.4.10. Automatic switching requires a running game with a valid NXRT record.

## Ultrahand overlay

The full SD archive includes the sysmodule, the AutoDock NX overlay and default settings. Open Ultrahand → Overlays → AutoDock NX.

Automation and Notifications use the existing INI. Press A or tap a switch. The overlay backs up the INI, writes one digit directly and verifies the saved value. Settings shows Saved after confirmation. Checking... means the byte was verified but the full read failed. Both switches refresh automatically when reading resumes and Settings shows Synced. Write errors display the stage and code. No stream is required. If config.ini is missing or incomplete, the sysmodule reads the valid backup directly. Opening the overlay attempts to restore the primary file. Read errors are retried. Persistent I/O errors keep automation off until a successful read and block writes from the overlay. All three keys (enabled, notifications, logging) must have values 0 or 1. Live status refreshes approximately once per second. FPS comes from Switch Frame Tap. The mode is the ReverseNX-RT override. Unavailable means the live query failed. The overlay cannot verify that the sysmodule is running.

## Installation and recovery

1. Power off and back up the SD card. This is a fresh installation and includes a default config.ini.
2. Extract the SD ZIP at the card root. Defaults enable automation, notifications and logging. For a first boot with automation off, set enabled=0 in config/AutoDock/config.ini before booting.
3. Reboot Atmosphère. Allow at least 12 seconds for startup. Start a compatible game. Use the AutoDock NX overlay to toggle Automation and Notifications, or edit the INI while powered off. Inspect config/AutoDock/events.log for applied modes or attachment errors.
4. To stop automatic startup, power off and remove atmosphere/contents/4200000041444E58/flags/boot2.flag with a card reader. Turning automation off stops future writes and can leave the current game override in place until the game exits.

## Behavior and limitations

Sampling runs about once per second. Docked requires five consecutive qualifying samples, Handheld three. A managed session falls back to Handheld after six missing or invalid samples. Changing games clears session state. After a polling gap of at least four seconds, the same game retains its confirmed Docked state. Six consecutive missing samples then trigger Handheld. Pending notifications and old sample counts are discarded. The module waits for a stable, unique NXRT record and rechecks the PID before writing. The first confirmed Docked mode in a game triggers a notification when enabled. Initial Handheld is silent. Later changes can generate a 2.2 second Ultrahand notification with up to three write attempts.

When automation is enabled and no game is running, AutoDock reads the default display resolution via vi:m and logs initial and changed dimensions if logging is enabled. Outside games, notifications report changes in the filtered stream target after an initial silent sample. They do not indicate a physical dock change. Game memory is accessed only in a running game. A changed shared-memory protocol could cause incorrect behavior.

## Build and verify

Use Linux x86-64, devkitPro devkitA64, libnx, switch-tools, make, a host C compiler and Python 3. Set DEVKITPRO and add its tools/bin and devkitA64/bin to PATH. GitHub Actions runs the tests and build in a devkitPro container pinned by digest in [.github/workflows/build.yml](.github/workflows/build.yml). The original SD release was built separately with the packages recorded in toolchain.sha256. Compiler versions can differ between CI and the release.

    make test
    make

Output is build/AutoDock-NX-0.5.6-SD.zip. Tests exercise the decision filter, shared page layout and notification retry bookkeeping. Packaging checks the PFS0, NSO and NPDM headers and program ID. IPC, game compatibility, startup and notifications require hardware tests.

## License

ISC for the sysmodule. The separate overlay is GPL-2.0-or-later. See overlay/NOTICE and overlay/LICENSE. See libnx-LICENSE.md for libnx. The service names identify external dependencies and do not imply endorsement.
