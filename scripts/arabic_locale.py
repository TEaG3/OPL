"""Shared locale-name validation for the Arabic OPL language pack."""

ARABIC_LOCALE_NAMES = frozenset({"Arabic", "العربية"})


def is_arabic_locale(value: object) -> bool:
    return isinstance(value, str) and value in ARABIC_LOCALE_NAMES
