#ifndef EOF_MENU_NATIVE_H
#define EOF_MENU_NATIVE_H

#include <allegro.h>

// [BEGIN Gemini4Hydrogen&catara | 2026-11-22 14:04 CET] Increase native menu capacity for rc16 + Rocksmith Focus submenus (merged with upstream 2048 menus)
#define EOF_MAX_NATIVE_MENUS 2048
#define EOF_MAX_MENU_ITEMS   8192
// [END Gemini4Hydrogen&catara | 2026-11-22 14:04 CET]

bool eof_set_up_native_menus(MENU * mp);
void eof_update_native_menus(void);
// [BEGIN Gemini4Hydrogen&catara | 2026-12-18 11:34 CET] Rebuild native macOS Cocoa menus dynamically on focus/menu changes
void eof_rebuild_native_menus(MENU * mp);
void eof_handle_native_menu_clicks(void);

#endif
