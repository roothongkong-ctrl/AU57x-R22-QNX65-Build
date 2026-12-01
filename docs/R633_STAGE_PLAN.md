# R633 staged wireless CarPlay development (NOT flashable)
Target: Audi AU57x MU1005 QNX 6.5. Preserve working wired CarPlay.
Stages: 0 verify firmware and stock backup; 1 original iAP2 config transaction; 2 OEM MFi authentication; 3 OEM receiver launch; 4 wireless reconnect; 5 wired regression and byte-exact restore.
No stage may claim PASS without actual observed evidence. STOP on missing binaries, unknown hashes, unsupported interfaces or failed stage. Do not install other firmware binaries. The car UI constraint: attempt CarPlay before entering green screen for post-connection collection.
Current status: stages 2-4 UNIMPLEMENTED, no verified vehicle installation package.
