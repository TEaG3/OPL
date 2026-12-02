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

void nuldUiRenderAdapter(menu_list_t *menu, submenu_list_t *current, int appMode)
{
    item_list_t *support = NULL;
    int sourceId = -1;
    const char *title = NULL;
    const char *startup = NULL;
    const char *sourceLabel = NULL;
    int w, h;
    int pad = 24;
    int headerY = 50;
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
    footerY = h - 44;
    titleFont = thmGetPS5TitleFont();
    bodyFont = gTheme ? gTheme->fonts[0] : titleFont;
    lang = lngGetValue();
    isArabic = (lang != NULL && strcmp(lang, "Arabic") == 0);

    /* Gentle 4-pixel bob; the horizontal carousel easing stays in OPL. */
    nuldFrame++;
    pulse = nuldFrame % 48;
    if (pulse > 24)
        pulse = 48 - pulse;
    pulse = (pulse * 4) / 24;

    rmDrawRoundedRectWide(pad, headerY, w - (pad * 2), 116, 12, panel);
    rmDrawRoundedRectWide(pad + 1, headerY + 1, w - (pad * 2) - 2, 114, 11, edge);
    rmDrawRoundedRectWide(pad, footerY - 8, w - (pad * 2), 30, 10, panel);

    coverX = pad + 12;
    coverY = headerY + 10 - pulse;
    if (!appMode)
        nuldDrawSelectedGameArtwork(menu, current, coverX, coverY, 66, 96);
    else {
        rmDrawRoundedRectWide(coverX - 3, coverY - 3, 72, 102, 10, edge);
        rmDrawRoundedRectWide(coverX, coverY, 66, 96, 8, GS_SETREG_RGBA(0x30, 0x48, 0x68, 0x70));
        nuldText(titleFont, coverX + 33, coverY + 48, ALIGN_CENTER | ALIGN_VCENTER, "APP", primary);
    }

    {
        int chipW = 116;
        int chipX = w - pad - chipW - 12;
        int chipY = headerY + 38;
        int textX = pad + 94;
        int textW = chipX - textX - 12;
        rmDrawRoundedRectWide(chipX, chipY, chipW, 30, 9, GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x14));
        nuldTextBox(titleFont, textX, headerY + 22, ALIGN_LEFT, textW, 28, title, primary);
        if (startup != NULL && startup[0] != '\0') {
            char gameIdLine[96];
            snprintf(gameIdLine, sizeof(gameIdLine), "%s  |  %s", startup, isArabic ? "معرّف اللعبة" : "GAME ID");
            nuldTextBox(bodyFont, textX, headerY + 58, ALIGN_LEFT, textW, 20, gameIdLine, secondary);
        }
        nuldTextBox(bodyFont, chipX + 8, chipY + 7, ALIGN_CENTER | ALIGN_VCENTER,
            chipW - 16, 18, sourceLabel, primary);
    }

    rmDrawLine(pad + 94, headerY + 82, w - pad - 18, headerY + 82, edge);
    nuldText(bodyFont, pad + 94, headerY + 91, ALIGN_LEFT,
        appMode ? "APPLICATION" : (isArabic ? "ألعاب بلايستيشن 2" : "PLAYSTATION 2  /  OPL"), secondary);

    if (isArabic) {
        nuldText(bodyFont, pad + 14, footerY + 7, ALIGN_LEFT, "تصفية القائمة", secondary);
        nuldText(bodyFont, pad + 108, footerY + 7, ALIGN_LEFT, "تنقّل بين الألعاب", secondary);
        nuldText(bodyFont, w - pad - 14, footerY + 7, ALIGN_RIGHT, "تشغيل  |  خيارات  |  تحديث", primary);
    } else {
        nuldText(bodyFont, pad + 14, footerY + 7, ALIGN_LEFT,
            "UP/DOWN  FILTER     LEFT/RIGHT  MOVE", secondary);
        nuldText(bodyFont, w - pad - 14, footerY + 7, ALIGN_RIGHT,
            "CROSS  PLAY     SQUARE  REFRESH", primary);
    }
}
