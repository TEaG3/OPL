#include "include/opl.h"
#include "include/menusys.h"
#include "include/themes.h"
#include "include/renderman.h"
#include "include/fntsys.h"
#include "include/lang.h"
#include <stdio.h>
#include <string.h>

/*
 * NULD/newday visual adapter.
 *
 * This file intentionally owns presentation only.  It does not scan devices,
 * resolve ISO paths, load a second engine, or launch games.  The selected OPL
 * item and its existing launch callbacks remain authoritative.
 *
 * The geometry follows the source newday launcher: wide header, selected-game
 * identity, compact source/status chips, and a persistent controller footer.
 */

static void nuld_text(int font, int x, int y, int align, const char *text, u64 color)
{
    if (text && *text)
        fntRenderString(font, x, y, align, 0, 0, text, color);
}

void nuldUiRenderAdapter(submenu_list_t *current, item_list_t *list, int appMode)
{
    int w, h;
    const char *title = NULL;
    const char *startup = NULL;
    int id = -1;

    if (!current || !current->item || !list)
        return;

    id = current->item.id;
    title = current->item.text;
    if (list->itemGetStartup)
        startup = list->itemGetStartup(list, id);

    rmGetScreenExtents(&w, &h);

    /*
     * The original newday launcher keeps the selected game identity readable
     * above the carousel and reserves a quiet footer for controls.  OPL's
     * existing renderer still owns the artwork and all interaction.
     */
    const int pad = 36;
    const int headerY = 28;
    const int footerY = h - 48;
    const u64 panel = GS_SETREG_RGBA(0x00, 0x00, 0x00, 0x66);
    const u64 edge = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x18);
    const u64 primary = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x80);
    const u64 secondary = GS_SETREG_RGBA(0xFF, 0xFF, 0xFF, 0x48);
    int titleFont = thmGetPS5TitleFont();
    int smallFont = gTheme ? gTheme->fonts[0] : titleFont;

    rmDrawRoundedRectWide(pad, headerY, w - pad * 2, 58, 10, panel);
    rmDrawRoundedRectWide(pad, footerY - 8, w - pad * 2, 30, 10, panel);
    rmDrawLine(pad + 18, headerY + 57, w - pad - 18, headerY + 57, edge);

    nuld_text(titleFont, pad + 22, headerY + 16, ALIGN_LEFT, title, primary);

    if (startup && *startup) {
        char idText[32];
        snprintf(idText, sizeof(idText), "%s", startup);
        nuld_text(smallFont, w - pad - 22, headerY + 18,
                  ALIGN_RIGHT, idText, secondary);
    }

    nuld_text(smallFont, pad + 22, footerY + 7, ALIGN_LEFT,
              appMode ? "APPS" : "OPL", secondary);

    {
        const char *hint = "LEFT / RIGHT  SELECT     CROSS  START";
        nuld_text(smallFont, w - pad - 22, footerY + 7, ALIGN_RIGHT,
                  hint, secondary);
    }
}
