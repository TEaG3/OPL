from __future__ import annotations

import unittest
from pathlib import Path

import yaml

from scripts.arabic_locale import is_arabic_locale


ROOT = Path(__file__).resolve().parents[1]


class ArabicLocaleTests(unittest.TestCase):
    def test_accepts_legacy_and_arabic_script_names(self) -> None:
        self.assertTrue(is_arabic_locale("Arabic"))
        self.assertTrue(is_arabic_locale("العربية"))

    def test_rejects_other_or_missing_locale(self) -> None:
        self.assertFalse(is_arabic_locale("English"))
        self.assertFalse(is_arabic_locale(None))

    def test_language_pack_declares_arabic_at_document_root(self) -> None:
        document = yaml.safe_load((ROOT / "lng_src" / "Arabic.yml").read_text(encoding="utf-8"))
        translations = document.get("translations", {})
        self.assertTrue(is_arabic_locale(translations.get("LOCALE")))


if __name__ == "__main__":
    unittest.main()
