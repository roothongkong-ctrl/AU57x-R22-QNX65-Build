# Independent wrapped-file audit — no vehicle release

Actual local tests against retained K0384 stock and modified files.
- Independent C decoder compiled with gcc, decoded both 3328-block wrappers to 27256372 bytes each.
- cmp matched original decoded JXE and candidate decoded JXE byte-for-byte. Stock decoded SHA256 ff56fcb45e68bbbfe1889f0b4244d80fcbdf6ed41948a0e3ed1672ef24cd5e02; candidate 29c83f9ace0b09a4c7125ff8babbc5d27ce7737d6ecb03e342a6b84d52403dd6.
- Actual stock compressed SHA256 aee761ec18c05a5410cd1dfa420bccb46db8a8f6c6753add02a9b148c4d5864b; candidate d36efc2fbead7517b331d3e69e78105492faaf52515774b2edfdaf34a6bfcb1f.
- 12 parallel subprocess interruption tests with max_workers=20: install journal, backup, stage, image, publish, installed; restore journal, restore live, remove image, remove stage, remove backup, restore done. All restored exact stock compressed SHA with no remaining lab files.
- Tests use Linux host temporary directories with fsync and atomic rename, process exit at completed boundaries, not actual power loss or QNX F3S. QNX may expose logical decompressed files rather than raw wrapper; determine correct representation before vehicle write. No device write approved.
- Native J9 graphics execution and writable mount/recovery remain unverified. NAS v3.752 SPK still required for integration. Existing website and MIB2 route untouched.
