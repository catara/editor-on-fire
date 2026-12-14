#!/usr/bin/env bash
set -euo pipefail

python3 - << 'EOF'
import sys

path = "src/menu/song.c"
with open(path, "r", encoding="utf-8", errors="surrogateescape") as f:
    content = f.read()

start_marker = "static int eof_chk_refresh_btn(DIALOG *d)"
end_marker = "// [END Gemini4Hydrogen&catara | 2026-11-30 18:08 CET]"

start_idx = content.find(start_marker)
end_idx = content.find(end_marker)

if start_idx == -1 or end_idx == -1 or end_idx <= start_idx:
    print(f"Error: Markers not found (start={start_idx}, end={end_idx})")
    sys.exit(1)

replacement = r"""extern char eof_ultrastar_creator_path[512];
extern char eof_ultrastar_creator_pc_path[512];
static int eof_chk_open_ultrastar_btn(DIALOG *d) {
	(void)d; char app[512], ogg_path[1024], cmd[2048]; struct stat st_buf;
	int has_ogg = 0;
	ogg_path[0] = '\0';
	if(eof_song_path[0] != '\0') {
		if(eof_loaded_ogg_name[0] != '\0') {
			snprintf(ogg_path, sizeof(ogg_path), "%s%s", eof_song_path, eof_loaded_ogg_name);
			if(stat(ogg_path, &st_buf) == 0) has_ogg = 1;
		}
		if(!has_ogg) {
			snprintf(ogg_path, sizeof(ogg_path), "%sguitar.ogg", eof_song_path);
			if(stat(ogg_path, &st_buf) == 0) has_ogg = 1;
		}
	}
#ifdef ALLEGRO_WINDOWS
	snprintf(app, sizeof(app), "%s", eof_ultrastar_creator_pc_path);
	if(stat(app, &st_buf) != 0) { allegro_message("UltraStar Creator not found at:\n%s\nSet ultrastar_creator_pc_path in eof.cfg.", app); return D_O_K; }
	if(has_ogg)
		snprintf(cmd, sizeof(cmd), "start \"\" \"%s\" \"%s\"", app, ogg_path);
	else
		snprintf(cmd, sizeof(cmd), "start \"\" \"%s\"", app);
	(void)system(cmd);
#else
	snprintf(app, sizeof(app), "%s", eof_ultrastar_creator_path);
	if(stat(app, &st_buf) != 0 && stat("/Applications/Rocksmith/UltraStar-Creator.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/Rocksmith/UltraStar-Creator.app");
	else if(stat(app, &st_buf) != 0 && stat("/Applications/UltraStar-Creator.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/UltraStar-Creator.app");
	if(stat(app, &st_buf) != 0) { allegro_message("UltraStar-Creator.app not found at:\n%s\nSet ultrastar_creator_path in eof.cfg.", app); return D_O_K; }
	if(has_ogg)
		snprintf(cmd, sizeof(cmd), "printf '%%s' \"%s\" | pbcopy && open -a \"%s\"", ogg_path, app);
	else
		snprintf(cmd, sizeof(cmd), "open -a \"%s\"", app);
	(void)system(cmd);
#endif
	if(has_ogg)
		allegro_message("UltraStar Creator launched.\nAudio path copied to clipboard (Cmd+Shift+G -> Cmd+V in Open dialog):\n%s", ogg_path);
	else
		allegro_message("UltraStar Creator launched.");
	eof_chk_evaluate_all(); return D_REDRAW;
}
static int eof_chk_refresh_btn(DIALOG *d) { (void)d; eof_chk_evaluate_all(); return D_REDRAW; }
int eof_menu_rocksmith_export_checklist(void) {
	DIALOG dlg[19]; int i, ret; eof_chk_evaluate_all(); memset(dlg, 0, sizeof(dlg));
	dlg[0] = (DIALOG){ eof_window_proc, 0, 0, 740, 344, 0, 0, 0, 0, 0, 0, "Rocksmith Export Quality Checklist (1/10 - 10/10)", NULL, NULL };
	for(i = 0; i < 10; i++) {
		int y = 34 + i * 24, w = (i == 8 || i == 9) ? 548 : 716;
		dlg[1 + i] = (DIALOG){ eof_chk_draw_line_proc, 12, y, w, 20, 0, 0, 0, 0, i, 0, chk_lines[i], NULL, NULL };
	}
	dlg[11] = (DIALOG){ d_agup_push_proc, 566, 34 + 8 * 24, 114, 20, 0, 0, 0, 0, 0, 0, "Copy Remote", NULL, (void *)eof_chk_copy_remote_btn };
	dlg[12] = (DIALOG){ eof_cdlc_status_proc, 686, 34 + 8 * 24, 42, 20, 0, 0, 0, 0, 0, 0, cdlc_remote_status_txt, NULL, NULL };
	dlg[13] = (DIALOG){ d_agup_push_proc, 566, 34 + 9 * 24, 80, 20, 0, 0, 0, 0, 0, 0, "StemRoller", NULL, (void *)eof_chk_open_stemroller_btn };
	dlg[15] = (DIALOG){ d_agup_push_proc, 648, 34 + 9 * 24, 80, 20, 0, 0, 0, 0, 0, 0, "UltraStar", NULL, (void *)eof_chk_open_ultrastar_btn };
	dlg[14] = (DIALOG){ d_agup_push_proc, 12, 296, 110, 26, 0, 0, 0, 0, 0, 0, "Refresh", NULL, (void *)eof_chk_refresh_btn };
	dlg[16] = (DIALOG){ d_agup_button_proc, 450, 296, 175, 26, 0, 0, 13, D_EXIT, 0, 0, "Export & Save Now", NULL, NULL };
	dlg[17] = (DIALOG){ d_agup_button_proc, 636, 296, 90, 26, 0, 0, 27, D_EXIT, 0, 0, "Cancel", NULL, NULL };
	dlg[18] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	centre_dialog(dlg); ret = eof_popup_dialog(dlg, 16);
	if(ret == 16) return eof_menu_file_save();
	return D_O_K;
}
"""

content = content[:start_idx] + replacement + content[end_idx:]

with open(path, "w", encoding="utf-8", errors="surrogateescape") as f:
    f.write(content)

print("Successfully patched src/menu/song.c!")
EOF

git diff src/menu/song.c
./build_eof_cocoa.sh
