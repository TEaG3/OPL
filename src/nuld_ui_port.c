#include "include/opl.h"
#include "include/menusys.h"
#include "include/themes.h"
#include "include/renderman.h"
#include "include/fntsys.h"
#include "include/lang.h"
#include "include/gui.h"
#include <stdio.h>
#include <string.h>

/*
 * NULD/newday presentation adapter.
 *
 * The game list, selection, source resolution and launch callbacks remain OPL
 * owned.  The game carousel itself is the OPL carousel in themes.c: its
 * existing filter, artwork cache and eased selection position are preserved.
 * This adapter adds the NULD selected-cover plate, source chip and footer.
 */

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

static int nuldListPosition(menu_list_t *menu, submenu_list_t *current, int *total)
{
    submenu_list_t *it;
    int pos = 0, count = 0;
    if (!menu || !menu->item) return 0;
    for (it = menu->item->submenu; it; it = it->next) {
        count++;
        if (it == current) pos = count;
    }
    if (total) *total = count;
    return pos;
}

static int nuldTag(int font, int x, int y, const char *text, u64 border, u64 textColor)
{
    int tw;
    if (!text || !text[0]) return x;
    tw = rmUnScaleX(fntCalcDimensions(font, text)) + 20;
    rmDrawRoundedRectWide(x, y, tw, 24, 8, GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x10));
    rmDrawRoundedRectWide(x, y, tw, 24, 8, border);
    fntRenderString(font, x + 10, y + 5, ALIGN_LEFT | ALIGN_VCENTER, 0, 0, text, textColor);
    return x + tw + 7;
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
    int pulse;
    static int nuldFrame;
    int isArabic;
    const char *lang;
    u64 panel = GS_SETREG_RGBA(0x00, 0x00, 0x00, 0x62);
    u64 edge = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x20);
    u64 acid = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x70);
    u64 primary = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x80);
    u64 secondary = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x54);

    if (menu == NULL || menu->item == NULL || current == NULL)
        return;

    if (oplResolveGameItem(current->item.id, (item_list_t *)menu->item->userdata, &support, &sourceId) && support != NULL) {
        if (support->itemGetName != NULL)
            title = support->itemGetName(support, sourceId);
        if (support->itemGetStartup != NULL)
            startup = support->itemGetStartup(support, sourceId);
        sourceLabel = appMode ? "APP" : nuldGetGameSourceLabel(support);
    }

    if (title == NULL || title[0] == '\0')
        title = submenuItemGetText(&current->item);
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

    lang = lngGetValue();
    isArabic = (lang != NULL && strcmp(lang, "Arabic") == 0);
    position = nuldListPosition(menu, current, &total);
    if (position <= 0 && total > 0)
        position = 1;

    /* NULD owns the presentation layer; OPL keeps ownership of catalog, input,
       source resolution and launching. Paint an opaque canvas so the legacy
       theme is not merely visible underneath the new layout. */
    rmDrawRect(0, 0, w, h, GS_SETREG_RGBA(0x03, 0x06, 0x0F, 0xFF));
    rmDrawRect(0, h / 2, w, h / 2, GS_SETREG_RGBA(0x05, 0x0B, 0x18, 0xFF));

    nuldFrame++;
    pulse = nuldFrame % 48;
    if (pulse > 24) pulse = 48 - pulse;
    pulse = (pulse * 4) / 24;

    /* Newday header: selected game identity and compact metadata tags. */
    nuldText(titleFont, pad + 8, 18, ALIGN_LEFT | ALIGN_VCENTER,
        isArabic ? "OPL العربي" : "OPL Arabic", primary);
    rmDrawLine(pad + 8, headerY + 8, w - pad - 8, headerY + 8, edge);

    coverX = pad + 18;
    coverY = headerY + 28 - pulse;
    if (!appMode)
        nuldDrawSelectedGameArtwork(menu, current, coverX, coverY, 92, 126);
    else {
        rmDrawRoundedRectWide(coverX - 3, coverY - 3, 98, 132, 10, edge);
        rmDrawRoundedRectWide(coverX, coverY, 92, 126, 8, GS_SETREG_RGBA(0x30, 0x48, 0x68, 0x70));
        nuldText(titleFont, coverX + 46, coverY + 63, ALIGN_CENTER | ALIGN_VCENTER, "APP", primary);
    }

    {
        int textX = coverX + 112;
        int right = w - pad - 12;
        int titleW = right - textX;
        int tagX = textX;
        char gameIdLine[96];
        char posLine[32];

        nuldTextBox(titleFont, textX, headerY + 34, ALIGN_LEFT, titleW, 34, title, primary);

        if (startup && startup[0]) {
            snprintf(gameIdLine, sizeof(gameIdLine), "%s", startup);
            nuldTextBox(bodyFont, textX, headerY + 68, ALIGN_LEFT, titleW, 20, gameIdLine, secondary);
        }

        tagX = nuldTag(bodyFont, tagX, headerY + 96,
            sourceLabel, acid, primary);

        if (startup && startup[0] && !appMode)
            tagX = nuldTag(bodyFont, tagX, headerY + 96,
                isArabic ? "معرّف اللعبة" : "GAME ID", edge, secondary);

        if (!appMode)
            tagX = nuldTag(bodyFont, tagX, headerY + 96,
                isArabic ? "تشغيل OPL" : "OPL ENGINE", edge, secondary);

        snprintf(posLine, sizeof(posLine), "%02d / %02d", position, total);
        nuldText(bodyFont, right, headerY + 126, ALIGN_RIGHT | ALIGN_VCENTER,
            posLine, secondary);
    }

    /* A newday-style centered view indicator, shown briefly but without
       changing OPL's actual view mode or navigation state. */
    {
        const char *view = isArabic ? "عرض الألعاب" : "GAME VIEW";
        int vw = rmUnScaleX(fntCalcDimensions(bodyFont, view)) + 42;
        int vx = (w - vw) / 2;
        int vy = h - 92;
        rmDrawRoundedRectWide(vx, vy, vw, 30, 10, panel);
        rmDrawRoundedRectWide(vx, vy, vw, 30, 10, acid);
        nuldText(bodyFont, vx + vw / 2, vy + 15,
            ALIGN_CENTER | ALIGN_VCENTER, view, primary);
    }

    /* Newday footer: OPL remains the owner of every action. */
    rmDrawRoundedRectWide(pad, footerY, w - (pad * 2), 34, 10, panel);
    if (isArabic) {
        nuldText(bodyFont, pad + 14, footerY + 8, ALIGN_LEFT,
            "L1 / R1  الفلاتر", secondary);
        nuldText(bodyFont, w / 2, footerY + 8, ALIGN_CENTER,
            "◀ / ▶  التنقّل", secondary);
        nuldText(bodyFont, w - pad - 14, footerY + 8, ALIGN_RIGHT,
            "✕ تشغيل   □ تحديث   △ خيارات", primary);
    } else {
        nuldText(bodyFont, pad + 14, footerY + 8, ALIGN_LEFT,
            "L1 / R1  FILTERS", secondary);
        nuldText(bodyFont, w / 2, footerY + 8, ALIGN_CENTER,
            "LEFT / RIGHT  NAVIGATE", secondary);
        nuldText(bodyFont, w - pad - 14, footerY + 8, ALIGN_RIGHT,
            "CROSS PLAY   SQUARE REFRESH   TRIANGLE OPTIONS", primary);
    }

    /* Developer credit stays inside the safe area and never participates in
       selection, launching, or catalogue state. */
    if (isArabic)
        nuldText(bodyFont, w - pad - 14, footerY - 18, ALIGN_RIGHT,
            "تعريب وتطوير TEa.G3 العراقي", secondary);
    else
        nuldText(bodyFont, w - pad - 14, footerY - 18, ALIGN_RIGHT,
            "Arabic UI by TEa.G3", secondary);
}
