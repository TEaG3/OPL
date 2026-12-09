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
        self.assertIn("menu_list_t *render_item = selected_item;", block)
        self.assertIn("if (selected_item == NULL || selected_item->item == NULL)", self.menus)
        guard = block.index("if (render_item == NULL || render_item->item == NULL)")
        dereference = block.index("render_item->item->userdata", guard)
        self.assertLess(guard, dereference)

    def test_nuld_layer_owns_empty_games_state(self) -> None:
        self.assertIn("if (gPS5ActiveTab == 0)", self.menus)
        self.assertIn("NO GAMES FOUND", self.port)
        self.assertIn("current != NULL &&", self.port)
        self.assertIn("nuldUiRenderAdapter(", self.menus)

    def test_nuld_adapter_is_called_once_from_native_items_list_render(self) -> None:
        self.assertEqual(self.menus.count("nuldUiRenderAdapter("), 1)
        self.assertEqual(self.themes.count("nuldUiRenderAdapter("), 0)
        start = self.menus.index("void menuRenderMain(void)")
        end = self.menus.index("void menuHandleInputMain()", start)
        render_block = self.menus[start:end]
        self.assertIn("nuldUiRenderAdapter(", render_block)
        self.assertIn("drawPS5Launcher(menu, item, elem);", self.themes)

    def test_developer_credit_uses_the_agreed_single_centered_line(self) -> None:
        self.assertIn('"تعريب المطور العراقي"', self.port)
        self.assertIn('"—"', self.port)
        self.assertIn('"TEa.G3"', self.port)
        self.assertIn("creditX = (w - creditWidth) / 2", self.port)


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

    def test_game_position_counter_uses_the_same_filters_as_the_carousel(self) -> None:
        start = self.port.index("static int nuldListPosition")
        end = self.port.index("\nstatic int nuldTag", start)
        block = self.port[start:end]
        self.assertIn("applyGameFilters && !nuldIsGameItemVisible(menu, it)", block)
        self.assertIn("nuldListPosition(menu, current, &total, !appMode)", self.port)
        self.assertNotIn("position = 1", self.port)

    def test_selected_cover_uses_lightweight_frame_driven_animation(self) -> None:
        self.assertIn("static unsigned nuldFocusPulse(int frame)", self.port)
        self.assertIn("int phase = frame % 96", self.port)
        self.assertIn("nuldFocusPulse(frame)", self.port)
        self.assertIn("int bob = (frame / 4) % 16", self.port)
        self.assertIn("nuldDrawChrome(t, x, y, cardW, cardH, distance == 0, frame)", self.port)

    def test_footer_hints_match_native_opl_controls(self) -> None:
        self.assertIn('"L1 / R1  التبويبات · ↑ / ↓ الحروف"', self.port)
        self.assertIn('"◀ / ▶  الألعاب"', self.port)
        self.assertIn('"L1 / R1 TABS · UP / DOWN A-Z"', self.port)
        self.assertIn('"LEFT / RIGHT GAMES"', self.port)
        self.assertIn("gSelectButton == KEY_CIRCLE", self.port)
        self.assertIn("actionHint", self.port)

    def test_nuld_library_strip_uses_seven_opl_backed_curved_covers(self) -> None:
        self.assertIn("for (distance = 3; distance >= 0; distance--)", self.port)
        self.assertIn("nuldDrawCarousel(menu, current", self.port)
        self.assertIn("nuldDrawSelectedGameArtwork(menu, candidate", self.port)
        self.assertIn("screenW / 2", self.port)
        self.assertIn("y = top - distance * 5", self.port)
        self.assertIn("rmDrawLine(x - 2, y - 2, x + w + 2, y - 2", self.port)
        self.assertIn("rmDrawRoundedRectWide(x - 4, y - 4, cardW + 8, cardH + 8", self.port)
        self.assertIn("carouselTop = (h * 36) / 100", self.port)
        self.assertIn("selectedTitleY = (h * 75) / 100", self.port)
        self.assertIn("progressY = (h * 82) / 100", self.port)
        self.assertIn("nuldTextBox(titleFont, pad + 8, selectedTitleY", self.port)
        self.assertIn("static void nuldDrawGlassRim(int w, int h, int frame)", self.port)
        self.assertIn("nuldDrawGlassRim(w, h, frame);", self.port)
        self.assertIn("nuldRgbToGs(0x9B83FF", self.port)

    def test_nuld_carousel_uses_opl_availability_and_alphabet_filters(self) -> None:
        self.assertIn("nuldIsGameItemVisible(menu, candidate)", self.port)
        self.assertIn("themeGameItemIsAvailable(menu->item->userdata, item->item.id)", self.themes)
        self.assertIn("ps5TitleMatchesAlpha(title, gPS5AlphaIdx)", self.themes)


if __name__ == "__main__":
    unittest.main()
