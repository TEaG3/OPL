#include "include/opl.h"
#include "include/menusys.h"
#include "include/themes.h"
#include "include/renderman.h"
#include "include/fntsys.h"
#include "include/lang.h"
#include "include/gui.h"
#include "include/pad.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

/*
 * NULD presentation port for the native OPL renderer.
 *
 * This is deliberately NOT a second launcher and does not scan devices.
 * menuRenderMain() remains the entry point; OPL owns the catalog, current
 * item, artwork cache, input, source resolution and launch callbacks.
 *
 * The palette and theme vocabulary below are taken from NULD's theme system
 * (theme.h/themes.c) and adapted to RenderMan primitives. The original NULD
 * launcher graphics backend is not linked: its standalone launcher.c/gfx
 * engine would create a second catalog and a second launch path.
 */

typedef struct {
    const char *key;
    const char *name;
    unsigned bg, panel, row, edge, dim, text, text2, label, accent, steel, inv;
    unsigned flags;
} nuld_theme_t;

enum {
    NTF_CHROME = 1,
    NTF_GHOST = 2,
    NTF_FLAT = 4,
    NTF_ACCENT = 8,
    NTF_MONO = 16,
    NTF_MARK = 32,
    NTF_PIANO = 64
};

static const nuld_theme_t nuldThemes[] = {
    {"torres",     "Torres",     0x01030F, 0x050C2E, 0x16296B, 0x4962A5, 0x3A4A80, 0xE8EEFF, 0xC3D0F5, 0xA6B8EA, 0x8FD8FF, 0x13235A, 0x031236, NTF_PIANO},
    {"classic",    "Classic",    0x05070B, 0x0C0E12, 0x161A21, 0x2A303A, 0x4A515C, 0xF4F4F0, 0xA9B0BA, 0x8E969F, 0xB9E640, 0x2A3038, 0x05070B, NTF_MARK},
    {"cristal",    "Cristal",    0x0B0A14, 0x15122A, 0x2E2A48, 0x6A6880, 0x4A4860, 0xFFFFFF, 0xEFECF6, 0xDAD5E8, 0xFFB454, 0x26233A, 0x15101F, NTF_ACCENT},
    {"aurora",     "Aurora",     0x03050F, 0x080C1A, 0x18233F, 0x3A4058, 0x39405C, 0xEEF2FF, 0xCBD2EC, 0xAEB7D6, 0x7CF5D6, 0x121A30, 0x070A14, NTF_PIANO},
    {"liquid",     "Liquid",     0x050E24, 0x1A1440, 0x3A3470, 0x9A94C0, 0x6A6590, 0xFFFFFF, 0xF0EDFA, 0xD6D6F0, 0x7FF0E0, 0x3A3560, 0x0B1F45, NTF_ACCENT},
    {"onda",       "Onda",       0x101622, 0x0A0E18, 0x2A3244, 0x8A90A0, 0x5A6070, 0xFFFFFF, 0xEEF1F8, 0xD5DBEA, 0xFFFFFF, 0x303848, 0x101622, NTF_PIANO},
    {"orbit",      "Orbit",      0x04060E, 0x0D1736, 0x1B3050, 0x3C6A8C, 0x3A4670, 0xEEF3FF, 0xC4CFEA, 0xA9B6D3, 0x5FD8FF, 0x16224A, 0x04060E, NTF_ACCENT},
    {"techstep",   "Techstep",   0x090909, 0x121212, 0x242420, 0xF4F4F0, 0x6A6A62, 0xF4F4F0, 0xF4F4F0, 0xB8B8B0, 0xD7FF3F, 0x2A2A26, 0x090909, NTF_FLAT},
    {"wireframe",  "Wireframe",  0x00030A, 0x00080E, 0x0A2A34, 0x1C7384, 0x2A5560, 0xE8FBFF, 0xB6E6F0, 0x8CC7D4, 0x39E6FF, 0x0A2630, 0x00090C, NTF_PIANO},
    {"neuro",      "Neuro",      0x0B0A0A, 0x131211, 0x1D1A18, 0x34302C, 0x4A4540, 0xF2EFEA, 0xC2BCB3, 0x9A948B, 0xFF6224, 0x24201D, 0x0A0A0A, NTF_PIANO},
    {"fosforo",    "Fosforo",    0x010703, 0x021408, 0x0E3A1C, 0x2A8046, 0x1E5A30, 0x6BFF96, 0x4FE07C, 0x3DB965, 0x6BFF96, 0x0A2A14, 0x021006, NTF_MONO},
    {"papel",      "Papel",      0xF1EEE7, 0xFBFAF6, 0xFFFFFF, 0xCFC9BD, 0xB0AA9E, 0x1B1A17, 0x45423B, 0x666158, 0xB4442C, 0xE4DFD4, 0xF4F1EA, NTF_FLAT}
};

