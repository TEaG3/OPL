#!/usr/bin/env python3
"""Fail the OPL build if its Arabic language pack is incomplete or loses placeholders."""
from __future__ import annotations

import re
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parent
BASE = yaml.safe_load((ROOT / "lng_tmpl" / "_base.yml").read_text(encoding="utf-8"))
ARABIC_PATH = ROOT / "lng_src" / "Arabic.yml"
FONT_PATH = ROOT / "lng_src" / "thirdparty" / "font_Arabic.ttf"

if not ARABIC_PATH.is_file() or not FONT_PATH.is_file() or FONT_PATH.stat().st_size == 0:
    raise SystemExit("Arabic source or Arabic font is missing; make clean must preserve tracked language assets")

arabic = yaml.safe_load(ARABIC_PATH.read_text(encoding="utf-8"))
base_strings = {item["label"]: item["string"] for item in BASE["gui_strings"]}
translations = arabic.get("translations", {})
missing = sorted(set(base_strings) - set(translations))
extra = sorted(set(translations) - set(base_strings) - {"ON", "OFF", "YES", "NO"})
untranslated = sorted(
    key for key, value in translations.items()
    if isinstance(value, list) and value and value[0] in {"untranslated", "same"}
)
empty = sorted(key for key, value in translations.items() if not isinstance(value, str) or not value.strip())
wrong_locale = translations.get("LOCALE") != "Arabic"
latin_only = sorted(
    key for key, value in translations.items()
    if key != "LOCALE" and isinstance(value, str)
    and not re.search(r"[\u0600-\u06FF]", value)
)

def font_has_codepoint(font_data: bytes, codepoint: int) -> bool:
    """Check TrueType cmap format 4/12 without adding a fontTools dependency."""
    def u16(offset: int) -> int:
        return int.from_bytes(font_data[offset:offset + 2], "big")

    def u32(offset: int) -> int:
        return int.from_bytes(font_data[offset:offset + 4], "big")

    cmap_offset = None
    for index in range(u16(4)):
        record = 12 + index * 16
        if font_data[record:record + 4] == b"cmap":
            cmap_offset = u32(record + 8)
            break
    if cmap_offset is None:
        return False

    for index in range(u16(cmap_offset + 2)):
        record = cmap_offset + 4 + index * 8
        subtable = cmap_offset + u32(record + 4)
        format_id = u16(subtable)

        if format_id == 12:
            for group_index in range(u32(subtable + 12)):
                group = subtable + 16 + group_index * 12
                first = u32(group)
                last = u32(group + 4)
                first_glyph = u32(group + 8)
                if first <= codepoint <= last:
                    return first_glyph + codepoint - first != 0

        elif format_id == 4 and codepoint <= 0xFFFF:
            segment_count = u16(subtable + 6) // 2
            end_codes = subtable + 14
            start_codes = end_codes + segment_count * 2 + 2
            deltas = start_codes + segment_count * 2
            range_offsets = deltas + segment_count * 2

            for segment in range(segment_count):
                last = u16(end_codes + segment * 2)
                first = u16(start_codes + segment * 2)
                if first <= codepoint <= last:
                    delta = int.from_bytes(
                        font_data[deltas + segment * 2:deltas + segment * 2 + 2],
                        "big",
                        signed=True,
                    )
                    range_offset = u16(range_offsets + segment * 2)
                    if range_offset == 0:
                        glyph = (codepoint + delta) & 0xFFFF
                    else:
                        glyph_offset = range_offsets + segment * 2 + range_offset + 2 * (codepoint - first)
                        glyph = u16(glyph_offset)
                        if glyph:
                            glyph = (glyph + delta) & 0xFFFF
                    if glyph:
                        return True

    return False


font_data = FONT_PATH.read_bytes()
missing_arabic_forms = [
    codepoint for codepoint in range(0xFE80, 0xFEFD)
    if not font_has_codepoint(font_data, codepoint)
]
if missing_arabic_forms:
    missing_text = ", ".join(f"U+{codepoint:04X}" for codepoint in missing_arabic_forms)
    raise SystemExit(f"Arabic font is missing contextual presentation glyphs: {missing_text}")


def placeholders(value: str) -> list[str]:
    return re.findall(r"%(?:[-+#0-9.*]*[hlzjtL]*)?[diuoxXfFeEgGaAcsp]", value)

placeholder_mismatches = []
for key, original in base_strings.items():
    translated = translations.get(key)
    if isinstance(translated, list):
        translated = translated[-1].get("original", "") if translated else ""
    if isinstance(translated, str) and placeholders(original) != placeholders(translated):
        placeholder_mismatches.append(key)

if missing or extra or untranslated or empty or wrong_locale or latin_only or placeholder_mismatches:
    raise SystemExit(
        "Arabic OPL translation check failed: "
        f"missing={missing}, extra={extra}, untranslated={untranslated}, "
        f"empty={empty}, wrong_locale={wrong_locale}, latin_only={latin_only}, "
        f"placeholder_mismatches={placeholder_mismatches}"
    )

print(
    f"Arabic OPL translation: {len(base_strings)}/{len(base_strings)} strings, "
    "0 untranslated, no English-only entries, placeholders preserved, Arabic presentation glyphs present"
)
