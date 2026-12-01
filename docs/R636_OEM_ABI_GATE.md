# R636 offline OEM ABI inventory
Based on GitHub reference RECEIVER_START.md (luka-dev/mib2q-carplay-rgi). That reference is MU1316 and specifically says opening TCP 7000 is insufficient; the SI-owned DIO event must start the receiver. Its offsets and addresses must NOT be copied into MU1005.
R636 adds a read-only tool to inventory the four original MU1005 ELF files, record SHA-256 and check ELF32 little-endian ARM. Presence/ABI is NOT proof of a working receiver or legitimate OEM authentication. Always stop with exit 21 when files pass, 20 if missing/unsupported.
Run offline against extracted firmware: python3 tools/r636/elf_inventory.py /path/to/extracted/firmware
Run negative tests: python3 tools/r636/test_inventory.py
No flashing, patching, authentication emulation, or vehicle installation.