#define NULD_THEME_COUNT ((int)(sizeof(nuldThemes) / sizeof(nuldThemes[0])))

int nuldUiPaletteCount(void)
{
    return NULD_THEME_COUNT;
}

const char *nuldUiPaletteName(int index)
{
    if (index < 0 || index >= NULD_THEME_COUNT)
        return NULL;

    return nuldThemes[index].name;
}

static unsigned nuldRgbToGs(unsigned rgb, unsigned alpha)
{
    return GS_SETREG_RGBA((rgb >> 16) & 0xFF, (rgb >> 8) & 0xFF, rgb & 0xFF, alpha);
}

static int nuldThemeIndex(void)
{
    const char *key = thmGetValue();
    int i;

    /* OPL exposes these entries as "NULD - <name>" in its normal theme list. */
    if (key != NULL && strncasecmp(key, "NULD - ", 7) == 0)
        key += 7;

    if (key != NULL) {
        for (i = 0; i < NULD_THEME_COUNT; i++) {
            if (strcasecmp(key, nuldThemes[i].key) == 0)
                return i;
        }
    }

    /* Non-NULD OPL themes use the stable Torres palette as the NULD fallback. */
    return 0;
}

static void nuldText(int font, int x, int y, int align, const char *text, u64 color)
{
    if (text != NULL && text[0] != '\0')
        fntRenderString(font, x, y, align, 0, 0, text, color);
}

static void nuldTextBox(int font, int x, int y, int align, int width, int height, const char *text, u64 color)
{
    if (text != NULL && text[0] != '\0')
        fntRenderString(font, x, y, align, width, height, text, color);
}

static int nuldListPosition(menu_list_t *menu, submenu_list_t *current,
                            int *total, int applyGameFilters)
{
    submenu_list_t *it;
    int pos = 0, count = 0;

    if (!menu || !menu->item)
        return 0;

    for (it = menu->item->submenu; it; it = it->next) {
        /* Match the exact set of games that OPL allows the carousel to show. */
        if (applyGameFilters && !nuldIsGameItemVisible(menu, it))
            continue;

        count++;
        if (it == current)
            pos = count;
    }

    if (total)
        *total = count;
    return pos;
}

static int nuldTag(int font, int x, int y, const char *text, unsigned borderRgb, unsigned textRgb)
{
    int tw;

    if (!text || !text[0])
        return x;

    tw = rmUnScaleX(fntCalcDimensions(font, text)) + 20;
    rmDrawRoundedRectWide(x, y, tw, 24, 8, nuldRgbToGs(0xFFFFFF, 0x12));
    rmDrawRoundedRectWide(x, y, tw, 24, 8, nuldRgbToGs(borderRgb, 0x60));
    fntRenderString(font, x + 10, y + 5, ALIGN_LEFT | ALIGN_VCENTER, 0, 0,
        text, nuldRgbToGs(textRgb, 0xC0));
    return x + tw + 7;
}

