# K0384 original SD launcher evidence
New actual local tests using retained original archive; no new firmware download.
- Variant 41 IFS: 37254070 bytes, archive CRC 11f9db27, SHA256 28cc4dc7cf0f4edbc7887911907d33d9bd90d6b64370b9d8e8c397e79a819042.
- Variant 51 IFS: 37255937 bytes, archive CRC 0ce42984, SHA256 63c39f7d278e4684bd946d281e06a8f3eaa24fed28e0af2f30416561963c6006.
- Both decompressed using bounded liblzo2 safe decoder in two parallel tasks, 571 chunks each, declared imagefs size 83455740 bytes and stream consumed exactly to end. Startup size 53512. Initial 4MiB chunk cap failed; adjusted to bounded declared remaining size, both passed.
- Decoded IFS SHA256: 41 89140d103924a3c79d2e808f139aa3bd9ab0c2a613bb304a0fce127cdffb6518; 51 f5ccaa38735eadbaa9636d032eef3ab2e479c8df142d5125686a93dffabe09ec.
- Extracted from real directory entry /mnt/ifs-root/bin/proc_scriptlauncher: imagefs-relative offset 0x15fef8, actual decoded offset 0x16d000, 17600 bytes. ELF32 little-endian SH4. Both binaries byte-identical SHA256 69103327475637a101ec8c3bc7f2a6609674ec7259316bb68a9a8d29b6555913.
- Both contain exact strings copie_scr.sh, copie_scr_.sh, script_decoder, /dev/medialauncher, /bin/ksh and /HBpersistence/copie_scr.sh. This establishes that the expected launcher exists on this exact train, rather than merely on other MMI3G firmwares. Execution, decoding compatibility, mount state and native rendering not yet verified.
- No firmware or NAS changes; no executable vehicle installer released. Next gate: validate a read-only diagnostic using the exact launcher, then use the confirmed target file representation and recovery prerequisites to decide whether to release a candidate. NAS v3.752 source still required for site integration.
