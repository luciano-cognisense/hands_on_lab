# V1C candidate integration

Base RetroGo: a9c8fb9b0b4ac4fe55f8f21f1c0f72cb2e953b24, repository luciano-cognisense/retro-go.
Apply `retrogo.patch` to a fresh checkout of that exact revision. It includes the v13 history; build with the versioned performance-v13 profile. GBSP boots with overclock level 0 (240 MHz). Actual speed requires console measurements.

Export ESP-IDF 5.3.1 and run `bash firmware/v1c/BUILD.sh /absolute/path/to/patched/retro-go` from this repository. Output: `firmware/v1c/dist/v1c.bin` and its manifest. No ROMs are bundled. Existing installed games are not part of this image.

SELECT+START opens the laboratory from RetroGo. In the laboratory menu, release the keys, then hold SELECT+START for 1.5 seconds to return. Within an activity the existing hold returns to the laboratory menu. Switching uses OTA boot selection and restart; no reflashing. NVS progress remains in hol_activity. Initial laboratory entry always opens the menu to avoid activating the GPIO48 LED while a display is connected.

## Flash layout and migration

Emulator offsets remain unchanged. Laboratory uses ota_5 at 0xf00000, size 0x100000. VFS retains its start 0x4b0000 but shrinks to 0xa50000. Old FAT volumes MUST NOT be mounted under the new size without migration. Automatic formatting on mount failure is disabled.

A full image is for a fresh installation after a verified recovery backup. It overwrites NVS, otadata and VFS. Do not flash on a populated console without: full 16 MiB recovery dump, verified hash, logical export of internal saves/configuration/files, a separately preserved NVS copy, and explicit user authorization. Restore the old full dump to recover the old layout; copying an old FAT binary into the smaller VFS is invalid. No device writes are performed by build/package scripts.

Physical gates: boot both applications, release/hold transitions, game exit, all controls, USB HOL/1, saved progress and settings after power cycle, internal storage and SD, sound/display stability, nominal-clock GBSP in multiple games. The software build cannot certify those gates.