static void nuldDrawBackground(const nuld_theme_t *t, int w, int h, int themeId, int frame)
{
    int y, x;

    rmDrawRect(0, 0, w, h, nuldRgbToGs(t->bg, 0xFF));

    /* The chosen palette owns the visual pattern; frame only animates it. */
    switch (themeId) {
    case 0: /* Torres: structured bands and restrained grid. */
        for (y = 0; y < h; y += 32)
            rmDrawRect(0, y, w, 1, nuldRgbToGs(t->edge, 0x35));
        for (x = 0; x < w; x += 64)
            rmDrawRect(x, 0, 1, h, nuldRgbToGs(t->accent, 0x18));
        break;
    case 1: /* Classic: quiet horizontal separators. */
        for (y = 72; y < h - 48; y += 64)
            rmDrawLine(24, y, w - 24, y, nuldRgbToGs(t->edge, 0x38));
        break;
    case 2: /* Cristal: layered glass panels. */
        for (y = 0; y < h; y += 54)
            rmDrawRect(0, y, w, 26, nuldRgbToGs(t->panel, 0x28));
        for (x = 0; x < w; x += 96)
            rmDrawRect(x, 0, 2, h, nuldRgbToGs(t->accent, 0x16));
        break;
    case 3: /* Aurora: moving vertical light bands. */
        for (x = -80; x < w + 80; x += 96) {
            int shift = (frame / 3 + x) % 96;
            rmDrawRect(x + shift, 0, 20, h, nuldRgbToGs(t->accent, 0x12));
        }
        for (y = 0; y < h; y += 72)
            rmDrawRect(0, y, w, 1, nuldRgbToGs(t->edge, 0x22));
        break;
    case 4: /* Liquid: animated horizontal wave guides. */
        for (y = 150; y < h - 30; y += 28) {
            int shift = (frame * (y / 28 + 1)) % 36;
            rmDrawLine(-36 + shift, y, w + shift, y, nuldRgbToGs(t->accent, 0x35));
        }
        break;
    case 5: /* Onda: offset wave bands. */
        for (y = 130; y < h - 28; y += 36) {
            int shift = (frame / 2 + y * 3) % 52;
            rmDrawLine(shift - 52, y, w + shift, y + 8, nuldRgbToGs(t->edge, 0x32));
        }
        break;
    case 6: /* Orbit: concentric guide arcs. */
        for (y = 90; y < 420; y += 46)
            rmDrawLine(w / 2 - y, 300 + y / 3, w / 2 + y, 300 + y / 3,
                nuldRgbToGs(t->edge, 0x30));
        break;
    case 7: /* Techstep: hard-edged grid. */
        for (x = 0; x < w; x += 32)
            rmDrawRect(x, 0, 1, h, nuldRgbToGs(t->edge, 0x35));
        for (y = 0; y < h; y += 32)
            rmDrawRect(0, y, w, 1, nuldRgbToGs(t->edge, 0x35));
        break;
    case 8: /* Wireframe: perspective fan. */
        for (x = 0; x < w; x += 48)
            rmDrawLine(w / 2, h - 90, x, 160, nuldRgbToGs(t->accent, 0x42));
        for (y = 180; y < h; y += 30)
            rmDrawLine(0, y, w, y + (y - 180) / 8, nuldRgbToGs(t->accent, 0x28));
        break;
    case 9: /* Neuro: scan lines and signal bars. */
        for (y = 0; y < h; y += 4)
            rmDrawRect(0, y, w, 1, nuldRgbToGs(t->accent, 0x12));
        for (x = 28; x < w - 28; x += 42)
            rmDrawRect(x, 150, 2, 250, nuldRgbToGs(t->accent, 0x20));
        break;
    case 10: /* Fosforo: monochrome pulse grid. */
        for (y = 0; y < h; y += 24)
            rmDrawRect(0, y, w, 1, nuldRgbToGs(t->accent, (frame / 8) % 2 ? 0x2A : 0x18));
        for (x = 32; x < w; x += 64)
            rmDrawRect(x, 0, 1, h, nuldRgbToGs(t->edge, 0x18));
        break;
    case 11: /* Papel: quiet paper rules. */
    default:
        for (y = 86; y < h - 70; y += 54)
            rmDrawLine(34, y, w - 34, y, nuldRgbToGs(t->edge, 0x45));
        break;
    }
}
static void nuldDrawChrome(const nuld_theme_t *t, int x, int y, int w, int h, int focused)
{
    unsigned edge = nuldRgbToGs(t->edge, focused ? 0xD0 : 0x70);
    unsigned accent = nuldRgbToGs(t->accent, focused ? 0xD0 : 0x70);

    rmDrawRoundedRectWide(x - 4, y - 4, w + 8, h + 8, 10, edge);
    if (focused)
        rmDrawRoundedRectWide(x - 2, y - 2, w + 4, h + 4, 8, accent);
}

