# Reuse boundary and exact boot-info blocker
Reviewed actual K1006-2 GitHub job results:
- 46164925808 R39: real QNX ARM boot and native checksum/filesystem capability probe passed.
- 46166662080 R42C: exact stock JXE/background fingerprints and startup edit audit passed.
- 46421252129 R86: original app70 extraction and dynamic background algorithm passed.
- 46166428802 R42B: original J9 startup in disposable QNX guest failed; do not treat this as native HMI pass.
Reuse website v3.753 unchanged, its image normalization, transaction/recovery contract, manual SD UX, exact stock fingerprint gates and test methodology. Do not reuse ARM binaries, MIB2-specific file paths, content.kzb or SHA1 SWDL metadata on SH4.

New real local QMP probes (2 parallel workers) reused the already built cloud emulator artifact 15411242174 (revision d0ba8689e5b9431e64e6892f89ae91873833dfb3) and both unchanged stock IFS carriers. Both guests paused at PC 0x88015a1e (prior confirmed "No memory configured!" loop). Physical memory inspection returned identical values:
- 0x0801cf2c = 0x88010000 (boot-info pointer).
- 0x0801cda4 = 0 (RAM override).
- 0x08010040 through 0x0801004f = sixteen zero bytes.
Actual stock lookup function at 0x88017160 reads the boot-info pointer and begins scanning at header+64; trace shows first record length zero, lookup returns zero. Stock startup tries type 0x8004 and legacy type 1 before failure. This identifies missing startup information in the emulator, not a failed wallpaper package.
Checked archive index: 17 files under MU9498, including original root/emergency IFS, EFS and FPGA files and scripts/tools. No separately named main-unit IPL image. This does not exclude embedded boot code or other sources.
No arbitrary memory values injected, no OEM file modified. Next: derive correct startup record layout and board memory map from verified startup code/reference IPL, supply through emulator-only boot setup, then require actual kernel/J9 startup evidence. No release until target-specific SWDL installation, rendering and restore pass. No production website changes.
