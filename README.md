# AutoDock NX 0.5.10 (test build)

[Stable release 0.5.6](https://github.com/howforsomeone/AutoDock-NX/releases/tag/v0.5.6) remains available while hardware testing is pending.

AutoDock NX switches compatible games between Handheld and Docked modes based on the streaming status reported by Switch Frame Tap.

For 0.5.10, use the ZIP in the successful GitHub Actions build artifacts. Back up existing settings before extracting.

## Required software

**Install Switch Frame Tap and ReverseNX-RT before using AutoDock NX.** You also need SaltyNX. These dependencies are installed separately on a Switch running Atmosphère.

- [Switch Frame Tap](https://github.com/TomasUribe/switch-frame-tap/releases) reports stream status through the `sftap` service.
- [ReverseNX-RT](https://github.com/masagrator/ReverseNX-RT/releases) lets AutoDock change the game’s rendering mode.
- [SaltyNX](https://github.com/masagrator/SaltyNX/releases) provides the shared memory used by ReverseNX-RT.

ReverseNX-RT requires **SaltyNX 1.4.3 or later** and a Tesla-compatible overlay environment. Use versions compatible with your firmware and Atmosphère. ReverseNX-RT cannot switch 32-bit games or titles excluded by SaltyNX. Check that ReverseNX-RT works in your chosen game before testing automation.

For the AutoDock NX menu and notifications, install [Ultrahand Overlay](https://github.com/ppkantorski/Ultrahand-Overlay/releases/latest). Its full `sdout.zip` includes [nx-ovlloader](https://github.com/ppkantorski/nx-ovlloader/releases/latest). If you already have a working loader, check the Ultrahand installation instructions before replacing it. AutoDock runs in the background with the menu closed.

The maintainer reports successful use on one console. Compatibility across games and firmware versions is unverified. This version uses a protocol inferred from AutoDock 0.4.10. Automatic switching requires a running game with a valid NXRT record.

## ⚠️ Disclaimer

AutoDock NX is provided “as is”, without warranty of any kind. Use it at your own risk.

To the extent permitted by applicable law, the author and contributors disclaim liability for console damage, system crashes, data loss, SD card corruption, account restrictions, bans or other issues arising from use of this software.

**Back up your SD card and important data before installation.** Compatibility with every firmware version, custom firmware configuration and game is not guaranteed.

This unofficial project is not affiliated with or endorsed by Nintendo.

## Installation and recovery

1. Power off and back up the SD card. This is a fresh installation and includes a default config.ini.
2. Extract the SD ZIP at the card root. Defaults enable automation, notifications and logging. For a first boot with automation off, set enabled=0 in config/AutoDock/config.ini before booting.
3. Reboot Atmosphère. Allow at least 12 seconds for startup. Start a compatible game. Use the AutoDock NX overlay to toggle Automation and Notifications, or edit the INI while powered off. Inspect config/AutoDock/events.log for applied modes or attachment errors.
4. To stop automatic startup, power off and remove atmosphere/contents/4200000041444E58/flags/boot2.flag with a card reader. Turning automation off stops future writes and can leave the current game override in place until the game exits.

### Check your installation

Confirm these paths start at the SD card root. Enable hidden files in your file manager to see `.overlays`. No Ultrahand package is needed.

- `atmosphere/contents/4200000041444E58/exefs.nsp`
- `atmosphere/contents/4200000041444E58/flags/boot2.flag` (an empty file is correct)
- `switch/.overlays/AutoDock-NX.ovl`
- `config/AutoDock/config.ini`

1. Launch a compatible game in handheld mode. Open **Ultrahand → Overlays → AutoDock NX**. Check that **Automation** is on and both services show **Connected**.
2. Start a Switch Frame Tap stream. Look for **Active** and a positive stream FPS. After about three seconds of stable streaming, check for **Docked**. Initial attachment may take longer.
3. Stop streaming. After several seconds, check for **Handheld**. If the mode stays unchanged, check the status table below and `config/AutoDock/events.log` with logging enabled.
4. To test saving, toggle **Notifications**, reopen the menu and verify the setting. Restore your preferred value.

## Ultrahand overlay

The full SD archive includes the sysmodule, the AutoDock NX overlay and default settings. Open Ultrahand → Overlays → AutoDock NX.

Automation and Notifications use the existing INI. Press A or tap a switch. The overlay backs up the INI, writes one digit directly and verifies the saved value. Saving runs in a background worker. Settings shows Saved after confirmation. Checking... means the byte was verified but the full read failed. Both switches refresh automatically when reading resumes and Settings shows Synced. Write errors display the stage and code. No stream is required. If config.ini is missing or incomplete, the sysmodule recovers logging and notifications from a valid backup and leaves Automation off. Opening the overlay attempts to restore the primary file. Read errors are retried. Persistent I/O errors keep automation off until a successful read and block writes from the overlay. All three keys (enabled, notifications, logging) must have values 0 or 1.

Live status refreshes approximately once per second. FPS comes from Switch Frame Tap. The mode is the ReverseNX-RT override. Unavailable means the live query failed. The Sysmodule row checks process presence. Update the overlay and sysmodule together. Stream status requires a running 0.5.10 sysmodule and an overlay loader that permits service registration. A missing or stale status shows Unavailable.

### Live status and troubleshooting

| Display | Meaning and next step |
| --- | --- |
| Frame Tap or ReverseNX-RT · Connected | The overlay read that component successfully. Check **Streaming** separately. |
| Streaming · Idle / Active / Excluded | No active stream detected, streaming detected, or the app is excluded. For **Excluded**, check the app selection in Switch Frame Tap. |
| ReverseNX-RT · No game | Launch a supported game and wait for it to finish loading. |
| ReverseNX-RT · Attach failed / No NXRT | Shared memory could not be opened or no unique valid record was found. Check SaltyNX and ReverseNX-RT in the same game, then restart the game. |
| Unavailable / — | The overlay could not obtain a valid reading. Retry after the game loads. If it persists, check the relevant dependency and reboot Atmosphère. |
| Current mode · System | ReverseNX-RT is following the system mode. A manual override can be replaced while automation is on. |
| Settings · Not saved or an error code | Reopen the overlay and check the value. If the error persists, power off and check the SD card and INI file. |

## Uninstall

Power off the console and back up any settings or logs you want to keep. Remove only the following AutoDock NX items from the SD card, then reboot Atmosphère.

- `atmosphere/contents/4200000041444E58/`
- `switch/.overlays/AutoDock-NX.ovl`
- `config/AutoDock/` (includes settings, backups, logs and licences)

Leave shared folders such as `config/ultrahand/notifications/` and the other modules in place.

## Changes in 0.5.10

- Temporary INI errors pause writes while stream sampling continues with the last known automation setting. A valid read is required before changing game memory.
- Transitions check the PID and reacquire the NXRT record before and after writes. A failed verification suppresses confirmation and allows a retry. SaltyNX can still replace a page after the last check.
- Unsent notifications expire after five seconds. Already delivered files are managed by Ultrahand.
- The overlay receives status and FPS from the sysmodule via adnx:v1. It never waits for a Frame Tap reply. Samples expire after two seconds. The game mode is still queried separately from ReverseNX-RT.

## Changes in 0.5.9

- With Automation enabled, live streaming selects Docked even when the game is excluded. The excluded flag by itself never selects a mode. An excluded game without a stream uses Handheld.
- A single background worker queries Frame Tap. A 100 ms response deadline keeps the sysmodule running during a blocked request. Late replies are discarded. If Frame Tap keeps reporting live status with positive FPS, this interface cannot distinguish a frozen report from a live one.
- Mode transitions and Automation OFF reacquire the SaltyNX page. OFF restores the previous mode only if AutoDock still owns the override. Manual changes are preserved.
- A missing status delays a notification retry until the mode is confirmed again.

## Changes in 0.5.8

- Four-byte aligned ARM64 writes retry a lost exclusive reservation up to seven times. Each attempt checks the original word and header again. A mismatch stops the write.
- After INI recovery, explicitly re-enable Automation if desired. A valid primary file still takes priority.

## Changes in 0.5.7

- Disabling automation or excluding the game restores the previous ReverseNX-RT mode if the same process still has our override. A manual change seen at release time is preserved. Restoration requires a readable config and accessible NXRT record. Disabled settings are polled every three seconds once released.
- A polling gap drops the mapping. Five unstable or failed record checks trigger reconnection. Active mappings refresh after about a minute. A config read failure pauses writes without discarding the previous mode.
- Waiting counts toward the six-sample fallback. Streaming shows the current Frame Tap sample, while Current mode reflects the filtered result. Sysmodule checks process presence only. Aligned entries use a single 64-bit compare-and-swap. For 4-byte alignment the mode update is atomic, but the separate header cannot be locked against a concurrent page replacement.
- Both readers accept the same INI format (up to 1023 bytes, LF or CRLF, no embedded NUL). Notification files are published after close. Display polling only runs with logging enabled.
- For rollback, power off and replace both the overlay and sysmodule with the [0.5.6 release](https://github.com/howforsomeone/AutoDock-NX/releases/tag/v0.5.6). Keep your existing config.

## Behavior and limitations

Sampling runs about once per second. Docked requires three full seconds from the first positive sample with no interruptions. With one-second polling this is typically 3–4 seconds after the stream starts. Handheld requires three consecutive idle samples. Six samples without evidence of a live stream also select Handheld, including waiting or unavailable status at game launch. The module starts checking the record one poll before confirmation. Missing or unstable records can delay the change. Changing games clears session state. A polling gap of at least four seconds resets sample counts and triggers a fresh mapping. Pending notifications and old sample counts are discarded. The module waits for a stable, unique NXRT record and rechecks the PID before writing. The first confirmed Docked mode in a game triggers a notification when enabled. Initial Handheld is silent. Later changes can generate a 2.2 second Ultrahand notification with up to three write attempts.

When automation is enabled and no game is running, AutoDock reads the default display resolution via vi:m and logs initial and changed dimensions if logging is enabled. Outside games, notifications report changes in the filtered stream target after an initial silent sample. They do not indicate a physical dock change. Game memory is accessed only in a running game. A changed shared-memory protocol could cause incorrect behavior.

## Build and verify

Use Linux x86-64, devkitPro devkitA64, libnx, switch-tools, make, a host C compiler and Python 3. Set DEVKITPRO and add its tools/bin and devkitA64/bin to PATH. GitHub Actions runs the tests and build in a devkitPro container pinned by digest in [.github/workflows/build.yml](.github/workflows/build.yml). The original SD release was built separately with the packages recorded in toolchain.sha256. Compiler versions can differ between CI and the release.

    make test
    make

Output is build/AutoDock-NX-0.5.10-SD.zip. Tests exercise the decision filter, shared page layout and notification retry bookkeeping. Packaging checks the PFS0, NSO and NPDM headers and program ID. IPC, game compatibility, startup and notifications require hardware tests.

## Support the project

AutoDock NX is free and open source. If it makes streaming easier for you, you can help me test and improve it. Support is entirely optional.

[![Support me on Patreon](https://img.shields.io/badge/Support_me_on_Patreon-FF424D?style=for-the-badge&logo=patreon&logoColor=white)](https://www.patreon.com/cw/howforsomeone)

## License

ISC for the sysmodule. The separate overlay is GPL-2.0-or-later. See overlay/NOTICE and overlay/LICENSE. See libnx-LICENSE.md for libnx. The service names identify external dependencies and do not imply endorsement.