static submenu_list_t *nuldFindVisibleNeighbor(menu_list_t *menu,
                                                        submenu_list_t *from,
                                                        int direction)
{
    submenu_list_t *candidate = from != NULL
        ? (direction < 0 ? from->prev : from->next)
        : NULL;

    while (candidate != NULL && !nuldIsGameItemVisible(menu, candidate))
        candidate = direction < 0 ? candidate->prev : candidate->next;

    return candidate;
}

/* Render a small OPL-backed game strip in NULD's main library view. */
static void nuldDrawGameList(menu_list_t *menu, submenu_list_t *current,
                              const nuld_theme_t *t, int bodyFont, int isArabic)
{
    enum { VISIBLE_ROWS = 7, CENTER_ROW = 3 };
    submenu_list_t *items[VISIBLE_ROWS] = {NULL, NULL, NULL, NULL, NULL, NULL, NULL};
    int i, x = 24, y = 236, width = 198, rowH = 23;
    int total = 0, position = nuldListPosition(menu, current, &total, 1);

    items[CENTER_ROW] = current;
    for (i = CENTER_ROW - 1; i >= 0; i--)
        items[i] = items[i + 1] != NULL
            ? nuldFindVisibleNeighbor(menu, items[i + 1], -1) : NULL;
    for (i = CENTER_ROW + 1; i < VISIBLE_ROWS; i++)
        items[i] = items[i - 1] != NULL
            ? nuldFindVisibleNeighbor(menu, items[i - 1], 1) : NULL;

    nuldText(bodyFont, x + 8, y - 20, ALIGN_LEFT | ALIGN_VCENTER,
        isArabic ? "مكتبة الألعاب" : "GAME LIBRARY",
        nuldRgbToGs(t->label, 0xD0));
    rmDrawRoundedRectWide(x, y - 8, width, rowH * VISIBLE_ROWS + 16, 8,
        nuldRgbToGs(t->panel, 0xA0));
    rmDrawRoundedRectWide(x, y - 8, width, rowH * VISIBLE_ROWS + 16, 8,
        nuldRgbToGs(t->edge, 0x55));

    for (i = 0; i < VISIBLE_ROWS; i++) {
        const char *label;
        int rowY = y + i * rowH;
        if (items[i] == NULL)
            continue;
        label = submenuItemGetText(&items[i]->item);
        if (label == NULL)
            label = "";
        if (i == CENTER_ROW) {
            rmDrawRoundedRectWide(x + 5, rowY, width - 13, rowH - 1, 6,
                nuldRgbToGs(t->accent, 0x48));
            nuldDrawChrome(t, x + 5, rowY, width - 13, rowH - 1, 1);
        }
        nuldTextBox(bodyFont, x + 13, rowY + 2,
            ALIGN_LEFT | ALIGN_VCENTER, width - 28, rowH - 5, label,
            nuldRgbToGs(i == CENTER_ROW ? t->text : t->text2,
                        i == CENTER_ROW ? 0xF0 : 0xA0));
    }

    /* Thin position rail, derived from the same filtered OPL list. */
    if (total > VISIBLE_ROWS && position > 0) {
        int railX = x + width - 5;
        int railY = y + 3;
        int railH = rowH * VISIBLE_ROWS - 6;
        int thumbH = (railH * VISIBLE_ROWS) / total;
        int thumbY = railY + ((railH - thumbH) * (position - 1)) / (total - 1);
        rmDrawRect(railX, railY, 2, railH, nuldRgbToGs(t->edge, 0x50));
        rmDrawRoundedRectWide(railX - 1, thumbY, 4, thumbH, 2,
            nuldRgbToGs(t->accent, 0xD0));
    }
}

