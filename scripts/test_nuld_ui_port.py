from __future__ import annotations

import unittest
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]


class NuldUiPortRegressionTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.menus = (ROOT / "src" / "menusys.c").read_text(encoding="utf-8")
        cls.port = (ROOT / "src" / "nuld_ui_port.c").read_text(encoding="utf-8")
        cls.themes = (ROOT / "src" / "themes.c").read_text(encoding="utf-8")

    def test_main_menu_checks_selected_menu_before_dereferencing(self) -> None:
        start = self.menus.index("void menuRenderMain(void)")
        end = self.menus.index("void menuHandleInputMain()", start)
        block = self.menus[start:end]
        guard = block.index("selected_item == NULL || selected_item->item == NULL")
        dereference = block.index("list = (item_list_t *)selected_item->item->userdata")
        self.assertLess(guard, dereference)

    def test_nuld_layer_owns_empty_games_state(self) -> None:
        self.assertIn("if (gPS5ActiveTab == 0)", self.menus)
        self.assertIn("NO GAMES FOUND", self.port)
        self.assertIn("current != NULL &&", self.port)


    def test_background_pattern_is_selected_by_palette_not_frame_number(self) -> None:
        self.assertIn("switch (themeId)", self.port)
        self.assertNotIn("switch (frame % 12)", self.port)
        self.assertIn("nuldDrawBackground(t, w, h, themeId, frame);", self.port)

    def test_all_nuld_palettes_are_available_in_opl_theme_selector(self) -> None:
        self.assertIn("thmAddNuldPalettes();", self.themes)
        self.assertIn("nuldUiPaletteCount()", self.themes)
        self.assertIn('"NULD - %s"', self.themes)

    def test_theme_cleanup_skips_builtin_palette_entries(self) -> None:
        self.assertIn("themes[i].filePath != NULL", self.themes)

    def test_play_hint_uses_opl_confirm_button_setting(self) -> None:
        self.assertIn("gSelectButton == KEY_CIRCLE", self.port)
        self.assertIn("actionHint", self.port)

    def test_nuld_library_strip_uses_opl_submenu_and_artwork_resolver(self) -> None:
        self.assertIn("nuldDrawCarousel(menu, current", self.port)
        self.assertIn("nuldDrawSelectedGameArtwork(menu, candidate", self.port)

    def test_nuld_carousel_uses_opl_availability_and_alphabet_filters(self) -> None:
        self.assertIn("nuldIsGameItemVisible(menu, candidate)", self.port)
        self.assertIn("themeGameItemIsAvailable(menu->item->userdata, item->item.id)", self.themes)
        self.assertIn("ps5TitleMatchesAlpha(title, gPS5AlphaIdx)", self.themes)


if __name__ == "__main__":
    unittest.main()
