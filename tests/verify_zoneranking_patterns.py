#!/usr/bin/env python3
"""Verify that the binary layout expected by ESR-ZoneRanking-Bridge matches
ZoneRankingAsi 1.4.5 (UE4SS and ASI editions share the same core).

Usage: python tests/verify_zoneranking_patterns.py <path-to-ZoneRankingAsi.asi-or-.dll>
The target file is not redistributed in this repository.
"""
import hashlib
import struct
import sys
from pathlib import Path

EXPECTED_SHA256 = "2a51122ed4cd61060b459629a9cbb204ac4b5b35470e6f4068d99f3f62cd34d2"
EXPECTED_SIZE = 1242112
EXPECTED_IMAGE_SIZE_MIN = 0x130000

PATTERNS = {
    0x19F20: "488bc4488958104889701848897820",
    0x31640: "48895c24185556574154415541564157",
    0x3DBE0: "48895c242041564881ecc000000080b9",
    0x393D0: "4055535657415441564157488dac2440",
    0x39330: "4883ec288bc28b91980800008bc8e84d",
}
SITES = [
    (0x194AE, 0x3DBE0),
    (0x1BA27, 0x3DBE0),
    (0x31C53, 0x3DBE0),
    (0x3B746, 0x3DBE0),
    (0x3B76B, 0x3DBE0),
    (0x1A9D2, 0x393D0),
    (0x1B31C, 0x393D0),
]
LANGUAGE_CODES = [
    "en", "de", "ru", "uk", "pl", "fr", "it", "pt-BR", "tr",
    "zh-Hans", "zh-Hant", "es", "es-419", "cs", "ja", "ko", "sr", "ar",
]


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: verify_zoneranking_patterns.py <ZoneRankingAsi.asi|dll>")
        return 2
    path = Path(sys.argv[1])
    data = path.read_bytes()
    ok = True

    digest = hashlib.sha256(data).hexdigest()
    print(f"file={path} size={len(data)} sha256={digest}")
    if len(data) != EXPECTED_SIZE or digest != EXPECTED_SHA256:
        print(f"FAIL unexpected build (expected size={EXPECTED_SIZE} sha256={EXPECTED_SHA256})")
        ok = False
    else:
        print("PASS exact tested ZoneRankingAsi 1.4.5 core hash")

    pe_off = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[:2] == b"MZ" and data[pe_off:pe_off + 4] == b"PE\0\0"
    nsec = struct.unpack_from("<H", data, pe_off + 6)[0]
    opt = pe_off + 24
    assert struct.unpack_from("<H", data, opt)[0] == 0x20B
    size_of_image = struct.unpack_from("<I", data, opt + 56)[0]
    print(f"image_size=0x{size_of_image:x}")
    if size_of_image < EXPECTED_IMAGE_SIZE_MIN:
        print("FAIL image size smaller than expected language-table range")
        ok = False
    sec = opt + 240
    sections = []
    for i in range(nsec):
        o = sec + i * 40
        name = data[o:o + 8].rstrip(b"\0").decode("ascii", "replace")
        vs, va, rs, ro = struct.unpack_from("<IIII", data, o + 8)
        sections.append((name, va, vs, ro, rs))

    def rva_to_off(rva: int):
        for _, va, vs, ro, rs in sections:
            if va <= rva < va + max(vs, rs):
                return rva - va + ro
        return None

    for rva, expected_hex in PATTERNS.items():
        off = rva_to_off(rva)
        actual = data[off:off + len(expected_hex) // 2].hex() if off is not None else ""
        passed = actual == expected_hex
        print(f"{'PASS' if passed else 'FAIL'} pattern 0x{rva:x} {actual}")
        ok &= passed

    for site, target in SITES:
        off = rva_to_off(site)
        if off is None:
            print(f"FAIL site 0x{site:x} outside sections")
            ok = False
            continue
        opcode = data[off]
        rel = struct.unpack_from("<i", data, off + 1)[0]
        actual_target = (site + 5 + rel) & 0xFFFFFFFF
        passed = opcode == 0xE8 and actual_target == target
        print(f"{'PASS' if passed else 'FAIL'} site 0x{site:x} E8->0x{actual_target:x} expected 0x{target:x}")
        ok &= passed

    image_base = 0x180000000
    for index, expected in enumerate(LANGUAGE_CODES):
        off = rva_to_off(0xFFF40 + index * 0x140)
        ptr = struct.unpack_from("<Q", data, off)[0]
        ptr_rva = ptr - image_base
        str_off = rva_to_off(ptr_rva)
        actual = data[str_off:data.index(b"\0", str_off)].decode("ascii", "replace")
        passed = actual == expected
        print(f"{'PASS' if passed else 'FAIL'} language_block[{index}]={actual} expected={expected}")
        ok &= passed

    print("RESULT", "PASS" if ok else "FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
