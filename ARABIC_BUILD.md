# Arabic OPL Edition — TEa.G3

This branch completes the Arabic interface for the TEa.G3 OPL build. It uses Noto Sans Arabic and includes Arabic right-to-left layout plus contextual joining and Lam-Alef ligatures for Arabic letters.

## Build the PlayStation 2 application

Build in the normal PS2DEV / PS2SDK environment used by Open PS2 Loader:

```sh
make clean release
```

The Arabic edition enables `RTL=1` by default. To build without the RTL code path, explicitly override it with `make RTL=0`.

## Build the Arabic language package

```sh
make languages
bash lng_pack.sh
```

The generated archive is named `OPNPS2LD-LANGS-<version>.zip`. Its Arabic folder includes:

- `lang_Arabic.lng` — compiled Arabic interface strings.
- `font_Arabic.ttf` — Noto Sans Arabic regular UI font.
- `OFL.txt` — the font's SIL Open Font License 1.1.

The language build runs `check_arabic_translation.py` automatically. It verifies that all current OPL labels are translated, there are no English-only entries, format placeholders such as `%s` and `%d` are preserved, the locale is Arabic, and all 125 Arabic presentation-form glyphs used by the shaper are present in the font.

## Install on a PlayStation 2

1. Extract the Arabic folder from the language package.
2. Copy both `lang_Arabic.lng` and `font_Arabic.ttf` into the same OPL directory on the memory card, normally `mc0:/OPL/`.
3. Start OPL and open **Settings → Display Settings**.
4. Select **Arabic**, confirm the selection, then save the settings.

Keep the filenames unchanged. OPL looks for `font_Arabic.ttf` beside `lang_Arabic.lng`.

## Clean builds

`make realclean` removes generated language files but deliberately preserves the tracked Arabic YAML source and font. The Arabic source, font, and license are committed so the build does not need to download a separate language repository.

GitHub Actions checks both the PS2 ELF release build and the compiled Arabic language ZIP. A build is considered verified only when those jobs pass.
