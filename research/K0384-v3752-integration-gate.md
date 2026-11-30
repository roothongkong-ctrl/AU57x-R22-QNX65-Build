# K0384 / NAS v3.752 integration handoff — research only

## Verified local stock evidence
- metainfo2.txt: release HN+_CN_AU3G_K0384, region China, variant 9498.
- EFS 41/51 SHA-256 identical: 7089973c39cb8ad4e2eded2f5fd32d2bb0ff92a88c07a3945ae6002ef371b668.
- Exact F3S path: /mnt/efs-system/lsd/images/HMIMediaD4/28426.png; 799x278 RGB; size 96895; SHA-256 85163a44b294c6e107e6646582800d784517a35118a88436f2cf5a539fc09074.
- The extracted lsd.jxe ZIP contains 386 entries and testzip() returned None.
- rom.classes includes a contiguous ascending table of 89 pairs of little-endian uint32 (ID, 1) at offsets 0x186132c..0x18615ec (inclusive pair starts); 13 IDs correspond to existing HMIMediaD4 PNGs, including 28426 at 0x1861554. Of the 13, only 28426 has width >500 and height >1. ID 28426 has one exact numbered PNG path in the recovered filesystem. This strengthens the candidate, but does not establish which live screen uses it.
- The embedded HMIMediaD4/images.chk contains 158 IDs; 111 are absent from the recovered media PNG paths, only three recorded sizes match. 28426 is absent. Do not infer that the checksum file can simply be ignored or patched.
- A separate little-endian occurrence at 0x16e79b8 sits in a table-like region; semantics unresolved.
- Existing MIB2 stock resource uses content.kzb instead; retain its existing release path and scripts.

## Integration contract
- Base: actual NAS v3.752 SPK required before production changes; v3.753 is proposed, not released.
- Shared upload/crop UI, unchanged existing passwords/permissions, K1006-2 selection, existing mh.zip and hf.zip names.
- Add distinct legacy route for exact train HN+_CN_AU3G_K0384 and verified resource fingerprints, not for arbitrary HN+R or other 3G releases.
- Candidate crop 799x278; do not advertise full 800x480 background support.
- Legacy install generation remains disabled until actual display binding, installation mechanism, writable mount behavior, recovery and device verification are established. No flash image or startup script modifications in this research step.
- No production website changes or runnable vehicle package generated.
- Prior 20/20 prototype checks: run 46474544155. They are not a live renderer test.
