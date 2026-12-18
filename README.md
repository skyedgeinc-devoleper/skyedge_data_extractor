# SkyEdge Data Extractor 27.1E Beta 2

C/GTK3 port of the extraction routines found in SkyEdge Data Extractor 27 Engineering 27.1E.

## Ported modules

- `multiext`: scans raw input for JPEG SOI/EOI markers and writes carved JPEG files.
- `multiextV2`: invokes Binwalk recursive carving for JPEG/PNG/BMP.
- `extforabl`: uses Binwalk to locate UEFI PI Firmware Volumes, cuts FV ranges, invokes Binwalk extraction, then carves JPEG/PNG/BMP recursively.
- `bootext`: preserves the original script's signature-based component carving for zImage, ANDROID!, gzip initrd, CPIO and LZ4 markers. It is not a full Android boot image parser.
- `recext`: invokes `abootimg -x`, then handles ramdisk/initrd output and attempts gzip/LZ4 and CPIO extraction.
- `Universal scan`: scans arbitrary binary input for embedded PNG, JPEG, GIF, BMP, PDF, ZIP, 7z and GZIP data. GZIP streams are decompressed. ELF, PE and Mach-O executables are identified as machine-code files rather than reported as empty. Unknown formats receive a separate diagnostic.

The default compiled executable is named `sk-data-ext`.

The general archive path remains available through libarchive and the basic Android boot parser.

## Build dependencies

GTK 3, GLib, libarchive, zlib, GCC/Clang and pkg-config. Optional external programs used by individual modules: `binwalk`, `abootimg`, `gzip`, `lz4`, `cpio`. Missing optional programs cause the corresponding module to report an error; they are not silently emulated.

Build: `make`

Linux: install development packages for GTK3, libarchive and zlib. Windows: use MSYS2 MinGW-w64 with GTK3/libarchive/zlib development packages and the optional command-line tools in PATH.

## Porting notes and limitations

This is a C port of the source scripts' actual workflows, not a feature-equivalent rewrite of every third-party dependency. The source `extforabl.py` used Pillow to verify image integrity; this C port performs signature/range-based carving and does not include Pillow-equivalent full image validation. The original scripts' rough signature heuristics are retained where practical. `bootext` continues to carve from signatures rather than parse every Android boot header generation. `recext` depends on `abootimg` and external decompression tools. Review extracted files before using them.
