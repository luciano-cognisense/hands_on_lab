# V1C candidate integration

Base RetroGo: a9c8fb9b0b4ac4fe55f8f21f1c0f72cb2e953b24, repository luciano-cognisense/retro-go.
Apply `retrogo.patch` to a fresh checkout of that exact revision. It includes the v13 history; build with the versioned performance-v13 profile. GBSP boots with overclock level 0 (240 MHz). Actual speed requires console measurements.

Export ESP-IDF 5.3.1 and run `bash firmware/v1c/BUILD.sh /absolute/path/to/patched/retro-go` from this repository. Output: `firmware/v1c/dist/v1c.bin` and its manifest. No ROMs are bundled. Existing installed games are not part of this image.

SELECT+START opens the laboratory from RetroGo. In the laboratory menu, release the keys, then hold SELECT+START for 1.5 seconds to return. Within an activity the existing hold returns to the laboratory menu. Switching uses OTA boot selection and restart; no reflashing. NVS progress remains in hol_activity. Initial laboratory entry always opens the menu to avoid activating the GPIO48 LED while a display is connected.

## Flash layout and preserving update

The final layout keeps NVS at 0x9000/0x4000 and the entire legacy VFS at 0x4b0000/0xb50000. App slots are launcher 0x10000/0xd0000, retro-core 0xe0000/0xd0000, snes9x 0x1b0000/0xa0000, gwenesis 0x250000/0x100000, gbsp 0x350000/0xb0000, laboratory 0x400000/0xb0000. Never flash emulator updates using legacy offsets. Retro-core headroom is only 2352 bytes; future growth is blocked by packaging validation.

Generic v1c.bin is for a fresh installation: it contains empty NVS and formatted empty VFS. For an existing console, after explicit authorization:

1. `python scripts/v1c-device.py backup --port PORT --file backup.bin` (refuses existing file; creates SHA256 sidecar).
2. `python scripts/prepare-v1c-update.py --backup backup.bin --candidate firmware/v1c/dist --output preserving.bin`. This verifies the old layout and backup hash and retains NVS/VFS byte for byte. Keep this personalized image private; it may contain user games and settings.
3. Only after reviewing backup and image: `python scripts/v1c-device.py install-preserving --port PORT --file preserving.bin --acknowledge-full-flash-replacement`.
4. Recovery: the same tool with `restore --file backup.bin` and the explicit acknowledgement. Restore reinstates the entire old layout and data.

Build/package/preparation scripts never access a device. Full writes can be interrupted by power loss; retain the original backup separately. No physical read/write was performed in this campaign. Application switching and real storage consistency still require device testing.

Physical gates: boot both applications, release/hold transitions, game exit, all controls, USB HOL/1, saved progress and settings after power cycle, internal storage and SD, sound/display stability, nominal-clock GBSP in multiple games. The software build cannot certify those gates.
