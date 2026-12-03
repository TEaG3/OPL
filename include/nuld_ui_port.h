#ifndef __NULD_UI_PORT_H
#define __NULD_UI_PORT_H

#include "include/menusys.h"
#include "include/iosupport.h"

void nuldUiRenderAdapter(menu_list_t *menu, submenu_list_t *current, int appMode);

/* Built-in NULD palettes exposed through OPL's existing theme selector. */
int nuldUiPaletteCount(void);
const char *nuldUiPaletteName(int index);

#endif
