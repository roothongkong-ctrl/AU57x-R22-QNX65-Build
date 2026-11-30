# K0384 music skin research (read-only)

Source: retained Audi-K0384-original artifact 15349948635, run 46358088503. Both MU9498 efs-system variants were decoded and compared byte-for-byte in the research container.

- 41 and 51: 49,283,072 bytes each; SHA-256 `7089973c39cb8ad4e2eded2f5fd32d2bb0ff92a88c07a3945ae6002ef371b668`; cmp equal.
- 2,619 directly contiguous PNG files validated by PNG chunk CRC and PIL verify (not a full filesystem extraction; fragmented files may be omitted).
- Directory entry `HMIMediaD4` at image offset 11499668, next directory `HMINavAsiaD4` at 11536824. The 48 named PNG entries in this span are mostly small UI assets, including 98093.png (245x1), 98094.png (1x1), 98126.png (1x1), 98127.png (25x372), 98128.png (800x53). No full-size 800x480 image was found in this span. The scan does not establish the actual background rendering binding or fully reconstruct the filesystem tree.
- Full-size image candidates elsewhere include vehicle graphics and splash screens; do not replace based on size alone.
- Firmware identity does not prove installer compatibility. Existing MIB2 K1006-2 uses content.kzb, unlike the extracted legacy image resources. Reuse website image processing; do not apply MIB2 startup modifications to K0384. Next: resolve the media renderer's resource binding; verify exact original path and recovery before producing a package. No device write, no production changes.
