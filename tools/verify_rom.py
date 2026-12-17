#!/usr/bin/env python3
"""Check that a file is the Friday the 13th (USA) NES ROM this port was built for.

Usage:
    python tools/verify_rom.py "C:/path/Friday the 13th (USA).nes"

Checks the file size, the iNES/NES 2.0 header (mapper 3 CNROM, 32 KiB PRG,
32 KiB CHR ROM, vertical mirroring, no battery), and the CRC32/SHA-256 of the
whole file and of the cartridge payload (the bytes after the 16-byte header).
Prints a short report and exits 0 when the ROM matches, 1 otherwise.
"""
from __future__ import annotations

import hashlib
import sys
import zlib
from pathlib import Path

EXPECTED_SIZE = 65552
EXPECTED_FILE_CRC32 = 0xDF4D7414
EXPECTED_PAYLOAD_CRC32 = 0xBEB15855
EXPECTED_PAYLOAD_SHA256 = "7e94b4fe8c33439779bb653d007ba4678dd589636ffbc87d1535629578a64d5e"


def main() -> int:
    if len(sys.argv) != 2:
        print(__doc__.strip())
        return 1
    path = Path(sys.argv[1])
    if not path.is_file():
        print(f"error: no such file: {path}")
        return 1
    data = path.read_bytes()
    problems: list[str] = []
    if len(data) != EXPECTED_SIZE:
        problems.append(f"size is {len(data)}, expected {EXPECTED_SIZE}")
    if len(data) < 16 or data[:4] != b"NES\x1a":
        problems.append("no iNES header (first 4 bytes must be NES\\x1a)")
        print("\n".join(problems))
        return 1
    header, payload = data[:16], data[16:]
    mapper = ((header[6] >> 4) & 0x0F) | (header[7] & 0xF0)
    nes2 = (header[7] & 0x0C) == 0x08
    prg_16k = header[4]
    chr_8k = header[5]
    mirroring = "vertical" if header[6] & 1 else "horizontal"
    battery = bool(header[6] & 2)
    if mapper != 3:
        problems.append(f"mapper is {mapper}, expected 3 (CNROM)")
    if prg_16k != 2:
        problems.append(f"PRG size is {prg_16k * 16} KiB, expected 32 KiB")
    if chr_8k != 4:
        problems.append(f"CHR size is {chr_8k * 8} KiB, expected 32 KiB")
    if mirroring != "vertical":
        problems.append(f"mirroring is {mirroring}, expected vertical")
    if battery:
        problems.append("battery flag is set, expected none")
    file_crc = zlib.crc32(data) & 0xFFFFFFFF
    payload_crc = zlib.crc32(payload) & 0xFFFFFFFF
    if file_crc != EXPECTED_FILE_CRC32:
        problems.append(f"file CRC32 is {file_crc:08x}, expected {EXPECTED_FILE_CRC32:08x}")
    if payload_crc != EXPECTED_PAYLOAD_CRC32:
        problems.append(f"payload CRC32 is {payload_crc:08x}, expected {EXPECTED_PAYLOAD_CRC32:08x}")
    payload_sha = hashlib.sha256(payload).hexdigest()
    if payload_sha != EXPECTED_PAYLOAD_SHA256:
        problems.append(f"payload SHA-256 is {payload_sha}, expected {EXPECTED_PAYLOAD_SHA256}")
    print(f"file: {path}")
    print(f"size: {len(data)} bytes; header: {'NES 2.0' if nes2 else 'iNES'}; mapper: {mapper} (CNROM)")
    print(f"PRG: {prg_16k * 16} KiB; CHR: {chr_8k * 8} KiB; mirroring: {mirroring}; battery: {battery}")
    print(f"file CRC32: {file_crc:08x}; payload CRC32: {payload_crc:08x}; payload SHA-256: {payload_sha}")
    if problems:
        print("NOT the supported ROM:")
        for p in problems:
            print(f"  - {p}")
        return 1
    print("OK: this is the supported Friday the 13th (USA) ROM.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