/* Five-cover carousel sized for OPL's 640x480 virtual display. */
static void nuldDrawCarousel(menu_list_t *menu, submenu_list_t *current,
                             const nuld_theme_t *t, int bodyFont, int screenW, int top)
{
    int offset;
    const int centerX = (screenW * 2) / 3;
    const int step = 66;

    for (offset = -2; offset <= 2; offset++) {
        submenu_list_t *candidate = current;
        int walk;
        int distance = offset < 0 ? -offset : offset;
        int cardW = distance == 0 ? 96 : (distance == 1 ? 72 : 58);
        int cardH = distance == 0 ? 132 : (distance == 1 ? 100 : 80);
        int x;
        int y;
        const char *label;

        for (walk = 0; walk < distance && candidate != NULL; walk++)
            candidate = nuldFindVisibleNeighbor(menu, candidate, offset < 0 ? -1 : 1);

        if (candidate == NULL || !nuldIsGameItemVisible(menu, candidate))
            continue;

        x = centerX + offset * step - cardW / 2;
        y = top + distance * 10;

        nuldDrawSelectedGameArtwork(menu, candidate, x, y, cardW, cardH);
        nuldDrawChrome(t, x, y, cardW, cardH, offset == 0);

        label = submenuItemGetText(&candidate->item);
        if (label == NULL)
            label = "";
        nuldTextBox(bodyFont, x - 8, y + cardH + 4,
            ALIGN_CENTER | ALIGN_VCENTER, cardW + 16, 20, label,
            nuldRgbToGs(offset == 0 ? t->text : t->text2, offset == 0 ? 0xE0 : 0xA0));
    }
}

