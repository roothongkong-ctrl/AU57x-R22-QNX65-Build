# K0384 screen-binding audit — read only

Supersedes the inferred ordinary music-background candidate in K0384-v3752-integration-gate.md. No installer is approved.

- Read actual retained K0384 EFS and extracted lsd.jxe (ZIP integrity test passed). J9 ROM header has 5,431 class TOC entries. Parsed self-relative class pointers and method boundaries following the public luka-dev/jxe2jar src/jxe.py layout.
- The two previous 32-bit little-endian 28426 occurrences at 0x1861554 and 0x16e79b8 are inside de/audi/atip/sds/GCFContainer and de/audi/tghu/navasia/app/NavAsiaModelBank respectively. They do not prove image binding.
- Direct 16-bit literal sequence `11 0a 6f` at ROM offset 0xfce187 occurs in de/audi/tghu/media/hmi/d4/MediaScreenBag4.tvPlayRadio, method bytecode 0xfce0f8..0xfce964, surrounded by array initialization instructions. This is evidence for a TV-radio screen graphic, not ordinary music playback. The file is HMIMediaD4/28426.png, 799x278. Do not treat it as a normal music wallpaper target.
- Scanned 648 methods in MediaScreenBag and MediaScreenFactory classes (176 ScreenBag methods) against exact PNG inventory for candidate 16-bit literal references. cdaMain, cdaMainNoSubtitle, mediaMvAuxMain, mediaMvDdtCoverFlow and mediaMvDdtCoverFlowList had no direct matching PNG literals of width >=500 and height >=100; wizard screens reference shared HMISystemD4/9418 and 9420. This is a pattern scan, not a complete disassembly or proof no indirect background exists.
- Factory lsd.sh and lsd_production.sh specify -DImageRoot=/lsd/images. Development and mediadisk startup scripts contain writable-mount commands; this is not proof of safe production writes. Factory delete-image-cache.sh concerns picture-viewer cache, not HMI textures. Do not use it for this change.
- Next: trace common screen/widget background renderer and distinguish source-specific media screens; use a scoped image-layer adapter only if needed. Preserve existing K1006-2 implementation, do not generate install packages until target and recovery verified. NAS v3.752 SPK still unavailable in current research context.

Source for ROM structure: https://github.com/luka-dev/jxe2jar/blob/master/src/jxe.py
