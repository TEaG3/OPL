# Arabic Edition

This repository includes an Arabic OPL language source and its matching DejaVu Sans font.

## Build

Use the normal PS2SDK / PS2DEV build environment used by the upstream Open PS2 Loader project:

```sh
make clean release
```

The default build sets `RTL=1` so OPL compiles its right-to-left text-rendering path. You can explicitly override that setting with `make RTL=0` when producing a non-Arabic build.

To build the separate Arabic language package:

```sh
make languages
bash lng_pack.sh
```

The package is written as `OPNPS2LD-LANGS-<version>.zip`. Its Arabic folder contains:

- `lang_Arabic.lng` — compiled interface translations.
- `font_Arabic.ttf` — the matching Arabic-capable UI font.
- `LICENSE-DejaVu.txt` — the font redistribution license.

## Install on the console

1. Extract the Arabic folder from the language package.
2. Copy both `lang_Arabic.lng` and `font_Arabic.ttf` into the same OPL folder on the memory card (normally `mc0:/OPL/`).
3. Start OPL and open **Settings → Display Settings**.
4. Select **Arabic** as the language, confirm, then save the settings.

Keep the font filename unchanged: OPL looks for `font_Arabic.ttf` next to `lang_Arabic.lng`.

## Clean builds

`make realclean` removes generated language files but deliberately preserves the committed Arabic YAML source and font. The Arabic source and font are kept in `lng_src/` so a clean checkout can build the Arabic package without downloading another language repository.

GitHub Actions runs two checks for changes to the Arabic build inputs: a PS2 ELF release build using the upstream OPL build container, and a language-pack build that verifies both the compiled `.lng` file and Arabic TTF are present in the generated ZIP.