void nuldUiRenderAdapter(menu_list_t *menu, submenu_list_t *current, int appMode)
{
    item_list_t *support = NULL;
    int sourceId = -1;
    const char *title = NULL;
    const char *startup = NULL;
    const char *sourceLabel = NULL;
    int w, h, total = 0, position;
    int pad = 24;
    int headerY = 38;
    int footerY;
    int titleFont;
    int bodyFont;
    int coverX, coverY;
    int frame;
    int isArabic;
    int themeId;
    const char *lang;
    const nuld_theme_t *t;

    if (menu == NULL || menu->item == NULL)
        return;

    lang = lngGetValue();
    isArabic = (lang != NULL && strcmp(lang, "Arabic") == 0);

    if (current != NULL &&
        oplResolveGameItem(current->item.id, (item_list_t *)menu->item->userdata, &support, &sourceId) &&
        support != NULL) {
        if (support->itemGetName != NULL)
            title = support->itemGetName(support, sourceId);
        if (support->itemGetStartup != NULL)
            startup = support->itemGetStartup(support, sourceId);
        sourceLabel = appMode ? "APP" : nuldGetGameSourceLabel(support);
    }

    if (title == NULL || title[0] == '\0')
        title = current != NULL ? submenuItemGetText(&current->item) :
            (isArabic ? "لا توجد ألعاب" : "NO GAMES FOUND");
    if (sourceLabel == NULL || sourceLabel[0] == '\0')
        sourceLabel = appMode ? "APP" : "OPL";

    rmGetScreenExtents(&w, &h);
    footerY = h - 54;
    titleFont = thmGetPS5TitleFont();
    bodyFont = gTheme ? gTheme->fonts[0] : titleFont;
    if (titleFont < 0)
        titleFont = FNT_DEFAULT;
    if (bodyFont < 0)
        bodyFont = FNT_DEFAULT;

    /* APP lists keep their own count; the game library follows OPL filters. */
    position = nuldListPosition(menu, current, &total, !appMode);

    themeId = nuldThemeIndex();
    t = &nuldThemes[themeId];
    frame = guiFrameId;

    /* This is the actual NULD presentation pass. It paints over the legacy
       theme so the old OPL layout cannot leak through underneath it. */
    nuldDrawBackground(t, w, h, themeId, frame);

    /* Header / identity. */
    nuldText(titleFont, pad + 8, 18, ALIGN_LEFT | ALIGN_VCENTER,
        isArabic ? "OPL العربي" : "OPL Arabic",
        nuldRgbToGs(t->text, 0xE0));
    rmDrawLine(pad + 8, headerY + 8, w - pad - 8, headerY + 8,
        nuldRgbToGs(t->edge, 0x80));

    coverX = pad + 18;
    coverY = headerY + 28;
    if (!appMode && current != NULL) {
        nuldDrawSelectedGameArtwork(menu, current, coverX, coverY, 92, 126);
        nuldDrawChrome(t, coverX, coverY, 92, 126, 1);
    } else {
        const char *placeholder = appMode ? "APP" : "PS2";
        rmDrawRoundedRectWide(coverX, coverY, 92, 126, 8,
            nuldRgbToGs(t->panel, 0xC0));
        nuldDrawChrome(t, coverX, coverY, 92, 126, 1);
        nuldText(titleFont, coverX + 46, coverY + 63,
            ALIGN_CENTER | ALIGN_VCENTER, placeholder, nuldRgbToGs(t->text, 0xD0));
    }

    {
        int textX = coverX + 112;
        int right = w - pad - 12;
        int titleW = right - textX;
        int tagX = textX;
        char gameIdLine[96];
        char posLine[32];

        nuldTextBox(titleFont, textX, headerY + 34, ALIGN_LEFT,
            titleW, 34, title, nuldRgbToGs(t->text, 0xF0));

        if (startup && startup[0]) {
            snprintf(gameIdLine, sizeof(gameIdLine), "%s", startup);
            nuldTextBox(bodyFont, textX, headerY + 68, ALIGN_LEFT,
                titleW, 20, gameIdLine, nuldRgbToGs(t->text2, 0xD0));
        }

        tagX = nuldTag(bodyFont, tagX, headerY + 96, sourceLabel,
            t->accent, t->text);

        if (startup && startup[0] && !appMode)
            tagX = nuldTag(bodyFont, tagX, headerY + 96,
                isArabic ? "معرّف اللعبة" : "GAME ID",
                t->edge, t->text2);

        if (!appMode)
            tagX = nuldTag(bodyFont, tagX, headerY + 96,
                isArabic ? "تشغيل OPL" : "OPL ENGINE",
                t->edge, t->text2);

        snprintf(posLine, sizeof(posLine), "%02d / %02d", position, total);
        nuldText(bodyFont, right, headerY + 126,
            ALIGN_RIGHT | ALIGN_VCENTER, posLine,
            nuldRgbToGs(t->label, 0xD0));
    }

    /* OPL submenu entries remain the source of truth for the visible game strip. */
    if (!appMode && current != NULL) {
        nuldText(bodyFont, (w * 2) / 3, 218, ALIGN_CENTER | ALIGN_VCENTER,
            isArabic ? "الأغلفة" : "COVERS",
            nuldRgbToGs(t->label, 0xD0));
        nuldDrawGameList(menu, current, t, bodyFont, isArabic);
        nuldDrawCarousel(menu, current, t, bodyFont, w, 236);
    } else if (!appMode) {
        nuldText(bodyFont, w / 2, 268, ALIGN_CENTER | ALIGN_VCENTER,
            isArabic ? "لا توجد ألعاب في القائمة" : "NO GAMES FOUND",
            nuldRgbToGs(t->text2, 0xD0));
    }

    /* NULD-style centered library indicator. */
    {
        const char *view = t->name;
        int vw = rmUnScaleX(fntCalcDimensions(bodyFont, view)) + 42;
        int vx = (w - vw) / 2;
        int vy = h - 92;

        rmDrawRoundedRectWide(vx, vy, vw, 30, 10,
            nuldRgbToGs(t->panel, 0xD0));
        rmDrawRoundedRectWide(vx, vy, vw, 30, 10,
            nuldRgbToGs(t->edge, 0xA0));
        nuldText(bodyFont, vx + vw / 2, vy + 15,
            ALIGN_CENTER | ALIGN_VCENTER, view,
            nuldRgbToGs(t->text, 0xD0));
    }

    /* OPL remains the owner of every action and input. */
    rmDrawRoundedRectWide(pad, footerY, w - (pad * 2), 34, 10,
        nuldRgbToGs(t->panel, 0xE0));

    {
        extern int gSelectButton;
        const char *playGlyph = gSelectButton == KEY_CIRCLE ? "○" : "✕";
        const char *playWord = gSelectButton == KEY_CIRCLE ? "CIRCLE" : "CROSS";
        char actionHint[128];

        if (isArabic) {
            snprintf(actionHint, sizeof(actionHint), "%s تشغيل   □ تحديث   △ خيارات", playGlyph);
            nuldText(bodyFont, pad + 14, footerY + 8, ALIGN_LEFT,
                "L1 / R1  التبويبات · ↑ / ↓ الحروف", nuldRgbToGs(t->text2, 0xD0));
            nuldText(bodyFont, w / 2, footerY + 8, ALIGN_CENTER,
                "◀ / ▶  الألعاب", nuldRgbToGs(t->text2, 0xD0));
        } else {
            snprintf(actionHint, sizeof(actionHint), "%s PLAY   SQUARE REFRESH   TRIANGLE OPTIONS", playWord);
            nuldText(bodyFont, pad + 14, footerY + 8, ALIGN_LEFT,
                "L1 / R1 TABS · UP / DOWN A-Z", nuldRgbToGs(t->text2, 0xD0));
            nuldText(bodyFont, w / 2, footerY + 8, ALIGN_CENTER,
                "LEFT / RIGHT GAMES", nuldRgbToGs(t->text2, 0xD0));
        }

        nuldText(bodyFont, w - pad - 14, footerY + 8, ALIGN_RIGHT,
            actionHint, nuldRgbToGs(t->text, 0xE0));
    }

    if (isArabic) {
        /* Keep the agreed developer credit on one centered visual line.
           Draw bidi segments separately so the Latin suffix stays in place. */
        const char *creditArabic = "تعريب المطور العراقي";
        const char *creditDash = "—";
        const char *creditName = "TEa.G3";
        const int creditGap = 4;
        int arabicWidth = rmUnScaleX(fntCalcDimensions(bodyFont, creditArabic));
        int dashWidth = rmUnScaleX(fntCalcDimensions(bodyFont, creditDash));
        int nameWidth = rmUnScaleX(fntCalcDimensions(bodyFont, creditName));
        int creditWidth = arabicWidth + dashWidth + nameWidth + (creditGap * 2);
        int creditX = (w - creditWidth) / 2;
        int nameX = creditX;
        int dashX = nameX + nameWidth + creditGap;
        int arabicX = dashX + dashWidth + creditGap;
        u64 shadow = nuldRgbToGs(0x000000, 0x90);
        u64 foreground = nuldRgbToGs(t->text, 0xD0);

        nuldText(bodyFont, nameX + 1, footerY - 17, ALIGN_LEFT | ALIGN_VCENTER, creditName, shadow);
        nuldText(bodyFont, dashX + 1, footerY - 17, ALIGN_LEFT | ALIGN_VCENTER, creditDash, shadow);
        nuldText(bodyFont, arabicX + 1, footerY - 17, ALIGN_LEFT | ALIGN_VCENTER, creditArabic, shadow);
        nuldText(bodyFont, nameX, footerY - 18, ALIGN_LEFT | ALIGN_VCENTER, creditName, foreground);
        nuldText(bodyFont, dashX, footerY - 18, ALIGN_LEFT | ALIGN_VCENTER, creditDash, foreground);
        nuldText(bodyFont, arabicX, footerY - 18, ALIGN_LEFT | ALIGN_VCENTER, creditArabic, foreground);
    }
}
