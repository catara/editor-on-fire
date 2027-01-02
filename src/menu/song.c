#include <allegro.h>
#include <vorbis/vorbisfile.h>
#include <ctype.h>	//For isdigit()
#include <math.h>	//For sqrt()
#include <string.h>	//For memcpy()
#include "../agup/agup.h"
#include "../main.h"
#include "../config.h"
#include "../dialog.h"
#include "../mix.h"
#include "../beat.h"
#include "../utility.h"
#include "../midi.h"
#include "../midi_data_import.h"
#include "../ini.h"
#include "../ini_import.h"
#include "../dialog/proc.h"
#include "../undo.h"
#include "../player.h"
#include "../waveform.h"
#include "../spectrogram.h"
#include "../notefunc.h"
#include "../silence.h"
#include "../song.h"
#include "../tuning.h"
#include "../rs.h"	//For hand position generation logic
#include "beat.h"	//For eof_add_or_edit_floating_text_event()
#include "edit.h"	//For eof_menu_edit_paste_from_difficulty()
#include "note.h"	//For eof_update_implied_note_selection()
#include "song.h"
#include "file.h"	//For eof_menu_prompt_save_changes()
#include "track.h"	//For tech view functions
#include "main.h"

#ifdef USEMEMWATCH
#include "../memwatch.h"
#endif

char eof_raw_midi_track_error[] = "(error)";
struct eof_MIDI_data_track *eof_parsed_MIDI;
char eof_raw_midi_track_undo_made;

MENU eof_song_seek_bookmark_menu[] =
{
	{"&0\tNum 0", eof_menu_song_seek_bookmark_0, NULL, 0, NULL},
	{"&1\tNum 1", eof_menu_song_seek_bookmark_1, NULL, 0, NULL},
	{"&2\tNum 2", eof_menu_song_seek_bookmark_2, NULL, 0, NULL},
	{"&3\tNum 3", eof_menu_song_seek_bookmark_3, NULL, 0, NULL},
	{"&4\tNum 4", eof_menu_song_seek_bookmark_4, NULL, 0, NULL},
	{"&5\tNum 5", eof_menu_song_seek_bookmark_5, NULL, 0, NULL},
	{"&6\tNum 6", eof_menu_song_seek_bookmark_6, NULL, 0, NULL},
	{"&7\tNum 7", eof_menu_song_seek_bookmark_7, NULL, 0, NULL},
	{"&8\tNum 8", eof_menu_song_seek_bookmark_8, NULL, 0, NULL},
	{"&9\tNum 9", eof_menu_song_seek_bookmark_9, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_seek_note_menu[] =
{
	{"&First\t" CTRL_NAME "+Home", eof_menu_song_seek_first_note, NULL, 0, NULL},
	{"&Last\t" CTRL_NAME "+End", eof_menu_song_seek_last_note, NULL, 0, NULL},
	{"&Previous\tShift+PGUP", eof_menu_song_seek_previous_note, NULL, 0, NULL},
	{"&Next\tShift+PGDN", eof_menu_song_seek_next_note, NULL, 0, NULL},
	{"Pr&Evious h.l.\t" CTRL_NAME "+Shift+Y", eof_menu_song_seek_previous_highlighted_note, NULL, 0, NULL},
	{"Ne&Xt h.l.\tShift+Y", eof_menu_song_seek_next_highlighted_note, NULL, 0, NULL},
	{"Note &Index", eof_menu_song_seek_note_index, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_seek_menu[] =
{
	{"&Bookmark", NULL, eof_song_seek_bookmark_menu, 0, NULL},
	{"&Note", NULL, eof_song_seek_note_menu, 0, NULL},
	{"Start\tHome", eof_menu_song_seek_start, NULL, 0, NULL},
	{"End of audio\tEnd", eof_menu_song_seek_end, NULL, 0, NULL},
	{"End of chart\t" CTRL_NAME "+Shift+End", eof_menu_song_seek_chart_end, NULL, 0, NULL},
	{"&Catalog entry", eof_menu_song_seek_catalog_entry, NULL, 0, NULL},
	{"Rewind\tR", eof_menu_song_seek_rewind, NULL, 0, NULL},
	{"&Timestamp", eof_menu_song_seek_timestamp, NULL, 0, NULL},
	{"&Start point", eof_menu_song_seek_start_point, NULL, 0, NULL},
	{"&End point", eof_menu_song_seek_end_point, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"Previous Screen\t" CTRL_NAME "+PGUP", eof_menu_song_seek_previous_screen, NULL, 0, NULL},
	{"Next Screen\t" CTRL_NAME "+PGDN", eof_menu_song_seek_next_screen, NULL, 0, NULL},
	{"Previous Grid Snap\t" CTRL_NAME "+Shift+PGUP", eof_menu_song_seek_previous_grid_snap, NULL, 0, NULL},
	{"Next Grid Snap\t" CTRL_NAME "+Shift+PGDN", eof_menu_song_seek_next_grid_snap, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"First Beat\t"  CTRL_NAME "+Shift+Home", eof_menu_song_seek_first_beat, NULL, 0, NULL},
	{"Previous Beat\tPGUP", eof_menu_song_seek_previous_beat, NULL, 0, NULL},
	{"Next Beat\tPGDN", eof_menu_song_seek_next_beat, NULL, 0, NULL},
	{"Previous Anchor\tALT+PGUP", eof_menu_song_seek_previous_anchor, NULL, 0, NULL},
	{"Next Anchor\tALT+PGDN", eof_menu_song_seek_next_anchor, NULL, 0, NULL},
	{"Previous TS change", eof_menu_song_seek_previous_ts_change, NULL, 0, NULL},
	{"Next TS change", eof_menu_song_seek_next_ts_change, NULL, 0, NULL},
	{"Beat/&Measure\t" CTRL_NAME "+Shift+B", eof_menu_song_seek_beat_measure, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_track_selected_menu[EOF_TRACKS_MAX] =
{
	{eof_menu_track_names[0], eof_menu_track_selected_1, NULL, D_SELECTED | D_USER, NULL},
	{eof_menu_track_names[1], eof_menu_track_selected_2, NULL, D_USER, NULL},
	{eof_menu_track_names[2], eof_menu_track_selected_3, NULL, D_USER, NULL},
	{eof_menu_track_names[3], eof_menu_track_selected_4, NULL, D_USER, NULL},
	{eof_menu_track_names[4], eof_menu_track_selected_5, NULL, D_USER, NULL},
	{eof_menu_track_names[5], eof_menu_track_selected_6, NULL, D_USER, NULL},
	{eof_menu_track_names[6], eof_menu_track_selected_7, NULL, D_USER, NULL},
	{eof_menu_track_names[7], eof_menu_track_selected_8, NULL, D_USER, NULL},
	{eof_menu_track_names[8], eof_menu_track_selected_9, NULL, D_USER, NULL},
	{eof_menu_track_names[9], eof_menu_track_selected_10, NULL, D_USER, NULL},
	{eof_menu_track_names[10], eof_menu_track_selected_11, NULL, D_USER, NULL},
	{eof_menu_track_names[11], eof_menu_track_selected_12, NULL, D_USER, NULL},
	{eof_menu_track_names[12], eof_menu_track_selected_13, NULL, D_USER, NULL},
	{eof_menu_track_names[13], eof_menu_track_selected_14, NULL, D_USER, NULL},
	{eof_menu_track_names[14], eof_menu_track_selected_15, NULL, D_USER, NULL},
	{eof_menu_track_names[15], eof_menu_track_selected_16, NULL, D_USER, NULL},
	{eof_menu_track_names[16], eof_menu_track_selected_17, NULL, D_USER, NULL},
	{eof_menu_track_names[17], eof_menu_track_selected_18, NULL, D_USER, NULL},
	{eof_menu_track_names[18], eof_menu_track_selected_19, NULL, D_USER, NULL},
	{eof_menu_track_names[19], eof_menu_track_selected_20, NULL, D_USER, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_rs_focus_track_selected_menu[EOF_TRACKS_MAX] =
{
	{eof_menu_track_names[5], eof_menu_track_selected_6, NULL, D_USER, NULL},
	{eof_menu_track_names[7], eof_menu_track_selected_8, NULL, D_USER, NULL},
	{eof_menu_track_names[8], eof_menu_track_selected_9, NULL, D_USER, NULL},
	{eof_menu_track_names[10], eof_menu_track_selected_11, NULL, D_USER, NULL},
	{eof_menu_track_names[11], eof_menu_track_selected_12, NULL, D_USER, NULL},
	{eof_menu_track_names[13], eof_menu_track_selected_14, NULL, D_USER, NULL},
	{eof_menu_track_names[14], eof_menu_track_selected_15, NULL, D_USER, NULL},
	{eof_menu_track_names[15], eof_menu_track_selected_16, NULL, D_USER, NULL},
	{eof_menu_track_names[16], eof_menu_track_selected_17, NULL, D_USER, NULL},
	{eof_menu_track_names[17], eof_menu_track_selected_18, NULL, D_USER, NULL},
	{eof_menu_track_names[18], eof_menu_track_selected_19, NULL, D_USER, NULL},
	{eof_menu_track_names[19], eof_menu_track_selected_20, NULL, D_USER, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_catalog_menu[] =
{
	{"&Show\tQ", eof_menu_catalog_show, NULL, 0, NULL},
	{"Full &Width\tSHIFT+Q", eof_menu_catalog_toggle_full_width, NULL, 0, NULL},
	{"&Edit Name", eof_menu_catalog_edit_name, NULL, 0, NULL},
	{"Edit &Timing", eof_menu_song_catalog_edit_timing, NULL, 0, NULL},
	{"&Copy", eof_menu_song_catalog_copy, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"&Add\tSHIFT+W", eof_menu_catalog_add, NULL, 0, NULL},
	{"&Delete", eof_menu_catalog_delete, NULL, 0, NULL},
	{"&Reorder", eof_menu_catalog_reorder, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"&Previous\tW", eof_menu_catalog_previous, NULL, 0, NULL},
	{"&Next\tE", eof_menu_catalog_next, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"Find Previous\tShift+F3", eof_menu_catalog_find_prev, NULL, 0, NULL},
	{"Find Next\tF3", eof_menu_catalog_find_next, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_waveform_menu[] =
{
	{"&Show\tF5", eof_menu_song_waveform, NULL, D_USER, NULL},
	{"&Configure", eof_menu_song_waveform_settings, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_spectrogram_menu[] =
{
	{"&Show", eof_menu_song_spectrogram, NULL, D_USER, NULL},
	{"&Configure", eof_menu_song_spectrogram_settings, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_proguitar_menu[] =
{
	{"Enable &Legacy view", eof_menu_song_legacy_view, NULL, D_USER, NULL},
	{"&Previous chord name\t" CTRL_NAME "+Shift+W", eof_menu_previous_chord_result, NULL, 0, NULL},
	{"&Next chord name\t" CTRL_NAME "+Shift+E", eof_menu_next_chord_result, NULL, 0, NULL},
	{"&Highlight notes in arpeggios", eof_menu_song_highlight_arpeggios, NULL, D_USER, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_rocksmith_menu[] =
{
	{"&Fingering view\tF8", eof_menu_song_rocksmith_fingering_view, NULL, 0, NULL},
	{"Flat &DD view", eof_menu_song_flat_dd_view, NULL, 0, NULL},
	{"&Correct chord fingerings", eof_correct_chord_fingerings_menu, NULL, 0, NULL},
	{"Check &Fret hand positions", eof_check_fret_hand_positions_menu, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"Export chord techniques (RS1)", eof_menu_song_rocksmith_export_chord_techniques, NULL, 0, NULL},
	{"Suppress DD warnings", eof_menu_song_rocksmith_suppress_dynamic_difficulty_warnings, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_piano_roll_menu[] =
{
	{"&Display\tShift+Enter", eof_menu_song_toggle_second_piano_roll, NULL, 0, NULL},
	{"S&wap with main piano roll\t" CTRL_NAME "+Enter", eof_menu_song_swap_piano_rolls, NULL, 0, NULL},
	{"&Sync with main piano roll", eof_menu_song_toggle_piano_roll_sync, NULL, 0, NULL},
	{"&Compare", eof_menu_song_doubly_compare_piano_rolls, NULL, 0, NULL},
	{"&One way compare", eof_menu_song_singly_compare_piano_rolls, NULL, 0, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_test_menu[] =
{
	{"Test in &FOF", eof_menu_song_test_fof, NULL, EOF_LINUX_DISABLE, NULL},
	{"Test in &Phase Shift", eof_menu_song_test_ps, NULL, EOF_LINUX_DISABLE, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_song_menu[] =
{
	{"&Seek", NULL, eof_song_seek_menu, 0, NULL},
	{"&Track", NULL, eof_track_selected_menu, 0, NULL},
	{"&File Info", eof_menu_song_file_info, NULL, 0, NULL},
	{"&Audio cues", eof_menu_audio_cues, NULL, 0, NULL},
	{"Display semitones as flat", eof_display_flats_menu, NULL, 0, NULL},
	{"&Waveform Graph", NULL, eof_waveform_menu, 0, NULL},
	{"Spectrogra&m", NULL, eof_spectrogram_menu, 0, NULL},
	{"Show &Heatmap", eof_menu_song_heatmap, NULL, 0, NULL},
	{"Highlight non grid snapped notes", eof_menu_song_highlight_non_grid_snapped_notes, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"&Catalog", NULL, eof_catalog_menu, 0, NULL},
	{"&INI Settings", eof_menu_song_ini_settings, NULL, 0, NULL},
	{"Properties\tF9", eof_menu_song_properties, NULL, 0, NULL},
	{"&Leading Silence", eof_menu_song_add_silence, NULL, 0, NULL},
	{"&Disable click and drag", eof_menu_song_disable_click_drag, NULL, 0, NULL},
	{"Pro &Guitar", NULL, eof_song_proguitar_menu, 0, NULL},
	{"&Rocksmith", NULL, eof_song_rocksmith_menu, 0, NULL},
	{"Second &Piano roll", NULL, eof_song_piano_roll_menu, 0, NULL},
	{"Manage raw MIDI tracks", eof_menu_song_raw_MIDI_tracks, NULL, 0, NULL},
	{"Place floating event", eof_menu_song_add_floating_text_event, NULL, 0, NULL},
	{"", NULL, NULL, 0, NULL},
	{"T&Est song", NULL, eof_song_test_menu, EOF_LINUX_DISABLE, NULL},
	{NULL, NULL, NULL, 0, NULL}
};

MENU eof_filtered_song_menu[EOF_SCRATCH_MENU_SIZE];	//This will be built by eof_create_filtered_menu() to contain the contents of eof_song_menu[] minus the hidden items

char (*eof_ini_dialog_array)[EOF_INI_LENGTH] = NULL;	//Used to point to whichever array of strings is to be edited by the INI dialog functions
unsigned short *eof_ini_dialog_count = NULL;			//Used to point to the counter tracking the number of strings in the above array
// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] Clipboard Paste helper for Song Properties & Default INI reference text
static const char eof_ini_reference_text[] =
	"setting_key = value (UI / Code Name)\n"
	"------------------------------------\n"
	"charter = <name> (Charter / Fretter / frettist)\n"
	"frets = <name> (Charter / Fretter / frettist)\n"
	"name = <title> (Song Title)\n"
	"artist = <artist> (Artist)\n"
	"album = <album> (Album)\n"
	"genre = <genre> (Genre)\n"
	"year = <YYYY> (Year)\n"
	"track = <num> (Track #)\n"
	"delay = <ms> (Delay / midi_offset)\n"
	"loading_phrase = <text> (Loading Text [Non-RS])\n"
	"diff_band = <0-6> (Band Diff. [Non-RS])\n"
	"diff_guitar = <0-6> (5-Fret Lead Diff. [Non-RS])\n"
	"diff_bass = <0-6> (5-Fret Bass Diff. [Non-RS])\n"
	"diff_rhythm = <0-6> (5-Fret Rhythm Diff. [Non-RS])\n"
	"diff_drums = <0-6> (Drums Diff. [Non-RS])\n"
	"diff_drums_real = <0-6> (Pro Drums Diff. [Non-RS])\n"
	"diff_vocals = <0-6> (Vocals Diff. [Non-RS])\n"
	"diff_vocals_harm = <0-6> (Harmony Diff. [Non-RS])\n"
	"diff_keys = <0-6> (Keys Diff. [Non-RS])\n"
	"diff_bass_real = <0-6> (PART REAL_BASS 17-Fret [RS])\n"
	"diff_guitar_real = <0-6> (PART REAL_GUITAR 17-Fret [RS])\n"
	"diff_bass_real_22 = <0-6> (PART REAL_BASS_22 Bonus [RS])\n"
	"diff_guitar_real_22 = <0-6> (PART REAL_GUITAR_22 Bonus [RS])\n"
	"lyrics = <1|0> (Lyrics Icon Flag [Non-RS])\n"
	"eighthnote_hopo = <1|0> (8th Note HO/PO [Non-RS])\n"
	"Note: Applied when creating NEW songs (File > New).";

static int eof_props_paste_btn(DIALOG *d) {
	char *dst = (char *)d->dp2;
	FILE *fp = popen("pbpaste", "r");
	if(fp && dst) {
		size_t n = fread(dst, 1, 254, fp);
		dst[n] = 0;
		while(n > 0 && (dst[n-1] == '\n' || dst[n-1] == '\r')) dst[--n] = 0;
		pclose(fp);
	}
	return D_REDRAW;
}
// [END Gemini4Hydrogen&catara | 2026-11-25 22:32 CET]

DIALOG eof_ini_dialog[] =
{
	/* (proc)             (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                 (dp2) (dp3) */
	{ eof_window_proc, 0,   48,  690, 320, 2,   23,  0,    0,      0,   0,   eof_etext2,          NULL, NULL },
	{ d_agup_list_proc,   12,  84,  240, 138, 2,   23,  0,    0,      0,   0,   (void *)eof_ini_list,NULL, NULL },
	{ d_agup_push_proc,   264, 84,  68,  28,  2,   23,  'a',  D_EXIT, 0,   0,   "&Add",              NULL, (void *)eof_ini_dialog_add },
	{ d_agup_push_proc,   264, 124,  68,  28,  2,   23,  'e',  D_EXIT, 0,   0,   "&Edit",              NULL, (void *)eof_ini_dialog_edit },
	{ d_agup_push_proc,   264, 164, 68,  28,  2,   23,  'l',  D_EXIT, 0,   0,   "De&lete",           NULL, (void *)eof_ini_dialog_delete },
	{ d_agup_button_proc, 12,  235, 240, 28,  2,   23,  '\r', D_EXIT, 0,   0,   "Done",              NULL, NULL },
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] INI key reference box
	{ d_agup_textbox_proc,344, 84,  334, 268, 2,   23,  0,    0,      0,   0,   (void *)eof_ini_reference_text, NULL, NULL },
	// [END Gemini4Hydrogen&catara | 2026-11-25 22:32 CET]
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

char eof_ini_add_dialog_string[EOF_INI_ADD_DIALOG_STRING_LENGTH + 1] = {0};
DIALOG eof_ini_add_dialog[] =
{
	/* (proc)             (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)              (dp2) (dp3) */
	{ eof_window_proc, 0,   48,  314, 106, 2,   23,  0,    0,      0,   0,   eof_ini_add_dialog_string,NULL, NULL },
	{ d_agup_text_proc,   12,  84,  64,  8,   2,   23,  0,    0,      0,   0,   "Text:",          NULL, NULL },
	{ eof_edit_proc,   48,  80,  254, 20,  2,   23,  0,    0,      255, 0,   eof_etext,        NULL, NULL },
	{ d_agup_button_proc, 67,  112, 84,  28,  2,   23,  '\r', D_EXIT, 0,   0,   "OK",             NULL, NULL },
	{ d_agup_button_proc, 163, 112, 78,  28,  2,   23,  0,    D_EXIT, 0,   0,   "Cancel",         NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

///When inserting items into this dialog menu that are before the loading text, update eof_popup_dialog() with the new indexes for the loading text related fields

// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 20:20 CET] CDLC & Fork Metadata dialog
#include <dirent.h>
#include <sys/stat.h>
extern char eof_dlcm_mac[1024], eof_dlcm_pc[1024], eof_dlcm_remote[1024], eof_dlcm_nas[1024], eof_dlcm_temppath[1024];
static char cdlc_tbufs[24][512], cdlc_remote_status_txt[8] = "NOK";
static const char * const cdlc_lang_options[7] = {"EN", "DE", "FR", "IT", "JP", "CH", "RO"};
static char cdlc_lang_buf[16] = "EN";
static char *eof_cdlc_lang_getter(int index, int *list_size) {
	if(index < 0) { if(list_size) *list_size = 7; return NULL; }
	if(index >= 0 && index < 7) return (char *)cdlc_lang_options[index];
	return NULL;
}
static int eof_gp5_dropdown_push_proc(int msg, DIALOG *d, int c);
static int eof_cdlc_lang_dropdown_btn(DIALOG *d) {
	int cur = 0, k, ret;
	DIALOG ddlg[3];
	for(k = 0; k < 7; k++) if(!strcasecmp(cdlc_lang_buf, cdlc_lang_options[k])) { cur = k; break; }
	memset(ddlg, 0, sizeof(ddlg));
	int lx = d->x, ly = d->y + d->h;
	if(ly + 116 > SCREEN_H) ly = d->y - 116;
	if(ly < 4) ly = 4;
	ddlg[0] = (DIALOG){ eof_shadow_box_proc, lx - 2, ly - 2, 92, 114, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	ddlg[1] = (DIALOG){ d_agup_list_proc, lx, ly, 88, 110, 0, 0, 0, D_EXIT, cur, 0, (void *)eof_cdlc_lang_getter, NULL, NULL };
	ddlg[2] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	ret = eof_popup_dialog(ddlg, 1);
	if(ret == 1 && ddlg[1].d1 >= 0 && ddlg[1].d1 < 7) snprintf(cdlc_lang_buf, sizeof(cdlc_lang_buf), "%s", cdlc_lang_options[ddlg[1].d1]);
	return D_REDRAW;
}
static int cdlc_remote_status_state = 0; /* 0=N/A, 1=OK, 2=NOK, 3=OLD */
extern char eof_extapp_tuxguitar[2048];
static int eof_resolve_first_path(const char *multi, char *out, size_t sz);
static int eof_ends_with_dot_app(const char *path);

static void eof_cdlc_today_str(char *out, size_t sz) {
	time_t now = time(NULL); struct tm *tm_info = localtime(&now);
	if(tm_info) strftime(out, sz, "%Y-%m-%d", tm_info); else snprintf(out, sz, "1970-01-01");
}
static void eof_cdlc_expand_path(const char *in, char *out, size_t sz) {
	if(!in || !in[0]) { out[0] = 0; return; }
	if(in[0] == '~' && (in[1] == '/' || in[1] == '\0')) {
		const char *home = getenv("HOME");
		if(home) { snprintf(out, sz, "%s%s", home, in + 1); return; }
	}
	snprintf(out, sz, "%s", in);
}
static void eof_cdlc_pick_default_remote_path(char *out, size_t sz) {
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 17:15 CET] Prioritize dlcm_TempPath (/Volumes/Kits_Software/t/0/0_intheworks) first
	const char *cands[5] = { eof_dlcm_temppath, eof_dlcm_mac, eof_dlcm_pc, eof_dlcm_remote, eof_dlcm_nas };
	// [END Gemini4Hydrogen&catara | 2026-12-13 17:15 CET]
	char expanded[1024]; struct stat st; int i; out[0] = 0;
	for(i = 0; i < 5; i++) {
		if(!cands[i] || !cands[i][0]) continue;
		eof_cdlc_expand_path(cands[i], expanded, sizeof(expanded));
		if(stat(expanded, &st) == 0 && S_ISDIR(st.st_mode)) { snprintf(out, sz, "%s", expanded); return; }
	}
}
static void eof_cdlc_update_remote_status(void) {
	char dir[1024], temp_root[1024], sdir[1024], rem_notes[1400], loc_notes[1400];
	struct stat st_root, st_rem, st_loc;
	const char *proj_base = "";

	eof_cdlc_expand_path(cdlc_tbufs[13], dir, sizeof(dir));
	size_t len = strlen(dir);
	while(len > 1 && (dir[len - 1] == '/' || dir[len - 1] == '\\')) dir[--len] = 0;

	if(eof_song_path[0]) {
		snprintf(sdir, sizeof(sdir), "%s", eof_song_path);
		size_t slen = strlen(sdir);
		while(slen > 1 && (sdir[slen - 1] == '/' || sdir[slen - 1] == '\\')) sdir[--slen] = 0;
		const char *b = strrchr(sdir, '/');
		proj_base = b ? b + 1 : sdir;
	}

	eof_cdlc_expand_path(eof_dlcm_temppath, temp_root, sizeof(temp_root));
	size_t tlen = strlen(temp_root);
	while(tlen > 1 && (temp_root[tlen - 1] == '/' || temp_root[tlen - 1] == '\\')) temp_root[--tlen] = 0;

	/* Check if dlcm_TempPath (or remote base) exists on disk; if not, report N/A */
	int root_exists = 0;
	if(temp_root[0] && stat(temp_root, &st_root) == 0 && S_ISDIR(st_root.st_mode)) {
		root_exists = 1;
	} else if(!temp_root[0] && dir[0]) {
		char parent[1024];
		snprintf(parent, sizeof(parent), "%s", dir);
		char *sl = strrchr(parent, '/');
		if(sl && sl > parent) *sl = 0;
		if(stat(parent, &st_root) == 0 && S_ISDIR(st_root.st_mode)) root_exists = 1;
	}

	if(!root_exists) {
		cdlc_remote_status_state = 0;
		strcpy(cdlc_remote_status_txt, "N/A");
		return;
	}

	/* Resolve remote project notes.eof path */
	rem_notes[0] = 0;
	if(dir[0]) {
		const char *dbase = strrchr(dir, '/');
		dbase = dbase ? dbase + 1 : dir;
		if(proj_base[0] && strcmp(dbase, proj_base) != 0)
			snprintf(rem_notes, sizeof(rem_notes), "%s/%s/notes.eof", dir, proj_base);
		else
			snprintf(rem_notes, sizeof(rem_notes), "%s/notes.eof", dir);
	} else if(temp_root[0] && proj_base[0]) {
		snprintf(rem_notes, sizeof(rem_notes), "%s/%s/notes.eof", temp_root, proj_base);
	}

	if(!rem_notes[0] || stat(rem_notes, &st_rem) != 0 || !S_ISREG(st_rem.st_mode)) {
		cdlc_remote_status_state = 2;
		strcpy(cdlc_remote_status_txt, "NOK");
		return;
	}

	/* Compare local notes.eof mtime & size against remote notes.eof */
	if(eof_song_path[0]) {
		snprintf(loc_notes, sizeof(loc_notes), "%s/notes.eof", sdir);
		if(stat(loc_notes, &st_loc) == 0 && S_ISREG(st_loc.st_mode)) {
			if(st_loc.st_mtime > st_rem.st_mtime || st_loc.st_size != st_rem.st_size) {
				cdlc_remote_status_state = 3;
				strcpy(cdlc_remote_status_txt, "OLD");
				return;
			}
		}
	}

	cdlc_remote_status_state = 1;
	strcpy(cdlc_remote_status_txt, "OK");
}
static int eof_cdlc_status_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW) {
		int fg = (cdlc_remote_status_state == 1) ? makecol(0, 150, 0)
		       : (cdlc_remote_status_state == 3) ? makecol(210, 110, 0)
		       : (cdlc_remote_status_state == 0) ? makecol(110, 110, 110)
		       : makecol(200, 0, 0);
		rectfill(screen, d->x, d->y, d->x + d->w - 1, d->y + d->h - 1, d->bg);
		textout_centre_ex(screen, font, (char *)d->dp, d->x + d->w / 2, d->y + (d->h - text_height(font)) / 2, fg, d->bg);
		return D_O_K;
	}
	return d_agup_text_proc(msg, d, c);
}
// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 22:25 CET] Auto-pick .gp when .gp5 missing & sync newly added GP files into BasedOn_GP
static int eof_cdlc_has_ext_in_song_dir(const char *ext) {
	DIR *dp; struct dirent *ep; struct stat st; char full[1200];
	size_t wlen = strlen(ext);
	if(!eof_song_path[0]) return 0;
	dp = opendir(eof_song_path); if(!dp) return 0;
	while((ep = readdir(dp)) != NULL) {
		size_t nlen = strlen(ep->d_name);
		if(nlen <= wlen) continue;
		if(strcasecmp(ep->d_name + nlen - wlen, ext) != 0) continue;
		snprintf(full, sizeof(full), "%s/%s", eof_song_path, ep->d_name);
		if(stat(full, &st) == 0 && S_ISREG(st.st_mode)) { closedir(dp); return 1; }
	}
	closedir(dp);
	return 0;
}

static void eof_cdlc_append_semicolon_item(char *buf, size_t sz, const char *item) {
	if(!buf || sz == 0 || !item || !item[0]) return;
	char tmp[1024];
	snprintf(tmp, sizeof(tmp), "%s", buf);
	char *tok = tmp;
	while(tok && *tok) {
		char *semi = strchr(tok, ';');
		if(semi) *semi = 0;
		while(*tok == ' ' || *tok == '\t') tok++;
		if(strcasecmp(tok, item) == 0) return;
		tok = semi ? semi + 1 : NULL;
	}
	size_t cur = strlen(buf);
	if(cur > 0 && cur + 1 < sz) { buf[cur++] = ';'; buf[cur] = 0; }
	strncat(buf, item, sz - strlen(buf) - 1);
}

static void eof_cdlc_scan_gp_files(char *out, size_t sz) {
	DIR *dp; struct dirent *ep; struct stat st; char full[1200];
	off_t sizes[64]; int count = 0;
	if(!out || sz == 0 || !eof_song_path[0]) return;
	const char *want_ext = eof_cdlc_has_ext_in_song_dir(".gp5") ? ".gp5" : ".gp";
	size_t wlen = strlen(want_ext);
	dp = opendir(eof_song_path); if(!dp) return;
	while((ep = readdir(dp)) != NULL) {
		size_t nlen = strlen(ep->d_name); if(nlen <= wlen) continue;
		if(strcasecmp(ep->d_name + nlen - wlen, want_ext) != 0) continue;
		snprintf(full, sizeof(full), "%s/%s", eof_song_path, ep->d_name);
		if(stat(full, &st) != 0 || !S_ISREG(st.st_mode)) continue;
		int dup = 0, k; for(k = 0; k < count; k++) if(sizes[k] == st.st_size) { dup = 1; break; }
		if(dup) continue; if(count < 64) sizes[count++] = st.st_size;
		eof_cdlc_append_semicolon_item(out, sz, ep->d_name);
	}
	closedir(dp);
}

static int eof_cdlc_add_gp_file_btn(DIALOG *d) {
	(void)d;
	const char *start_dir = eof_song_path[0] ? eof_song_path : eof_last_eof_path;
	char *picked = ncd_file_select(0, start_dir, "Select Guitar Pro File (.gp5 / .gp)", NULL);
	eof_clear_input();
	if(picked && picked[0]) {
		eof_cdlc_append_semicolon_item(cdlc_tbufs[7], 510, picked);
		return D_REDRAW;
	}
	return D_O_K;
}
static void eof_cdlc_meta_filepath(char *out, size_t sz) {
	if(eof_song_path[0]) snprintf(out, sz, "%s/cdlc_meta.ini", eof_song_path); else snprintf(out, sz, "cdlc_meta.ini");
}
// [END Gemini4Hydrogen&catara | 2026-12-13 22:25 CET]
static int eof_cdlc_paste_btn(DIALOG *d) {
	int idx = d->d1; char clip[512] = {0}; FILE *fp = popen("pbpaste", "r");
	if(fp && idx >= 0 && idx < 24) {
		size_t n = fread(clip, 1, sizeof(clip) - 1, fp); clip[n] = 0;
		while(n > 0 && (clip[n - 1] == '\n' || clip[n - 1] == '\r')) clip[--n] = 0;
		pclose(fp);
		if(clip[0]) {
			if(((idx >= 4 && idx <= 8) || idx == 22) && cdlc_tbufs[idx][0]) {
				size_t cur = strlen(cdlc_tbufs[idx]);
				if(cdlc_tbufs[idx][cur - 1] != ';') strncat(cdlc_tbufs[idx], ";", 510 - cur);
				strncat(cdlc_tbufs[idx], clip, 510 - strlen(cdlc_tbufs[idx]));
			} else snprintf(cdlc_tbufs[idx], 511, "%s", clip);
			if(idx == 13) eof_cdlc_update_remote_status();
		}
	}
	return D_REDRAW;
}
static int eof_cdlc_browse_remote_btn(DIALOG *d) {
	(void)d; char buf[512] = {0};
	FILE *fp = popen("osascript -e 'POSIX path of (choose folder with prompt \"Select SaveRemotelyPath folder\")' 2>/dev/null", "r");
	if(fp) {
		size_t n = fread(buf, 1, sizeof(buf) - 1, fp); buf[n] = 0;
		while(n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r' || buf[n - 1] == '/')) buf[--n] = 0;
		pclose(fp);
	}
	if(buf[0]) { snprintf(cdlc_tbufs[13], 511, "%s", buf); eof_cdlc_update_remote_status(); }
	return D_REDRAW;
}
static void eof_cdlc_meta_rw(DIALOG *dlg, int save);
static int eof_cdlc_get_multitracks_info(char *rel_path, size_t rel_sz, char *file_list, size_t list_sz);

static int eof_cdlc_copy_remote_btn(DIALOG *d) {
	(void)d; char src[1024], dst[1024], cmd[2400];
	if(!eof_song_path[0] || !cdlc_tbufs[13][0]) return D_O_K;
	snprintf(src, sizeof(src), "%s", eof_song_path);
	size_t slen = strlen(src);
	while(slen > 1 && (src[slen - 1] == '/' || src[slen - 1] == '\\')) src[--slen] = 0;
	eof_cdlc_expand_path(cdlc_tbufs[13], dst, sizeof(dst));
	size_t dlen = strlen(dst);
	while(dlen > 1 && (dst[dlen - 1] == '/' || dst[dlen - 1] == '\\')) dst[--dlen] = 0;
	if(!src[0] || !dst[0]) return D_O_K;
	snprintf(cmd, sizeof(cmd), "mkdir -p \"%s\" && cp -R \"%s\" \"%s/\"", dst, src, dst);
	int rc = system(cmd);
	if(rc == 0) {
		const char *proj_folder = strrchr(src, '/');
		proj_folder = proj_folder ? proj_folder + 1 : src;
		if(proj_folder[0]) {
			const char *dst_base = strrchr(dst, '/');
			dst_base = dst_base ? dst_base + 1 : dst;
			if(strcmp(dst_base, proj_folder) != 0) {
				snprintf(cdlc_tbufs[13], 511, "%s/%s", dst, proj_folder);
			} else {
				snprintf(cdlc_tbufs[13], 511, "%s", dst);
			}
			eof_cdlc_meta_rw(NULL, 1);
		}
	}
	eof_cdlc_update_remote_status();
	allegro_message(rc == 0 ? "Song folder copied to:\n%s" : "Failed to copy song folder to:\n%s", cdlc_tbufs[13]);
	return D_REDRAW;
}
static int eof_cdlc_is_video_file(const char *name) {
	static const char * const exts[] = {".mp4", ".mov", ".mkv", ".webm", ".avi", ".m4v", ".wmv", ".flv"};
	size_t nlen, i;
	if(!name) return 0;
	nlen = strlen(name);
	for(i = 0; i < sizeof(exts) / sizeof(exts[0]); i++) {
		size_t elen = strlen(exts[i]);
		if(nlen > elen && strcasecmp(name + nlen - elen, exts[i]) == 0) return 1;
	}
	return 0;
}

static void eof_cdlc_scan_video_dir_rec(const char *dir_path, const char *rel_prefix, char *out, size_t sz, int depth) {
	DIR *dp; struct dirent *ep; struct stat st; char full[1200], rel[1024];
	if(depth > 3 || !dir_path || !dir_path[0]) return;
	dp = opendir(dir_path);
	if(!dp) return;
	while((ep = readdir(dp)) != NULL) {
		if(ep->d_name[0] == '.') continue;
		snprintf(full, sizeof(full), "%s/%s", dir_path, ep->d_name);
		if(stat(full, &st) != 0) continue;
		if(rel_prefix && rel_prefix[0]) snprintf(rel, sizeof(rel), "%s/%s", rel_prefix, ep->d_name);
		else snprintf(rel, sizeof(rel), "%s", ep->d_name);
		if(S_ISDIR(st.st_mode)) {
			eof_cdlc_scan_video_dir_rec(full, rel, out, sz, depth + 1);
		} else if(S_ISREG(st.st_mode) && st.st_size > 0 && eof_cdlc_is_video_file(ep->d_name)) {
			eof_cdlc_append_semicolon_item(out, sz, rel);
		}
	}
	closedir(dp);
}

static void eof_cdlc_scan_video_file(char *out, size_t sz) {
	char sdir[1024];
	if(!out || sz == 0 || !eof_song_path[0]) return;
	snprintf(sdir, sizeof(sdir), "%s", eof_song_path);
	size_t slen = strlen(sdir);
	while(slen > 1 && sdir[slen - 1] == '/') sdir[--slen] = 0;
	eof_cdlc_scan_video_dir_rec(sdir, "", out, sz, 0);
}

static int eof_cdlc_add_video_file_btn(DIALOG *d) {
	(void)d;
	const char *start_dir = eof_song_path[0] ? eof_song_path : eof_last_eof_path;
	char *picked = ncd_file_select(0, start_dir, "Select Video Clip File", NULL);
	eof_clear_input();
	if(picked && picked[0]) {
		if(eof_song_path[0]) {
			char sdir[1024];
			snprintf(sdir, sizeof(sdir), "%s", eof_song_path);
			size_t slen = strlen(sdir);
			while(slen > 1 && sdir[slen - 1] == '/') sdir[--slen] = 0;
			if(strncmp(picked, sdir, slen) == 0 && picked[slen] == '/') {
				eof_cdlc_append_semicolon_item(cdlc_tbufs[21], 510, picked + slen + 1);
				return D_REDRAW;
			}
		}
		eof_cdlc_append_semicolon_item(cdlc_tbufs[21], 510, picked);
		return D_REDRAW;
	}
	return D_O_K;
}

static int eof_cdlc_open_field_btn(DIALOG *d) {
	int idx = d ? d->d1 : -1;
	char tux_app[1024] = {0}, sdir[1024] = {0}, tmp[512];
	int opened = 0;

	if(idx < 0 || idx >= 22 || !cdlc_tbufs[idx][0]) {
		allegro_message("This field is empty.");
		return D_O_K;
	}
	if(eof_song_path[0]) {
		snprintf(sdir, sizeof(sdir), "%s", eof_song_path);
		size_t slen = strlen(sdir);
		while(slen > 1 && sdir[slen - 1] == '/') sdir[--slen] = 0;
	}
	if(idx == 7) (void)eof_resolve_first_path(eof_extapp_tuxguitar, tux_app, sizeof(tux_app));

	snprintf(tmp, sizeof(tmp), "%s", cdlc_tbufs[idx]);
	char *tok = tmp;
	while(tok && *tok) {
		char *semi = strchr(tok, ';');
		if(semi) *semi = 0;
		while(*tok == ' ' || *tok == '\t') tok++;
		size_t tlen = strlen(tok);
		while(tlen > 0 && (tok[tlen - 1] == ' ' || tok[tlen - 1] == '\t' || tok[tlen - 1] == '\r' || tok[tlen - 1] == '\n')) tok[--tlen] = 0;
		if(tok[0]) {
			char cmd[2400];
			int is_gp = (idx == 7) || (tlen > 3 && (!strcasecmp(tok + tlen - 3, ".gp") || (tlen > 4 && (!strcasecmp(tok + tlen - 4, ".gp5") || !strcasecmp(tok + tlen - 4, ".gp4") || !strcasecmp(tok + tlen - 4, ".gp3") || !strcasecmp(tok + tlen - 4, ".gpx")))));
			if(is_gp) {
				char gp_full[1400];
				if(tok[0] == '/' || tok[0] == '~') eof_cdlc_expand_path(tok, gp_full, sizeof(gp_full));
				else if(sdir[0]) snprintf(gp_full, sizeof(gp_full), "%s/%s", sdir, tok);
				else snprintf(gp_full, sizeof(gp_full), "%s", tok);

				if(tux_app[0]) {
					if(eof_ends_with_dot_app(tux_app))
						snprintf(cmd, sizeof(cmd), "open -a \"%s\" \"%s\"", tux_app, gp_full);
					else
						snprintf(cmd, sizeof(cmd), "\"\"%s\" \"%s\" &", tux_app, gp_full);
				} else {
					snprintf(cmd, sizeof(cmd), "open \"%s\"", gp_full);
				}
			} else if(idx == 21) {
				char vid_full[1400];
				if(tok[0] == '/' || tok[0] == '~') eof_cdlc_expand_path(tok, vid_full, sizeof(vid_full));
				else if(sdir[0]) snprintf(vid_full, sizeof(vid_full), "%s/%s", sdir, tok);
				else snprintf(vid_full, sizeof(vid_full), "%s", tok);
				snprintf(cmd, sizeof(cmd), "open \"%s\"", vid_full);
			} else {
				char url[1200];
				if(strncmp(tok, "http://", 7) == 0 || strncmp(tok, "https://", 8) == 0 || strncmp(tok, "spotify:", 8) == 0)
					snprintf(url, sizeof(url), "%s", tok);
				else
					snprintf(url, sizeof(url), "https://%s", tok);
				snprintf(cmd, sizeof(cmd), "open \"%s\"", url);
			}
			(void)system(cmd);
			opened++;
		}
		tok = semi ? semi + 1 : NULL;
	}
	if(opened == 0) allegro_message("This field is empty.");
	return D_O_K;
}

static void eof_sh_quote(const char *in, char *out, size_t sz) {
	size_t j = 0;
	if(!out || sz == 0) return;
	if(j + 1 < sz) out[j++] = 39;
	if(in) {
		for(; *in && j + 5 < sz; in++) {
			if(*in == 39) {
				out[j++] = 39; out[j++] = 92; out[j++] = 39; out[j++] = 39;
			} else {
				out[j++] = *in;
			}
		}
	}
	if(j + 1 < sz) out[j++] = 39;
	out[j] = 0;
}

static void eof_resolve_song_dir(char *out, size_t sz);
static int eof_cdlc_collect_oggs_from_dir_semicolon(const char *target_dir, char *out, size_t sz) {
	char sdir[1024] = {0}, tdir[1200] = {0}, full[1400], entry[512], prefix[512] = {0};
	DIR *dp; struct dirent *ep; struct stat st;
	int cnt = 0;
	if(!out || sz == 0) return 0;
	out[0] = 0;
	if(!target_dir || !target_dir[0]) return 0;
	snprintf(tdir, sizeof(tdir), "%s", target_dir);
	size_t tlen = strlen(tdir);
	while(tlen > 1 && (tdir[tlen - 1] == '/' || tdir[tlen - 1] == '\\')) tdir[--tlen] = 0;

	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(sdir[0]) {
		size_t slen = strlen(sdir);
		if(strcmp(tdir, sdir) == 0) {
			prefix[0] = 0;
		} else if(strncmp(tdir, sdir, slen) == 0 && (tdir[slen] == '/' || tdir[slen] == '\\')) {
			const char *rel = tdir + slen + 1;
			snprintf(prefix, sizeof(prefix), "%s\\", rel);
			char *p;
			for(p = prefix; *p; p++) if(*p == '/') *p = '\\';
		} else {
			snprintf(prefix, sizeof(prefix), "%s/", tdir);
		}
	} else {
		snprintf(prefix, sizeof(prefix), "%s/", tdir);
	}

	dp = opendir(tdir);
	if(!dp) return 0;
	while((ep = readdir(dp)) != NULL) {
		size_t nl = strlen(ep->d_name);
		if(ep->d_name[0] == '.' || nl < 5) continue;
		if(strcasecmp(ep->d_name + nl - 4, ".ogg") != 0) continue;
		if(strcmp(tdir, sdir) == 0 && strcasecmp(ep->d_name, "guitar.ogg") == 0) continue;
		snprintf(full, sizeof(full), "%s/%s", tdir, ep->d_name);
		if(stat(full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
			snprintf(entry, sizeof(entry), "%s%s", prefix, ep->d_name);
			eof_cdlc_append_semicolon_item(out, sz, entry);
			cnt++;
		}
	}
	closedir(dp);
	return cnt;
}

static int eof_cdlc_collect_guitar_oggs_semicolon(char *out, size_t sz) {
	char sdir[1024] = {0}, gdir[1200] = {0};
	if(!out || sz == 0) return 0;
	out[0] = 0;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) return 0;
	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	return eof_cdlc_collect_oggs_from_dir_semicolon(gdir, out, sz);
}

extern DIALOG eof_cdlc_metadata_dialog[];
static int eof_cdlc_browse_multitrack_btn(DIALOG *d) {
	(void)d;
	char folder[1024] = {0}, sdir[1024] = {0}, gdir[1200] = {0}, cmd[1600];
	char found_oggs[512] = {0};
	struct stat st;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	if(sdir[0] && stat(gdir, &st) == 0 && S_ISDIR(st.st_mode)) {
		snprintf(cmd, sizeof(cmd), "osascript -e 'POSIX path of (choose folder with prompt \"Select Multitracks Folder (.ogg stems)\" default location POSIX file \"%s\")' 2>/dev/null", gdir);
	} else if(sdir[0]) {
		snprintf(cmd, sizeof(cmd), "osascript -e 'POSIX path of (choose folder with prompt \"Select Multitracks Folder (.ogg stems)\" default location POSIX file \"%s\")' 2>/dev/null", sdir);
	} else {
		snprintf(cmd, sizeof(cmd), "osascript -e 'POSIX path of (choose folder with prompt \"Select Multitracks Folder (.ogg stems)\")' 2>/dev/null");
	}
	FILE *fp = popen(cmd, "r");
	if(fp) {
		size_t n = fread(folder, 1, sizeof(folder) - 1, fp);
		folder[n] = 0;
		while(n > 0 && (folder[n - 1] == '\n' || folder[n - 1] == '\r' || folder[n - 1] == '/')) folder[--n] = 0;
		pclose(fp);
	}
	if(!folder[0]) return D_O_K;
	int cnt = eof_cdlc_collect_oggs_from_dir_semicolon(folder, found_oggs, sizeof(found_oggs));
	if(cnt > 0) {
		snprintf(cdlc_tbufs[22], 511, "%s", found_oggs);
		eof_cdlc_metadata_dialog[88].flags = (cnt >= 2) ? D_SELECTED : 0;
		allegro_message("Detected %d .ogg multitrack stem(s) in:\n%s", cnt, folder);
	} else {
		allegro_message("No non-empty .ogg stem files found in:\n%s", folder);
	}
	return D_REDRAW;
}

static void eof_cdlc_detect_track_flags(int *out_piano, int *out_tenor) {
	unsigned long t;
	int has_piano = 0, has_tenor = 0;
	if(eof_song) {
		for(t = 1; t < eof_song->tracks; t++) {
			const char *n1, *n2;
			char comb[256];
			if(!eof_song->track[t]) continue;
			if(eof_get_track_size_all(eof_song, t) == 0 && !(eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME)) continue;
			n1 = eof_song->track[t]->name;
			n2 = (eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME) ? eof_song->track[t]->altname : "";
			snprintf(comb, sizeof(comb), "%s %s", n1, n2);
			if(strcasestr(comb, "keyboard") || strcasestr(comb, "synth") || strcasestr(comb, "keys") ||
			   strcasestr(comb, "synthesizer") || strcasestr(comb, "piano") || strcasestr(comb, "wind") ||
			   strcasestr(comb, "strings")) {
				has_piano = 1;
			}
			if(eof_track_is_pro_guitar_track(eof_song, t) || t == EOF_TRACK_GUITAR || t == EOF_TRACK_BASS || t == EOF_TRACK_RHYTHM || t == EOF_TRACK_GUITAR_COOP) {
				if(strcasestr(comb, "vocal") || strcasestr(comb, "voice") || strcasestr(comb, "tenor") || strcasestr(comb, "sax") || strcasestr(comb, "sing")) {
					has_tenor = 1;
				}
			}
		}
	}
	if(out_piano) *out_piano = has_piano;
	if(out_tenor) *out_tenor = has_tenor;
}

static void eof_cdlc_meta_rw(DIALOG *dlg, int save) {
	char path[1024], ogg_semicolon[512] = {0};
	const char *tkeys[] = {"Version","CDLCID","txt_EoFPath","YBLink","BasedOnYB","BasedOnCF","BaseOnRB","BasedOn_GP","TabLinks","Spotify","Description","toDo","ToneDetails","SaveRemotelyPath","PackageDate","UpdateDate","PackageDetails","CF_Author","SongtitleSort","ArtistSort","AlbumSort","VideoClip_Path","Multitracks_Path"};
	const char *legacy[] = {"","","","","BasedOnYB -s (sepBy\";\"):","BasedOnCF -s (sepBy\";\"):","BaseOnRB -s (sepBy\";\"):","BasedOn_GP -s (sepBy\";\"):","TabLinks -s (sepBy\";\"):","","","","","","","","","","Songtitle","Artist","Album","",""};
	const char *ckeys[] = {"SaveInVerisonInfo","SaveInDB","SaveRemotely","Has_Slide","Has_Acoustic","NOTProductionReady","Has_AIUsedForGeneration","Is_AIFullyGenerated"};
	const char *extra_ckeys[] = {"Has_Multitracks","Is_Amateur","Has_Piano-Synth-Wind-Strings","Has_TenorTrack","Is_Live","Is_Cover"};
	int i, ogg_stem_cnt = 0, wav_stem_cnt = 0, def_piano = 0, def_tenor = 0;
	eof_cdlc_meta_filepath(path, sizeof(path));
	ogg_stem_cnt = eof_cdlc_collect_guitar_oggs_semicolon(ogg_semicolon, sizeof(ogg_semicolon));
	wav_stem_cnt = eof_cdlc_get_multitracks_info(NULL, 0, NULL, 0);
	eof_cdlc_detect_track_flags(&def_piano, &def_tenor);
	if(!save) {
		const char *dt = (eof_song && eof_song->tags && eof_song->tags->title[0]) ? eof_song->tags->title : eof_etext;
		const char *da = (eof_song && eof_song->tags && eof_song->tags->artist[0]) ? eof_song->tags->artist : eof_etext2;
		const char *dl = (eof_song && eof_song->tags && eof_song->tags->album[0]) ? eof_song->tags->album : eof_etext8;
		push_config_state(); set_config_file(path);
		for(i = 0; i < 23; i++) {
			const char *val = get_config_string("CDLC", tkeys[i], "");
			if(!val[0] && legacy[i][0]) val = get_config_string("CDLC", legacy[i], "");
// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 17:05 CET] Default empty Version to eof_default_version (0.1)
			extern char eof_default_version[64];
			if(!val[0] && i == 0) val = (eof_default_version[0] ? eof_default_version : "0.1");
// [END Gemini4Hydrogen&catara | 2026-12-13 17:05 CET]
			if(!val[0] && i == 2) val = eof_filename;
			if(!val[0] && i == 18) val = dt;
			if(!val[0] && i == 19) val = da;
			if(!val[0] && i == 20) val = dl;
			strncpy(cdlc_tbufs[i], val, 510); cdlc_tbufs[i][510] = 0;
		}
		if(ogg_stem_cnt > 0 && (!cdlc_tbufs[22][0] || strcmp(cdlc_tbufs[22], "guitar/") == 0 || strcmp(cdlc_tbufs[22], "./") == 0)) {
			snprintf(cdlc_tbufs[22], 511, "%s", ogg_semicolon);
		}
		eof_cdlc_scan_gp_files(cdlc_tbufs[7], 510);
		eof_cdlc_scan_video_file(cdlc_tbufs[21], 510);
		if(!cdlc_tbufs[13][0]) eof_cdlc_pick_default_remote_path(cdlc_tbufs[13], 510);
		if(!cdlc_tbufs[14][0]) eof_cdlc_today_str(cdlc_tbufs[14], 510);
		{
			const char *lval = get_config_string("CDLC", "Language", "EN");
			snprintf(cdlc_lang_buf, sizeof(cdlc_lang_buf), "%s", (lval && lval[0]) ? lval : "EN");
		}
		if(dlg) {
			int def_mt = (ogg_stem_cnt >= 2 || wav_stem_cnt >= 2 || cdlc_tbufs[22][0]) ? 1 : 0;
			int extra_defs[6] = { def_mt, 0, def_piano, def_tenor, 0, 0 };
			for(i = 0; i < 8; i++) dlg[55 + i].flags = get_config_int("CDLC", ckeys[i], 0) ? D_SELECTED : 0;
			for(i = 0; i < 6; i++) {
				int v = get_config_int("CDLC", extra_ckeys[i], extra_defs[i]);
				if(extra_defs[i]) v = 1;
				dlg[88 + i].flags = v ? D_SELECTED : 0;
			}
		}
		pop_config_state(); eof_cdlc_update_remote_status();
	} else {
		int cvals[8] = {0}, extra_vals[6] = {0};
		int def_mt = (ogg_stem_cnt >= 2 || wav_stem_cnt >= 2 || cdlc_tbufs[22][0]) ? 1 : 0;
		int extra_defs[6] = { def_mt, 0, def_piano, def_tenor, 0, 0 };
		if(!dlg) {
			push_config_state(); set_config_file(path);
			for(i = 0; i < 8; i++) cvals[i] = get_config_int("CDLC", ckeys[i], 0);
			for(i = 0; i < 6; i++) {
				extra_vals[i] = get_config_int("CDLC", extra_ckeys[i], extra_defs[i]);
				if(extra_defs[i]) extra_vals[i] = 1;
			}
			pop_config_state();
		}
		if(ogg_stem_cnt > 0 && (!cdlc_tbufs[22][0] || strcmp(cdlc_tbufs[22], "guitar/") == 0 || strcmp(cdlc_tbufs[22], "./") == 0)) {
			snprintf(cdlc_tbufs[22], 511, "%s", ogg_semicolon);
		}
		FILE *f = fopen(path, "w");
		if(f) {
			fprintf(f, "[CDLC]\n");
			for(i = 0; i < 22; i++) fprintf(f, "%s=%s\n", tkeys[i], cdlc_tbufs[i]);
			for(i = 0; i < 8; i++) fprintf(f, "%s=%d\n", ckeys[i], dlg ? ((dlg[55 + i].flags & D_SELECTED) ? 1 : 0) : cvals[i]);
			for(i = 0; i < 6; i++) fprintf(f, "%s=%d\n", extra_ckeys[i], dlg ? ((dlg[88 + i].flags & D_SELECTED) ? 1 : 0) : extra_vals[i]);
			fprintf(f, "Language=%s\n", cdlc_lang_buf[0] ? cdlc_lang_buf : "EN");
			fprintf(f, "Multitracks_Path=%s\n", cdlc_tbufs[22]);
			const char *st_title = (eof_song && eof_song->tags) ? eof_song->tags->title : eof_etext;
			const char *st_artist = (eof_song && eof_song->tags) ? eof_song->tags->artist : eof_etext2;
			const char *st_charter = (eof_song && eof_song->tags) ? eof_song->tags->frettist : eof_etext3;
			const char *st_album = (eof_song && eof_song->tags) ? eof_song->tags->album : eof_etext8;
			const char *st_genre = (eof_song && eof_song->tags) ? eof_song->tags->genre : eof_etext9;
			const char *st_tracknum = (eof_song && eof_song->tags) ? eof_song->tags->tracknumber : eof_etext10;
			const char *st_year = (eof_song && eof_song->tags) ? eof_song->tags->year : eof_etext5;
			const char *st_comment = (eof_song && eof_song->tags) ? eof_song->tags->loading_text : eof_etext6;
			long st_delay = (eof_song && eof_song->tags) ? eof_song->tags->ogg[0].midi_offset : atol(eof_etext4);
			char st_diff[16] = {0};
			if(eof_song && eof_song->tags) { if(eof_song->tags->difficulty != 0xFF) snprintf(st_diff, sizeof(st_diff), "%lu", eof_song->tags->difficulty); }
			else snprintf(st_diff, sizeof(st_diff), "%s", eof_etext7);
			int sp_lyrics = (eof_song && eof_song->tags) ? (eof_song->tags->lyrics ? 1 : 0) : 0;
			int sp_hopo = (eof_song && eof_song->tags) ? (eof_song->tags->eighth_note_hopo ? 1 : 0) : 0;
			int sp_fhp_pg = (eof_song && eof_song->tags) ? (eof_song->tags->eof_fret_hand_pos_1_pg ? 1 : 0) : 0;
			int sp_fhp_pb = (eof_song && eof_song->tags) ? (eof_song->tags->eof_fret_hand_pos_1_pb ? 1 : 0) : 0;
			int sp_acc_ts = (eof_song && eof_song->tags) ? (eof_song->tags->accurate_ts ? 1 : 0) : 0;
			int sp_foflc = (eof_song && eof_song->tags) ? (eof_song->tags->foflc_export_without_pitch_shifts ? 1 : 0) : 0;
			fprintf(f, "\n[SongProperties]\n");
			fprintf(f, "Songtitle=%s\nArtist=%s\nCharter=%s\nAlbum=%s\nGenre=%s\n", st_title, st_artist, st_charter, st_album, st_genre);
			fprintf(f, "TrackNumber=%s\nDelay=%ld\nYear=%s\nDiff=%s\n", st_tracknum, st_delay, st_year, st_diff);
			fprintf(f, "SongComment=%s\nLyrics=%d\nEighthNoteHOPO=%d\n", st_comment, sp_lyrics, sp_hopo);
			fprintf(f, "UseFretHandPos1ProG=%d\nUseFretHandPos1ProB=%d\n", sp_fhp_pg, sp_fhp_pb);
			fprintf(f, "UseAccurateTimeSignatures=%d\nFoFLCExportWithoutPitchShifts=%d\n", sp_acc_ts, sp_foflc);
			fclose(f);
		}
	}
}
void eof_cdlc_on_song_open(void) { eof_cdlc_meta_rw(NULL, 0); if(!cdlc_tbufs[14][0]) eof_cdlc_today_str(cdlc_tbufs[14], 510); eof_cdlc_meta_rw(NULL, 1); }
void eof_cdlc_on_song_save(void) { eof_cdlc_meta_rw(NULL, 0); if(!cdlc_tbufs[15][0]) { eof_cdlc_today_str(cdlc_tbufs[15], 510); eof_cdlc_meta_rw(NULL, 1); } }
void eof_cdlc_on_project_create(void) { eof_cdlc_meta_rw(NULL, 0); if(!cdlc_tbufs[13][0]) eof_cdlc_pick_default_remote_path(cdlc_tbufs[13], 510); if(!cdlc_tbufs[14][0]) eof_cdlc_today_str(cdlc_tbufs[14], 510); eof_cdlc_meta_rw(NULL, 1); }
// [BEGIN Gemini4Hydrogen&catara | 2026-11-30 01:23 CET] Log imported GP file and matched tracks into Description
void eof_cdlc_append_gp_import(const char *gp_fn, unsigned long gp_idx, const char *gp_track_name, const char *eof_track_name) {
	char entry[256];
	const char *base = gp_fn ? strrchr(gp_fn, '/') : NULL;
	const char *bwin = gp_fn ? strrchr(gp_fn, '\\') : NULL;
	if(bwin && (!base || bwin > base)) base = bwin;
	base = base ? base + 1 : (gp_fn ? gp_fn : "");
	if(!base[0]) return;
	eof_cdlc_meta_rw(NULL, 0);
	snprintf(entry, sizeof(entry), "%s: GP Track %lu (%s) -> %s",
		base, gp_idx + 1, (gp_track_name && gp_track_name[0]) ? gp_track_name : "Unnamed",
		(eof_track_name && eof_track_name[0]) ? eof_track_name : "Unknown");
	if(!strstr(cdlc_tbufs[10], entry)) {
		size_t cur = strlen(cdlc_tbufs[10]);
		if(cur > 0 && cur + 2 < 510) { strcat(cdlc_tbufs[10], "; "); cur += 2; }
		if(cur < 510) strncat(cdlc_tbufs[10], entry, 510 - cur);
		eof_cdlc_meta_rw(NULL, 1);
	}
}
// [END Gemini4Hydrogen&catara | 2026-11-30 01:23 CET]
void eof_cdlc_on_ogg_import(const char *ogg_path) {
	OggVorbis_File vf; const char *base, *bwin; long br = 0;
	char entry[256], yt_url[256] = {0}; int i;
	if(!ogg_path || !ogg_path[0]) return;
	base = strrchr(ogg_path, "/"[0]); bwin = strrchr(ogg_path, "\\"[0]);
	if(bwin && (!base || bwin > base)) base = bwin;
	base = base ? base + 1 : ogg_path;
	eof_cdlc_meta_rw(NULL, 0);
	if(ov_fopen(ogg_path, &vf) == 0) {
		vorbis_comment *vc = ov_comment(&vf, -1);
		vorbis_info *vi = ov_info(&vf, -1);
		br = ov_bitrate(&vf, -1);
		if(br <= 0 && vi && vi->bitrate_nominal > 0) br = vi->bitrate_nominal;
		if(vc) for(i = 0; i < vc->comments; i++) {
			const char *c = vc->user_comments[i], *p = NULL;
			if(!c) continue;
			p = strstr(c, "https://");
			if(!p) p = strstr(c, "http://");
			if(!p) p = strstr(c, "://youtube.com");
			if(!p) p = strstr(c, "://youtube.com");
			if(!p) p = strstr(c, "youtu.be/");
			if(p && (strstr(p, "youtube.com") || strstr(p, "youtu.be"))) {
				size_t k = 0;
				while(p[k] && p[k] > 32 && p[k] != 34 && p[k] != 60 && p[k] != 62 && k < 254) yt_url[k++] = p[k];
				yt_url[k] = 0; break;
			}
		}
		ov_clear(&vf);
	}
	if(yt_url[0] && !strstr(cdlc_tbufs[3], yt_url)) {
		size_t cur = strlen(cdlc_tbufs[3]);
		if(cur > 0 && cur + 2 < 510) { strcat(cdlc_tbufs[3], "; "); cur += 2; }
		if(cur < 510) strncat(cdlc_tbufs[3], yt_url, 510 - cur);
	}
	if(br > 0) snprintf(entry, sizeof(entry), "Based on: %s (%ld kbps)", base, br / 1000);
	else snprintf(entry, sizeof(entry), "Based on: %s", base);
	if(!strstr(cdlc_tbufs[10], entry)) {
		size_t cur = strlen(cdlc_tbufs[10]);
		if(cur > 0 && cur + 2 < 510) { strcat(cdlc_tbufs[10], "; "); cur += 2; }
		if(cur < 510) strncat(cdlc_tbufs[10], entry, 510 - cur);
	}
	eof_cdlc_meta_rw(NULL, 1);
}
DIALOG eof_cdlc_metadata_dialog[] = {
	{ eof_window_proc, 0, 0, 820, 540, 0, 0, 0, 0, 0, 0, "CDLC / Fork Properties (41 Fields)", NULL, NULL },
	{ d_agup_text_proc, 12, 30, 166, 12, 0, 0, 0, 0, 0, 0, "Version", NULL, NULL },
	{ eof_edit_proc, 188, 26, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[0], NULL, NULL },
	{ d_agup_push_proc, 424, 26, 44, 18, 0, 0, 0, 0, 0, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 51, 166, 12, 0, 0, 0, 0, 0, 0, "CDLCID", NULL, NULL },
	{ eof_edit_proc, 188, 47, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[1], NULL, NULL },
	{ d_agup_push_proc, 424, 47, 44, 18, 0, 0, 0, 0, 1, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 72, 166, 12, 0, 0, 0, 0, 0, 0, "txt_EoFPath", NULL, NULL },
	{ eof_edit_proc, 188, 68, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[2], NULL, NULL },
	{ d_agup_push_proc, 424, 68, 44, 18, 0, 0, 0, 0, 2, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 93, 166, 12, 0, 0, 0, 0, 0, 0, "YBLink", NULL, NULL },
	{ eof_edit_proc, 188, 89, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[3], NULL, NULL },
	{ d_agup_push_proc, 424, 89, 44, 18, 0, 0, 0, 0, 3, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 114, 166, 12, 0, 0, 0, 0, 0, 0, "BasedOnYB -s (sepBy\";\"):", NULL, NULL },
	{ eof_edit_proc, 188, 110, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[4], NULL, NULL },
	{ d_agup_push_proc, 424, 110, 44, 18, 0, 0, 0, 0, 4, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 135, 166, 12, 0, 0, 0, 0, 0, 0, "BasedOnCF -s (sepBy\";\"):", NULL, NULL },
	{ eof_edit_proc, 188, 131, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[5], NULL, NULL },
	{ d_agup_push_proc, 424, 131, 44, 18, 0, 0, 0, 0, 5, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 156, 166, 12, 0, 0, 0, 0, 0, 0, "BaseOnRB -s (sepBy\";\"):", NULL, NULL },
	{ eof_edit_proc, 188, 152, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[6], NULL, NULL },
	{ d_agup_push_proc, 424, 152, 44, 18, 0, 0, 0, 0, 6, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 177, 166, 12, 0, 0, 0, 0, 0, 0, "BasedOn_GP -s (sepBy\";\"):", NULL, NULL },
	{ eof_edit_proc, 188, 173, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[7], NULL, NULL },
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 22:25 CET] Manual GP file picker button for BasedOn_GP
	{ d_agup_push_proc, 424, 173, 56, 18, 0, 0, 0, 0, 0, 0, "Add GP", NULL, (void *)eof_cdlc_add_gp_file_btn },
	// [END Gemini4Hydrogen&catara | 2026-12-13 22:25 CET]
	{ d_agup_text_proc, 12, 198, 166, 12, 0, 0, 0, 0, 0, 0, "TabLinks -s (sepBy\";\"):", NULL, NULL },
	{ eof_edit_proc, 188, 194, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[8], NULL, NULL },
	{ d_agup_push_proc, 424, 194, 44, 18, 0, 0, 0, 0, 8, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 219, 166, 12, 0, 0, 0, 0, 0, 0, "Spotify", NULL, NULL },
	{ eof_edit_proc, 188, 215, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[9], NULL, NULL },
	{ d_agup_push_proc, 424, 215, 44, 18, 0, 0, 0, 0, 9, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 240, 166, 12, 0, 0, 0, 0, 0, 0, "Description", NULL, NULL },
	{ eof_edit_proc, 188, 236, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[10], NULL, NULL },
	{ d_agup_push_proc, 424, 236, 44, 18, 0, 0, 0, 0, 10, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 261, 166, 12, 0, 0, 0, 0, 0, 0, "toDo", NULL, NULL },
	{ eof_edit_proc, 188, 257, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[11], NULL, NULL },
	{ d_agup_push_proc, 424, 257, 44, 18, 0, 0, 0, 0, 11, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 282, 166, 12, 0, 0, 0, 0, 0, 0, "ToneDetails", NULL, NULL },
	{ eof_edit_proc, 188, 278, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[12], NULL, NULL },
	{ d_agup_push_proc, 424, 278, 44, 18, 0, 0, 0, 0, 12, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 8, 303, 174, 12, 0, 0, 0, 0, 0, 0, "SaveRemotelyPath", NULL, NULL },
	{ eof_edit_proc, 188, 299, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[13], NULL, NULL },
	{ d_agup_push_proc, 424, 299, 44, 18, 0, 0, 0, 0, 13, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 324, 166, 12, 0, 0, 0, 0, 0, 0, "PackageDate", NULL, NULL },
	{ eof_edit_proc, 188, 320, 229, 18, 0, 0, 0, D_DISABLED, 510, 0, cdlc_tbufs[14], NULL, NULL },
	{ d_agup_text_proc, 0, 0, 0, 0, 0, 0, 0, D_HIDDEN, 14, 0, "", NULL, NULL },
	{ d_agup_text_proc, 12, 345, 166, 12, 0, 0, 0, 0, 0, 0, "UpdateDate", NULL, NULL },
	{ eof_edit_proc, 188, 341, 229, 18, 0, 0, 0, D_DISABLED, 510, 0, cdlc_tbufs[15], NULL, NULL },
	{ d_agup_text_proc, 0, 0, 0, 0, 0, 0, 0, D_HIDDEN, 15, 0, "", NULL, NULL },
	{ d_agup_text_proc, 12, 366, 166, 12, 0, 0, 0, 0, 0, 0, "PackageDetails", NULL, NULL },
	{ eof_edit_proc, 188, 362, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[16], NULL, NULL },
	{ d_agup_push_proc, 424, 362, 44, 18, 0, 0, 0, 0, 16, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 17:05 CET]
	{ d_agup_text_proc, 12, 387, 166, 12, 0, 0, 0, 0, 0, 0, "CF/RB/GP_Author", NULL, NULL },
	// [END Gemini4Hydrogen&catara | 2026-12-13 17:05 CET]
	{ eof_edit_proc, 188, 383, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[17], NULL, NULL },
	{ d_agup_push_proc, 424, 383, 44, 18, 0, 0, 0, 0, 17, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_check_proc, 608, 26, 198, 16, 0, 0, 0, 0, 1, 0, "SaveInVerisonInfo", NULL, NULL },
	{ d_agup_check_proc, 608, 48, 198, 16, 0, 0, 0, 0, 1, 0, "SaveInDB", NULL, NULL },
	{ d_agup_check_proc, 608, 70, 198, 16, 0, 0, 0, 0, 1, 0, "SaveRemotely", NULL, NULL },
	{ d_agup_check_proc, 608, 92, 198, 16, 0, 0, 0, 0, 1, 0, "Has_Slide", NULL, NULL },
	{ d_agup_check_proc, 608, 114, 198, 16, 0, 0, 0, 0, 1, 0, "Has_Acoustic", NULL, NULL },
	{ d_agup_check_proc, 608, 136, 198, 16, 0, 0, 0, 0, 1, 0, "NOTProductionReady", NULL, NULL },
	{ d_agup_check_proc, 608, 158, 198, 16, 0, 0, 0, 0, 1, 0, "Has_AIUsedForGeneration", NULL, NULL },
	{ d_agup_check_proc, 608, 180, 198, 16, 0, 0, 0, 0, 1, 0, "Is_AIFullyGenerated", NULL, NULL },
	{ eof_edit_proc, 608, 224, 148, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[18], NULL, NULL },
	{ eof_edit_proc, 608, 268, 148, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[19], NULL, NULL },
	{ eof_edit_proc, 608, 312, 148, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[20], NULL, NULL },
	{ d_agup_button_proc, 608, 496, 92, 28, 0, 0, 13, D_EXIT, 0, 0, "Save", NULL, NULL },
	{ d_agup_button_proc, 712, 496, 92, 28, 0, 0, 0, D_EXIT, 0, 0, "Cancel", NULL, NULL },
	{ d_agup_push_proc, 472, 299, 32, 18, 0, 0, 0, 0, 0, 0, "...", NULL, (void *)eof_cdlc_browse_remote_btn },
	{ d_agup_push_proc, 508, 299, 44, 18, 0, 0, 0, 0, 0, 0, "Copy", NULL, (void *)eof_cdlc_copy_remote_btn },
	{ eof_cdlc_status_proc, 556, 299, 38, 18, 0, 0, 0, 0, 0, 0, cdlc_remote_status_txt, NULL, NULL },
	{ d_agup_text_proc, 608, 210, 198, 12, 0, 0, 0, 0, 0, 0, "SongtitleSort", NULL, NULL },
	{ d_agup_push_proc, 760, 224, 44, 18, 0, 0, 0, 0, 18, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 608, 254, 198, 12, 0, 0, 0, 0, 0, 0, "ArtistSort", NULL, NULL },
	{ d_agup_push_proc, 760, 268, 44, 18, 0, 0, 0, 0, 19, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 608, 298, 198, 12, 0, 0, 0, 0, 0, 0, "AlbumSort", NULL, NULL },
	{ d_agup_push_proc, 760, 312, 44, 18, 0, 0, 0, 0, 20, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 12, 408, 166, 12, 0, 0, 0, 0, 0, 0, "VideoClip_Path", NULL, NULL },
	{ eof_edit_proc, 188, 404, 229, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[21], NULL, NULL },
	{ d_agup_push_proc, 424, 404, 68, 18, 0, 0, 0, 0, 0, 0, "Add Video", NULL, (void *)eof_cdlc_add_video_file_btn },
	{ d_agup_push_proc, 496, 404, 42, 18, 0, 0, 0, 0, 21, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 89, 42, 18, 0, 0, 0, 0, 3, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 110, 42, 18, 0, 0, 0, 0, 4, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 131, 42, 18, 0, 0, 0, 0, 5, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 152, 42, 18, 0, 0, 0, 0, 6, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 484, 173, 42, 18, 0, 0, 0, 0, 7, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 194, 42, 18, 0, 0, 0, 0, 8, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_push_proc, 472, 215, 42, 18, 0, 0, 0, 0, 9, 0, "Open", NULL, (void *)eof_cdlc_open_field_btn },
	{ d_agup_check_proc, 608, 344, 198, 16, 0, 0, 0, 0, 1, 0, "Has_MultiTrack", NULL, NULL },
	{ d_agup_check_proc, 608, 366, 198, 16, 0, 0, 0, 0, 1, 0, "Is_Amateur", NULL, NULL },
	{ d_agup_check_proc, 608, 388, 206, 16, 0, 0, 0, 0, 1, 0, "Has_Piano-Synth-Wind-Strings", NULL, NULL },
	{ d_agup_check_proc, 608, 410, 198, 16, 0, 0, 0, 0, 1, 0, "Has_TenorTrack", NULL, NULL },
	{ d_agup_check_proc, 608, 432, 198, 16, 0, 0, 0, 0, 1, 0, "Is_Live", NULL, NULL },
	{ d_agup_check_proc, 608, 454, 198, 16, 0, 0, 0, 0, 1, 0, "Is_Cover", NULL, NULL },
	{ d_agup_text_proc, 12, 429, 166, 12, 0, 0, 0, 0, 0, 0, "MultitrackPath(s)", NULL, NULL },
	{ eof_edit_proc, 188, 425, 348, 18, 0, 0, 0, 0, 510, 0, cdlc_tbufs[22], NULL, NULL },
	{ d_agup_push_proc, 540, 425, 36, 18, 0, 0, 0, 0, 0, 0, "...", NULL, (void *)eof_cdlc_browse_multitrack_btn },
	{ d_agup_text_proc, 12, 452, 166, 12, 0, 0, 0, 0, 0, 0, "Language", NULL, NULL },
	{ eof_gp5_dropdown_push_proc, 188, 448, 88, 22, 0, 0, 0, 0, 0, 0, cdlc_lang_buf, NULL, (void *)eof_cdlc_lang_dropdown_btn },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};
// [BEGIN Gemini4Hydrogen&catara | 2026-11-30 18:08 CET] 10-point RS Export Quality Checklist (1/10 - 10/10)
extern char eof_stemroller_path[512];
extern int eof_menu_file_save(void);
static char chk_lines[10][160];
static int chk_pass[10];

static int eof_chk_draw_line_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW) {
		int idx = d->d1, pass = (idx >= 0 && idx < 10) ? chk_pass[idx] : 0;
		int row_bg = makecol(226, 226, 226);
		int col = pass ? makecol(0, 135, 0) : makecol(195, 30, 30);
		rectfill(screen, d->x, d->y, d->x + d->w - 1, d->y + d->h - 1, row_bg);
		hline(screen, d->x, d->y + d->h - 1, d->x + d->w - 1, makecol(200, 200, 200));
		textout_ex(screen, font, pass ? "[OK]" : "[!!]", d->x + 2, d->y + 3, col, row_bg);
		textout_ex(screen, font, (char *)d->dp, d->x + 40, d->y + 3, makecol(15, 15, 15), row_bg);
		return D_O_K;
	}
	return d_agup_text_proc(msg, d, c);
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 18:05 CET] Detect any *.wav stem in guitar/ (or song dir)
static int eof_cdlc_get_multitracks_info(char *rel_path, size_t rel_sz, char *file_list, size_t list_sz) {
	const char *subdirs[2] = {"guitar", ""};
	char base_dir[1024] = {0}, dir_path[1100], probe[1400];
	DIR *dirp; struct dirent *ent; struct stat st_buf;
	int d, count = 0;
	if(rel_path && rel_sz > 0) rel_path[0] = 0;
	if(file_list && list_sz > 0) file_list[0] = 0;
	if(eof_song_path[0]) {
		snprintf(base_dir, sizeof(base_dir), "%s", eof_song_path);
	} else if(eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sizeof(base_dir)) n = sizeof(base_dir) - 1;
			memcpy(base_dir, eof_filename, n);
			base_dir[n] = 0;
		}
	}
	if(!base_dir[0]) return 0;
	size_t blen = strlen(base_dir);
	while(blen > 1 && base_dir[blen - 1] == '/') base_dir[--blen] = 0;
	for(d = 0; d < 2; d++) {
		if(subdirs[d][0]) snprintf(dir_path, sizeof(dir_path), "%s/%s", base_dir, subdirs[d]);
		else snprintf(dir_path, sizeof(dir_path), "%s", base_dir);
		dirp = opendir(dir_path);
		if(!dirp) continue;
		count = 0;
		if(file_list && list_sz > 0) file_list[0] = 0;
		while((ent = readdir(dirp)) != NULL) {
			size_t nlen = strlen(ent->d_name);
			if(nlen < 5) continue;
			if(strcasecmp(ent->d_name + nlen - 4, ".wav") != 0) continue;
			snprintf(probe, sizeof(probe), "%s/%s", dir_path, ent->d_name);
			if(stat(probe, &st_buf) == 0 && S_ISREG(st_buf.st_mode) && st_buf.st_size > 0) {
				count++;
				if(file_list && list_sz > 0 && strlen(file_list) + nlen + 6 < list_sz) {
					if(file_list[0]) strcat(file_list, ", ");
					strcat(file_list, ent->d_name);
				}
			}
		}
		closedir(dirp);
		if(count > 0) {
			if(rel_path && rel_sz > 0) {
				snprintf(rel_path, rel_sz, "%s", subdirs[d][0] ? "guitar/" : "./");
			}
			return count;
		}
	}
	return 0;
}

static void eof_count_dir_wav_ogg(const char *dir_path, int *out_wav, int *out_ogg) {
	DIR *dirp; struct dirent *ent; struct stat st_buf;
	char probe[1400];
	int w = 0, o = 0;
	dirp = opendir(dir_path);
	if(dirp) {
		while((ent = readdir(dirp)) != NULL) {
			size_t nlen = strlen(ent->d_name);
			if(ent->d_name[0] == '.' || nlen < 5) continue;
			snprintf(probe, sizeof(probe), "%s/%s", dir_path, ent->d_name);
			if(stat(probe, &st_buf) != 0 || !S_ISREG(st_buf.st_mode) || st_buf.st_size == 0) continue;
			if(strcasecmp(ent->d_name + nlen - 4, ".wav") == 0) w++;
			else if(strcasecmp(ent->d_name + nlen - 4, ".ogg") == 0) o++;
		}
		closedir(dirp);
	}
	if(out_wav) *out_wav = w;
	if(out_ogg) *out_ogg = o;
}

static int eof_chk_multitracks_exist(char *found_detail, size_t sz) {
	char base_dir[1024] = {0}, gdir[1200], sub[1200];
	DIR *dirp; struct dirent *ent; struct stat st_buf;
	int wav_cnt = 0, ogg_cnt = 0;
	found_detail[0] = 0;
	eof_resolve_song_dir(base_dir, sizeof(base_dir));
	if(!base_dir[0]) {
		snprintf(found_detail, sz, "0 WAVs, 0 OGGs - need >=2 in guitar/");
		return 0;
	}
	/* 1. Prefer guitar/ subfolder */
	snprintf(gdir, sizeof(gdir), "%s/guitar", base_dir);
	eof_count_dir_wav_ogg(gdir, &wav_cnt, &ogg_cnt);
	if(wav_cnt >= 2 || ogg_cnt >= 2) {
		snprintf(found_detail, sz, "%d WAVs, %d OGGs in guitar/", wav_cnt, ogg_cnt);
		return 1;
	}
	/* 2. Check immediate subdirectories other than guitar/ */
	dirp = opendir(base_dir);
	if(dirp) {
		while((ent = readdir(dirp)) != NULL) {
			if(ent->d_name[0] == '.' || strcasecmp(ent->d_name, "guitar") == 0) continue;
			snprintf(sub, sizeof(sub), "%s/%s", base_dir, ent->d_name);
			if(stat(sub, &st_buf) != 0 || !S_ISDIR(st_buf.st_mode)) continue;
			int sw = 0, so = 0;
			eof_count_dir_wav_ogg(sub, &sw, &so);
			if(sw >= 2 || so >= 2) {
				closedir(dirp);
				snprintf(found_detail, sz, "%d WAVs, %d OGGs in %.24s/", sw, so, ent->d_name);
				return 1;
			}
		}
		closedir(dirp);
	}
	/* 3. Fallback to root song folder */
	eof_count_dir_wav_ogg(base_dir, &wav_cnt, &ogg_cnt);
	if(wav_cnt >= 2 || ogg_cnt >= 2) {
		snprintf(found_detail, sz, "%d WAVs, %d OGGs in ./", wav_cnt, ogg_cnt);
		return 1;
	} else if(wav_cnt == 1 || ogg_cnt == 1) {
		snprintf(found_detail, sz, "%d WAV, %d OGG in ./ - need >=2", wav_cnt, ogg_cnt);
		return 0;
	}
	snprintf(found_detail, sz, "0 WAVs, 0 OGGs - need >=2 in guitar/");
	return 0;
}
// [END Gemini4Hydrogen&catara | 2026-12-13 18:05 CET]

static void eof_chk_evaluate_all(void) {
	int i, pg_tracks = 0, all_sect_phr = 1, all_tones = 1, all_fhp = 1, roles_ok = 1, lead_cnt = 0, rhy_cnt = 0, combo_cnt = 0, bass_cnt = 0, unset_cnt = 0;
	char role_note[64] = {0};
	unsigned long earliest_pos = ULONG_MAX; char stem_info[128];
	eof_cdlc_meta_rw(NULL, 0); eof_cdlc_update_remote_status();
	if(eof_song) {
		for(i = 1; i < EOF_TRACKS_MAX; i++) {
			if(eof_get_track_size_all(eof_song, i) == 0) continue;
			if(eof_track_is_pro_guitar_track(eof_song, i)) {
				unsigned long tnum = eof_song->track[i]->tracknum, j, sects = 0, phrs = 0;
				unsigned long arr = eof_get_pro_guitar_track_arrangement_type(eof_song, i), flg = eof_song->track[i]->flags;
				EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[tnum]; pg_tracks++;
				for(j = 0; j < eof_song->text_events; j++) if(!eof_song->text_event[j]->track || eof_song->text_event[j]->track == i) {
					if(eof_song->text_event[j]->flags & EOF_EVENT_FLAG_RS_SECTION) sects++;
					if(eof_song->text_event[j]->flags & EOF_EVENT_FLAG_RS_PHRASE) phrs++;
				}
				if(sects == 0 || phrs == 0) all_sect_phr = 0;
				if(!tp || tp->tonechanges < 2 || tp->defaulttone[0] == 0) all_tones = 0;
				if(!tp || tp->handpositions == 0) all_fhp = 0;
				// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Fix bass counter across pro bass tracks, bass flags & bass track names
				if((flg & 16) || eof_song->track[i]->track_type == EOF_TRACK_PRO_BASS || eof_song->track[i]->track_type == EOF_TRACK_PRO_BASS_22 || strcasestr(eof_song->track[i]->name, "BASS")) bass_cnt++;
				else if(arr == 1) combo_cnt++;
				else if(arr == 2) rhy_cnt++;
				else if(arr == 3) lead_cnt++;
				else {
					roles_ok = 0;
					unset_cnt++;
					if(!role_note[0]) snprintf(role_note, sizeof(role_note), ", unset: %s", eof_song->track[i]->name);
				}
				// [END Gemini4Hydrogen&catara | 2026-12-16]
				if(tp) for(j = 0; j < tp->notes; j++) if(tp->note[j]->pos < earliest_pos) earliest_pos = tp->note[j]->pos;
			} else if(i == EOF_TRACK_VOCALS && eof_song->vocal_track[0]) {
				unsigned long j; for(j = 0; j < eof_song->vocal_track[0]->lyrics; j++) if(eof_song->vocal_track[0]->lyric[j]->pos < earliest_pos) earliest_pos = eof_song->vocal_track[0]->lyric[j]->pos;
			}
		}
	}
	if(pg_tracks == 0) { all_sect_phr = 0; all_tones = 0; all_fhp = 0; roles_ok = 0; }
	if(lead_cnt > 1 || rhy_cnt > 1) roles_ok = 0;
	chk_pass[0] = all_sect_phr; snprintf(chk_lines[0], 160, "1/10 a. Sections & phrases (%d trk) | OK: >=1 sect & >=1 phrase/trk", pg_tracks);
	chk_pass[1] = all_tones; snprintf(chk_lines[1], 160, "2/10 b. Tones & default tone | OK: >=2 tone changes & 1 default/trk");
	chk_pass[2] = all_fhp; snprintf(chk_lines[2], 160, "3/10 c. Fingerings / FHP (%d trk) | OK: >=1 FHP per PG/Bass track", pg_tracks);
	chk_pass[3] = (earliest_pos != ULONG_MAX && earliest_pos >= 4000) ? 1 : 0;
	if(earliest_pos == ULONG_MAX) snprintf(chk_lines[3], 160, "4/10 d. Lead-in >= 4.000s (none) | OK: first note/lyric >= 4.000s");
	else snprintf(chk_lines[3], 160, "4/10 d. Lead-in (%.3fs) | OK: first note/lyric >= 4.000s", earliest_pos / 1000.0);
	chk_pass[4] = (eof_song && eof_song->vocal_track[0] && eof_song->vocal_track[0]->lyrics > 0) ? 1 : 0;
	snprintf(chk_lines[4], 160, "5/10 e. Lyrics (%lu) | OK: >=1 vocal lyric entry in PART VOCALS", (eof_song && eof_song->vocal_track[0]) ? eof_song->vocal_track[0]->lyrics : 0UL);
	chk_pass[5] = (cdlc_tbufs[3][0] || cdlc_tbufs[4][0] || cdlc_tbufs[5][0] || cdlc_tbufs[6][0] || cdlc_tbufs[7][0] || cdlc_tbufs[8][0]) ? 1 : 0;
	snprintf(chk_lines[5], 160, "6/10 f. Source trail | OK: YBLink, TabLink1-4, or GP file in Meta");
	if(lead_cnt > 1 || rhy_cnt > 1) {
		roles_ok = 0;
		if(!role_note[0]) snprintf(role_note, sizeof(role_note), ", dup %s", (lead_cnt > 1) ? "Lead" : "Rhythm");
	}
	chk_pass[6] = roles_ok; snprintf(chk_lines[6], 160, "7/10 g. Track roles (L:%d R:%d C:%d B:%d%s) | OK: distinct roles", lead_cnt, rhy_cnt, combo_cnt, bass_cnt, role_note);
	chk_pass[7] = ((eof_song && eof_song->tags && eof_song->tags->frettist[0]) || cdlc_tbufs[17][0]) ? 1 : 0;
	snprintf(chk_lines[7], 160, "8/10 h. Author (%s) | OK: Charter/Frettist set in Song Props", (eof_song && eof_song->tags && eof_song->tags->frettist[0]) ? eof_song->tags->frettist : (cdlc_tbufs[17][0] ? cdlc_tbufs[17] : "missing"));
	chk_pass[8] = (cdlc_remote_status_state == 1) ? 1 : 0;
	snprintf(chk_lines[8], 160, "9/10 i. Remote copy (%s) | OK: notes.eof synced to Remote", cdlc_remote_status_txt);
	chk_pass[9] = eof_chk_multitracks_exist(stem_info, sizeof(stem_info));
	snprintf(chk_lines[9], 160, "10/10 j. Multitracks (%s)", stem_info);
}

static int eof_chk_copy_remote_btn(DIALOG *d) { int rc = eof_cdlc_copy_remote_btn(d); eof_chk_evaluate_all(); return rc; }
// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 21:16 CET]
extern char eof_extapp_ultrastar[2048];
extern char eof_extapp_stemroller[2048];
extern char eof_extapp_dlcbuilder[2048];
extern char eof_extapp_audacity[2048];
extern char eof_extapp_tuxguitar[2048];
extern char eof_extapp_psarc2feedpak[2048];
extern char eof_ultrastar_creator_path[512];
extern char eof_ultrastar_creator_pc_path[512];

static void eof_resolve_song_dir(char *out, size_t sz) {
	out[0] = 0;
	if(eof_song_path[0]) {
		snprintf(out, sz, "%s", eof_song_path);
	} else if(eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sz) n = sz - 1;
			memcpy(out, eof_filename, n);
			out[n] = 0;
		}
	}
	size_t len = strlen(out);
	while(len > 1 && out[len - 1] == '/') out[--len] = 0;
}

static void eof_resolve_song_ogg(char *out, size_t sz) {
	char sdir[1024] = {0}, cand[1200] = {0};
	struct stat st_b;
	out[0] = 0;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) return;
	snprintf(cand, sizeof(cand), "%s/guitar.ogg", sdir);
	if(stat(cand, &st_b) == 0 && S_ISREG(st_b.st_mode)) {
		snprintf(out, sz, "%s", cand);
		return;
	}
	if(eof_loaded_ogg_name[0]) {
		snprintf(cand, sizeof(cand), "%s/%s", sdir, eof_loaded_ogg_name);
		if(stat(cand, &st_b) == 0 && S_ISREG(st_b.st_mode)) {
			snprintf(out, sz, "%s", cand);
		}
	}
}

static int eof_resolve_first_path(const char *multi, char *out, size_t sz) {
	char buf[2048]; const char *p, *semi; struct stat st_b;
	if(!out || sz == 0) return 0;
	out[0] = 0;
	if(!multi || !multi[0]) return 0;
	p = multi;
	while(*p) {
		semi = strchr(p, ';');
		size_t len = semi ? (size_t)(semi - p) : strlen(p);
		if(len >= sizeof(buf)) len = sizeof(buf) - 1;
		memcpy(buf, p, len); buf[len] = 0;
		while(buf[0] == ' ' || buf[0] == '\t') memmove(buf, buf + 1, strlen(buf));
		while(len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\t' || buf[len - 1] == '\r' || buf[len - 1] == '\n')) buf[--len] = 0;
		if(len >= 2 && ((buf[0] == '"' && buf[len - 1] == '"') || (buf[0] == '\'' && buf[len - 1] == '\''))) {
			buf[len - 1] = 0; memmove(buf, buf + 1, len - 1); len -= 2;
		}
		if(buf[0] == '~' && (buf[1] == '/' || buf[1] == 0)) {
			const char *home = getenv("HOME");
			if(home && home[0]) {
				char exp_b[2048];
				snprintf(exp_b, sizeof(exp_b), "%s%s", home, buf + 1);
				snprintf(buf, sizeof(buf), "%s", exp_b);
			}
		}
		if(buf[0] && stat(buf, &st_b) == 0) {
			snprintf(out, sz, "%s", buf);
			return 1;
		}
		if(!semi) break;
		p = semi + 1;
	}
	return 0;
}

static int eof_ends_with_dot_app(const char *path) {
	size_t n = path ? strlen(path) : 0;
	if(n < 4) return 0;
	return (strcasecmp(path + n - 4, ".app") == 0) ? 1 : 0;
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-14] Resolve latest *.rs2dlc in song project folder
static int eof_resolve_latest_rs2dlc(const char *sdir, char *out, size_t sz) {
	DIR *dirp;
	struct dirent *ent;
	struct stat st_b;
	time_t newest_mtime = 0;
	int found = 0;
	if(!out || sz == 0) return 0;
	out[0] = 0;
	if(!sdir || !sdir[0]) return 0;
	dirp = opendir(sdir);
	if(!dirp) return 0;
	while((ent = readdir(dirp)) != NULL) {
		size_t nlen = strlen(ent->d_name);
		if(nlen < 7 || strcasecmp(ent->d_name + nlen - 7, ".rs2dlc") != 0) continue;
		char cand[1800];
		int w = snprintf(cand, sizeof(cand), "%s/%s", sdir, ent->d_name);
		if(w < 0 || (size_t)w >= sizeof(cand)) continue;
		if(stat(cand, &st_b) == 0 && S_ISREG(st_b.st_mode)) {
			if(!found || st_b.st_mtime >= newest_mtime) {
				newest_mtime = st_b.st_mtime;
				snprintf(out, sz, "%s", cand);
				found = 1;
			}
		}
	}
	closedir(dirp);
	return found;
}
// [END Gemini4Hydrogen&catara | 2026-12-14]

static void eof_launch_external_tool(const char *name, const char *multi, int pass_ogg) {
	char resolved[1024] = {0}, app_cand[1040] = {0}, ogg_path[1200] = {0};
	char sdir[1024] = {0}, rs2dlc_path[1800] = {0}, cmd[4200];
	struct stat st_b;
	if(!eof_resolve_first_path(multi, resolved, sizeof(resolved))) {
		allegro_message("%s not found in configured paths:\n%s", name, multi ? multi : "");
		return;
	}
	if(!eof_ends_with_dot_app(resolved)) {
		snprintf(app_cand, sizeof(app_cand), "%s.app", resolved);
		if(stat(app_cand, &st_b) == 0 && S_ISDIR(st_b.st_mode)) {
			snprintf(resolved, sizeof(resolved), "%s", app_cand);
		}
	}
	if(pass_ogg) eof_resolve_song_ogg(ogg_path, sizeof(ogg_path));
	int has_ogg = (ogg_path[0] && stat(ogg_path, &st_b) == 0 && S_ISREG(st_b.st_mode)) ? 1 : 0;
	int is_dlcbuilder = (name && strcasecmp(name, "DLCBuilder") == 0) ? 1 : 0;
	int has_rs2dlc = 0;
	if(is_dlcbuilder) {
		eof_resolve_song_dir(sdir, sizeof(sdir));
		if(!sdir[0] && eof_filename[0]) {
			const char *slash = strrchr(eof_filename, '/');
			if(slash) {
				size_t n = (size_t)(slash - eof_filename);
				if(n >= sizeof(sdir)) n = sizeof(sdir) - 1;
				memcpy(sdir, eof_filename, n);
				sdir[n] = 0;
			}
		}
		if(eof_resolve_latest_rs2dlc(sdir, rs2dlc_path, sizeof(rs2dlc_path))) {
			has_rs2dlc = 1;
		}
	}
	{
		char qres[2200], qogg[2600], qdlc[3800];
		eof_sh_quote(resolved, qres, sizeof(qres));
		eof_sh_quote(ogg_path, qogg, sizeof(qogg));
		eof_sh_quote(rs2dlc_path, qdlc, sizeof(qdlc));
		if(eof_ends_with_dot_app(resolved)) {
			if(has_ogg && has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a %s --args --ogg %s %s &", qres, qogg, qdlc);
			else if(has_ogg) snprintf(cmd, sizeof(cmd), "open -a %s --args --ogg %s &", qres, qogg);
			else if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a %s --args %s &", qres, qdlc);
			else snprintf(cmd, sizeof(cmd), "open -a %s &", qres);
		} else {
			if(has_ogg && has_rs2dlc) snprintf(cmd, sizeof(cmd), "%s --ogg %s %s &", qres, qogg, qdlc);
			else if(has_ogg) snprintf(cmd, sizeof(cmd), "%s --ogg %s &", qres, qogg);
			else if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "%s %s &", qres, qdlc);
			else snprintf(cmd, sizeof(cmd), "%s &", qres);
		}
	}
	(void)system(cmd);
}

static const char *eof_eapps_list_multi[6];
static const char *eof_eapps_list_names[6] = {
	"UltraStar-Creator", "StemRoller", "DLCBuilder", "Audacity", "TuxGuitar", "psarc2feedpak"
};
static char eof_eapps_row_text[6][260];

static int eof_eapp_launch_0(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[0], eof_eapps_list_multi[0], 1); return D_O_K; }
static int eof_eapp_launch_1(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[1], eof_eapps_list_multi[1], 1); return D_O_K; }
static int eof_eapp_launch_2(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[2], eof_eapps_list_multi[2], 0); return D_O_K; }
static int eof_eapp_launch_3(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[3], eof_eapps_list_multi[3], 0); return D_O_K; }
static int eof_eapp_launch_4(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[4], eof_eapps_list_multi[4], 0); return D_O_K; }
static int eof_eapp_launch_5(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[5], eof_eapps_list_multi[5], 0); return D_O_K; }

static int eof_chk_open_stemroller_btn(DIALOG *d) {
	(void)d; char app[1024] = {0}, ogg_path[1200] = {0}, cmd[4200];
	struct stat st_buf;
	if(!eof_resolve_first_path(eof_extapp_stemroller, app, sizeof(app))) {
		snprintf(app, sizeof(app), "%s", eof_stemroller_path);
		if(stat(app, &st_buf) != 0) {
			if(stat("/Applications/StemRoller.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/StemRoller.app");
			else if(stat("/Applications/Rocksmith/StemRoller.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/Rocksmith/StemRoller.app");
		}
	}
	if(!app[0] || stat(app, &st_buf) != 0) {
		allegro_message("StemRoller.app not found.\nSet StemRoller under [paths] in eof.cfg.");
		return D_O_K;
	}
	eof_resolve_song_ogg(ogg_path, sizeof(ogg_path));
	{
		char qapp[2200], qogg[2600];
		eof_sh_quote(app, qapp, sizeof(qapp));
		eof_sh_quote(ogg_path, qogg, sizeof(qogg));
		if(eof_ends_with_dot_app(app)) {
			if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" open -a %s %s >/tmp/eof_stemroller.log 2>&1 &", qapp, qogg);
			else snprintf(cmd, sizeof(cmd), "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" open -a %s >/tmp/eof_stemroller.log 2>&1 &", qapp);
		} else {
			if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" %s %s >/tmp/eof_stemroller.log 2>&1 &", qapp, qogg);
			else snprintf(cmd, sizeof(cmd), "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" %s >/tmp/eof_stemroller.log 2>&1 &", qapp);
		}
	}
	(void)system(cmd);
	eof_chk_evaluate_all(); return D_REDRAW;
}

static int eof_chk_open_ultrastar_btn(DIALOG *d) {
	(void)d; char app[1024] = {0}, ogg_path[1200] = {0}, cmd[2600];
	struct stat st_buf;
	if(!eof_resolve_first_path(eof_extapp_ultrastar, app, sizeof(app))) {
		snprintf(app, sizeof(app), "%s", eof_ultrastar_creator_path);
		if(stat(app, &st_buf) != 0 && stat("/Applications/Rocksmith/UltraStar-Creator.app", &st_buf) == 0)
			snprintf(app, sizeof(app), "/Applications/Rocksmith/UltraStar-Creator.app");
		else if(stat(app, &st_buf) != 0 && stat("/Applications/UltraStar-Creator.app", &st_buf) == 0)
			snprintf(app, sizeof(app), "/Applications/UltraStar-Creator.app");
	}
	if(!app[0] || stat(app, &st_buf) != 0) {
		allegro_message("UltraStar-Creator.app not found.\nSet UltraStar-Creator under [paths] in eof.cfg.");
		return D_O_K;
	}
	eof_resolve_song_ogg(ogg_path, sizeof(ogg_path));
	{
		char qapp[2200], qogg[2600];
		eof_sh_quote(app, qapp, sizeof(qapp));
		eof_sh_quote(ogg_path, qogg, sizeof(qogg));
		if(eof_ends_with_dot_app(app)) {
			if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "open -a %s --args --ogg %s &", qapp, qogg);
			else snprintf(cmd, sizeof(cmd), "open -a %s &", qapp);
		} else {
			if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "%s --ogg %s &", qapp, qogg);
			else snprintf(cmd, sizeof(cmd), "%s &", qapp);
		}
	}
	(void)system(cmd);
	eof_chk_evaluate_all(); return D_REDRAW;
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 21:30 CET]
int eof_chk_open_eapps_btn(DIALOG *d) {
	(void)d;
	DIALOG edlg[15]; int i;
	const char *multis[6] = {
		eof_extapp_ultrastar, eof_extapp_stemroller, eof_extapp_dlcbuilder,
		eof_extapp_audacity, eof_extapp_tuxguitar, eof_extapp_psarc2feedpak
	};
	int (*handlers[6])(DIALOG *) = {
		eof_eapp_launch_0, eof_eapp_launch_1, eof_eapp_launch_2,
		eof_eapp_launch_3, eof_eapp_launch_4, eof_eapp_launch_5
	};
	memset(edlg, 0, sizeof(edlg));
	edlg[0] = (DIALOG){ eof_window_proc, 0, 0, 760, 260, 0, 0, 0, 0, 0, 0, "External Apps (E-APPs)", NULL, NULL };
	for(i = 0; i < 6; i++) {
		char found[512] = {0};
		eof_eapps_list_multi[i] = multis[i];
		int ok = eof_resolve_first_path(multis[i], found, sizeof(found));
		snprintf(eof_eapps_row_text[i], sizeof(eof_eapps_row_text[i]), "%s: %s", eof_eapps_list_names[i], ok ? found : "[not found]");
		int y = 36 + i * 28;
		edlg[1 + i * 2] = (DIALOG){ d_agup_text_proc, 14, y + 4, 620, 18, 0, 0, 0, 0, 0, 0, eof_eapps_row_text[i], NULL, NULL };
		edlg[2 + i * 2] = (DIALOG){ d_agup_push_proc, 644, y, 96, 22, 0, 0, 0, 0, 0, 0, "Open", NULL, (void *)handlers[i] };
	}
	edlg[13] = (DIALOG){ d_agup_button_proc, 644, 214, 96, 26, 0, 0, 27, D_EXIT, 0, 0, "Close", NULL, NULL };
	edlg[14] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	centre_dialog(edlg);
	eof_popup_dialog(edlg, 13);
	return D_REDRAW;
}
// [END Gemini4Hydrogen&catara | 2026-12-13 21:30 CET]

static void eof_chk_maybe_prompt_wav_to_ogg(void);
static int eof_chk_refresh_btn(DIALOG *d) { (void)d; eof_chk_maybe_prompt_wav_to_ogg(); eof_chk_evaluate_all(); return D_REDRAW; }

// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 21:29 CET]
// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 21:40 CET]
static void eof_launch_dlcbuilder_tool(void) {
	char resolved[1024] = {0}, app_cand[1040] = {0}, sdir[1024] = {0}, rs2dlc_path[1800] = {0}, cmd[4200];
	struct stat st_b;
	if(!eof_resolve_first_path(eof_extapp_dlcbuilder, resolved, sizeof(resolved))) {
		if(stat("/Users/ladmin/Rocksmith2014.NET/artifacts/osx-arm64/DLCBuilder.app", &st_b) == 0) {
			snprintf(resolved, sizeof(resolved), "/Users/ladmin/Rocksmith2014.NET/artifacts/osx-arm64/DLCBuilder.app");
		} else {
			allegro_message("DLCBuilder.app not found.\nSet DLCBuilder under [paths] in eof.cfg.");
			return;
		}
	}
	if(!eof_ends_with_dot_app(resolved)) {
		snprintf(app_cand, sizeof(app_cand), "%s.app", resolved);
		if(stat(app_cand, &st_b) == 0 && S_ISDIR(st_b.st_mode)) {
			snprintf(resolved, sizeof(resolved), "%s", app_cand);
		}
	}
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0] && eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sizeof(sdir)) n = sizeof(sdir) - 1;
			memcpy(sdir, eof_filename, n);
			sdir[n] = 0;
		}
	}
	int has_rs2dlc = eof_resolve_latest_rs2dlc(sdir, rs2dlc_path, sizeof(rs2dlc_path));
	{
		char qres[2200], qdlc[3800];
		eof_sh_quote(resolved, qres, sizeof(qres));
		eof_sh_quote(rs2dlc_path, qdlc, sizeof(qdlc));
		if(eof_ends_with_dot_app(resolved)) {
			if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a %s --args %s &", qres, qdlc);
			else snprintf(cmd, sizeof(cmd), "open -a %s &", qres);
		} else {
			if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "%s %s &", qres, qdlc);
			else snprintf(cmd, sizeof(cmd), "%s &", qres);
		}
	}
	(void)system(cmd);
}
// [END Gemini4Hydrogen&catara | 2026-12-13 21:40 CET]

static int eof_chk_open_dlcbuilder_btn(DIALOG *d) {
	(void)d;
	eof_launch_dlcbuilder_tool();
	return D_O_K;
}

static int eof_chk_import_vocals_btn(DIALOG *d) {
	(void)d;
	extern int eof_menu_file_lyrics_import(void);
	unsigned long orig_trk = eof_selected_track;
	eof_menu_track_selected_track_number(EOF_TRACK_VOCALS, 1);
	(void)eof_menu_file_lyrics_import();
	eof_menu_track_selected_track_number(orig_trk, 1);
	eof_chk_evaluate_all();
	return D_REDRAW;
}

static int eof_chk_open_latest_txt_btn(DIALOG *d) {
	(void)d;
	char sdir[1024] = {0}, newest_path[1400] = {0}, cand[1400], cmd[1600];
	DIR *dirp; struct dirent *ent; struct stat st_b;
	time_t newest_mtime = 0; int found = 0;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) { allegro_message("No active song project folder found."); return D_O_K; }
	dirp = opendir(sdir);
	if(!dirp) { allegro_message("Cannot open project folder:\n%s", sdir); return D_O_K; }
	while((ent = readdir(dirp)) != NULL) {
		size_t nlen = strlen(ent->d_name);
		if(nlen < 5 || strcasecmp(ent->d_name + nlen - 4, ".txt") != 0) continue;
		snprintf(cand, sizeof(cand), "%s/%s", sdir, ent->d_name);
		if(stat(cand, &st_b) == 0 && S_ISREG(st_b.st_mode)) {
			if(!found || st_b.st_mtime >= newest_mtime) {
				newest_mtime = st_b.st_mtime;
				snprintf(newest_path, sizeof(newest_path), "%s", cand);
				found = 1;
			}
		}
	}
	closedir(dirp);
	if(!found) { allegro_message("No .txt file found in project folder:\n%s", sdir); return D_O_K; }
	{ char qtmp[3000]; eof_sh_quote(newest_path, qtmp, sizeof(qtmp)); snprintf(cmd, sizeof(cmd), "open %s &", qtmp); }
	(void)system(cmd);
	return D_O_K;
}

static int eof_chk_open_multitrack_dir_btn(DIALOG *d) {
	(void)d;
	char sdir[1024] = {0}, gdir[1200] = {0}, target[1200] = {0}, cmd[1400];
	struct stat st_b;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) { allegro_message("No active song project folder found."); return D_O_K; }
	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	if(stat(gdir, &st_b) == 0 && S_ISDIR(st_b.st_mode)) snprintf(target, sizeof(target), "%s", gdir);
	else snprintf(target, sizeof(target), "%s", sdir);
	{ char qtmp[2600]; eof_sh_quote(target, qtmp, sizeof(qtmp)); snprintf(cmd, sizeof(cmd), "open %s &", qtmp); }
	(void)system(cmd);
	return D_O_K;
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-13 22:20 CET] Multi-row Export Complete XML summary dialog & DLCBuilder launch
#define EOF_EXPORT_XML_MAX_ROWS 32

static void eof_collect_xml_rows(const char *base, const char *prefix, int *xml_cnt, char rows[][260], int max_rows) {
	DIR *dirp; struct dirent *ent; struct stat st_b;
	if(!base || !base[0] || !xml_cnt || !rows || max_rows <= 0) return;
	dirp = opendir(base);
	if(!dirp) return;
	while((ent = readdir(dirp)) != NULL) {
		size_t nlen = strlen(ent->d_name);
		if(nlen < 5 || strcasecmp(ent->d_name + nlen - 4, ".xml") != 0) continue;
		char full[1800];
		snprintf(full, sizeof(full), "%s/%s", base, ent->d_name);
		if(stat(full, &st_b) == 0 && S_ISREG(st_b.st_mode)) {
			if(*xml_cnt < max_rows) {
				if(prefix && prefix[0]) snprintf(rows[*xml_cnt], 260, "%s/%s", prefix, ent->d_name);
				else snprintf(rows[*xml_cnt], 260, "%s", ent->d_name);
			}
			(*xml_cnt)++;
		}
	}
	closedir(dirp);
}

static void eof_show_export_xml_summary_and_dlcbuilder(int launch_dlcbuilder) {
	char sdir[1024] = {0};
	char xml_rows[EOF_EXPORT_XML_MAX_ROWS][260];
	char header_txt[1100] = {0};
	char overflow_txt[160] = {0};
	DIR *dirp; struct dirent *ent; struct stat st_b;
	int xml_cnt = 0, shown_cnt, extra_cnt = 0, i, dlg_idx = 0;
	DIALOG sum_dlg[EOF_EXPORT_XML_MAX_ROWS + 6];

	memset(xml_rows, 0, sizeof(xml_rows));
	memset(sum_dlg, 0, sizeof(sum_dlg));

	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0] && eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sizeof(sdir)) n = sizeof(sdir) - 1;
			memcpy(sdir, eof_filename, n);
			sdir[n] = 0;
		}
	}
	if(sdir[0]) {
		eof_collect_xml_rows(sdir, NULL, &xml_cnt, xml_rows, EOF_EXPORT_XML_MAX_ROWS);
		dirp = opendir(sdir);
		if(dirp) {
			while((ent = readdir(dirp)) != NULL) {
				if(strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
				char sub[1500];
				snprintf(sub, sizeof(sub), "%s/%s", sdir, ent->d_name);
				if(stat(sub, &st_b) == 0 && S_ISDIR(st_b.st_mode)) {
					eof_collect_xml_rows(sub, ent->d_name, &xml_cnt, xml_rows, EOF_EXPORT_XML_MAX_ROWS);
				}
			}
			closedir(dirp);
		}
	}

	shown_cnt = (xml_cnt > EOF_EXPORT_XML_MAX_ROWS) ? EOF_EXPORT_XML_MAX_ROWS : xml_cnt;
	if(xml_cnt > EOF_EXPORT_XML_MAX_ROWS) {
		extra_cnt = xml_cnt - EOF_EXPORT_XML_MAX_ROWS;
		snprintf(overflow_txt, sizeof(overflow_txt), "... and %d more .xml file(s)", extra_cnt);
	}

	if(xml_cnt > 0) {
		snprintf(header_txt, sizeof(header_txt), "Rocksmith XMLs (%d) in %s", xml_cnt, sdir[0] ? sdir : "(unknown folder)");
	} else {
		snprintf(header_txt, sizeof(header_txt), "No .xml files found in %s", sdir[0] ? sdir : "(unknown folder)");
	}

	int content_lines = (shown_cnt > 0 ? shown_cnt : 1) + (extra_cnt > 0 ? 1 : 0);
	int win_h = 104 + content_lines * 20;
	int win_w = 720;

	sum_dlg[dlg_idx++] = (DIALOG){ eof_window_proc, 0, 0, win_w, win_h, 0, 0, 0, 0, 0, 0, "Export Complete", NULL, NULL };
	sum_dlg[dlg_idx++] = (DIALOG){ d_agup_text_proc, 16, 34, win_w - 32, 18, 0, 0, 0, 0, 0, 0, header_txt, NULL, NULL };

	int y = 56;
	if(shown_cnt > 0) {
		for(i = 0; i < shown_cnt; i++) {
			sum_dlg[dlg_idx++] = (DIALOG){ d_agup_text_proc, 24, y, win_w - 48, 18, 0, 0, 0, 0, 0, 0, xml_rows[i], NULL, NULL };
			y += 20;
		}
		if(extra_cnt > 0) {
			sum_dlg[dlg_idx++] = (DIALOG){ d_agup_text_proc, 24, y, win_w - 48, 18, 0, 0, 0, 0, 0, 0, overflow_txt, NULL, NULL };
			y += 20;
		}
	} else {
		sum_dlg[dlg_idx++] = (DIALOG){ d_agup_text_proc, 24, y, win_w - 48, 18, 0, 0, 0, 0, 0, 0, "(none)", NULL, NULL };
		y += 20;
	}

	int ok_idx = dlg_idx;
	sum_dlg[dlg_idx++] = (DIALOG){ d_agup_button_proc, (win_w - 100) / 2, win_h - 36, 100, 24, 0, 0, 13, D_EXIT, 0, 0, "&OK", NULL, NULL };
	sum_dlg[dlg_idx] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };

	centre_dialog(sum_dlg);
	(void)eof_popup_dialog(sum_dlg, ok_idx);

	if(launch_dlcbuilder) eof_launch_dlcbuilder_tool();
}
// [END Gemini4Hydrogen&catara | 2026-12-13 22:20 CET]

// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Checklist helpers: DefT (1/10 & 2/10), Auto Fingerings + Incl. Delta (3/10), GP5 Multi-Track Mapper (7/10)
static int eof_chk_incl_delta_selected = 0;
static DIALOG *eof_active_chk_dlg = NULL;
static void eof_menu_rocksmith_export_checklist_dlg_ptr_enable_del(void) {
	if(eof_active_chk_dlg) {
		eof_active_chk_dlg[24].flags &= ~D_DISABLED;
	}
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-18] Restore canonical native EoF track names so Rocksmith focus menu never hides tracks
void eof_repair_canonical_track_names(void) {
	static const char * const canonical[EOF_TRACKS_MAX] = {
		"",
		"PART GUITAR",
		"PART BASS",
		"PART GUITAR COOP",
		"PART RHYTHM",
		"PART DRUMS",
		"PART VOCALS",
		"PART KEYS",
		"PART REAL_BASS",
		"PART REAL_GUITAR",
		"PART DRUMS_PS",
		"PART REAL_BASS_22",
		"PART REAL_GUITAR_22",
		"PART DANCE",
		"PART REAL_GUITAR_BONUS",
		"PART REAL_BASS_33",
		"PART REAL_GUITAR_33",
		"PART REAL_BASS_44",
		"PART REAL_GUITAR_44",
		"PART REAL_BASS_55",
		"PART REAL_GUITAR_55",
		"PART REAL_KEYS"
	};
	unsigned long t;
	if(!eof_song) return;
	for(t = 1; t < eof_song->tracks && t < EOF_TRACKS_MAX; t++) {
		if(!eof_song->track[t] || !canonical[t] || !canonical[t][0]) continue;
		if(strcmp(eof_song->track[t]->name, canonical[t]) != 0) {
			if(!(eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME) && eof_song->track[t]->name[0]) {
				snprintf(eof_song->track[t]->altname, sizeof(eof_song->track[t]->altname), "%s", eof_song->track[t]->name);
				eof_song->track[t]->flags |= EOF_TRACK_FLAG_ALT_NAME;
			}
			snprintf(eof_song->track[t]->name, sizeof(eof_song->track[t]->name), "%s", canonical[t]);
		}
	}
}
// [END Gemini4Hydrogen&catara | 2026-12-18]

static int eof_chk_any_track_has_fingerings(void) {
	unsigned long t, n;
	int f;
	if(!eof_song) return 0;
	for(t = 0; t < eof_song->pro_guitar_tracks; t++) {
		EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[t];
		if(!tp) continue;
		if(tp->handpositions > 0) return 1;
		for(n = 0; n < tp->notes; n++) {
			if(!tp->note[n]) continue;
			for(f = 0; f < 8; f++) {
				if(tp->note[n]->finger[f] != 0) return 1;
			}
		}
	}
	return 0;
}

static int eof_chk_props_btn(DIALOG *d) {
	(void)d;
	(void)eof_menu_cdlc_metadata(NULL);
	eof_chk_evaluate_all();
	return D_REDRAW;
}

static int eof_chk_deft_btn(DIALOG *d) {
	(void)d;
	extern void eof_apply_default_rs_tones(void);
	eof_apply_default_rs_tones();
	eof_chk_evaluate_all();
	return D_REDRAW;
}

static int eof_chk_auto_fingerings_btn(DIALOG *d) {
	unsigned long t, n, orig_track = eof_selected_track;
	int has_fing = eof_chk_any_track_has_fingerings();
	int incl_del = (has_fing && eof_chk_incl_delta_selected) ? 1 : 0;
	(void)d;
	if(!eof_song || !eof_song_loaded) return D_O_K;
	for(t = 1; t < eof_song->tracks; t++) {
		if(eof_song->track[t] && eof_track_is_pro_guitar_track(eof_song, t) && eof_get_track_size_all(eof_song, t) > 0) {
			unsigned long tnum = eof_song->track[t]->tracknum;
			if(tnum < eof_song->pro_guitar_tracks && eof_song->pro_guitar_track[tnum]) {
				EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[tnum];
				if(incl_del) {
					for(n = 0; n < tp->notes; n++) {
						if(tp->note[n]) memset(tp->note[n]->finger, 0, sizeof(tp->note[n]->finger));
					}
					tp->handpositions = 0;
				}
				eof_pro_guitar_track_fix_fingerings(tp, NULL, 0);
				eof_selected_track = t;
				(void)eof_track_fret_hand_positions_generate_all();
			}
		}
	}
	eof_selected_track = orig_track;
	eof_chk_evaluate_all();
	if(eof_chk_any_track_has_fingerings()) {
		eof_menu_rocksmith_export_checklist_dlg_ptr_enable_del();
	}
	return D_REDRAW;
}

static const char * const eof_gp5_dest_options[13] = {
	"PART REAL_GUITAR",
	"PART REAL_BASS",
	"PART REAL_GUITAR_22",
	"PART REAL_GUITAR_BONUS",
	"PART REAL_GUITAR_33",
	"PART REAL_GUITAR_44",
	"PART REAL_GUITAR_55",
	"PART REAL_BASS_22",
	"PART REAL_BASS_33",
	"PART REAL_BASS_44",
	"PART REAL_BASS_55",
	"PART VOCALS",
	"DRUMS (skipped for RS2014)"
};

static char eof_gp5_active_dest_bufs[16][64];
static char eof_gp5_dropdown_btn_lbls[16][72];

static void eof_gp5_sync_dropdown_label(int row) {
	if(row < 0 || row >= 16) return;
	snprintf(eof_gp5_dropdown_btn_lbls[row], sizeof(eof_gp5_dropdown_btn_lbls[row]), "%s", eof_gp5_active_dest_bufs[row]);
}

static int eof_gp5_dropdown_push_proc(int msg, DIALOG *d, int c) {
	int rc = d_agup_push_proc(msg, d, c);
	if(msg == MSG_DRAW && d) {
		int sep_x = d->x + d->w - 22;
		int cx = d->x + d->w - 11;
		int cy = d->y + d->h / 2;
		vline(screen, sep_x, d->y + 4, d->y + d->h - 5, makecol(150, 150, 150));
		triangle(screen, cx - 4, cy - 2, cx + 4, cy - 2, cx, cy + 3, makecol(25, 25, 25));
	}
	return rc;
}

static char *eof_gp5_dest_list_getter(int index, int *list_size) {
	if(index < 0) {
		if(list_size) *list_size = 13;
		return NULL;
	}
	if(index >= 0 && index < 13) return (char *)eof_gp5_dest_options[index];
	return NULL;
}

static int eof_gp5_dest_dropdown_btn(DIALOG *d) {
	int row = d ? d->d1 : -1;
	int cur_sel = 0, k, lret;
	DIALOG ddlg[4];
	if(row < 0 || row >= 16) return D_O_K;
	for(k = 0; k < 13; k++) {
		if(!strcasecmp(eof_gp5_active_dest_bufs[row], eof_gp5_dest_options[k])) {
			cur_sel = k;
			break;
		}
	}
	memset(ddlg, 0, sizeof(ddlg));
	int lx = d->x;
	int ly = d->y + d->h;
	if(ly + 148 > SCREEN_H) ly = d->y - 148;
	if(ly < 4) ly = 4;
	ddlg[0] = (DIALOG){ eof_shadow_box_proc, lx - 2, ly - 2, 290, 146, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	ddlg[1] = (DIALOG){ d_agup_list_proc, lx, ly, 286, 142, 0, 0, 0, D_EXIT, cur_sel, 0, (void *)eof_gp5_dest_list_getter, NULL, NULL };
	ddlg[2] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	lret = eof_popup_dialog(ddlg, 1);
	if(lret == 1 && ddlg[1].d1 >= 0 && ddlg[1].d1 < 13) {
		snprintf(eof_gp5_active_dest_bufs[row], sizeof(eof_gp5_active_dest_bufs[row]), "%s", eof_gp5_dest_options[ddlg[1].d1]);
		eof_gp5_sync_dropdown_label(row);
	}
	return D_REDRAW;
}

static int eof_gp5_is_valid_dest_name(const char *s) {
	int k;
	if(!s || !s[0]) return 0;
	for(k = 0; k < 13; k++) {
		if(!strcasecmp(s, eof_gp5_dest_options[k])) return 1;
	}
	return 0;
}

static void eof_gp5_default_dest_for_track(const char *gp_name, int gp_idx, char *out, size_t sz) {
	char piano_cfg[256], sax_cfg[128], gtr_cfg[128], bass_cfg[128];
	snprintf(piano_cfg, sizeof(piano_cfg), "%s", get_config_string("gp_track_mapping", "piano", "PART REAL_GUITAR_22"));
	snprintf(sax_cfg, sizeof(sax_cfg), "%s", get_config_string("gp_track_mapping", "sax", "PART REAL_GUITAR"));
	snprintf(gtr_cfg, sizeof(gtr_cfg), "%s", get_config_string("gp_track_mapping", "guitar", "PART REAL_GUITAR"));
	snprintf(bass_cfg, sizeof(bass_cfg), "%s", get_config_string("gp_track_mapping", "bass", "PART REAL_BASS"));

	if(!gp_name) gp_name = "";
	if(strcasestr(gp_name, "piano") || strcasestr(gp_name, "keys") || strcasestr(gp_name, "rhodes") || strcasestr(gp_name, "rhythm")) {
		char *tok, *saveptr = NULL;
		for(tok = strtok_r(piano_cfg, ",;", &saveptr); tok != NULL; tok = strtok_r(NULL, ",;", &saveptr)) {
			while(*tok == ' ') tok++;
			if(eof_gp5_is_valid_dest_name(tok)) { snprintf(out, sz, "%s", tok); return; }
		}
		snprintf(out, sz, "PART REAL_GUITAR_22");
		return;
	}
	if(strcasestr(gp_name, "sax") || strcasestr(gp_name, "lead") || strcasestr(gp_name, "solo")) {
		snprintf(out, sz, "%s", eof_gp5_is_valid_dest_name(sax_cfg) ? sax_cfg : "PART REAL_GUITAR");
		return;
	}
	if(strcasestr(gp_name, "bass") || gp_idx == 1) {
		snprintf(out, sz, "%s", eof_gp5_is_valid_dest_name(bass_cfg) ? bass_cfg : "PART REAL_BASS");
		return;
	}
	snprintf(out, sz, "%s", eof_gp5_is_valid_dest_name(gtr_cfg) ? gtr_cfg : "PART REAL_GUITAR");
}

#include "../gp_import.h"
#include "file.h"
#include "track.h"

extern int eof_gp_import_use_track_names;

static const char *eof_gp5_gm_patch_name(int patch, int inst_type, const char *tname) {
	static const char * const gm[128] = {
		"Acoustic Grand Piano", "Bright Acoustic Piano", "Electric Grand Piano", "Honky-tonk Piano",
		"Electric Piano 1", "Electric Piano 2", "Harpsichord", "Clavi",
		"Celesta", "Glockenspiel", "Music Box", "Vibraphone",
		"Marimba", "Xylophone", "Tubular Bells", "Dulcimer",
		"Drawbar Organ", "Percussive Organ", "Rock Organ", "Church Organ",
		"Reed Organ", "Accordion", "Harmonica", "Tango Accordion",
		"Acoustic Guitar (nylon)", "Acoustic Guitar (steel)", "Electric Guitar (jazz)", "Electric Guitar (clean)",
		"Electric Guitar (muted)", "Overdriven Guitar", "Distortion Guitar", "Guitar Harmonics",
		"Acoustic Bass", "Fingered Electric Bass", "Picked Electric Bass", "Fretless Bass",
		"Slap Bass 1", "Slap Bass 2", "Synth Bass 1", "Synth Bass 2",
		"Violin", "Viola", "Cello", "Contrabass",
		"Tremolo Strings", "Pizzicato Strings", "Orchestral Harp", "Timpani",
		"String Ensemble 1", "String Ensemble 2", "SynthStrings 1", "SynthStrings 2",
		"Choir Aahs", "Voice Oohs", "Synth Voice", "Orchestra Hit",
		"Trumpet", "Trombone", "Tuba", "Muted Trumpet",
		"French Horn", "Brass Section", "SynthBrass 1", "SynthBrass 2",
		"Soprano Sax", "Alto Sax", "Tenor Sax", "Baritone Sax",
		"Oboe", "English Horn", "Bassoon", "Clarinet",
		"Piccolo", "Flute", "Recorder", "Pan Flute",
		"Blown Bottle", "Shakuhachi", "Whistle", "Ocarina",
		"Lead 1 (square)", "Lead 2 (sawtooth)", "Lead 3 (calliope)", "Lead 4 (chiff)",
		"Lead 5 (charang)", "Lead 6 (voice)", "Lead 7 (fifths)", "Lead 8 (bass + lead)",
		"Pad 1 (new age)", "Pad 2 (warm)", "Pad 3 (polysynth)", "Pad 4 (choir)",
		"Pad 5 (bowed)", "Pad 6 (metallic)", "Pad 7 (halo)", "Pad 8 (sweep)",
		"FX 1 (rain)", "FX 2 (soundtrack)", "FX 3 (crystal)", "FX 4 (atmosphere)",
		"FX 5 (brightness)", "FX 6 (goblins)", "FX 7 (echoes)", "FX 8 (sci-fi)",
		"Sitar", "Banjo", "Shamisen", "Koto",
		"Kalimba", "Bag pipe", "Fiddle", "Shanai",
		"Tinkle Bell", "Agogo", "Steel Drums", "Woodblock",
		"Taiko Drum", "Melodic Tom", "Synth Drum", "Reverse Cymbal",
		"Guitar Fret Noise", "Breath Noise", "Seashore", "Bird Tweet",
		"Telephone Ring", "Helicopter", "Applause", "Gunshot"
	};
	if(inst_type == 3 || (tname && strcasestr(tname, "drum"))) return "DrumKit";
	if(patch >= 0 && patch < 128) return gm[patch];
	if(tname) {
		if(strcasestr(tname, "vocal") || strcasestr(tname, "voice") || strcasestr(tname, "sing")) return "Voice Oohs";
		if(strcasestr(tname, "piano") || strcasestr(tname, "keys") || strcasestr(tname, "rhodes")) return "Acoustic Grand Piano";
		if(strcasestr(tname, "sax")) return "Tenor Sax";
		if(strcasestr(tname, "dist")) return "Distortion Guitar";
		if(strcasestr(tname, "overdriv")) return "Overdriven Guitar";
		if(strcasestr(tname, "acoustic")) return "Acoustic Guitar (steel)";
	}
	if(inst_type == 2) return "Fingered Electric Bass";
	if(inst_type == 1) return "Electric Guitar (clean)";
	return "Instrument";
}

static int eof_gp5_dest_already_used(const char *cand, int up_to_idx) {
	int k;
	for(k = 0; k < up_to_idx; k++) {
		if(!strcasecmp(eof_gp5_active_dest_bufs[k], cand)) return 1;
	}
	return 0;
}

static void eof_gp5_pick_unique_dest(const char * const *prefs, int nprefs, int track_idx, char *out, size_t sz) {
	int p;
	for(p = 0; p < nprefs; p++) {
		if(!eof_gp5_dest_already_used(prefs[p], track_idx)) {
			snprintf(out, sz, "%s", prefs[p]);
			return;
		}
	}
	snprintf(out, sz, "%s", prefs[nprefs - 1]);
}

static void eof_gp5_suggest_eof_dest(const char *gp_name, const char *gp_inst, int inst_type, int track_idx, char *out, size_t sz) {
	static const char * const gtr_lead_prefs[] = {"PART REAL_GUITAR", "PART REAL_GUITAR_22", "PART REAL_GUITAR_BONUS", "PART REAL_GUITAR_33", "PART REAL_GUITAR_44", "PART REAL_GUITAR_55"};
	static const char * const gtr_rhy_prefs[] = {"PART REAL_GUITAR_22", "PART REAL_GUITAR", "PART REAL_GUITAR_BONUS", "PART REAL_GUITAR_33", "PART REAL_GUITAR_44", "PART REAL_GUITAR_55"};
	static const char * const gtr_tenor_prefs[] = {"PART REAL_GUITAR_55", "PART REAL_GUITAR_33", "PART REAL_GUITAR_44", "PART REAL_GUITAR_BONUS", "PART REAL_GUITAR_22", "PART REAL_GUITAR"};
	static const char * const bass_prefs[] = {"PART REAL_BASS", "PART REAL_BASS_22", "PART REAL_BASS_33", "PART REAL_BASS_44", "PART REAL_BASS_55"};
	char combined[160];
	snprintf(combined, sizeof(combined), "%s %s", gp_name ? gp_name : "", gp_inst ? gp_inst : "");
	if(inst_type == 3 || strcasestr(combined, "drum")) {
		snprintf(out, sz, "DRUMS (skipped for RS2014)");
		return;
	}
	if(strcasestr(combined, "tenor") || strcasestr(combined, "sax")) {
		eof_gp5_pick_unique_dest(gtr_tenor_prefs, 6, track_idx, out, sz);
		return;
	}
	if(strcasestr(combined, "vocal") || strcasestr(combined, "voice") || strcasestr(combined, "sing") || strcasestr(combined, "choir")) {
		if(!eof_gp5_dest_already_used("PART VOCALS", track_idx)) {
			snprintf(out, sz, "PART VOCALS");
			return;
		}
	}
	if(inst_type == 2 || strcasestr(combined, "bass")) {
		eof_gp5_pick_unique_dest(bass_prefs, 5, track_idx, out, sz);
		return;
	}
	if(strcasestr(combined, "rhythm") || strcasestr(combined, "piano") || strcasestr(combined, "keys") || strcasestr(combined, "rhodes") || strcasestr(combined, "synth")) {
		eof_gp5_pick_unique_dest(gtr_rhy_prefs, 6, track_idx, out, sz);
		return;
	}
	eof_gp5_pick_unique_dest(gtr_lead_prefs, 6, track_idx, out, sz);
}

static int eof_gp5_resolve_eof_track_by_name(const char *dest_name) {
	int t;
	if(!eof_song || !dest_name || !dest_name[0]) return 0;
	if(strcasestr(dest_name, "DRUM")) return 0;
	if(strcasestr(dest_name, "VOCAL")) return EOF_TRACK_VOCALS;
	if(strcasestr(dest_name, "REAL_BASS_55") || strcasestr(dest_name, "REALBASS_55")) return EOF_TRACK_PRO_BASS_55;
	if(strcasestr(dest_name, "REAL_BASS_44") || strcasestr(dest_name, "REALBASS_44")) return EOF_TRACK_PRO_BASS_44;
	if(strcasestr(dest_name, "REAL_BASS_33") || strcasestr(dest_name, "REALBASS_33")) return EOF_TRACK_PRO_BASS_33;
	if(strcasestr(dest_name, "REAL_BASS_22") || strcasestr(dest_name, "REALBASS_22")) return EOF_TRACK_PRO_BASS_22;
	if(strcasestr(dest_name, "REAL_BASS") || strcasestr(dest_name, "REALBASS")) return EOF_TRACK_PRO_BASS;
	if(strcasestr(dest_name, "REAL_GUITAR_BONUS") || strcasestr(dest_name, "BONUS")) return EOF_TRACK_PRO_GUITAR_B;
	if(strcasestr(dest_name, "REAL_GUITAR_55") || strcasestr(dest_name, "REALGUITAR_55")) return EOF_TRACK_PRO_GUITAR_55;
	if(strcasestr(dest_name, "REAL_GUITAR_44") || strcasestr(dest_name, "REALGUITAR_44")) return EOF_TRACK_PRO_GUITAR_44;
	if(strcasestr(dest_name, "REAL_GUITAR_33") || strcasestr(dest_name, "REALGUITAR_33")) return EOF_TRACK_PRO_GUITAR_33;
	if(strcasestr(dest_name, "REAL_GUITAR_22") || strcasestr(dest_name, "REALGUITAR_22")) return EOF_TRACK_PRO_GUITAR_22;
	if(strcasestr(dest_name, "REAL_GUITAR") || strcasestr(dest_name, "REALGUITAR")) return EOF_TRACK_PRO_GUITAR;
	for(t = 1; t < (int)eof_song->tracks; t++) {
		if(!eof_song->track[t]) continue;
		if(!strcasecmp(eof_song->track[t]->name, dest_name)) return t;
		if((eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME) && !strcasecmp(eof_song->track[t]->altname, dest_name)) return t;
	}
	return 0;
}

static void eof_gp5_free_parsed(struct eof_guitar_pro_struct *gp) {
	unsigned long ctr, ctr2;
	if(!gp) return;
	for(ctr = 0; ctr < gp->text_events; ctr++) {
		free(gp->text_event[ctr]);
	}
	for(ctr = 0; ctr < gp->numtracks; ctr++) {
		if(gp->names) free(gp->names[ctr]);
		if(gp->track && gp->track[ctr]) {
			for(ctr2 = 0; ctr2 < gp->track[ctr]->notes; ctr2++) free(gp->track[ctr]->note[ctr2]);
			for(ctr2 = 0; ctr2 < gp->track[ctr]->technotes; ctr2++) free(gp->track[ctr]->technote[ctr2]);
			free(gp->track[ctr]);
		}
	}
	free(gp->names);
	free(gp->track);
	free(gp->instrument_types);
	free(gp);
}

static int eof_gp5_strcount_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW && d && d->dp) {
		const char *txt = (const char *)d->dp;
		int warn = d->d1; /* 1 = Bass > 4 or Guitar > 6 */
		int bg = makecol(232, 232, 232);
		rectfill(screen, d->x, d->y, d->x + d->w - 1, d->y + d->h - 1, bg);
		if(txt[0]) {
			if(warn) {
				int red = makecol(200, 15, 15);
				textout_ex(screen, font, txt, d->x + 2, d->y + 2, red, -1);
				textout_ex(screen, font, txt, d->x + 3, d->y + 2, red, -1);
			} else {
				textout_ex(screen, font, txt, d->x + 2, d->y + 2, makecol(40, 40, 40), -1);
			}
		}
		return D_O_K;
	}
	return d_agup_text_proc(msg, d, c);
}

static void eof_gp5_format_tuning(EOF_PRO_GUITAR_TRACK *tp, char *out, size_t sz) {
	static const char * const names[12] = {"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
	int nstr, i;
	if(!out || sz == 0) return;
	out[0] = 0;
	if(!tp) return;
	nstr = (tp->numstrings >= 4 && tp->numstrings <= 7) ? (int)tp->numstrings : 6;
	/* Check common 6-string / 4-string tunings */
	if(nstr == 6) {
		int t[6];
		for(i = 0; i < 6; i++) t[i] = tp->tuning[i];
		if(t[0]==40 && t[1]==45 && t[2]==50 && t[3]==55 && t[4]==59 && t[5]==64) { snprintf(out, sz, "E Std"); return; }
		if(t[0]==38 && t[1]==45 && t[2]==50 && t[3]==55 && t[4]==59 && t[5]==64) { snprintf(out, sz, "Drop D"); return; }
		if(t[0]==39 && t[1]==44 && t[2]==49 && t[3]==54 && t[4]==58 && t[5]==63) { snprintf(out, sz, "Eb Std"); return; }
		if(t[0]==37 && t[1]==44 && t[2]==49 && t[3]==54 && t[4]==58 && t[5]==63) { snprintf(out, sz, "Drop C#"); return; }
		if(t[0]==38 && t[1]==43 && t[2]==48 && t[3]==53 && t[4]==57 && t[5]==62) { snprintf(out, sz, "D Std"); return; }
		if(t[0]==36 && t[1]==43 && t[2]==48 && t[3]==53 && t[4]==57 && t[5]==62) { snprintf(out, sz, "Drop C"); return; }
		if(t[0]==36 && t[1]==41 && t[2]==46 && t[3]==51 && t[4]==55 && t[5]==60) { snprintf(out, sz, "C Std"); return; }
		if(t[0]==35 && t[1]==40 && t[2]==45 && t[3]==50 && t[4]==54 && t[5]==59) { snprintf(out, sz, "B Std"); return; }
	} else if(nstr == 4) {
		int t[4];
		for(i = 0; i < 4; i++) t[i] = tp->tuning[i];
		if(t[0]==28 && t[1]==33 && t[2]==38 && t[3]==43) { snprintf(out, sz, "E Std"); return; }
		if(t[0]==26 && t[1]==33 && t[2]==38 && t[3]==43) { snprintf(out, sz, "Drop D"); return; }
		if(t[0]==27 && t[1]==32 && t[2]==37 && t[3]==42) { snprintf(out, sz, "Eb Std"); return; }
		if(t[0]==26 && t[1]==31 && t[2]==36 && t[3]==41) { snprintf(out, sz, "D Std"); return; }
		if(t[0]==24 && t[1]==31 && t[2]==36 && t[3]==41) { snprintf(out, sz, "Drop C"); return; }
	}
	for(i = 0; i < nstr; i++) {
		int m = tp->tuning[i] % 12;
		if(m < 0) m += 12;
		if(i > 0) strncat(out, " ", sz - strlen(out) - 1);
		strncat(out, names[m], sz - strlen(out) - 1);
	}
}

static void eof_sanitize_ascii_label(char *s) {
	unsigned char *p = (unsigned char *)s;
	if(!p) return;
	while(*p) {
		if(*p < 32 || *p > 126) *p = ' ';
		p++;
	}
	/* Trim trailing spaces */
	size_t n = strlen(s);
	while(n > 0 && s[n - 1] == ' ') s[--n] = 0;
}

static void eof_xml_extract_tag(const char *xml, const char *tag, char *out, size_t sz) {
	char open_t[64], close_t[64];
	const char *p, *q;
	if(!out || sz == 0) return;
	out[0] = 0;
	if(!xml || !tag) return;
	snprintf(open_t, sizeof(open_t), "<%s>", tag);
	snprintf(close_t, sizeof(close_t), "</%s>", tag);
	p = strstr(xml, open_t);
	if(!p) return;
	p += strlen(open_t);
	/* Handle <![CDATA[...]]> if present */
	if(strncmp(p, "<![CDATA[", 9) == 0) {
		p += 9;
		q = strstr(p, "]]>");
	} else {
		q = strstr(p, close_t);
	}
	if(!q || q <= p) return;
	size_t len = (size_t)(q - p);
	if(len >= sz) len = sz - 1;
	memcpy(out, p, len);
	out[len] = 0;
	eof_sanitize_ascii_label(out);
}

static void eof_gp5_read_header_meta(const char *gp_path, double *out_bpm, char *out_tab_author, size_t tab_sz, char *out_origin, size_t orig_sz, int *out_track_programs, int max_tracks) {
	FILE *f;
	unsigned char buf[8192];
	size_t n, pos;
	char fields[9][160];
	int ver = 0, s, fcount, k;

	if(out_bpm) *out_bpm = 0.0;
	if(out_tab_author && tab_sz > 0) out_tab_author[0] = 0;
	if(out_origin && orig_sz > 0) out_origin[0] = 0;
	if(out_track_programs && max_tracks > 0) {
		for(k = 0; k < max_tracks; k++) out_track_programs[k] = -1;
	}
	if(!gp_path) return;

	f = fopen(gp_path, "rb");
	if(!f) return;
	n = fread(buf, 1, sizeof(buf), f);
	fclose(f);
	if(n < 32) return;

	/* Check for GP7/GP8 .gp ZIP container ("PK\x03\x04") -> read Content/score.gpif XML */
	if(buf[0] == 'P' && buf[1] == 'K' && buf[2] == 3 && buf[3] == 4) {
		char cmd[1400];
		FILE *zp;
		snprintf(cmd, sizeof(cmd), "unzip -p \"%s\" Content/score.gpif 2>/dev/null", gp_path);
		zp = popen(cmd, "r");
		if(zp) {
			size_t cap = 524288;
			char *xml = (char *)malloc(cap);
			if(xml) {
				size_t xlen = fread(xml, 1, cap - 1, zp);
				xml[xlen] = 0;
				char tmp[160] = {0};
				/* Extract initial BPM from <Tempo>...</Tempo> inside <MasterTrack>/<Automations> */
				const char *auto_p = strstr(xml, "<Automations>");
				if(auto_p) {
					const char *val_p = strstr(auto_p, "<Value>");
					if(val_p) {
						double v = atof(val_p + 7);
						if(v >= 30.0 && v <= 350.0 && out_bpm) *out_bpm = v;
					}
				}
				if(out_bpm && *out_bpm <= 0.0) {
					eof_xml_extract_tag(xml, "Tempo", tmp, sizeof(tmp));
					if(tmp[0] && atof(tmp) >= 30.0) *out_bpm = atof(tmp);
				}
				/* Extract Tabber / Words / Music / Copyright / Notices */
				eof_xml_extract_tag(xml, "Tabber", out_tab_author, tab_sz);
				if(out_tab_author && !out_tab_author[0]) eof_xml_extract_tag(xml, "WordsAndMusic", out_tab_author, tab_sz);
				if(out_tab_author && !out_tab_author[0]) eof_xml_extract_tag(xml, "Music", out_tab_author, tab_sz);
				if(out_origin && orig_sz > 0) {
					eof_xml_extract_tag(xml, "Copyright", out_origin, orig_sz);
					if(!out_origin[0]) eof_xml_extract_tag(xml, "Notices", out_origin, orig_sz);
				}
				/* Extract exact <Program>...</Program> for each <Track id="..."> */
				if(out_track_programs && max_tracks > 0) {
					const char *tp = strstr(xml, "<Tracks>");
					int tidx = 0;
					while(tp && tidx < max_tracks) {
						tp = strstr(tp, "<Track ");
						if(!tp) break;
						const char *tend = strstr(tp, "</Track>");
						if(!tend) break;
						const char *prog = strstr(tp, "<Program>");
						if(prog && prog < tend) {
							int pv = atoi(prog + 9);
							if(pv >= 0 && pv < 128) out_track_programs[tidx] = pv;
						}
						tidx++;
						tp = tend + 8;
					}
				}
				free(xml);
			}
			pclose(zp);
		}
		return;
	}

	/* Binary GP3/GP4/GP5 format */
	if(strstr((char *)buf + 1, "v5.")) ver = 5;
	else if(strstr((char *)buf + 1, "v4.")) ver = 4;
	else if(strstr((char *)buf + 1, "v3.")) ver = 3;
	if(ver == 0) return;

	pos = 31;
	fcount = (ver >= 5) ? 9 : 8;
	memset(fields, 0, sizeof(fields));
	for(s = 0; s < fcount && pos + 5 < n; s++) {
		uint32_t slen = (uint32_t)buf[pos] | ((uint32_t)buf[pos+1] << 8) | ((uint32_t)buf[pos+2] << 16) | ((uint32_t)buf[pos+3] << 24);
		if(slen > 2048 || pos + 4 + slen > n) break;
		unsigned char bstrlen = buf[pos + 4];
		size_t copy_len = (slen > 1) ? (size_t)(slen - 1) : 0;
		if(bstrlen > 0 && bstrlen <= copy_len) copy_len = bstrlen;
		if(copy_len >= sizeof(fields[0])) copy_len = sizeof(fields[0]) - 1;
		if(copy_len > 0) {
			memcpy(fields[s], buf + pos + 5, copy_len);
			fields[s][copy_len] = 0;
			eof_sanitize_ascii_label(fields[s]);
		}
		pos += 4 + slen;
	}

	int tab_idx = (ver >= 5) ? 7 : 6;
	int copy_idx = (ver >= 5) ? 6 : 5;
	int inst_idx = (ver >= 5) ? 8 : 7;
	if(out_tab_author && tab_sz > 0 && fields[tab_idx][0]) {
		snprintf(out_tab_author, tab_sz, "%s", fields[tab_idx]);
	}
	if(out_origin && orig_sz > 0) {
		if(fields[inst_idx][0]) snprintf(out_origin, orig_sz, "%s", fields[inst_idx]);
		else if(fields[copy_idx][0]) snprintf(out_origin, orig_sz, "%s", fields[copy_idx]);
	}

	if(pos + 4 < n) {
		uint32_t nlines = (uint32_t)buf[pos] | ((uint32_t)buf[pos+1] << 8) | ((uint32_t)buf[pos+2] << 16) | ((uint32_t)buf[pos+3] << 24);
		pos += 4;
		if(nlines <= 64) {
			for(s = 0; s < (int)nlines && pos + 4 < n; s++) {
				uint32_t llen = (uint32_t)buf[pos] | ((uint32_t)buf[pos+1] << 8) | ((uint32_t)buf[pos+2] << 16) | ((uint32_t)buf[pos+3] << 24);
				if(llen > 2048 || pos + 4 + llen > n) break;
				if(out_origin && !out_origin[0] && llen > 1) {
					size_t cl = llen - 1;
					if(cl >= orig_sz) cl = orig_sz - 1;
					memcpy(out_origin, buf + pos + 5, cl);
					out_origin[cl] = 0;
					eof_sanitize_ascii_label(out_origin);
				}
				pos += 4 + llen;
			}
		}
	}
	if(ver <= 4) pos += 1;
	else if(pos + 4 < n) {
		pos += 4;
		for(s = 0; s < 5 && pos + 8 < n; s++) {
			uint32_t lsz = (uint32_t)buf[pos+4] | ((uint32_t)buf[pos+5] << 8) | ((uint32_t)buf[pos+6] << 16) | ((uint32_t)buf[pos+7] << 24);
			if(lsz > 4096 || pos + 8 + lsz > n) break;
			pos += 8 + lsz;
		}
	}
	size_t scan_end = (pos + 48 < n - 4) ? pos + 48 : n - 4;
	for(; pos <= scan_end; pos++) {
		int32_t cand = (int32_t)((uint32_t)buf[pos] | ((uint32_t)buf[pos+1] << 8) | ((uint32_t)buf[pos+2] << 16) | ((uint32_t)buf[pos+3] << 24));
		if(cand >= 35 && cand <= 320) {
			int8_t key_sig = (int8_t)buf[pos + 4];
			if(key_sig >= -7 && key_sig <= 7) {
				if(out_bpm) *out_bpm = (double)cand;
				break;
			}
		}
	}
}

static double eof_gp_extract_exact_bpm(struct eof_guitar_pro_struct *gp) {
	double bpm = 0.0;
	if(gp && gp->tempo >= 25 && gp->tempo <= 400) return (double)gp->tempo;
	unsigned long orig_beats, ctr;
	unsigned long *b_pos = NULL, *b_ppqn = NULL, *b_flags = NULL;
	double *b_fpos = NULL;
	if(!gp || !eof_song || eof_song->beats == 0) return 0.0;
	orig_beats = eof_song->beats;
	b_pos = (unsigned long *)malloc(orig_beats * sizeof(unsigned long));
	b_ppqn = (unsigned long *)malloc(orig_beats * sizeof(unsigned long));
	b_flags = (unsigned long *)malloc(orig_beats * sizeof(unsigned long));
	b_fpos = (double *)malloc(orig_beats * sizeof(double));
	if(b_pos && b_ppqn && b_flags && b_fpos) {
		for(ctr = 0; ctr < orig_beats; ctr++) {
			b_pos[ctr] = eof_song->beat[ctr]->pos;
			b_ppqn[ctr] = eof_song->beat[ctr]->ppqn;
			b_flags[ctr] = eof_song->beat[ctr]->flags;
			b_fpos[ctr] = eof_song->beat[ctr]->fpos;
		}
		eof_song->beat[0]->ppqn = 0;
		(void)eof_unwrap_gp_track(gp, 0, 1, 1);
		if(eof_song->beat[0]->ppqn > 0) {
			bpm = 60000000.0 / (double)eof_song->beat[0]->ppqn;
		}
		unsigned long restore_n = (eof_song->beats < orig_beats) ? eof_song->beats : orig_beats;
		for(ctr = 0; ctr < restore_n; ctr++) {
			eof_song->beat[ctr]->pos = b_pos[ctr];
			eof_song->beat[ctr]->ppqn = b_ppqn[ctr];
			eof_song->beat[ctr]->flags = b_flags[ctr];
			eof_song->beat[ctr]->fpos = b_fpos[ctr];
		}
		while(eof_song->beats > orig_beats) {
			eof_song_delete_beat(eof_song, eof_song->beats - 1);
		}
		eof_beat_stats_cached = 0;
	}
	free(b_pos);
	free(b_ppqn);
	free(b_flags);
	free(b_fpos);
	return bpm;
}

static int eof_chk_gp5_multi_import_btn(DIALOG *d) {
	char gp_path[1024] = {0};
	char gp_names[16][64];
	char gp_insts[16][64];
	char row_lbls[16][140];
	char tuning_lbls[16][40];
	char strcnt_lbls[16][16];
	int strcnt_warn[16];
	char meta_footer[220] = {0};
	double gp_bpm = 0.0;
	char gp_tab_author[128] = {0};
	char gp_origin[128] = {0};
	char saved_t_names[EOF_TRACKS_MAX][EOF_NAME_LENGTH + 1];
	char saved_t_altnames[EOF_TRACKS_MAX][EOF_NAME_LENGTH + 1];
	unsigned long saved_t_flags[EOF_TRACKS_MAX];
	int gp_is_drum[16];
	int gp_is_vocal[16];
	DIALOG mdlg[104];
	struct eof_guitar_pro_struct *gp = NULL;
	unsigned long ctr, saved_selected_track;
	int max_rows = 16, i, idx = 0, ret;
	int all_selected_excl_dv = 0; /* Always initially unselected */
	const char *start_dir;
	char *picked;
	(void)d;

	if(!eof_song || !eof_song_loaded) {
		allegro_message("No active song project loaded.");
		return D_O_K;
	}

	saved_selected_track = eof_selected_track;

	/* Always prompt user to select the .gp5 / .gp file first */
	start_dir = eof_song_path[0] ? eof_song_path : eof_last_gp_path;
	picked = ncd_file_select(0, start_dir, "Select Guitar Pro File (.gp5 / .gp)", eof_filter_gp_files);
	eof_clear_input();
	if(!picked || !picked[0]) return D_O_K;
	snprintf(gp_path, sizeof(gp_path), "%s", picked);

	eof_repair_canonical_track_names();
	/* Snapshot all EoF track names/altnames/flags before eof_load_gp() so Cancel never mutates tracks */
	memset(saved_t_names, 0, sizeof(saved_t_names));
	memset(saved_t_altnames, 0, sizeof(saved_t_altnames));
	memset(saved_t_flags, 0, sizeof(saved_t_flags));
	for(ctr = 1; ctr < eof_song->tracks && ctr < EOF_TRACKS_MAX; ctr++) {
		if(eof_song->track[ctr]) {
			snprintf(saved_t_names[ctr], sizeof(saved_t_names[ctr]), "%s", eof_song->track[ctr]->name);
			snprintf(saved_t_altnames[ctr], sizeof(saved_t_altnames[ctr]), "%s", eof_song->track[ctr]->altname);
			saved_t_flags[ctr] = eof_song->track[ctr]->flags;
		}
	}

	gp_import_undo_made = 0;
	gp = eof_load_gp(gp_path, &gp_import_undo_made);

	/* Immediately restore canonical EoF track names/altnames/flags & active track */
	for(ctr = 1; ctr < eof_song->tracks && ctr < EOF_TRACKS_MAX; ctr++) {
		if(eof_song->track[ctr]) {
			snprintf(eof_song->track[ctr]->name, sizeof(eof_song->track[ctr]->name), "%s", saved_t_names[ctr]);
			snprintf(eof_song->track[ctr]->altname, sizeof(eof_song->track[ctr]->altname), "%s", saved_t_altnames[ctr]);
			eof_song->track[ctr]->flags = saved_t_flags[ctr];
		}
	}
	if(saved_selected_track > 0 && saved_selected_track < eof_song->tracks) {
		eof_menu_track_selected_track_number(saved_selected_track, 1);
	}
	eof_prepare_menus();

	if(!gp || gp->numtracks == 0) {
		if(gp) eof_gp5_free_parsed(gp);
		allegro_message("Could not read tracks from Guitar Pro file:\n%s", gp_path);
		return D_O_K;
	}

	memset(gp_names, 0, sizeof(gp_names));
	memset(gp_insts, 0, sizeof(gp_insts));
	memset(eof_gp5_active_dest_bufs, 0, sizeof(eof_gp5_active_dest_bufs));
	memset(eof_gp5_dropdown_btn_lbls, 0, sizeof(eof_gp5_dropdown_btn_lbls));
	memset(row_lbls, 0, sizeof(row_lbls));
	memset(tuning_lbls, 0, sizeof(tuning_lbls));
	memset(strcnt_lbls, 0, sizeof(strcnt_lbls));
	memset(strcnt_warn, 0, sizeof(strcnt_warn));
	memset(gp_is_drum, 0, sizeof(gp_is_drum));
	memset(gp_is_vocal, 0, sizeof(gp_is_vocal));

	int gp_track_programs[16];
	eof_gp5_read_header_meta(gp_path, &gp_bpm, gp_tab_author, sizeof(gp_tab_author), gp_origin, sizeof(gp_origin), gp_track_programs, 16);
	{
		double exact_bpm = eof_gp_extract_exact_bpm(gp);
		if(exact_bpm >= 30.0) gp_bpm = exact_bpm;
	}
	if(gp_tab_author[0]) {
		eof_cdlc_meta_rw(NULL, 0);
		if(!cdlc_tbufs[17][0]) {
			snprintf(cdlc_tbufs[17], sizeof(cdlc_tbufs[17]), "%s", gp_tab_author);
			eof_cdlc_meta_rw(NULL, 1);
		}
	}

	/* Show ALL tracks from the selected .gp5/.gp file without dropping any */
	for(ctr = 0; ctr < gp->numtracks && idx < max_rows; ctr++) {
		int itype = gp->instrument_types ? (int)gp->instrument_types[ctr] : 0;
		const char *raw_name = (gp->names && gp->names[ctr] && gp->names[ctr][0]) ? gp->names[ctr] : "Track";
		int patch = (ctr < 64) ? (int)gp->track_patch[ctr] : -1;
		if(patch <= 0 && idx < 16 && gp_track_programs[idx] >= 0) patch = gp_track_programs[idx];
		int is_drum = (itype == 3 || strcasestr(raw_name, "drum")) ? 1 : 0;
		if(!is_drum && patch <= 0) {
			/* Scan gp->channel_instrument[0..63] matching track's instrument family first, else fallback to track's channel */
			int ch, cand_patch = -1;
			for(ch = 0; ch < 64; ch++) {
				unsigned char pval = (unsigned char)gp->channel_instrument[ch];
				if(pval == 0 || pval >= 128) continue;
				if(itype == 2 && pval >= 32 && pval <= 39) { cand_patch = (int)pval; break; }
				if(itype == 1 && pval >= 24 && pval <= 31 && ch >= (int)(ctr * 2)) { cand_patch = (int)pval; break; }
			}
			if(cand_patch < 0) {
				int ch_idx = (int)(ctr * 2);
				if(ch_idx >= 0 && ch_idx < 64) {
					unsigned char pval = (unsigned char)gp->channel_instrument[ch_idx];
					if(pval > 0 && pval < 128) cand_patch = (int)pval;
				}
			}
			/* Override with specific name-matched GM instrument when track name explicitly specifies vocal/pick/finger/slap/piano/sax */
			if(strcasestr(raw_name, "vocal") || strcasestr(raw_name, "voice") || strcasestr(raw_name, "sing")) cand_patch = 53;
			else if(itype == 2 || strcasestr(raw_name, "bass")) {
				if(strcasestr(raw_name, "pick")) cand_patch = 34;
				else if(strcasestr(raw_name, "slap")) cand_patch = 36;
				else if(strcasestr(raw_name, "fretless")) cand_patch = 35;
				else if(strcasestr(raw_name, "synth")) cand_patch = 38;
				else if(strcasestr(raw_name, "acoustic") || strcasestr(raw_name, "upright")) cand_patch = 32;
				else if(cand_patch < 32 || cand_patch > 39) cand_patch = 33;
			}
			patch = cand_patch;
		}
		gp_is_drum[idx] = is_drum;
		snprintf(gp_names[idx], sizeof(gp_names[idx]), "%s", raw_name);
		snprintf(gp_insts[idx], sizeof(gp_insts[idx]), "%s", eof_gp5_gm_patch_name(patch, itype, raw_name));
		eof_gp5_suggest_eof_dest(gp_names[idx], gp_insts[idx], itype, idx, eof_gp5_active_dest_bufs[idx], sizeof(eof_gp5_active_dest_bufs[idx]));
		eof_gp5_sync_dropdown_label(idx);
		gp_is_vocal[idx] = strcasestr(eof_gp5_active_dest_bufs[idx], "VOCAL") ? 1 : 0;
		if(!is_drum && !gp_is_vocal[idx] && gp->track && gp->track[ctr]) {
			int nstr = (int)gp->track[ctr]->numstrings;
			int is_bass_trk = (itype == 2 || strcasestr(raw_name, "bass") || strcasestr(eof_gp5_active_dest_bufs[idx], "BASS")) ? 1 : 0;
			eof_gp5_format_tuning(gp->track[ctr], tuning_lbls[idx], sizeof(tuning_lbls[idx]));
			if(nstr > 0) {
				snprintf(strcnt_lbls[idx], sizeof(strcnt_lbls[idx]), "%d str", nstr);
				if((is_bass_trk && nstr > 4) || (!is_bass_trk && nstr > 6)) strcnt_warn[idx] = 1;
			}
		}
		snprintf(row_lbls[idx], sizeof(row_lbls[idx]), "%s (%s) ->", gp_names[idx], gp_insts[idx]);
		idx++;
	}

	memset(mdlg, 0, sizeof(mdlg));
	int win_h = 152 + idx * 28;
	mdlg[0] = (DIALOG){ eof_window_proc, 0, 0, 816, win_h, 0, 0, 0, 0, 0, 0, "GP5 Multi-Track Summary & EoF Destination Mapping", NULL, NULL };
	for(i = 0; i < idx; i++) {
		int y = 38 + i * 28;
		int cflags = (!gp_is_drum[i] && !gp_is_vocal[i]) ? D_SELECTED : 0;
		mdlg[1 + i * 5] = (DIALOG){ d_agup_check_proc, 16, y + 2, 22, 20, 0, 0, 0, cflags, 0, 0, "", NULL, NULL };
		mdlg[2 + i * 5] = (DIALOG){ d_agup_text_proc, 42, y + 4, 306, 18, 0, 0, 0, 0, 0, 0, row_lbls[i], NULL, NULL };
		mdlg[3 + i * 5] = (DIALOG){ d_agup_text_proc, 354, y + 4, 68, 18, 0, 0, 0, 0, 0, 0, tuning_lbls[i], NULL, NULL };
		mdlg[4 + i * 5] = (DIALOG){ eof_gp5_strcount_proc, 426, y + 2, 62, 18, 0, 0, 0, 0, strcnt_warn[i], 0, strcnt_lbls[i], NULL, NULL };
		mdlg[5 + i * 5] = (DIALOG){ eof_gp5_dropdown_push_proc, 492, y, 286, 22, 0, 0, 0, 0, i, 0, eof_gp5_dropdown_btn_lbls[i], NULL, (void *)eof_gp5_dest_dropdown_btn };
	}
	if(gp_bpm > 0.0 && gp_tab_author[0])
		snprintf(meta_footer, sizeof(meta_footer), "GP5 BPM: %.0f  |  Tab Author: %s%s%s", gp_bpm, gp_tab_author, gp_origin[0] ? "  |  " : "", gp_origin);
	else if(gp_bpm > 0.0)
		snprintf(meta_footer, sizeof(meta_footer), "GP5 BPM: %.0f  |  Tab Author: (none in GP5 header)%s%s", gp_bpm, gp_origin[0] ? "  |  " : "", gp_origin);
	else
		snprintf(meta_footer, sizeof(meta_footer), "Tab Author: %s", gp_tab_author[0] ? gp_tab_author : "(none in GP5 header)");
	int chk_idx = 1 + idx * 5;
	mdlg[chk_idx] = (DIALOG){ d_agup_check_proc, 16, win_h - 86, 520, 20, 0, 0, 0, 0, 0, 0, "Load for all selected tracks (except Drums && Vocals)", NULL, NULL };
	mdlg[chk_idx + 1] = (DIALOG){ d_agup_text_proc, 16, win_h - 38, 556, 20, 0, 0, 0, 0, 0, 0, meta_footer, NULL, NULL };
	mdlg[chk_idx + 2] = (DIALOG){ d_agup_button_proc, 584, win_h - 42, 100, 28, 0, 0, '\r', D_EXIT, 0, 0, "Import", NULL, NULL };
	mdlg[chk_idx + 3] = (DIALOG){ d_agup_button_proc, 694, win_h - 42, 100, 28, 0, 0, 27, D_EXIT, 0, 0, "Cancel", NULL, NULL };
	mdlg[chk_idx + 4] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };

	centre_dialog(mdlg);
	ret = eof_popup_dialog(mdlg, chk_idx + 2);
	all_selected_excl_dv = (mdlg[chk_idx].flags & D_SELECTED) ? 1 : 0;

	if(ret == chk_idx + 2) {
		int imported = 0;
		unsigned long last_dest_track = saved_selected_track;
		char summary[1024] = {0};

		eof_parsed_gp_file = gp;
		for(i = 0; i < idx; i++) {
			int row_sel = (mdlg[1 + i * 5].flags & D_SELECTED) ? 1 : 0;
			int tidx;
			if(gp_is_drum[i]) continue;
			if(gp_is_vocal[i] && !row_sel) continue;
			if(!row_sel && !all_selected_excl_dv) continue;
			tidx = eof_gp5_resolve_eof_track_by_name(eof_gp5_active_dest_bufs[i]);
			if(tidx > 0 && tidx < (int)eof_song->tracks && eof_song->track[tidx]) {
				eof_menu_track_selected_track_number((unsigned long)tidx, 1);
				eof_gp_import_dialog[1].d1 = i;
				if(eof_gp_import_track(&eof_gp_import_dialog[1]) == D_CLOSE) {
					snprintf(eof_song->track[tidx]->name, sizeof(eof_song->track[tidx]->name), "%s", saved_t_names[tidx]);
					if(eof_gp_import_use_track_names || !(eof_song->track[tidx]->flags & EOF_TRACK_FLAG_ALT_NAME)) {
						(void)snprintf(eof_song->track[tidx]->altname, sizeof(eof_song->track[tidx]->altname), "%s (%s)", gp_names[i], gp_insts[i]);
						eof_song->track[tidx]->flags |= EOF_TRACK_FLAG_ALT_NAME;
					}
					eof_track_find_crazy_notes(eof_song, (unsigned long)tidx, 1);
					eof_track_fixup_notes(eof_song, (unsigned long)tidx, 1);
					eof_cdlc_append_gp_import(gp_path, (unsigned long)i, gp_names[i], eof_song->track[tidx]->name);
					if(strlen(summary) + 120 < sizeof(summary)) {
						char line[140];
						snprintf(line, sizeof(line), "%s (%s) -> %s\n", gp_names[i], gp_insts[i], eof_song->track[tidx]->name);
						strcat(summary, line);
					}
					last_dest_track = (unsigned long)tidx;
					imported++;
				}
			}
		}
		eof_parsed_gp_file = NULL;

		if(imported > 0) {
			eof_truncate_chart(eof_song);
			eof_beat_stats_cached = 0;
			eof_changes = eof_project_unsaved = 1;
			eof_menu_track_selected_track_number(last_dest_track, 1);
			(void)eof_detect_difficulties(eof_song, eof_selected_track);
			eof_prepare_menus();
			eof_chk_evaluate_all();
			allegro_message("Imported %d GP5 track(s) into EoF:\n\n%s", imported, summary);
		} else {
			eof_prepare_menus();
			eof_chk_evaluate_all();
			allegro_message("No tracks were imported (check that at least one row is selected and mapped to a valid EoF track).");
		}
	}

	eof_gp5_free_parsed(gp);
	return D_REDRAW;
}

// [BEGIN Gemini4Hydrogen&catara | 2026-12-18] Generate human-readable diff summary vs imported GP5 and write to PackageDetails in cdlc_meta.ini
static int eof_chk_summarize_gp5_diff_selected = 1;

static void eof_gp5_pitch_str_desc(int str_idx, int fret, const char *tuning, int is_bass, char *out, size_t sz) {
	static const char * const note_names[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
	static const int std_gtr[6] = {4, 9, 2, 7, 11, 4}; /* E A D G B E */
	static const int std_bass[6] = {4, 9, 2, 7, 11, 4}; /* E A D G B E */
	static const char * const str_lbl[6] = {"E", "A", "D", "G", "B", "e"};
	int base = is_bass ? std_bass[str_idx % 6] : std_gtr[str_idx % 6];
	int rel = tuning ? (int)tuning[str_idx % 6] : 0;
	int midi = (base + rel + fret) % 12;
	if(midi < 0) midi += 12;
	snprintf(out, sz, "%s on %s string", note_names[midi], str_lbl[str_idx % 6]);
}

static double eof_gp5_read_header_bpm(const char *gp_path) {
	double bpm = 0.0;
	eof_gp5_read_header_meta(gp_path, &bpm, NULL, 0, NULL, 0, NULL, 0);
	return bpm;
}

typedef struct {
	int tenths; /* signed delta in 0.1s units, e.g. +7 -> +0.7s */
	unsigned long count;
} EOF_TIMING_BUCKET;

static int eof_cmp_timing_bucket_desc(const void *a, const void *b) {
	const EOF_TIMING_BUCKET *ba = (const EOF_TIMING_BUCKET *)a;
	const EOF_TIMING_BUCKET *bb = (const EOF_TIMING_BUCKET *)b;
	if(bb->count > ba->count) return 1;
	if(bb->count < ba->count) return -1;
	return 0;
}

static void eof_build_gp5_diff_report(char *report, size_t report_sz, char *out_gp_name, size_t gp_name_sz) {
	char gp_full[1024] = {0};
	char sdir[1024] = {0};
	struct eof_guitar_pro_struct *gp = NULL;
	char saved_t_names[EOF_TRACKS_MAX][EOF_NAME_LENGTH + 1];
	char saved_t_altnames[EOF_TRACKS_MAX][EOF_NAME_LENGTH + 1];
	unsigned long saved_t_flags[EOF_TRACKS_MAX];
	unsigned long saved_beat0_pos = 0;
	unsigned long ctr, saved_sel = eof_selected_track;
	int t;

	if(report && report_sz > 0) report[0] = 0;
	if(out_gp_name && gp_name_sz > 0) out_gp_name[0] = 0;
	if(!eof_song || !eof_song_loaded) return;

	eof_cdlc_meta_rw(NULL, 0);
	eof_resolve_song_dir(sdir, sizeof(sdir));
	saved_beat0_pos = (eof_song->beats > 0 && eof_song->beat[0]) ? eof_song->beat[0]->pos : 0;

	if(cdlc_tbufs[7][0]) {
		char tmp[512];
		snprintf(tmp, sizeof(tmp), "%s", cdlc_tbufs[7]);
		char *semi = strchr(tmp, ';');
		if(semi) *semi = 0;
		while(tmp[0] == ' ') memmove(tmp, tmp + 1, strlen(tmp));
		if(tmp[0] == '/') snprintf(gp_full, sizeof(gp_full), "%s", tmp);
		else if(sdir[0]) snprintf(gp_full, sizeof(gp_full), "%s/%s", sdir, tmp);
	}
	if(!gp_full[0] && sdir[0]) {
		DIR *dp = opendir(sdir);
		struct dirent *ep;
		if(dp) {
			while((ep = readdir(dp)) != NULL) {
				size_t nl = strlen(ep->d_name);
				if((nl > 4 && !strcasecmp(ep->d_name + nl - 4, ".gp5")) || (nl > 3 && !strcasecmp(ep->d_name + nl - 3, ".gp"))) {
					snprintf(gp_full, sizeof(gp_full), "%s/%s", sdir, ep->d_name);
					break;
				}
			}
			closedir(dp);
		}
	}
	if(!gp_full[0]) return;
	if(out_gp_name && gp_name_sz > 0) {
		const char *base = strrchr(gp_full, '/');
		snprintf(out_gp_name, gp_name_sz, "%s", base ? base + 1 : gp_full);
	}

	double header_gp_bpm = eof_gp5_read_header_bpm(gp_full);

	memset(saved_t_names, 0, sizeof(saved_t_names));
	memset(saved_t_altnames, 0, sizeof(saved_t_altnames));
	memset(saved_t_flags, 0, sizeof(saved_t_flags));
	for(ctr = 1; ctr < eof_song->tracks && ctr < EOF_TRACKS_MAX; ctr++) {
		if(eof_song->track[ctr]) {
			snprintf(saved_t_names[ctr], sizeof(saved_t_names[ctr]), "%s", eof_song->track[ctr]->name);
			snprintf(saved_t_altnames[ctr], sizeof(saved_t_altnames[ctr]), "%s", eof_song->track[ctr]->altname);
			saved_t_flags[ctr] = eof_song->track[ctr]->flags;
		}
	}

	unsigned long orig_beats = eof_song->beats;
	unsigned long *orig_beat_pos = (orig_beats > 0) ? (unsigned long *)malloc(orig_beats * sizeof(unsigned long)) : NULL;
	unsigned long *orig_beat_ppqn = (orig_beats > 0) ? (unsigned long *)malloc(orig_beats * sizeof(unsigned long)) : NULL;
	double *orig_beat_fpos = (orig_beats > 0) ? (double *)malloc(orig_beats * sizeof(double)) : NULL;
	if(orig_beat_pos && orig_beat_ppqn && orig_beat_fpos) {
		for(ctr = 0; ctr < orig_beats; ctr++) {
			orig_beat_pos[ctr] = eof_song->beat[ctr]->pos;
			orig_beat_ppqn[ctr] = eof_song->beat[ctr]->ppqn;
			orig_beat_fpos[ctr] = eof_song->beat[ctr]->fpos;
			/* Temporarily reset beat map to 0ms start & GP5 tempo so eof_load_gp() places GP5 notes cleanly from 0ms */
			unsigned long gp_ppqn_tmp = (header_gp_bpm >= 30.0) ? (unsigned long)(60000000.0 / header_gp_bpm + 0.5) : 500000UL;
			eof_song->beat[ctr]->ppqn = gp_ppqn_tmp;
			eof_song->beat[ctr]->pos = (unsigned long)((double)ctr * (60000000.0 / (double)gp_ppqn_tmp) / 1000.0 + 0.5);
			eof_song->beat[ctr]->fpos = (double)ctr * ((double)gp_ppqn_tmp / 1000.0);
		}
	}

	gp_import_undo_made = 0;
	gp = eof_load_gp(gp_full, &gp_import_undo_made);

	unsigned long gp_parsed_beat0_pos = (eof_song->beats > 0 && eof_song->beat[0]) ? eof_song->beat[0]->pos : 0;
	unsigned long gp_parsed_beat0_ppqn = (eof_song->beats > 0 && eof_song->beat[0]) ? eof_song->beat[0]->ppqn : 0;
	if(orig_beat_pos && orig_beat_ppqn && orig_beat_fpos) {
		unsigned long restore_n = (eof_song->beats < orig_beats) ? eof_song->beats : orig_beats;
		for(ctr = 0; ctr < restore_n; ctr++) {
			eof_song->beat[ctr]->pos = orig_beat_pos[ctr];
			eof_song->beat[ctr]->ppqn = orig_beat_ppqn[ctr];
			eof_song->beat[ctr]->fpos = orig_beat_fpos[ctr];
		}
	}
	free(orig_beat_pos);
	free(orig_beat_ppqn);
	free(orig_beat_fpos);

	for(ctr = 1; ctr < eof_song->tracks && ctr < EOF_TRACKS_MAX; ctr++) {
		if(eof_song->track[ctr]) {
			snprintf(eof_song->track[ctr]->name, sizeof(eof_song->track[ctr]->name), "%s", saved_t_names[ctr]);
			snprintf(eof_song->track[ctr]->altname, sizeof(eof_song->track[ctr]->altname), "%s", saved_t_altnames[ctr]);
			eof_song->track[ctr]->flags = saved_t_flags[ctr];
		}
	}
	if(saved_sel > 0 && saved_sel < eof_song->tracks) {
		eof_menu_track_selected_track_number(saved_sel, 1);
	}
	eof_prepare_menus();
	if(!gp) return;

	/* 1. Leading silence / padding added (GP5 always starts at 0.000s) */
	if(saved_beat0_pos > 100) {
		char seg[180];
		snprintf(seg, sizeof(seg), "Leading silence/padding added: +%.3fs (chart starts @ %.3fs vs GP5 0.000s)", saved_beat0_pos / 1000.0, saved_beat0_pos / 1000.0);
		eof_cdlc_append_semicolon_item(report, report_sz, seg);
	}

	/* 2. BPM changed compared with GP5 (check both header BPM & parsed beat[0] BPM, plus mid-song tempo changes) */
	if(orig_beats > 0 && eof_song->beat[0]->ppqn > 0) {
		double cur_bpm = 60000000.0 / (double)eof_song->beat[0]->ppqn;
		double unwrapped_gp_bpm = eof_gp_extract_exact_bpm(gp);
		double gp_bpm = (unwrapped_gp_bpm >= 30.0) ? unwrapped_gp_bpm : ((header_gp_bpm >= 35.0) ? header_gp_bpm : ((gp_parsed_beat0_ppqn > 0) ? (60000000.0 / (double)gp_parsed_beat0_ppqn) : 0.0));
		unsigned long tempo_changes = 0;
		for(ctr = 1; ctr < eof_song->beats; ctr++) {
			if(eof_song->beat[ctr]->ppqn > 0 && eof_song->beat[ctr - 1]->ppqn > 0) {
				double b1 = 60000000.0 / (double)eof_song->beat[ctr - 1]->ppqn;
				double b2 = 60000000.0 / (double)eof_song->beat[ctr]->ppqn;
				if(fabs(b2 - b1) >= 0.05) tempo_changes++;
			}
		}
		if(gp_bpm > 0.0 && fabs(cur_bpm - gp_bpm) >= 0.25) {
			char seg[160];
			if(tempo_changes > 0)
				snprintf(seg, sizeof(seg), "BPM changed vs GP5: %.2f BPM (was %.2f BPM in GP5, +%lu tempo changes)", cur_bpm, gp_bpm, tempo_changes);
			else
				snprintf(seg, sizeof(seg), "BPM changed vs GP5: %.2f BPM (was %.2f BPM in GP5)", cur_bpm, gp_bpm);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		} else if(tempo_changes > 0) {
			char seg[180];
			if(gp_bpm > 0.0)
				snprintf(seg, sizeof(seg), "Tempo map adjusted vs GP5: %lu tempo change(s), base %.2f BPM (GP5 original: %.2f BPM)", tempo_changes, cur_bpm, gp_bpm);
			else
				snprintf(seg, sizeof(seg), "Tempo map adjusted vs GP5: %lu tempo change(s), base %.2f BPM", tempo_changes, cur_bpm);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
	}

	/* 3. Sections added on top of GP5 imported ones */
	unsigned long eof_rs_sects = 0;
	char sect_names[256] = {0};
	for(ctr = 0; ctr < eof_song->text_events; ctr++) {
		if(eof_song->text_event[ctr]->flags & EOF_EVENT_FLAG_RS_SECTION) {
			eof_rs_sects++;
			if(strlen(sect_names) + 32 < sizeof(sect_names)) {
				if(sect_names[0]) strcat(sect_names, ", ");
				strcat(sect_names, eof_song->text_event[ctr]->text);
			}
		}
	}
	if(eof_rs_sects > gp->text_events) {
		char seg[340];
		snprintf(seg, sizeof(seg), "Sections & phrases added via EoF automation: +%lu section(s) (%s)", eof_rs_sects - gp->text_events, sect_names);
		eof_cdlc_append_semicolon_item(report, report_sz, seg);
	}

	/* 3b. RS tones & default tones added via EoF automation (GP5 has no RS tone changes) */
	{
		unsigned long total_tones = 0, tracks_with_tones = 0;
		char tone_names[256] = {0};
		for(t = 1; t < (int)eof_song->tracks; t++) {
			if(!eof_track_is_pro_guitar_track(eof_song, t)) continue;
			EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[eof_song->track[t]->tracknum];
			if(!tp || tp->notes == 0) continue;
			if(tp->tonechanges > 0) {
				tracks_with_tones++;
				total_tones += tp->tonechanges;
				unsigned long tc;
				for(tc = 0; tc < tp->tonechanges; tc++) {
					if(tp->tonechange[tc].name[0] && !strstr(tone_names, tp->tonechange[tc].name)) {
						if(strlen(tone_names) + strlen(tp->tonechange[tc].name) + 4 < sizeof(tone_names)) {
							if(tone_names[0]) strcat(tone_names, ", ");
							strcat(tone_names, tp->tonechange[tc].name);
						}
					}
				}
			}
		}
		if(total_tones > 0) {
			char seg[340];
			snprintf(seg, sizeof(seg), "RS tones added via EoF automation: %lu tone change(s) across %lu track(s) (%s)", total_tones, tracks_with_tones, tone_names);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
	}

	/* 3c. Fret hand positions (FHPs) & chord fingerings generated via EoF automation */
	{
		unsigned long total_fhp = 0, fingered_notes = 0, tracks_with_fhp = 0;
		for(t = 1; t < (int)eof_song->tracks; t++) {
			if(!eof_track_is_pro_guitar_track(eof_song, t)) continue;
			EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[eof_song->track[t]->tracknum];
			if(!tp || tp->notes == 0) continue;
			if(tp->handpositions > 0) {
				tracks_with_fhp++;
				total_fhp += tp->handpositions;
			}
			unsigned long nn;
			for(nn = 0; nn < tp->notes; nn++) {
				int ff;
				for(ff = 0; ff < 6; ff++) {
					if(tp->note[nn] && tp->note[nn]->finger[ff] != 0) {
						fingered_notes++;
						break;
					}
				}
			}
		}
		if(total_fhp > 0 || fingered_notes > 0) {
			char seg[220];
			snprintf(seg, sizeof(seg), "Fingerings & FHPs generated via EoF automation: %lu FHP(s) across %lu track(s), %lu fingered note(s)", total_fhp, tracks_with_fhp, fingered_notes);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
	}

	/* 4. Vocals added manually */
	if(eof_song->vocal_track[0] && eof_song->vocal_track[0]->lyrics > 0) {
		char seg[140];
		snprintf(seg, sizeof(seg), "Vocals added manually: %lu lyrics (not imported from GP5)", eof_song->vocal_track[0]->lyrics);
		eof_cdlc_append_semicolon_item(report, report_sz, seg);
	}

	/* 4b. Multitrack stems added (count + filenames) */
	{
		char mt_path[128] = {0}, mt_files[384] = {0};
		int mt_cnt = eof_cdlc_get_multitracks_info(mt_path, sizeof(mt_path), mt_files, sizeof(mt_files));
		if(mt_cnt > 0) {
			char seg[560];
			snprintf(seg, sizeof(seg), "Multitracks added: %d stem WAV(s) in %s (%s)", mt_cnt, mt_path, mt_files);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
	}

	/* 5. Per-track tuning, note count, grouped timing deltas, and pitch/string/sustain-trail changes */
	int gp_used[64] = {0};
	for(t = 1; t < (int)eof_song->tracks; t++) {
		if(!eof_track_is_pro_guitar_track(eof_song, t)) continue;
		EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[eof_song->track[t]->tracknum];
		if(!tp || tp->notes == 0) continue;

		int best_gp = -1;
		for(ctr = 0; ctr < gp->numtracks && ctr < 64; ctr++) {
			if(gp_used[ctr]) continue;
			const char *gname = (gp->names && gp->names[ctr]) ? gp->names[ctr] : "";
			if(gname[0] && (eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME) && strcasestr(eof_song->track[t]->altname, gname) != NULL) {
				best_gp = (int)ctr;
				break;
			}
		}
		if(best_gp < 0) {
			int want_bass = (t == EOF_TRACK_PRO_BASS || t == EOF_TRACK_PRO_BASS_22) ? 1 : 0;
			for(ctr = 0; ctr < gp->numtracks && ctr < 64; ctr++) {
				if(gp_used[ctr]) continue;
				int it = gp->instrument_types ? (int)gp->instrument_types[ctr] : 0;
				if(it == 3) continue;
				if(want_bass && it == 2) { best_gp = (int)ctr; break; }
				if(!want_bass && it != 2) { best_gp = (int)ctr; break; }
			}
		}
		if(best_gp >= 0 && best_gp < 64) gp_used[best_gp] = 1;
		if(best_gp < 0 || !gp->track || !gp->track[best_gp]) continue;

		EOF_PRO_GUITAR_TRACK *gtp = gp->track[best_gp];
		const char *disp_name = (eof_song->track[t]->flags & EOF_TRACK_FLAG_ALT_NAME) ? eof_song->track[t]->altname : eof_song->track[t]->name;
		int is_bass = (t == EOF_TRACK_PRO_BASS || t == EOF_TRACK_PRO_BASS_22) ? 1 : 0;

		/* Tuning change check */
		int tuning_diff = 0, s;
		for(s = 0; s < 6; s++) {
			int def_abs = eof_lookup_default_string_tuning_absolute(tp, t, s);
			int gp_rel = (def_abs >= 0) ? ((gtp->tuning[s] - def_abs) % 12) : 0;
			if(tp->tuning[s] != gp_rel) { tuning_diff = 1; break; }
		}
		if(tuning_diff) {
			char seg[160];
			snprintf(seg, sizeof(seg), "%s: tuning changed vs GP5", disp_name);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}

		/* Note count & percentage changed */
		long note_delta = (long)tp->notes - (long)gtp->notes;
		double pct_count = (gtp->notes > 0) ? (fabs((double)note_delta) * 100.0 / (double)gtp->notes) : 100.0;
		if(note_delta != 0) {
			char seg[180];
			snprintf(seg, sizeof(seg), "%s: %+ld notes (%.0f%% changed vs GP5 %lu)", disp_name, note_delta, pct_count, gtp->notes);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}

		/* Compare in beat-space with nearest-note matching so added/deleted notes on one track never cascade false diffs */
		unsigned long cmp_n = (tp->notes < gtp->notes) ? tp->notes : gtp->notes;
		unsigned long timing_changed = 0, notes_edited = 0;
		EOF_TIMING_BUCKET buckets[64];
		int num_buckets = 0;
		memset(buckets, 0, sizeof(buckets));

		/* Measure GP5 notes on a clean 0ms grid at gp_bpm */
		double gp_b_ms = (header_gp_bpm >= 30.0) ? (60000.0 / header_gp_bpm) : 500.0;
		double beat_shift = 0.0;
		if(cmp_n > 0) {
			unsigned long sample_n = (cmp_n < 64) ? cmp_n : 64;
			double deltas[64];
			unsigned long k, a, b_i;
			for(k = 0; k < sample_n; k++) {
				double eb = eof_get_beatpos_abs(eof_song, tp->note[k]->pos);
				double gb = (double)gtp->note[k]->pos / gp_b_ms;
				deltas[k] = eb - gb;
			}
			for(a = 0; a < sample_n; a++) {
				for(b_i = a + 1; b_i < sample_n; b_i++) {
					if(deltas[b_i] < deltas[a]) { double t_v = deltas[a]; deltas[a] = deltas[b_i]; deltas[b_i] = t_v; }
				}
			}
			beat_shift = deltas[sample_n / 2];
		}

		char example_change[140] = {0};
		unsigned long n, g_cursor = 0;
		for(n = 0; n < tp->notes; n++) {
			EOF_PRO_GUITAR_NOTE *en = tp->note[n];
			if(!en) continue;
			double eb_start = eof_get_beatpos_abs(eof_song, en->pos);
			double target_gb = eb_start - beat_shift;

			/* Advance g_cursor to closest GP5 note in beat-space */
			while(g_cursor + 1 < gtp->notes) {
				double d_cur = fabs(((double)gtp->note[g_cursor]->pos / gp_b_ms) - target_gb);
				double d_nxt = fabs(((double)gtp->note[g_cursor + 1]->pos / gp_b_ms) - target_gb);
				if(d_nxt <= d_cur) g_cursor++;
				else break;
			}
			if(g_cursor >= gtp->notes) break;
			EOF_PRO_GUITAR_NOTE *gn = gtp->note[g_cursor];
			if(!gn) continue;

			double gb_start = (double)gn->pos / gp_b_ms;
			double d_beats = target_gb - gb_start;
			/* If > 1.5 beats away, this note was inserted/deleted (already counted in note_delta) */
			if(fabs(d_beats) > 1.5) continue;

			unsigned long b_idx = eof_get_beat(eof_song, en->pos);
			double b_ms = (b_idx < eof_song->beats) ? eof_calc_beat_length(eof_song, b_idx) : gp_b_ms;
			if(b_ms <= 0.0) b_ms = gp_b_ms;
			long dt_ms = (long)(d_beats * b_ms);
			if(fabs(d_beats) > 0.04 && labs(dt_ms) > 20) {
				int tenths = (int)((dt_ms >= 0) ? ((dt_ms + 50) / 100) : ((dt_ms - 50) / 100));
				if(tenths == 0) tenths = (dt_ms > 0) ? 1 : -1;
				timing_changed++;
				int b, found = 0;
				for(b = 0; b < num_buckets; b++) {
					if(buckets[b].tenths == tenths) {
						buckets[b].count++;
						found = 1;
						break;
					}
				}
				if(!found && num_buckets < 64) {
					buckets[num_buckets].tenths = tenths;
					buckets[num_buckets].count = 1;
					num_buckets++;
				}
			}

			double eb_len = eof_get_beatpos_abs(eof_song, en->pos + en->length) - eb_start;
			double gb_len = (double)gn->length / gp_b_ms;
			int pitch_or_str_diff = (en->note != gn->note || memcmp(en->frets, gn->frets, 6) != 0) ? 1 : 0;
			int trail_diff = (fabs(eb_len - gb_len) > 0.08) ? 1 : 0;
			if(pitch_or_str_diff || trail_diff) {
				notes_edited++;
				if(!example_change[0]) {
					int es = 0, gs = 0;
					for(s = 0; s < 6; s++) if(en->note & (1 << s)) { es = s; break; }
					for(s = 0; s < 6; s++) if(gn->note & (1 << s)) { gs = s; break; }
					char from_d[48], to_d[48];
					eof_gp5_pitch_str_desc(gs, gn->frets[gs] & 0x7f, gtp->tuning, is_bass, from_d, sizeof(from_d));
					eof_gp5_pitch_str_desc(es, en->frets[es] & 0x7f, tp->tuning, is_bass, to_d, sizeof(to_d));
					if(pitch_or_str_diff) {
						snprintf(example_change, sizeof(example_change), "changed from %s to %s", from_d, to_d);
					} else {
						snprintf(example_change, sizeof(example_change), "trail/sustain changed on %s: %.2fs -> %.2fs", to_d, gn->length / 1000.0, en->length / 1000.0);
					}
				}
			}
		}

		if(timing_changed > 0 && num_buckets > 0) {
			qsort(buckets, (size_t)num_buckets, sizeof(EOF_TIMING_BUCKET), eof_cmp_timing_bucket_desc);
			char grp_str[180] = {0};
			int show_b = (num_buckets > 4) ? 4 : num_buckets;
			int b;
			for(b = 0; b < show_b; b++) {
				char item[48];
				double sec = (double)buckets[b].tenths / 10.0;
				snprintf(item, sizeof(item), "%lu by %+.1fs", buckets[b].count, sec);
				if(grp_str[0]) strncat(grp_str, ", ", sizeof(grp_str) - strlen(grp_str) - 1);
				strncat(grp_str, item, sizeof(grp_str) - strlen(grp_str) - 1);
			}
			char seg[260];
			snprintf(seg, sizeof(seg), "%s: timing shifted on %lu notes (%s)", disp_name, timing_changed, grp_str);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}

		if(notes_edited > 0) {
			double edit_pct = (cmp_n > 0) ? ((double)notes_edited * 100.0 / (double)cmp_n) : 0.0;
			char seg[260];
			if(example_change[0])
				snprintf(seg, sizeof(seg), "%s: %lu note(s) changed (%.1f%% - %s)", disp_name, notes_edited, edit_pct, example_change);
			else
				snprintf(seg, sizeof(seg), "%s: %lu note(s) changed (%.1f%%)", disp_name, notes_edited, edit_pct);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
		if(!tuning_diff && note_delta == 0 && timing_changed == 0 && notes_edited == 0) {
			char seg[160];
			snprintf(seg, sizeof(seg), "%s: 0 note/timing changes vs GP5 (%lu notes)", disp_name, tp->notes);
			eof_cdlc_append_semicolon_item(report, report_sz, seg);
		}
	}

	eof_gp5_free_parsed(gp);
	if(report && report[0]) {
		snprintf(cdlc_tbufs[16], sizeof(cdlc_tbufs[16]), "%s", report);
		eof_cdlc_meta_rw(NULL, 1);
	}
}

static int eof_bold_heading_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW && d && d->dp) {
		int bg = makecol(214, 222, 235);
		int fg = makecol(10, 35, 90);
		rectfill(screen, d->x, d->y, d->x + d->w - 1, d->y + d->h - 1, bg);
		hline(screen, d->x, d->y + d->h - 1, d->x + d->w - 1, makecol(150, 165, 190));
		textout_ex(screen, font, (char *)d->dp, d->x + 6, d->y + 5, fg, -1);
		textout_ex(screen, font, (char *)d->dp, d->x + 7, d->y + 5, fg, -1);
		return D_O_K;
	}
	return d_agup_text_proc(msg, d, c);
}

static int eof_bullet_row_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW && d && d->dp) {
		const char *txt = (const char *)d->dp;
		const char *colon = strchr(txt, ':');
		int bg = makecol(232, 232, 232);
		rectfill(screen, d->x, d->y, d->x + d->w - 1, d->y + d->h - 1, bg);
		if(txt[0] == '-' && txt[1] == ' ' && colon && (colon - txt) < 64) {
			char prefix[72];
			size_t plen = (size_t)(colon - txt + 1);
			memcpy(prefix, txt, plen);
			prefix[plen] = 0;
			int bold_col = makecol(20, 20, 20);
			int norm_col = makecol(45, 45, 45);
			textout_ex(screen, font, prefix, d->x + 4, d->y + 4, bold_col, -1);
			textout_ex(screen, font, prefix, d->x + 5, d->y + 4, bold_col, -1);
			textout_ex(screen, font, colon + 1, d->x + 6 + text_length(font, prefix), d->y + 4, norm_col, -1);
		} else {
			textout_ex(screen, font, txt, d->x + 4, d->y + 4, makecol(20, 20, 20), -1);
		}
		return D_O_K;
	}
	return d_agup_text_proc(msg, d, c);
}

static void eof_show_unified_export_and_gp5_summary(int launch_dlcbuilder, int include_gp5_diff) {
	char sdir[1024] = {0};
	char xml_rows[EOF_EXPORT_XML_MAX_ROWS][260];
	char xml_disp[EOF_EXPORT_XML_MAX_ROWS][268];
	char gp5_rows[32][180];
	char xml_hdr[1100] = {0};
	char gp5_hdr[256] = {0};
	char report[2048] = {0};
	char gp_name[256] = {0};
	DIR *dirp; struct dirent *ent; struct stat st_b;
	int xml_cnt = 0, shown_xml = 0, gp5_cnt = 0, i, dlg_idx = 0;
	DIALOG udlg[96];

	memset(xml_rows, 0, sizeof(xml_rows));
	memset(xml_disp, 0, sizeof(xml_disp));
	memset(gp5_rows, 0, sizeof(gp5_rows));
	memset(udlg, 0, sizeof(udlg));

	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(sdir[0]) {
		eof_collect_xml_rows(sdir, NULL, &xml_cnt, xml_rows, EOF_EXPORT_XML_MAX_ROWS);
		dirp = opendir(sdir);
		if(dirp) {
			while((ent = readdir(dirp)) != NULL) {
				if(strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
				char sub[1500];
				snprintf(sub, sizeof(sub), "%s/%s", sdir, ent->d_name);
				if(stat(sub, &st_b) == 0 && S_ISDIR(st_b.st_mode)) {
					eof_collect_xml_rows(sub, ent->d_name, &xml_cnt, xml_rows, EOF_EXPORT_XML_MAX_ROWS);
				}
			}
			closedir(dirp);
		}
	}
	shown_xml = (xml_cnt > 12) ? 12 : xml_cnt;
	snprintf(xml_hdr, sizeof(xml_hdr), "ROCKSMITH XMLs EXPORTED (%d)", xml_cnt);

	if(include_gp5_diff) {
		eof_build_gp5_diff_report(report, sizeof(report), gp_name, sizeof(gp_name));
		snprintf(gp5_hdr, sizeof(gp5_hdr), "GP5 DIFF SUMMARY -> PackageDetails (%s)", gp_name[0] ? gp_name : "no GP5 found");
		if(report[0]) {
			char copy[2048];
			snprintf(copy, sizeof(copy), "%s", report);
			char *tok = copy;
			while(tok && *tok && gp5_cnt < 30) {
				char *semi = strchr(tok, ';');
				if(semi) *semi = 0;
				while(*tok == ' ') tok++;
				if(*tok) {
					char line_buf[512];
					snprintf(line_buf, sizeof(line_buf), "- %s", tok);
					const char *p = line_buf;
					int first_seg = 1;
					while(*p && gp5_cnt < 30) {
						size_t rem = strlen(p);
						size_t max_c = first_seg ? 136 : 134;
						if(rem <= max_c) {
							if(first_seg) snprintf(gp5_rows[gp5_cnt++], sizeof(gp5_rows[0]), "%s", p);
							else snprintf(gp5_rows[gp5_cnt++], sizeof(gp5_rows[0]), "  %s", p);
							break;
						}
						size_t split = max_c;
						while(split > 60 && p[split] != ' ' && p[split] != ',') split--;
						if(split <= 60) split = max_c;
						char chunk[172] = {0};
						memcpy(chunk, p, split);
						chunk[split] = 0;
						if(first_seg) snprintf(gp5_rows[gp5_cnt++], sizeof(gp5_rows[0]), "%s", chunk);
						else snprintf(gp5_rows[gp5_cnt++], sizeof(gp5_rows[0]), "  %s", chunk);
						p += split;
						while(*p == ' ') p++;
						first_seg = 0;
					}
				}
				tok = semi ? semi + 1 : NULL;
			}
		} else {
			snprintf(gp5_rows[gp5_cnt++], sizeof(gp5_rows[0]), "- No differences detected vs imported GP5");
		}
	}

	int total_rows = (shown_xml > 0 ? shown_xml : 1) + (include_gp5_diff ? (1 + gp5_cnt) : 0);
	int win_w = 960;
	int win_h = 98 + total_rows * 19;
	int y = 32;

	udlg[dlg_idx++] = (DIALOG){ eof_window_proc, 0, 0, win_w, win_h, 0, 0, 0, 0, 0, 0, "Export Complete & Package Summary", NULL, NULL };
	udlg[dlg_idx++] = (DIALOG){ eof_bold_heading_proc, 14, y, win_w - 28, 20, 0, 0, 0, 0, 0, 0, xml_hdr, NULL, NULL };
	y += 22;

	if(shown_xml > 0) {
		for(i = 0; i < shown_xml; i++) {
			snprintf(xml_disp[i], sizeof(xml_disp[i]), "- %s", xml_rows[i]);
			udlg[dlg_idx++] = (DIALOG){ eof_bullet_row_proc, 18, y, win_w - 36, 18, 0, 0, 0, 0, 0, 0, xml_disp[i], NULL, NULL };
			y += 19;
		}
	} else {
		udlg[dlg_idx++] = (DIALOG){ eof_bullet_row_proc, 18, y, win_w - 36, 18, 0, 0, 0, 0, 0, 0, "- (no .xml files found)", NULL, NULL };
		y += 19;
	}

	if(include_gp5_diff) {
		y += 6;
		udlg[dlg_idx++] = (DIALOG){ eof_bold_heading_proc, 14, y, win_w - 28, 20, 0, 0, 0, 0, 0, 0, gp5_hdr, NULL, NULL };
		y += 22;
		for(i = 0; i < gp5_cnt; i++) {
			udlg[dlg_idx++] = (DIALOG){ eof_bullet_row_proc, 18, y, win_w - 36, 18, 0, 0, 0, 0, 0, 0, gp5_rows[i], NULL, NULL };
			y += 19;
		}
	}

	int ok_idx = dlg_idx;
	udlg[dlg_idx++] = (DIALOG){ d_agup_button_proc, (win_w - 110) / 2, win_h - 36, 110, 26, 0, 0, '\r', D_EXIT, 0, 0, "OK", NULL, NULL };
	udlg[dlg_idx] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };

	centre_dialog(udlg);
	(void)eof_popup_dialog(udlg, ok_idx);

	if(launch_dlcbuilder) eof_launch_dlcbuilder_tool();
}

static char eof_wav2ogg_prompted_dir[1024] = "";
static char eof_chk_wav2ogg_btn_lbl[24] = "WAV->OGG";

static int eof_find_alt_wav_subdir(const char *sdir, char *out_sub, size_t sub_sz, char *out_name, size_t name_sz) {
	DIR *dp; struct dirent *ep; struct stat st;
	char cand[1200];
	if(out_sub && sub_sz > 0) out_sub[0] = 0;
	if(out_name && name_sz > 0) out_name[0] = 0;
	if(!sdir || !sdir[0]) return 0;
	dp = opendir(sdir);
	if(!dp) return 0;
	while((ep = readdir(dp)) != NULL) {
		if(ep->d_name[0] == '.' || strcasecmp(ep->d_name, "guitar") == 0) continue;
		snprintf(cand, sizeof(cand), "%s/%s", sdir, ep->d_name);
		if(stat(cand, &st) != 0 || !S_ISDIR(st.st_mode)) continue;
		int w = 0, o = 0;
		eof_count_dir_wav_ogg(cand, &w, &o);
		if(w > 0) {
			if(out_sub) snprintf(out_sub, sub_sz, "%s", cand);
			if(out_name) snprintf(out_name, name_sz, "%s", ep->d_name);
			closedir(dp);
			return w;
		}
	}
	closedir(dp);
	return 0;
}

static int eof_count_unconverted_wavs_in_dir(const char *target_dir) {
	char wav_full[1400], ogg_full[1400];
	DIR *dp; struct dirent *ep; struct stat st;
	int missing = 0;
	if(!target_dir || !target_dir[0]) return 0;
	dp = opendir(target_dir);
	if(!dp) return 0;
	while((ep = readdir(dp)) != NULL) {
		size_t nl = strlen(ep->d_name);
		if(ep->d_name[0] == '.' || nl < 5) continue;
		if(strcasecmp(ep->d_name + nl - 4, ".wav") != 0) continue;
		snprintf(wav_full, sizeof(wav_full), "%s/%s", target_dir, ep->d_name);
		if(stat(wav_full, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size == 0) continue;
		snprintf(ogg_full, sizeof(ogg_full), "%s/%.*s.ogg", target_dir, (int)(nl - 4), ep->d_name);
		if(stat(ogg_full, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size == 0) missing++;
	}
	closedir(dp);
	return missing;
}

static int eof_pick_wav_folder(const char *default_dir, char *out_dir, size_t sz) {
	char cmd[1800];
	if(!out_dir || sz == 0) return 0;
	out_dir[0] = 0;
	if(default_dir && default_dir[0]) {
		snprintf(cmd, sizeof(cmd), "osascript -e 'POSIX path of (choose folder with prompt \"Select Folder Containing Stem WAV Files\" default location POSIX file \"%s\")' 2>/dev/null", default_dir);
	} else {
		snprintf(cmd, sizeof(cmd), "osascript -e 'POSIX path of (choose folder with prompt \"Select Folder Containing Stem WAV Files\")' 2>/dev/null");
	}
	FILE *fp = popen(cmd, "r");
	if(fp) {
		size_t n = fread(out_dir, 1, sz - 1, fp);
		out_dir[n] = 0;
		while(n > 0 && (out_dir[n - 1] == '\n' || out_dir[n - 1] == '\r' || out_dir[n - 1] == '/')) out_dir[--n] = 0;
		pclose(fp);
	}
	return out_dir[0] ? 1 : 0;
}

static void eof_update_wav2ogg_btn_label(void) {
	snprintf(eof_chk_wav2ogg_btn_lbl, sizeof(eof_chk_wav2ogg_btn_lbl), "WAV->OGG");
}

static void eof_show_wav2ogg_summary_dialog(const char *dir_lbl, int wav_cnt, const char *wav_list, int ogg_cnt, int newly_converted, const char *ogg_list, const char *err_list) {
	char summary[3400];
	DIALOG sdlg[4];
	const char *dl = (dir_lbl && dir_lbl[0]) ? dir_lbl : "guitar/";
	if(err_list && err_list[0]) {
		snprintf(summary, sizeof(summary),
			"WAV -> OGG Conversion Finished with Errors!\n\n"
			"WAVs found in %s (%d):\n%s\n"
			"Valid OGGs (> 0 bytes) in %s (%d, +%d newly converted):\n%s\n"
			"Errors:\n%s",
			dl, wav_cnt, (wav_list && wav_list[0]) ? wav_list : "  (none)\n",
			dl, ogg_cnt, newly_converted, (ogg_list && ogg_list[0]) ? ogg_list : "  (none)\n",
			err_list);
	} else {
		snprintf(summary, sizeof(summary),
			"WAV -> OGG Conversion Complete!\n\n"
			"WAVs found in %s (%d):\n%s\n"
			"Valid OGGs (> 0 bytes) in %s (%d, +%d newly converted):\n%s",
			dl, wav_cnt, (wav_list && wav_list[0]) ? wav_list : "  (none)\n",
			dl, ogg_cnt, newly_converted, (ogg_list && ogg_list[0]) ? ogg_list : "  (none)\n");
	}
	memset(sdlg, 0, sizeof(sdlg));
	sdlg[0] = (DIALOG){ eof_window_proc, 0, 0, 580, 360, 2, 23, 0, 0, 0, 0, "WAV -> OGG Conversion Summary", NULL, NULL };
	sdlg[1] = (DIALOG){ d_agup_textbox_proc, 14, 34, 552, 280, 2, 23, 0, 0, 0, 0, summary, NULL, NULL };
	sdlg[2] = (DIALOG){ d_agup_button_proc, 240, 324, 100, 26, 2, 23, '\r', D_EXIT, 0, 0, "&OK", NULL, NULL };
	sdlg[3] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	eof_color_dialog(sdlg, gui_fg_color, gui_bg_color);
	centre_dialog(sdlg);
	(void)eof_popup_dialog(sdlg, 2);
}

static int eof_convert_wavs_in_folder(const char *target_dir, int interactive_button) {
	char wav_full[1400], ogg_full[1400], cmd[3400], dir_lbl[256] = {0};
	char wav_list[1024] = {0}, ogg_list[1024] = {0}, err_list[1024] = {0};
	DIR *dp; struct dirent *ep; struct stat st;
	int missing_ogg, converted = 0, wav_cnt = 0, ogg_cnt = 0;

	if(!target_dir || !target_dir[0]) {
		if(interactive_button) allegro_message("Error: No folder specified.");
		return 0;
	}
	const char *base = strrchr(target_dir, '/');
	snprintf(dir_lbl, sizeof(dir_lbl), "%s/", base ? base + 1 : target_dir);
	missing_ogg = eof_count_unconverted_wavs_in_dir(target_dir);

	dp = opendir(target_dir);
	if(!dp) {
		if(interactive_button) allegro_message("Error: Cannot open folder:\n%s\n(%s)", target_dir, strerror(errno));
		return 0;
	}
	while((ep = readdir(dp)) != NULL) {
		size_t nl = strlen(ep->d_name);
		if(ep->d_name[0] == '.' || nl < 5) continue;
		if(strcasecmp(ep->d_name + nl - 4, ".wav") != 0) continue;
		snprintf(wav_full, sizeof(wav_full), "%s/%s", target_dir, ep->d_name);
		if(stat(wav_full, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size == 0) continue;
		wav_cnt++;
		if(strlen(wav_list) + nl + 24 < sizeof(wav_list)) {
			char line[160];
			snprintf(line, sizeof(line), "  - %s (%.1f MB)\n", ep->d_name, (double)st.st_size / (1024.0 * 1024.0));
			strcat(wav_list, line);
		}
		snprintf(ogg_full, sizeof(ogg_full), "%s/%.*s.ogg", target_dir, (int)(nl - 4), ep->d_name);
		if(stat(ogg_full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) continue;

		{ char qwav[3000], qogg[3000]; eof_sh_quote(wav_full, qwav, sizeof(qwav)); eof_sh_quote(ogg_full, qogg, sizeof(qogg)); snprintf(cmd, sizeof(cmd), "PATH=\"/opt/homebrew/bin:/usr/local/bin:$PATH\" ffmpeg -v error -i %s -f wav -acodec pcm_s16le - 2>&1 | oggenc -Q -q 6 -o %s - 2>&1", qwav, qogg); }
		FILE *pp = popen(cmd, "r");
		char out_buf[256] = {0};
		if(pp) {
			size_t rn = fread(out_buf, 1, sizeof(out_buf) - 1, pp);
			out_buf[rn] = 0;
			int rc = pclose(pp);
			if(rc == 0 && stat(ogg_full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
				converted++;
			} else if(strlen(err_list) + nl + 180 < sizeof(err_list)) {
				char eline[320];
				snprintf(eline, sizeof(eline), "  - %s failed (rc=%d): %s\n", ep->d_name, rc, out_buf[0] ? out_buf : "ffmpeg produced 0-byte output");
				strcat(err_list, eline);
			}
		} else if(strlen(err_list) + nl + 80 < sizeof(err_list)) {
			char eline[180];
			snprintf(eline, sizeof(eline), "  - %s: popen(ffmpeg) failed (%s)\n", ep->d_name, strerror(errno));
			strcat(err_list, eline);
		}
	}
	closedir(dp);

	dp = opendir(target_dir);
	if(dp) {
		while((ep = readdir(dp)) != NULL) {
			size_t nl = strlen(ep->d_name);
			if(ep->d_name[0] == '.' || nl < 5) continue;
			if(strcasecmp(ep->d_name + nl - 4, ".ogg") != 0) continue;
			snprintf(ogg_full, sizeof(ogg_full), "%s/%s", target_dir, ep->d_name);
			if(stat(ogg_full, &st) == 0 && S_ISREG(st.st_mode) && st.st_size > 0) {
				ogg_cnt++;
				if(strlen(ogg_list) + nl + 24 < sizeof(ogg_list)) {
					char line[160];
					snprintf(line, sizeof(line), "  - %s (%.1f MB)\n", ep->d_name, (double)st.st_size / (1024.0 * 1024.0));
					strcat(ogg_list, line);
				}
			}
		}
		closedir(dp);
	}

	eof_update_wav2ogg_btn_label();
	if(missing_ogg > 0 || interactive_button || err_list[0]) {
		if(wav_cnt == 0 && ogg_cnt == 0 && !err_list[0]) {
			allegro_message("No stem WAV or OGG files found in:\n%s", target_dir);
		} else {
			eof_show_wav2ogg_summary_dialog(dir_lbl, wav_cnt, wav_list, ogg_cnt, converted, ogg_list, err_list);
		}
	}
	return converted;
}

static void eof_chk_maybe_prompt_wav_to_ogg(void) {
	char sdir[1024] = {0}, gdir[1200] = {0}, alt_dir[1200] = {0}, alt_name[256] = {0}, chosen[1200] = {0};
	char prompt_msg[320];
	eof_resolve_song_dir(sdir, sizeof(sdir));
	eof_update_wav2ogg_btn_label();
	if(!sdir[0]) return;
	if(strcmp(eof_wav2ogg_prompted_dir, sdir) == 0) return;

	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	if(eof_count_unconverted_wavs_in_dir(gdir) > 0) {
		snprintf(eof_wav2ogg_prompted_dir, sizeof(eof_wav2ogg_prompted_dir), "%s", sdir);
		if(alert("Stem WAV file(s) found in guitar/ without .ogg versions.", "Convert stem WAV(s) in guitar/ to .ogg for EoF playback?", NULL, "&Yes", "&No", 'y', 'n') == 1) {
			(void)eof_convert_wavs_in_folder(gdir, 0);
		}
		return;
	}

	if(eof_find_alt_wav_subdir(sdir, alt_dir, sizeof(alt_dir), alt_name, sizeof(alt_name)) > 0 &&
	   eof_count_unconverted_wavs_in_dir(alt_dir) > 0) {
		snprintf(eof_wav2ogg_prompted_dir, sizeof(eof_wav2ogg_prompted_dir), "%s", sdir);
		snprintf(prompt_msg, sizeof(prompt_msg), "No WAVs in guitar/, but stem WAVs found in %.48s/.", alt_name);
		if(alert(prompt_msg, "Select folder and convert stem WAV(s) to .ogg?", NULL, "&Yes", "&No", 'y', 'n') == 1) {
			if(eof_pick_wav_folder(alt_dir, chosen, sizeof(chosen))) {
				(void)eof_convert_wavs_in_folder(chosen, 1);
			}
		}
	}
}

static int eof_chk_convert_wavs_btn(DIALOG *d) {
	char sdir[1024] = {0}, gdir[1200] = {0}, alt_dir[1200] = {0}, chosen[1200] = {0};
	int g_wavs = 0, g_oggs = 0;
	(void)d;
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) {
		allegro_message("No active song project folder found.");
		return D_O_K;
	}
	snprintf(eof_wav2ogg_prompted_dir, sizeof(eof_wav2ogg_prompted_dir), "%s", sdir);
	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	eof_count_dir_wav_ogg(gdir, &g_wavs, &g_oggs);

	/* 1. Default to guitar/ if it has WAV files */
	if(g_wavs > 0) {
		(void)eof_convert_wavs_in_folder(gdir, 1);
		eof_chk_evaluate_all();
		return D_REDRAW;
	}

	/* 2. Otherwise open folder selector (defaulting to another subfolder with WAVs if found, else song root) */
	if(eof_find_alt_wav_subdir(sdir, alt_dir, sizeof(alt_dir), NULL, 0) > 0) {
		if(eof_pick_wav_folder(alt_dir, chosen, sizeof(chosen))) {
			(void)eof_convert_wavs_in_folder(chosen, 1);
			eof_chk_evaluate_all();
			return D_REDRAW;
		}
		return D_O_K;
	}

	if(eof_pick_wav_folder(sdir, chosen, sizeof(chosen))) {
		(void)eof_convert_wavs_in_folder(chosen, 1);
		eof_chk_evaluate_all();
		return D_REDRAW;
	}
	return D_O_K;
}

int eof_menu_rocksmith_export_checklist(void) {
	DIALOG dlg[32]; int i, ret, open_dlc_after = 1, summarize_gp5_diff = 1;
	eof_chk_maybe_prompt_wav_to_ogg();
	eof_chk_evaluate_all(); memset(dlg, 0, sizeof(dlg));
	dlg[0] = (DIALOG){ eof_window_proc, 0, 0, 760, 384, 0, 0, 0, 0, 0, 0, "Rocksmith Export Quality Checklist (1/10 - 10/10)", NULL, NULL };
	for(i = 0; i < 10; i++) {
		int y = 34 + i * 24, w = (i == 1 || i == 5) ? 662 : (i == 2) ? 404 : (i == 6) ? 606 : (i == 4 ? 454 : (i == 8 ? 520 : (i == 9 ? 464 : 736)));
		// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Keep row 3/10 text at x=12 on the left with width ending before right-side controls
		int lw = (i == 2) ? 520 : w;
		dlg[1 + i] = (DIALOG){ eof_chk_draw_line_proc, 12, y, lw, 20, 0, 0, 0, 0, i, 0, chk_lines[i], NULL, NULL };
		// [END Gemini4Hydrogen&catara | 2026-12-16]
	}
	dlg[11] = (DIALOG){ d_agup_push_proc, 538, 34 + 8 * 24, 140, 20, 0, 0, 0, 0, 0, 0, "Copy Remote", NULL, (void *)eof_chk_copy_remote_btn };
	dlg[12] = (DIALOG){ eof_cdlc_status_proc, 684, 34 + 8 * 24, 64, 20, 0, 0, 0, 0, 0, 0, cdlc_remote_status_txt, NULL, NULL };
	dlg[13] = (DIALOG){ d_agup_push_proc, 558, 34 + 9 * 24, 96, 20, 0, 0, 0, 0, 0, 0, "StemRoller", NULL, (void *)eof_chk_open_stemroller_btn };
	dlg[14] = (DIALOG){ d_agup_push_proc, 658, 34 + 9 * 24, 90, 20, 0, 0, 0, 0, 0, 0, "Stem Dir", NULL, (void *)eof_chk_open_multitrack_dir_btn };
	dlg[15] = (DIALOG){ d_agup_push_proc, 538, 34 + 4 * 24, 98, 20, 0, 0, 0, 0, 0, 0, "UltraStar", NULL, (void *)eof_chk_open_ultrastar_btn };
	dlg[16] = (DIALOG){ d_agup_push_proc, 642, 34 + 4 * 24, 106, 20, 0, 0, 0, 0, 0, 0, "Latest .txt", NULL, (void *)eof_chk_open_latest_txt_btn };
	dlg[17] = (DIALOG){ d_agup_push_proc, 12, 282, 96, 24, 0, 0, 0, 0, 0, 0, "Refresh", NULL, (void *)eof_chk_refresh_btn };
	dlg[18] = (DIALOG){ d_agup_push_proc, 116, 282, 108, 24, 0, 0, 0, 0, 0, 0, "DLCBuilder", NULL, (void *)eof_chk_open_dlcbuilder_btn };
	dlg[19] = (DIALOG){ d_agup_check_proc, 234, 313, 220, 20, 0, 0, 0, D_SELECTED, 0, 0, "Open DLCBuilder after export", NULL, NULL };
	dlg[20] = (DIALOG){ d_agup_button_proc, 460, 312, 180, 26, 0, 0, 13, D_EXIT, 0, 0, "Export & Save Now", NULL, NULL };
	dlg[21] = (DIALOG){ d_agup_button_proc, 648, 312, 100, 26, 0, 0, 27, D_EXIT, 0, 0, "Cancel", NULL, NULL };
	dlg[22] = (DIALOG){ d_agup_push_proc, 678, 34 + 1 * 24, 70, 20, 0, 0, 0, 0, 0, 0, "DefT", NULL, (void *)eof_chk_deft_btn };
	dlg[23] = (DIALOG){ d_agup_push_proc, 538, 34 + 2 * 24, 104, 20, 0, 0, 0, 0, 0, 0, "Auto Fing", NULL, (void *)eof_chk_auto_fingerings_btn };
	dlg[24] = (DIALOG){ d_agup_check_proc, 648, 34 + 2 * 24, 100, 20, 0, 0, 0, eof_chk_any_track_has_fingerings() ? (eof_chk_incl_delta_selected ? D_SELECTED : 0) : D_DISABLED, 0, 0, "Incl. Del", NULL, NULL };
	dlg[25] = (DIALOG){ d_agup_push_proc, 644, 34 + 6 * 24, 104, 20, 0, 0, 0, 0, 0, 0, "GP5 Multi", NULL, (void *)eof_chk_gp5_multi_import_btn };
	dlg[26] = (DIALOG){ d_agup_check_proc, 234, 340, 280, 20, 0, 0, 0, eof_chk_summarize_gp5_diff_selected ? D_SELECTED : 0, 0, 0, "Summarize GP5 diff -> PackageDetails", NULL, NULL };
	dlg[27] = (DIALOG){ d_agup_push_proc, 678, 34 + 5 * 24, 70, 20, 0, 0, 0, 0, 0, 0, "Props", NULL, (void *)eof_chk_props_btn };
	dlg[28] = (DIALOG){ d_agup_push_proc, 470, 34 + 4 * 24, 62, 20, 0, 0, 0, 0, 0, 0, "Import", NULL, (void *)eof_chk_import_vocals_btn };
	dlg[29] = (DIALOG){ d_agup_push_proc, 480, 34 + 9 * 24, 74, 20, 0, 0, 0, 0, 0, 0, eof_chk_wav2ogg_btn_lbl, NULL, (void *)eof_chk_convert_wavs_btn };
	dlg[30] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	eof_active_chk_dlg = dlg;
	centre_dialog(dlg);
	ret = eof_popup_dialog(dlg, 20);
	eof_active_chk_dlg = NULL;
	open_dlc_after = (dlg[19].flags & D_SELECTED) ? 1 : 0;
	summarize_gp5_diff = (dlg[26].flags & D_SELECTED) ? 1 : 0;
	eof_chk_summarize_gp5_diff_selected = summarize_gp5_diff;
	if(eof_chk_any_track_has_fingerings()) eof_chk_incl_delta_selected = (dlg[24].flags & D_SELECTED) ? 1 : 0;
	if(ret == 20) {
		int save_rc = eof_menu_file_save();
		if(save_rc == 0) {
			eof_show_unified_export_and_gp5_summary(open_dlc_after, summarize_gp5_diff);
		}
		return save_rc;
	}
	return D_O_K;
}
// [END Gemini4Hydrogen&catara | 2026-12-13 21:29 CET]
// [END Gemini4Hydrogen&catara | 2026-12-13 21:16 CET]
// [END Gemini4Hydrogen&catara | 2026-11-30 18:08 CET]


static char eof_playback_aud_labels[24][128];
static char eof_playback_aud_paths[24][1400];
static int eof_playback_aud_count = 0;
static char eof_playback_aud_active_label[64] = "";

int eof_is_stem_playback_active(void) {
	return eof_playback_aud_active_label[0] ? 1 : 0;
}

static char *eof_playback_aud_list_getter(int index, int *list_size) {
	if(index < 0) {
		if(list_size) *list_size = eof_playback_aud_count;
		return NULL;
	}
	if(index >= 0 && index < eof_playback_aud_count) return eof_playback_aud_labels[index];
	return NULL;
}

static void eof_playback_add_ogg_candidate(const char *full, const char *label, int *cur_sel) {
	struct stat st;
	int k;
	if(!full || !full[0] || !label || !label[0] || eof_playback_aud_count >= 24) return;
	if(stat(full, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size == 0) return;
	for(k = 0; k < eof_playback_aud_count; k++) {
		if(strcmp(eof_playback_aud_paths[k], full) == 0) return;
	}
	snprintf(eof_playback_aud_paths[eof_playback_aud_count], sizeof(eof_playback_aud_paths[0]), "%s", full);
	snprintf(eof_playback_aud_labels[eof_playback_aud_count], sizeof(eof_playback_aud_labels[0]), "%s", label);
	if(eof_playback_aud_active_label[0] && strcasecmp(label, eof_playback_aud_active_label) == 0 && cur_sel) {
		*cur_sel = eof_playback_aud_count;
	}
	eof_playback_aud_count++;
}

static void eof_playback_scan_dir_oggs(const char *dir_path, const char *prefix, int skip_default, int *cur_sel) {
	DIR *dp; struct dirent *ep;
	char full[1400], lbl[128];
	if(!dir_path || !dir_path[0]) return;
	dp = opendir(dir_path);
	if(!dp) return;
	while((ep = readdir(dp)) != NULL && eof_playback_aud_count < 24) {
		size_t nl = strlen(ep->d_name);
		if(ep->d_name[0] == '.' || nl < 5) continue;
		if(strcasecmp(ep->d_name + nl - 4, ".ogg") != 0) continue;
		if(skip_default) {
			if(eof_loaded_ogg_name[0] && strcasecmp(ep->d_name, eof_loaded_ogg_name) == 0) continue;
			if(strcasecmp(ep->d_name, "guitar.ogg") == 0) continue;
		}
		snprintf(full, sizeof(full), "%s/%s", dir_path, ep->d_name);
		snprintf(lbl, sizeof(lbl), "%s%s", prefix ? prefix : "", ep->d_name);
		eof_playback_add_ogg_candidate(full, lbl, cur_sel);
	}
	closedir(dp);
}

int eof_select_playback_audio_btn(DIALOG *d) {
	char sdir[1024] = {0}, gdir[1200] = {0}, saved_ogg_name[1024] = {0};
	DIR *dp; struct dirent *ep; struct stat st;
	int cur_sel = 0, ret;
	unsigned long saved_pos;
	char was_playing;
	DIALOG adlg[5];
	(void)d;

	if(!eof_song_loaded || !eof_song) {
		allegro_message("No active song project loaded.");
		return D_O_K;
	}

	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0]) return D_O_K;

	eof_playback_aud_count = 0;
	memset(eof_playback_aud_labels, 0, sizeof(eof_playback_aud_labels));
	memset(eof_playback_aud_paths, 0, sizeof(eof_playback_aud_paths));

	/* Entry 0: default chart audio (guitar.ogg) */
	snprintf(eof_playback_aud_paths[0], sizeof(eof_playback_aud_paths[0]), "%s/%s", sdir, eof_loaded_ogg_name[0] ? eof_loaded_ogg_name : "guitar.ogg");
	snprintf(eof_playback_aud_labels[0], sizeof(eof_playback_aud_labels[0]), "%s (Full Mix - Default)", eof_loaded_ogg_name[0] ? eof_loaded_ogg_name : "guitar.ogg");
	eof_playback_aud_count = 1;

	/* 1. guitar/ subfolder */
	snprintf(gdir, sizeof(gdir), "%s/guitar", sdir);
	eof_playback_scan_dir_oggs(gdir, "guitar/", 0, &cur_sel);

	/* 2. All other immediate subfolders (e.g. StemRoller output folder) */
	dp = opendir(sdir);
	if(dp) {
		while((ep = readdir(dp)) != NULL && eof_playback_aud_count < 24) {
			char sub[1200], pfx[128];
			if(ep->d_name[0] == '.' || strcasecmp(ep->d_name, "guitar") == 0) continue;
			snprintf(sub, sizeof(sub), "%s/%s", sdir, ep->d_name);
			if(stat(sub, &st) == 0 && S_ISDIR(st.st_mode)) {
				snprintf(pfx, sizeof(pfx), "%.24s/", ep->d_name);
				eof_playback_scan_dir_oggs(sub, pfx, 0, &cur_sel);
			}
		}
		closedir(dp);
	}

	/* 3. Song root folder */
	eof_playback_scan_dir_oggs(sdir, "", 1, &cur_sel);

	/* 4. Any stems listed in MultitrackPath(s) */
	eof_cdlc_meta_rw(NULL, 0);
	if(cdlc_tbufs[22][0]) {
		char mt_copy[512], *tok;
		snprintf(mt_copy, sizeof(mt_copy), "%s", cdlc_tbufs[22]);
		for(tok = strtok(mt_copy, ";"); tok && eof_playback_aud_count < 24; tok = strtok(NULL, ";")) {
			char full[1400], *p;
			while(*tok == ' ' || *tok == '\t') tok++;
			if(!tok[0]) continue;
			for(p = tok; *p; p++) if(*p == '\\') *p = '/';
			if(tok[0] == '/') snprintf(full, sizeof(full), "%s", tok);
			else snprintf(full, sizeof(full), "%s/%s", sdir, tok);
			const char *b = strrchr(full, '/');
			eof_playback_add_ogg_candidate(full, b ? b + 1 : tok, &cur_sel);
		}
	}

	{
		int max_tw = text_length(font, "Select Playback OGG Track (Stems / Full Mix)") + 40;
		int k, row_h = text_height(font) + 4;
		for(k = 0; k < eof_playback_aud_count; k++) {
			int tw = text_length(font, eof_playback_aud_labels[k]);
			if(tw > max_tw) max_tw = tw;
		}
		int win_w = max_tw + 52;
		if(win_w < 460) win_w = 460;
		if(eof_screen_width > 60 && win_w > eof_screen_width - 40) win_w = eof_screen_width - 40;
		int vis_rows = eof_playback_aud_count < 4 ? 4 : (eof_playback_aud_count > 16 ? 16 : eof_playback_aud_count);
		int list_h = vis_rows * row_h + 8;
		int win_h = list_h + 86;
		if(eof_screen_height > 60 && win_h > eof_screen_height - 40) {
			win_h = eof_screen_height - 40;
			list_h = win_h - 86;
		}
		memset(adlg, 0, sizeof(adlg));
		adlg[0] = (DIALOG){ eof_window_proc, 0, 0, win_w, win_h, 0, 0, 0, 0, 0, 0, "Select Playback OGG Track (Stems / Full Mix)", NULL, NULL };
		adlg[1] = (DIALOG){ d_agup_list_proc, 14, 36, win_w - 28, list_h, 0, 0, 0, D_EXIT, cur_sel, 0, (void *)eof_playback_aud_list_getter, NULL, NULL };
		adlg[2] = (DIALOG){ d_agup_button_proc, win_w / 2 - 110, win_h - 40, 100, 26, 0, 0, '\r', D_EXIT, 0, 0, "Select", NULL, NULL };
		adlg[3] = (DIALOG){ d_agup_button_proc, win_w / 2 + 10, win_h - 40, 100, 26, 0, 0, 27, D_EXIT, 0, 0, "Cancel", NULL, NULL };
		adlg[4] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	}

	centre_dialog(adlg);
	ret = eof_popup_dialog(adlg, 1);
	if((ret == 1 || ret == 2) && adlg[1].d1 >= 0 && adlg[1].d1 < eof_playback_aud_count) {
		int pick = adlg[1].d1;
		saved_pos = eof_music_pos.value;
		was_playing = !eof_music_paused;
		if(was_playing) eof_music_play(0);

		/* Preserve eof_loaded_ogg_name so project saves/exports always reference guitar.ogg */
		snprintf(saved_ogg_name, sizeof(saved_ogg_name), "%s", eof_loaded_ogg_name);
		if(eof_load_ogg(eof_playback_aud_paths[pick], 0)) {
			if(saved_ogg_name[0]) {
				snprintf(eof_loaded_ogg_name, sizeof(eof_loaded_ogg_name), "%s", saved_ogg_name);
			}
			if(pick == 0) eof_playback_aud_active_label[0] = 0;
			else snprintf(eof_playback_aud_active_label, sizeof(eof_playback_aud_active_label), "%s", eof_playback_aud_labels[pick]);
			eof_set_seek_position(saved_pos);
			if(was_playing) eof_music_play(1);
		} else {
			if(saved_ogg_name[0]) snprintf(eof_loaded_ogg_name, sizeof(eof_loaded_ogg_name), "%s", saved_ogg_name);
			allegro_message("Could not load audio track:\n%s", eof_playback_aud_paths[pick]);
		}
	}
	return D_REDRAW;
}

int eof_menu_cdlc_metadata(DIALOG *d) {
	(void)d; eof_cdlc_meta_rw(eof_cdlc_metadata_dialog, 0);
	eof_color_dialog(eof_cdlc_metadata_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_cdlc_metadata_dialog);
	if(eof_popup_dialog(eof_cdlc_metadata_dialog, 2) == 66) eof_cdlc_meta_rw(eof_cdlc_metadata_dialog, 1);
	eof_render(); broadcast_dialog_message(MSG_DRAW, 0); return D_O_K;
}
// [END Gemini4Hydrogen&catara | 2026-11-29 20:20 CET]
// [END Gemini4Hydrogen&catara | 2026-11-24 13:52 CET]

DIALOG eof_song_properties_dialog[] =
{
	/* (proc)              (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                    (dp2) (dp3) */
	{ eof_window_proc,  0,   0,   480, 370, 0,   0,   0,    0,      0,   0,   "Song Properties",      NULL, NULL },
	{ d_agup_text_proc,    12, 40, 150, 12,  0,   0,   0,    0,      0,   0,   "Song Title",           NULL, NULL },
	{ eof_edit_proc,        12, 56, 212, 20,  0,   0,   0,    0,      255, 0,   eof_etext,              NULL, NULL },
	{ d_agup_text_proc,    12, 88, 166, 12,  0,   0,   0,    0,      0,   0,   "Artist",               NULL, NULL },
	{ eof_edit_proc,        12, 104, 212, 20,  0,   0,   0,    0,      255, 0,   eof_etext2,             NULL, NULL },
	{ d_agup_text_proc,    12, 136, 178, 12,  0,   0,   0,    0,      0,   0,   "Charter",              NULL, NULL },
	{ eof_edit_proc,        12,  152, 184, 20,  0,   0,   0,    0,      255, 0,   eof_etext3,             NULL, NULL },
	{ d_agup_text_proc,    12, 184, 178, 12,  0,   0,   0,    0,      0,   0,   "Album",                NULL, NULL },
	{ eof_edit_proc,        12, 200, 212, 20,  0,   0,   0,    0,      255, 0,   eof_etext8,             NULL, NULL },
	{ d_agup_text_proc,    12, 232, 178, 12,  0,   0,   0,    0,      0,   0,   "Genre",                NULL, NULL },
	{ eof_edit_proc,        12,  248, 184, 20,  0,   0,   0,    0,      255, 0,   eof_etext9,             NULL, NULL },
	{ d_agup_text_proc,    12, 272, 178, 12,  0,   0,   0,    0,      0,   0,   "Track #",              NULL, NULL },
	{ eof_edit_proc,        12, 288, 120, 20,  0,   0,   0,    0,      30,  0,   eof_etext10,            NULL, NULL },
	{ d_agup_text_proc,    12, 310, 130, 12,  0,   0,   0,    0,      0,   0,   "Delay",                NULL, NULL },
	{ eof_verified_edit_proc,12, 326, 120, 20,  0,   0,   0,    0,      6,   0,   eof_etext4,     "0123456789", NULL },
	{ d_agup_text_proc,    74,  310, 48,  12,  0,   0,   0,    0,      0,   0,   "Year",                 NULL, NULL },
	{ eof_verified_edit_proc,74,326, 38,  20,  0,   0,   0,    0,      4,   0,   eof_etext5,     "0123456789", NULL },
	{ d_agup_text_proc,    194, 310, 60, 12,  0,   0,   0,    0,      0,   0,   "Diff.",                NULL, NULL },
	{ eof_verified_edit_proc,124,326,26,  20,  0,   0,   0,    0,      1,   0,   eof_etext7,        "0123456", NULL },
	{ d_agup_text_proc,    208, 40,  96,  12,  0,   0,   0,    0,      0,   0,   "Song Comment / Loading Text",         NULL, NULL },
	{ eof_edit_proc,            208, 56,  256, 20,  0,   0,   0,    0,      255, 0,   eof_etext6,             NULL, NULL },
	{ d_agup_text_proc,    208, 88,  96,  12,  0,   0,   0,    0,      0,   0,   "Song Comment / Loading Text Preview", NULL, NULL },
	{ d_agup_textbox_proc, 208, 104, 256,164,  0,   0,   0,    0,      0,   0,   eof_etext6,             NULL, NULL },
	{ d_agup_check_proc,   160, 271, 136, 16,  0,   0,   0,    0,      1,   0,   "Lyrics",               NULL, NULL },
	{ d_agup_check_proc,   160, 286, 136, 16,  0,   0,   0,    0,      1,   0,   "8th Note HO/PO",       NULL, NULL },
	{ d_agup_check_proc,   160, 301, 215, 16,  0,   0,   0,    0,      1,   0,   "Use fret hand pos of 1 (pro g)", NULL, NULL },
	{ d_agup_check_proc,   160, 316, 215, 16,  0,   0,   0,    0,      1,   0,   "Use fret hand pos of 1 (pro b)", NULL, NULL },
	{ d_agup_check_proc,   160, 331, 200, 16,  0,   0,   0,    0,      1,   0,   "Use accurate time signatures", NULL, NULL },
	{ d_agup_check_proc,   160, 346, 206, 16,  0,   0,   0,    0,      1,   0,   "FoFLC export w/o pitch shifts", NULL, NULL },
	{ d_agup_button_proc,  380, 315, 84,  24,  0,   0,   '\r', D_EXIT, 0,   0,   "OK",                   NULL, NULL },
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-24 15:42 CET] CDLC Meta button in Song Properties
	{ d_agup_push_proc,    380, 280, 84,  26,  0,   0,   0,      0,      0,   0,   "CDLC Meta...",         NULL, (void *)eof_menu_cdlc_metadata },
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] Paste buttons for Song Title, Artist & Album
	{ d_agup_push_proc,    156, 37,  40,  16,  0,   0,   0,      0,      0,   0,   "Paste",                eof_etext,  (void *)eof_props_paste_btn },
	{ d_agup_push_proc,    156, 85,  40,  16,  0,   0,   0,      0,      0,   0,   "Paste",                eof_etext2, (void *)eof_props_paste_btn },
	{ d_agup_push_proc,    156, 181, 40,  16,  0,   0,   0,      0,      0,   0,   "Paste",                eof_etext8, (void *)eof_props_paste_btn },
	// [END Gemini4Hydrogen&catara | 2026-11-25 22:32 CET]
	// [END Gemini4Hydrogen&catara | 2026-11-24 15:42 CET]
	{ NULL,                0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                   NULL, NULL }
};

void eof_prepare_song_menu(void)
{
	unsigned long i;
	long firstnote = -1;
	long lastnote = -1;
	int seekp = 0, seekph = 0, seekn = 0, seeknh = 0;
	unsigned long totalnotecount = 0;

	if(eof_song && eof_song_loaded)
	{	//If a chart is loaded
		char bmcount = 0;

		if(eof_rocksmith_focus)
		{	//If non Rocksmith related menu items are to be hidden
			eof_song_menu[11].flags = D_DISABLED | D_HIDDEN;	//Hide "Song>INI Settings"
			eof_song_menu[18].flags = D_DISABLED | D_HIDDEN;	//Hide "Song>Manage raw MIDI tracks"
			eof_song_menu[20].flags = D_DISABLED | D_HIDDEN;	//Hide line separator
			eof_song_menu[21].flags = D_DISABLED | D_HIDDEN;	//Hide "Song>Test song>"

			eof_song_menu[1].child = eof_rs_focus_track_selected_menu;	//Replace Song>Track> with just the vocal and pro guitar tracks
		}
		else
		{
			eof_song_menu[11].flags = 0;
			eof_song_menu[18].flags = 0;
			eof_song_menu[20].flags = 0;
			eof_song_menu[21].flags = 0;

			eof_song_menu[1].child = eof_track_selected_menu;	//Restore the complete Song>Track> menu
		}

		for(i = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
		{	//For each note in the active track
			unsigned char type;
			unsigned long pos;

			type = eof_get_note_type(eof_song, eof_selected_track, i);	//Simplify
			pos = eof_get_note_pos(eof_song, eof_selected_track, i);
			if(type == eof_note_type)
			{
				if(firstnote < 0)
				{
					firstnote = i;
				}
				lastnote = i;
			}
			if((type == eof_note_type) && (pos < ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
			{	//If the note is earlier than the seek position
				seekp = 1;
				if(eof_note_is_highlighted(eof_song, eof_selected_track, i))
				{	//If either the static or dynamic highlight flag of this note is set
					seekph = 1;
				}
			}
			if((type == eof_note_type) && (pos > ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
			{	//If the note is later than the seek position
				seekn = 1;
				if(eof_note_is_highlighted(eof_song, eof_selected_track, i))
				{	//If either the static or dynamic highlight flag of this note is set
					seeknh = 1;
				}
			}
		}

		/* track */
		for(i = 0; i < EOF_TRACKS_MAX; i++)
		{
			eof_track_selected_menu[i].flags = 0;	//Clear the check status for the tracks
		}
		eof_track_selected_menu[eof_selected_track-1].flags = D_SELECTED;	//Check the currently active track (EOF's track numbering begins at 1 instead of 0)

		//For the Rocksmith focus Song>Track> menu, replicate the checked/unchecked status for each track entry
		eof_rs_focus_track_selected_menu[0].flags = eof_track_selected_menu[5].flags;	//PART VOCALS
		eof_rs_focus_track_selected_menu[1].flags = eof_track_selected_menu[7].flags;	//PART REAL_BASS
		eof_rs_focus_track_selected_menu[2].flags = eof_track_selected_menu[8].flags;	//PART REAL_GUITAR
		eof_rs_focus_track_selected_menu[3].flags = eof_track_selected_menu[10].flags;	//PART REAL_BASS_22
		eof_rs_focus_track_selected_menu[4].flags = eof_track_selected_menu[11].flags;	//PART REAL_GUITAR_22
		eof_rs_focus_track_selected_menu[5].flags = eof_track_selected_menu[13].flags;	//PART REAL_GUITAR_BONUS
		eof_rs_focus_track_selected_menu[6].flags = eof_track_selected_menu[14].flags;	//PART REAL_BASS_33
		eof_rs_focus_track_selected_menu[7].flags = eof_track_selected_menu[15].flags;	//PART REAL_GUITAR_33
		eof_rs_focus_track_selected_menu[8].flags = eof_track_selected_menu[16].flags;	//PART REAL_BASS_44
		eof_rs_focus_track_selected_menu[9].flags = eof_track_selected_menu[17].flags;	//PART REAL_GUITAR_44
		eof_rs_focus_track_selected_menu[10].flags = eof_track_selected_menu[18].flags;	//PART REAL_BASS_55
		eof_rs_focus_track_selected_menu[11].flags = eof_track_selected_menu[19].flags;	//PART REAL_GUITAR_55

		/* seek start */
		if(eof_music_pos.value == eof_av_delay)
		{	//If the seek position is already at the start of the chart
			eof_song_seek_menu[2].flags = D_DISABLED;	//Seek start
			eof_song_seek_menu[17].flags = D_DISABLED;	//Previous beat
		}
		else
		{
			eof_song_seek_menu[2].flags = 0;
			eof_song_seek_menu[17].flags = 0;
		}

		eof_song_seek_menu[3].flags = (eof_music_pos.value >= eof_music_length - 1) ? D_DISABLED : 0;	//Update "Seek>End of audio" enable status, depending on whether the seek position is already at the end of the chart
		eof_song_seek_menu[18].flags = (EOF_SEEK_POS < eof_song->beat[eof_song->beats - 1]->pos) ? 0 : D_DISABLED;	//Update "Next beat" enable status, depending on whether the seek position is before the last beat marker

		/* Song>Catalog>Show */
		/* Song>Catalog>Edit name */
		/* Song>Catalog>Edit timing */
		/* seek catalog entry */
		if(eof_song->catalog->entries > 0)
		{	//If there are any fret catalog entries
			eof_catalog_menu[0].flags = eof_display_catalog ? D_SELECTED : 0;	//Update "Song>Catalog>Show" check status
			eof_catalog_menu[2].flags = 0;		//Enable "Edit name"
			eof_catalog_menu[3].flags = 0;		//Enable "Edit timing"
			eof_song_seek_menu[5].flags = 0;	//Enable Seek>Catalog entry
		}
		else
		{
			eof_display_catalog = 0;
			eof_catalog_menu[0].flags = D_DISABLED;		//Disable "Show catalog"
			eof_catalog_menu[2].flags = D_DISABLED;		//Disable "Edit name"
			eof_catalog_menu[3].flags = D_DISABLED;		//Disable "Edit timing"
			eof_song_seek_menu[5].flags = D_DISABLED;	//Disable Seek>Catalog entry
		}

		eof_catalog_menu[1].flags = eof_catalog_full_width ? D_SELECTED : 0;	//Update "Song>Catalog>Full width" check status
		eof_song_seek_menu[6].flags = (eof_music_pos.value == eof_music_rewind_pos) ? D_DISABLED : 0;	//Update Rewind enable status

		totalnotecount = eof_get_track_diff_size(eof_song, eof_selected_track, eof_note_type);	//Count the number of notes in the active track difficulty

		if(totalnotecount)
		{	//If there are any notes in the active track difficulty
			/* seek first note */
			if((firstnote >= 0) && (eof_get_note_pos(eof_song, eof_selected_track, firstnote) == EOF_SEEK_POS))
			{	//If the seek position is already at the first note
				eof_song_seek_note_menu[0].flags = D_DISABLED;	//Note>First note
			}
			else
			{
				eof_song_seek_note_menu[0].flags = 0;
			}

			/* seek last note */
			if((lastnote >= 0) && (eof_get_note_pos(eof_song, eof_selected_track, lastnote) == EOF_SEEK_POS))
			{
				eof_song_seek_note_menu[1].flags = D_DISABLED;	//Note>Last note
			}
			else
			{
				eof_song_seek_note_menu[1].flags = 0;
			}
		}
		else
		{
			eof_song_seek_note_menu[0].flags = D_DISABLED;
			eof_song_seek_note_menu[1].flags = D_DISABLED;
		}

		eof_song_seek_note_menu[2].flags = seekp ? 0 : D_DISABLED;	//Update Song>Seek>Note>Previous enable status
		eof_song_seek_note_menu[3].flags = seekn ? 0 : D_DISABLED;	//Update Song>Seek>Note>Next enable status
		eof_song_seek_note_menu[4].flags = seekph ? 0 : D_DISABLED;	//Update "Song>Seek>Note>Previous h.l" enable status
		eof_song_seek_note_menu[5].flags = seeknh ? 0 : D_DISABLED;	//Update "Song>Seek>Note>Next h.l" enable status
		eof_song_seek_menu[11].flags = (eof_music_pos.value <= eof_av_delay) ? D_DISABLED : 0;	//Update "Song>Seek>Previous screen" enable status
		eof_song_seek_menu[12].flags = (eof_music_pos.value >= eof_music_length - 1) ? D_DISABLED : 0;	//Update "Song>Seek>Next screen" enable status

		/* previous/next grid snap/anchor */
		if(eof_snap_mode == EOF_SNAP_OFF)
		{	//If grid snap is disabled
			eof_song_seek_menu[13].flags = D_DISABLED;	//Previous grid snap
			eof_song_seek_menu[14].flags = D_DISABLED;	//Next grid snap
		}
		else
		{
			eof_song_seek_menu[13].flags = 0;			//Previous grid snap
			eof_song_seek_menu[14].flags = 0;			//Next grid snap
		}

		/* seek bookmark # */
		for(i = 0; i < EOF_MAX_BOOKMARK_ENTRIES; i++)
		{
			if(eof_song->bookmark_pos[i] != 0)
			{
				eof_song_seek_bookmark_menu[i].flags = 0;
				bmcount++;
			}
			else
			{
				eof_song_seek_bookmark_menu[i].flags = D_DISABLED;
			}
		}

		/* seek bookmark */
		eof_song_seek_menu[0].flags = bmcount ? 0 : D_DISABLED;	//Update Song>Seek>Bookmark menu enable status

		/* Previous TS change */
		eof_song_seek_menu[21].flags = D_DISABLED;	//Previous TS change
		i = eof_get_beat(eof_song, EOF_SEEK_POS);
		while(eof_beat_num_valid(eof_song, i))
		{	//For each beat at or before the current seek position
			if(eof_get_ts(eof_song, NULL, NULL, i) == 1)
			{	//If this beat has a time signature change
				if(eof_song->beat[i]->pos < EOF_SEEK_POS)
				{	//If this beat is before the existing seek position
					eof_song_seek_menu[21].flags = 0;
					break;	//Break from the loop
				}
			}
			i--;	//Check previous beat
		}

		/* seek to start and end points */
		eof_song_seek_menu[8].flags = (eof_song->tags->start_point != ULONG_MAX) ? 0: D_DISABLED;
		eof_song_seek_menu[9].flags = (eof_song->tags->end_point != ULONG_MAX) ? 0: D_DISABLED;

		eof_song_seek_menu[22].flags = D_DISABLED;	//Next TS change
		i = eof_get_beat(eof_song, EOF_SEEK_POS);
		while(eof_beat_num_valid(eof_song, i))
		{	//For each beat at or before the current seek position
			if(eof_get_ts(eof_song, NULL, NULL, i) == 1)
			{	//If this beat has a time signature change
				if(eof_song->beat[i]->pos > EOF_SEEK_POS)
				{	//If this beat is after the existing seek position
					eof_song_seek_menu[22].flags = 0;
					break;	//Break from the loop
				}
			}
			i++;	//Check next beat
		}

		eof_song_menu[4].flags = eof_display_flats ? D_SELECTED : 0;	//Update "Song>Display semitones as flat" check status

		//Update Song>Catalog>Add enable status, depending on whether any notes are selected (explicitly or implicitly)
		if(eof_count_selected_and_unselected_notes(NULL))
		{	//If at least one note in the active track difficulty is explicitly selected
			eof_catalog_menu[6].flags = 0;
		}
		else if(eof_update_implied_note_selection())
		{	//If at least one note in the active track difficulty is implicitly selected
			eof_catalog_menu[6].flags = 0;
			(void) eof_menu_edit_deselect_all();	//Clear the note selection
		}
		else
		{	//No notes are selected
			eof_catalog_menu[6].flags = D_DISABLED;
		}

		/* copy */
		/* remove catalog entry */
		/* find previous */
		/* find next */
		if(eof_selected_catalog_entry < eof_song->catalog->entries)
		{	//If a valid catalog entry is selected
			eof_catalog_menu[4].flags = 0;
			eof_catalog_menu[7].flags = 0;
			eof_catalog_menu[12].flags = 0;
			eof_catalog_menu[13].flags = 0;
		}
		else
		{
			eof_catalog_menu[4].flags = D_DISABLED;
			eof_catalog_menu[7].flags = D_DISABLED;
			eof_catalog_menu[12].flags = D_DISABLED;
			eof_catalog_menu[13].flags = D_DISABLED;
		}

		/* previous/next catalog entry */
		if(eof_song->catalog->entries > 1)
		{
			eof_catalog_menu[9].flags = 0;
			eof_catalog_menu[10].flags = 0;
		}
		else
		{
			eof_catalog_menu[9].flags = D_DISABLED;
			eof_catalog_menu[10].flags = D_DISABLED;
		}

		/* catalog */
		if(!eof_song->catalog->entries && (eof_catalog_menu[6].flags == D_DISABLED))
		{	//If there are no catalog entries and no notes selected (in which case Song>Catalog>Add would have been disabled earlier)
			eof_song_menu[10].flags = D_DISABLED;	//Song>Catalog> submenu
		}
		else
		{
			eof_song_menu[10].flags = 0;
		}

		/* track */
		for(i = 0; i < EOF_TRACKS_MAX - 1 && eof_track_selected_menu[i].text; i++)
		{	//Access this array reflecting track numbering starting from 0 instead of 1
			if(eof_get_track_size_all(eof_song, i + 1))
			{	//If the track exists and is populated with normal notes or tech notes, draw the track populated indicator
				if(eof_track_has_highlighting(eof_song, i + 1))
				{	//If any of the track's notes are highlighted
					if(eof_track_selected_menu[i].text) eof_track_selected_menu[i].text[0] = '!';
				}
				else
				{
					if(eof_track_selected_menu[i].text) eof_track_selected_menu[i].text[0] = '*';
				}
			}
			else
			{	//Otherwise clear the indicator from the menu
				if(eof_track_selected_menu[i].text) eof_track_selected_menu[i].text[0] = ' ';
			}
		}

		eof_song_menu[8].flags = eof_song->tags->highlight_unsnapped_notes ? D_SELECTED : 0;	//Update "Song>Highlight non grid snapped notes" check status
		eof_song_menu[13].flags = eof_silence_loaded ? D_DISABLED : 0;	//Update "Song>Leading silence" enable status
		eof_song_menu[14].flags = eof_song->tags->click_drag_disabled ? D_SELECTED : 0;	//Update "Song>Disable click and drag" check status

		/* enable pro guitar and rocksmith submenus */
		if(eof_track_is_pro_guitar_track(eof_song, eof_selected_track))
		{	//If a pro guitar track is active
			eof_song_menu[15].flags = 0;			//Song>Pro Guitar> submenu
			eof_song_menu[16].flags = 0;			//Song>Rocksmith> submenu

			if(eof_enable_chord_cache && (eof_chord_lookup_count > 1))
			{	//If an un-named note is selected and it has at least two chord matches
				eof_song_proguitar_menu[1].flags = 0;	//Previous chord name
				eof_song_proguitar_menu[2].flags = 0;	//Next chord name
			}
			else
			{
				eof_song_proguitar_menu[1].flags = D_DISABLED;
				eof_song_proguitar_menu[2].flags = D_DISABLED;
			}

			eof_song_proguitar_menu[3].flags = eof_song->tags->highlight_arpeggios ? D_SELECTED : 0;	//Update "Song>Pro guitar>Highlight notes in arpeggios" check status
		}
		else
		{	//Otherwise disable and hide these menu items
			eof_song_menu[15].flags = D_DISABLED | D_HIDDEN;
			eof_song_menu[16].flags = D_DISABLED | D_HIDDEN;
		}

		eof_song_piano_roll_menu[0].flags = eof_display_second_piano_roll ? D_SELECTED : 0;	//Update "Song>Second piano roll>Display" check status
		eof_song_piano_roll_menu[2].flags = eof_sync_piano_rolls ? D_SELECTED : 0;			//Update "Song>Second piano roll>Sync with main piano roll" check status
		eof_song_rocksmith_menu[0].flags = eof_fingering_view ? D_SELECTED : 0;				//Update "Song>Rocksmith>Fingering view"
		eof_song_rocksmith_menu[1].flags = eof_flat_dd_view ? D_SELECTED : 0;				//Update "Song>Rocksmith>Flat DD view"
		eof_song_rocksmith_menu[5].flags = eof_song->tags->rs_chord_technique_export ? D_SELECTED : 0;		//Update "Song>Rocksmith>Export chord techniques" check status
		eof_song_rocksmith_menu[6].flags = eof_song->tags->rs_export_suppress_dd_warnings ? D_SELECTED : 0;	//Update "Song>Rocksmith>Suppress DD warnings" check status

		/* Second piano roll>Compare */
		if(!eof_display_second_piano_roll)
		{	//If the secondary piano roll isn't displayed
			eof_song_piano_roll_menu[3].flags = D_DISABLED;
			eof_song_piano_roll_menu[4].flags = D_DISABLED;
		}
		else if((eof_selected_track == eof_selected_track2) && (eof_note_type == eof_note_type2))
		{	//If both piano rolls are displaying the same track difficulty
			eof_song_piano_roll_menu[3].flags = D_DISABLED;
			eof_song_piano_roll_menu[4].flags = D_DISABLED;
		}
		else if(eof_song->track[eof_selected_track]->track_format != eof_song->track[eof_selected_track2]->track_format)
		{	//If each piano roll is displaying a different format of track
			eof_song_piano_roll_menu[3].flags = D_DISABLED;
			eof_song_piano_roll_menu[4].flags = D_DISABLED;
		}
		else
		{
			eof_song_piano_roll_menu[3].flags = 0;
			eof_song_piano_roll_menu[4].flags = 0;
		}

		if(eof_create_filtered_menu(eof_song_menu, eof_filtered_song_menu, EOF_SCRATCH_MENU_SIZE))
		{	//If the Song menu was recreated to filter out hidden items
			eof_main_menu[2].child = eof_filtered_song_menu;	//Use this in the main menu
		}
		else
		{	//Otherwise use the unabridged Song menu
			eof_main_menu[2].child = eof_song_menu;
		}
	}//If a chart is loaded
}

int eof_menu_song_seek_start(void)
{
	char wasplaying = 0;

	if(eof_music_catalog_playback)
		return 1;	//If the catalog is playing, return immediately

	if(!eof_music_paused)	//If the chart is already playing
	{
		eof_music_play(0);	//stop it
		wasplaying = 1;
	}
	if(eof_input_mode == EOF_INPUT_FEEDBACK)
	{	//If the feedback input method is in effect
		eof_set_seek_position(eof_song->beat[0]->pos + eof_av_delay);	//Seek to the first beat marker, because the Feedback seek controls aren't designed to work if the seek position is earlier than this
	}
	else
	{
		eof_set_seek_position(eof_av_delay);	//Seek to beginning of piano roll (adjusted for AV delay)
	}
	if(wasplaying)
	{	//If the playback was stopped to rewind the seek position
		eof_music_play(1);	//Resume playing using whatever playback rate was previously in use
	}

	return 1;
}

int eof_menu_song_seek_end(void)
{
	if(!eof_music_catalog_playback)
	{
		eof_set_seek_position(eof_music_length + eof_av_delay);
		if(!eof_music_paused)
		{	//If the chart was playing
			eof_music_play(0);	//Stop it here because ALOGG may not correctly detect the seek reached the end of the audio
		}
	}
	return 1;
}

int eof_menu_song_seek_chart_end(void)
{
	if(!eof_music_catalog_playback)
	{
		eof_set_seek_position(eof_chart_length + eof_av_delay);
		if(!eof_music_paused)
		{	//If the chart was playing
			eof_music_play(0);	//Stop it here because ALOGG may not correctly detect the seek reached the end of the audio
		}
	}
	return 1;
}

int eof_menu_song_seek_rewind(void)
{
	if(!eof_music_catalog_playback)
	{
		if(eof_music_rewind_pos < eof_av_delay)
		{	//If the rewind pos is not valid
			eof_music_rewind_pos = eof_av_delay;	//Set it to the beginning of the chart
		}

		eof_set_seek_position(eof_music_rewind_pos);
	}
	return 1;
}

int eof_menu_song_seek_first_note(void)
{
	unsigned long i;
	unsigned long first_pos = 0;
	char firstfound = 0;

	if(!eof_music_catalog_playback)
	{
		for(i = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
		{	//For each note in the active track
			if(eof_get_note_type(eof_song, eof_selected_track, i) == eof_note_type)
			{
				if(!firstfound || (eof_get_note_pos(eof_song, eof_selected_track, i) < first_pos))
				{
					first_pos = eof_get_note_pos(eof_song, eof_selected_track, i);
					firstfound = 1;
				}
			}
		}
		eof_set_seek_position(first_pos + eof_av_delay);
	}
	return 1;
}

int eof_menu_song_seek_last_note(void)
{
	unsigned long i;
	unsigned long last_pos = 0;
	char firstfound = 0;

	if(!eof_music_catalog_playback)
	{
		for(i = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
		{	//For each note in the active track
			if((eof_get_note_type(eof_song, eof_selected_track, i) == eof_note_type) && (eof_get_note_pos(eof_song, eof_selected_track, i) < eof_chart_length))
			{
				if(!firstfound || (eof_get_note_pos(eof_song, eof_selected_track, i) > last_pos))
				{
					last_pos = eof_get_note_pos(eof_song, eof_selected_track, i);
					firstfound = 1;
				}
			}
		}
		eof_set_seek_position(last_pos + eof_av_delay);
	}
	return 1;
}

int eof_menu_song_seek_previous_note(void)
{
	unsigned long i;

	for(i = eof_get_track_size(eof_song, eof_selected_track); i > 0; i--)
	{	//For each note in the active track, in reverse order
		if((eof_get_note_type(eof_song, eof_selected_track, i - 1) == eof_note_type) && (eof_get_note_pos(eof_song, eof_selected_track, i - 1) < ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
		{	//If this is the first note before the current seek position
			eof_set_seek_position(eof_get_note_pos(eof_song, eof_selected_track, i - 1) + eof_av_delay);
			break;
		}
	}
	return 1;
}

int eof_menu_song_seek_previous_highlighted_note(void)
{
	unsigned long i;

	for(i = eof_get_track_size(eof_song, eof_selected_track); i > 0; i--)
	{	//For each note in the active track
		if((eof_get_note_type(eof_song, eof_selected_track, i - 1) == eof_note_type) && (eof_get_note_pos(eof_song, eof_selected_track, i - 1) < ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
		{
			if(eof_note_is_highlighted(eof_song, eof_selected_track, i - 1))
			{	//If either the static or dynamic highlight flag of this note is set
				eof_set_seek_position(eof_get_note_pos(eof_song, eof_selected_track, i - 1) + eof_av_delay);
				break;
			}
		}
	}
	return 1;
}

int eof_menu_song_seek_next_note(void)
{
	unsigned long i;

	for(i = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
	{	//For each note in the active track
		if((eof_get_note_type(eof_song, eof_selected_track, i) == eof_note_type) && (eof_get_note_pos(eof_song, eof_selected_track, i) < eof_chart_length) && (eof_get_note_pos(eof_song, eof_selected_track, i) > ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
		{	//If this is the first note after the current seek position
			eof_set_seek_position(eof_get_note_pos(eof_song, eof_selected_track, i) + eof_av_delay);
			break;
		}
	}
	return 1;
}

int eof_menu_song_seek_next_highlighted_note(void)
{
	unsigned long i;

	for(i = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
	{	//For each note in the active track
		if((eof_get_note_type(eof_song, eof_selected_track, i) == eof_note_type) && (eof_get_note_pos(eof_song, eof_selected_track, i) < eof_chart_length) && (eof_get_note_pos(eof_song, eof_selected_track, i) > ((eof_music_pos.value >= eof_av_delay) ? EOF_SEEK_POS : 0)))
		{
			if(eof_note_is_highlighted(eof_song, eof_selected_track, i))
			{	//If either the static or dynamic highlight flag of this note is set
				eof_set_seek_position(eof_get_note_pos(eof_song, eof_selected_track, i) + eof_av_delay);
				break;
			}
		}
	}
	return 1;
}

int eof_menu_song_seek_previous_screen(void)
{
	if(!eof_music_catalog_playback)
	{
		if(eof_music_pos.value < SCREEN_W * eof_zoom)
		{	//Cannot seek left one full screen
			(void) eof_menu_song_seek_start();
		}
		else
		{
			eof_set_seek_position(eof_music_pos.value - SCREEN_W * eof_zoom);
		}
	}
	return 1;
}

int eof_menu_song_seek_next_screen(void)
{
	if(!eof_music_catalog_playback)
	{
		if(eof_music_pos.value + SCREEN_W * eof_zoom > eof_chart_length)
		{	//If the seek position is closer to the end of the chart than one more screen
			eof_set_seek_position(eof_chart_length + eof_av_delay);	//Seek to the end of the chart
		}
		else
		{
			eof_set_seek_position(eof_music_pos.value + SCREEN_W * eof_zoom);
		}
	}
	return 1;
}

DIALOG eof_song_seek_note_index_dialog[] =
{
	/* (proc)                          (x)  (y)  (w)  (h)  (fg) (bg)  (key)   (flags) (d1) (d2) (dp)       (dp2)             (dp3) */
	{ eof_window_proc,  0,   48,  314, 118, 2,   23,   0,      0,      0,   0,   "Seek to note index", NULL,             NULL },
	{ eof_verified_edit_proc, 12,  80,  254, 20,  2,   23,   0,      0,      15,  0,   eof_etext, "0123456789", NULL },
	{ d_agup_radio_proc,      16,  107, 100, 15,  2,   23,  0,      D_SELECTED,  0,   0,   "Within diff",          NULL, NULL },
	{ d_agup_radio_proc,      120,  107, 110, 15,  2,   23,  0,    0,          0,   0,   "Within track",        NULL, NULL },
	{ d_agup_button_proc,     67,  124, 84,  28,  2,   23,   '\r',   D_EXIT, 0,   0,   "OK",      NULL,             NULL },
	{ d_agup_button_proc,     163, 124, 78,  28,  2,   23,   0,      D_EXIT, 0,   0,   "Cancel",  NULL,             NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_song_seek_note_index(void)
{
	unsigned long i, index;
	long value;

	eof_color_dialog(eof_song_seek_note_index_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_song_seek_note_index_dialog);
	eof_etext[0] = '\0';	//Empty the input field

	if(eof_popup_dialog(eof_song_seek_note_index_dialog, 1) == 4)
	{	//User clicked OK
		value = atol(eof_etext);
		if(value < 0)
		{
			allegro_message("Must be a number >= 0");
			return 1;
		}

		if(eof_song_seek_note_index_dialog[3].flags == D_SELECTED)
		{	//User opted to seek to the note index in the track, without limiting it to the active difficulty
			if(value >= eof_get_track_size(eof_song, eof_selected_track))
			{
				allegro_message("There are only %lu notes in this track.  Enter a number smaller than this.", eof_get_track_size(eof_song, eof_selected_track));
				return 1;
			}
			eof_seek_and_render_position(eof_selected_track, eof_get_note_type(eof_song, eof_selected_track, value), eof_get_note_pos(eof_song, eof_selected_track, value));
			return 1;
		}
		else
		{	//Seek to the note index in the active track difficulty
			if(value >= eof_get_track_diff_size(eof_song, eof_selected_track, eof_note_type))
			{
				allegro_message("There are only %lu notes in this track difficulty.  Enter a number smaller than this.",  eof_get_track_diff_size(eof_song, eof_selected_track, eof_note_type));
				return 1;
			}
		}

		for(i = 0, index = 0; i < eof_get_track_size(eof_song, eof_selected_track); i++)
		{	//For each note in the active track
			if(eof_get_note_type(eof_song, eof_selected_track, i) == eof_note_type)
			{	//If the note is in the active track difficulty
				if(index == value)
				{	//If this is the target note
					eof_set_seek_position(eof_get_note_pos(eof_song, eof_selected_track, i) + eof_av_delay);
					return 1;
				}

				index++;	//Track how many notes in the active difficulty have been encountered
			}
		}
	}

	return 1;
}

void eof_song_seek_partial_screen(int direction)
{
	unsigned long amount = ((double)SCREEN_W * (double)eof_zoom);	//The seek amount for one full screen

	amount *= (double)eof_scroll_seek_percent / 100.0;	//Adjust the seek to be the user defined percentage of one screen
	amount *= labs(direction);	//Scale the seek by the number of ticks the scroll wheel was moved
	if(direction < 0)
	{	//Seek backward
		if(EOF_SEEK_POS < amount)
		{	//Cannot seek back by this amount
			(void) eof_menu_song_seek_start();
		}
		else
		{
			eof_set_seek_position(eof_music_pos.value - amount);
		}
	}
	else
	{	//Seek forward
		if(eof_music_pos.value + amount >= eof_chart_length)
		{	//Cannot seek forward by this amount
			eof_set_seek_position(eof_chart_length + eof_av_delay);	//Seek to the end of the chart
		}
		else
		{
			eof_set_seek_position(eof_music_pos.value + amount);
		}
	}
}

int eof_menu_song_seek_bookmark_help(int b)
{
	if(b >= EOF_MAX_BOOKMARK_ENTRIES)
		return 0;	//Invalid parameter

	if(!eof_music_catalog_playback && (eof_song->bookmark_pos[b] != 0))
	{
		eof_set_seek_position(eof_song->bookmark_pos[b] + eof_av_delay);
		return 1;
	}
	return 0;
}

int eof_menu_song_seek_bookmark_0(void)
{
	return eof_menu_song_seek_bookmark_help(0);
}

int eof_menu_song_seek_bookmark_1(void)
{
	return eof_menu_song_seek_bookmark_help(1);
}

int eof_menu_song_seek_bookmark_2(void)
{
	return eof_menu_song_seek_bookmark_help(2);
}

int eof_menu_song_seek_bookmark_3(void)
{
	return eof_menu_song_seek_bookmark_help(3);
}

int eof_menu_song_seek_bookmark_4(void)
{
	return eof_menu_song_seek_bookmark_help(4);
}

int eof_menu_song_seek_bookmark_5(void)
{
	return eof_menu_song_seek_bookmark_help(5);
}

int eof_menu_song_seek_bookmark_6(void)
{
	return eof_menu_song_seek_bookmark_help(6);
}

int eof_menu_song_seek_bookmark_7(void)
{
	return eof_menu_song_seek_bookmark_help(7);
}

int eof_menu_song_seek_bookmark_8(void)
{
	return eof_menu_song_seek_bookmark_help(8);
}

int eof_menu_song_seek_bookmark_9(void)
{
	return eof_menu_song_seek_bookmark_help(9);
}

int eof_menu_song_file_info(void)
{
	allegro_message("Song Folder:\n  %s\n\nEOF Filename:\n  %s\n\nRevision %lu", eof_song_path, eof_loaded_song_name, eof_song->tags->revision);
	return 1;
}

int eof_menu_song_ini_settings(void)
{
	eof_cursor_visible = 0;
	eof_render();

	if(!eof_song || !eof_song->tags)
		return 1;	//Error

	(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "INI Settings");
	eof_ini_dialog_array = eof_song->tags->ini_setting;	//The dialog will alter the project's INI settings list
	eof_ini_dialog_count = &eof_song->tags->ini_settings;

	eof_color_dialog(eof_ini_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_ini_dialog);
	if(eof_popup_dialog(eof_ini_dialog, 0) == 5)
	{	//User clicked Done
	}
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(NULL);
	return 1;
}

int eof_is_number(char * buffer)
{
	int i;

	if(!buffer)
		return 0;	//Invalid parameter

	for(i = 0; i < ustrlen(buffer); i++)
	{
		if((buffer[i] < '0') || (buffer[i] > '9'))
		{
			return 0;
		}
	}
	return 1;
}

// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 19:12]
#include <dirent.h>
#include <sys/stat.h>

static int cdlc_has_ext_ci(const char *name, const char *ext)
{
	size_t nlen, elen, i;
	if (!name || !ext) return 0;
	nlen = strlen(name);
	elen = strlen(ext);
	if (nlen < elen) return 0;
	for (i = 0; i < elen; i++) {
		char a = name[nlen - elen + i];
		char b = ext[i];
		if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
		if (a != b) return 0;
	}
	return 1;
}

static int cdlc_seen_filesize(const off_t *sizes, int count, off_t sz)
{
	int i;
	for (i = 0; i < count; i++) {
		if (sizes[i] == sz) return 1;
	}
	return 0;
}

static void cdlc_populate_default_tablinks(const char *song_path_or_dir, char *out_buf, size_t out_size)
{
	const char *exts[2] = { ".gp", ".gp5" };
	char dir_buf[1024];
	char *last_slash;
	struct stat st_in;
	int pass;

	if (!out_buf || out_size == 0) return;
	out_buf[0] = '\0';
	if (!song_path_or_dir || song_path_or_dir[0] == '\0') return;

	snprintf(dir_buf, sizeof(dir_buf), "%s", song_path_or_dir);
	if (stat(dir_buf, &st_in) != 0 || !S_ISDIR(st_in.st_mode)) {
		last_slash = strrchr(dir_buf, '/');
		if (!last_slash) last_slash = strrchr(dir_buf, '\\');
		if (last_slash) *last_slash = '\0';
	}

	for (pass = 0; pass < 2; pass++) {
		DIR *dir = opendir(dir_buf);
		struct dirent *ent;
		off_t *seen_sizes = NULL;
		int seen_count = 0, seen_cap = 0, found_any = 0;

		if (!dir) continue;
		while ((ent = readdir(dir)) != NULL) {
			char full_path[1024];
			struct stat st;
			if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
			if (!cdlc_has_ext_ci(ent->d_name, exts[pass])) continue;
			snprintf(full_path, sizeof(full_path), "%s/%s", dir_buf, ent->d_name);
			if (stat(full_path, &st) != 0 || !S_ISREG(st.st_mode)) continue;
			if (cdlc_seen_filesize(seen_sizes, seen_count, st.st_size)) continue;
			if (seen_count >= seen_cap) {
				int next_cap = seen_cap == 0 ? 16 : seen_cap * 2;
				off_t *tmp = (off_t *)realloc(seen_sizes, (size_t)next_cap * sizeof(off_t));
				if (!tmp) break;
				seen_sizes = tmp;
				seen_cap = next_cap;
			}
			seen_sizes[seen_count++] = st.st_size;
			if (out_buf[0] != '\0') {
				strncat(out_buf, ";", out_size - strlen(out_buf) - 1);
			}
			strncat(out_buf, ent->d_name, out_size - strlen(out_buf) - 1);
			found_any = 1;
		}
		free(seen_sizes);
		closedir(dir);
		if (found_any) break;
	}
}

static void cdlc_append_paste_semicolon(char *dst, size_t dst_size, const char *clip)
{
	if (!dst || dst_size == 0 || !clip || clip[0] == '\0') return;
	if (dst[0] != '\0') {
		size_t len = strlen(dst);
		if (len + 1 < dst_size && dst[len - 1] != ';') {
			strncat(dst, ";", dst_size - strlen(dst) - 1);
		}
	}
	strncat(dst, clip, dst_size - strlen(dst) - 1);
}
// [END Gemini4Hydrogen&catara | 2026-11-29 19:12]

// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 19:26]
#include <dirent.h>
#include <sys/stat.h>

static int cdlc_ci_ends_with(const char *name, const char *ext)
{
	size_t nlen, elen, i;
	if (!name || !ext) return 0;
	nlen = strlen(name);
	elen = strlen(ext);
	if (nlen < elen) return 0;
	for (i = 0; i < elen; i++) {
		char a = name[nlen - elen + i];
		char b = ext[i];
		if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
		if (b >= 'A' && b <= 'Z') b = (char)(b - 'A' + 'a');
		if (a != b) return 0;
	}
	return 1;
}

static int cdlc_size_already_seen(const off_t *sizes, int count, off_t sz)
{
	int i;
	for (i = 0; i < count; i++) {
		if (sizes[i] == sz) return 1;
	}
	return 0;
}

static void cdlc_scan_gp_dir_pass(const char *dir_path, const char *ext,
					char *out_buf, size_t out_size,
					off_t **seen_sizes, int *seen_count, int *seen_cap,
					int *found_any)
{
	DIR *d = opendir(dir_path);
	struct dirent *ent;
	if (!d) return;
	while ((ent = readdir(d)) != NULL) {
		char full_path[1200];
		struct stat st;
		if (strcmp(ent->d_name, ".") == 0 || strcmp(ent->d_name, "..") == 0) continue;
		snprintf(full_path, sizeof(full_path), "%s/%s", dir_path, ent->d_name);
		if (stat(full_path, &st) != 0) continue;
		if (S_ISDIR(st.st_mode)) {
			cdlc_scan_gp_dir_pass(full_path, ext, out_buf, out_size,
						seen_sizes, seen_count, seen_cap, found_any);
			continue;
		}
		if (!S_ISREG(st.st_mode)) continue;
		if (!cdlc_ci_ends_with(ent->d_name, ext)) continue;
		if (cdlc_size_already_seen(*seen_sizes, *seen_count, st.st_size)) continue;
		if (*seen_count >= *seen_cap) {
			int ncap = (*seen_cap == 0) ? 16 : (*seen_cap * 2);
			off_t *tmp = (off_t *)realloc(*seen_sizes, (size_t)ncap * sizeof(off_t));
			if (!tmp) break;
			*seen_sizes = tmp;
			*seen_cap = ncap;
		}
		(*seen_sizes)[(*seen_count)++] = st.st_size;
		if (out_buf[0] != '\0') {
			strncat(out_buf, ";", out_size - strlen(out_buf) - 1);
		}
		strncat(out_buf, ent->d_name, out_size - strlen(out_buf) - 1);
		*found_any = 1;
	}
	closedir(d);
}

static void cdlc_fill_gp_list(const char *project_path_or_dir, char *out_buf, size_t out_size)
{
	const char *exts[2] = { ".gp", ".gp5" };
	char dir_buf[1024];
	char *sep;
	struct stat st_in;
	int pass;

	if (!out_buf || out_size == 0) return;
	out_buf[0] = '\0';
	if (!project_path_or_dir || project_path_or_dir[0] == '\0') return;

	snprintf(dir_buf, sizeof(dir_buf), "%s", project_path_or_dir);
	if (stat(dir_buf, &st_in) != 0 || !S_ISDIR(st_in.st_mode)) {
		sep = strrchr(dir_buf, '/');
		if (!sep) sep = strrchr(dir_buf, '\\');
		if (sep) *sep = '\0';
	}

	for (pass = 0; pass < 2; pass++) {
		off_t *seen_sizes = NULL;
		int seen_count = 0, seen_cap = 0, found_any = 0;
		cdlc_scan_gp_dir_pass(dir_buf, exts[pass], out_buf, out_size,
					 &seen_sizes, &seen_count, &seen_cap, &found_any);
		free(seen_sizes);
		if (found_any) break;
	}
}

static void cdlc_append_field_paste(char *dst, size_t dst_size, const char *pasted)
{
	size_t len;
	if (!dst || dst_size == 0 || !pasted || pasted[0] == '\0') return;
	/* Trim trailing CR/LF from clipboard if present */
	len = strlen(pasted);
	char *tmp = (char *)malloc(len + 1);
	if (!tmp) return;
	memcpy(tmp, pasted, len + 1);
	while (len > 0 && (tmp[len - 1] == '\n' || tmp[len - 1] == '\r')) {
		tmp[--len] = '\0';
	}
	if (tmp[0] == '\0') {
		free(tmp);
		return;
	}
	if (dst[0] != '\0') {
		size_t dlen = strlen(dst);
		if (dlen + 1 < dst_size && dst[dlen - 1] != ';') {
			strncat(dst, ";", dst_size - strlen(dst) - 1);
		}
	}
	strncat(dst, tmp, dst_size - strlen(dst) - 1);
	free(tmp);
}
// [END Gemini4Hydrogen&catara | 2026-11-29 19:26]

int eof_menu_song_properties(void)
{
	int old_offset = 0;
	unsigned long i, invalid = 0;
	unsigned long difficulty, undo_made = 0;
	char newlyrics, neweighth_note_hopo, neweof_fret_hand_pos_1_pg, neweof_fret_hand_pos_1_pb, oldaccurate_ts, newaccurate_ts, newfoflc_export_without_pitch_shifts;

	if(!eof_song_loaded || !eof_song)
		return 1;	//Do not allow this function to run if a chart is not loaded

	old_offset = eof_song->tags->ogg[0].midi_offset;
	oldaccurate_ts = eof_song->tags->accurate_ts;
	eof_cursor_visible = 0;
	eof_music_paused = 1;
	eof_stop_midi();
	alogg_stop_ogg(eof_music_track);

	eof_render();
	eof_color_dialog(eof_song_properties_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_song_properties_dialog);
	(void) ustrzcpy(eof_etext, sizeof(eof_etext), eof_song->tags->title);
	(void) ustrzcpy(eof_etext2, sizeof(eof_etext2), eof_song->tags->artist);
	(void) ustrzcpy(eof_etext3,sizeof(eof_etext3),  eof_song->tags->frettist);
	(void) snprintf(eof_etext4, sizeof(eof_etext4) - 1, "%ld", eof_song->tags->ogg[0].midi_offset);
	(void) ustrzcpy(eof_etext5, sizeof(eof_etext5), eof_song->tags->year);
	(void) ustrzcpy(eof_etext6, sizeof(eof_etext6), eof_song->tags->loading_text);
	(void) ustrzcpy(eof_etext8, sizeof(eof_etext8), eof_song->tags->album);
	(void) ustrzcpy(eof_etext9, sizeof(eof_etext9), eof_song->tags->genre);
	(void) ustrzcpy(eof_etext10, sizeof(eof_etext10), eof_song->tags->tracknumber);
	eof_song_properties_dialog[23].flags = eof_song->tags->lyrics ? D_SELECTED : 0;
	eof_song_properties_dialog[24].flags = eof_song->tags->eighth_note_hopo ? D_SELECTED : 0;
	eof_song_properties_dialog[25].flags = eof_song->tags->eof_fret_hand_pos_1_pg ? D_SELECTED : 0;
	eof_song_properties_dialog[26].flags = eof_song->tags->eof_fret_hand_pos_1_pb ? D_SELECTED : 0;
	eof_song_properties_dialog[27].flags = eof_song->tags->accurate_ts ? D_SELECTED : 0;
	eof_song_properties_dialog[28].flags = eof_song->tags->foflc_export_without_pitch_shifts ? D_SELECTED : 0;
	if(eof_song->tags->difficulty != 0xFF)
	{	//If there is a band difficulty defined, populate the band difficulty field
		(void) snprintf(eof_etext7, sizeof(eof_etext7) - 1, "%lu", eof_song->tags->difficulty);
	}
	else
	{	//Othewise leave the field blank
		eof_etext7[0] = '\0';
	}
	if(eof_popup_dialog(eof_song_properties_dialog, 2) == 29)
	{	//User clicked OK
		newlyrics = (eof_song_properties_dialog[23].flags & D_SELECTED) ? 1 : 0;
		neweighth_note_hopo = (eof_song_properties_dialog[24].flags & D_SELECTED) ? 1 : 0;
		neweof_fret_hand_pos_1_pg = (eof_song_properties_dialog[25].flags & D_SELECTED) ? 1 : 0;
		neweof_fret_hand_pos_1_pb = (eof_song_properties_dialog[26].flags & D_SELECTED) ? 1 : 0;
		newaccurate_ts = (eof_song_properties_dialog[27].flags & D_SELECTED) ? 1 : 0;
		newfoflc_export_without_pitch_shifts = (eof_song_properties_dialog[28].flags & D_SELECTED) ? 1 : 0;
		if(ustricmp(eof_song->tags->title, eof_etext) || ustricmp(eof_song->tags->artist, eof_etext2) || ustricmp(eof_song->tags->frettist, eof_etext3) || ustricmp(eof_song->tags->year, eof_etext5) || ustricmp(eof_song->tags->loading_text, eof_etext6) || ustricmp(eof_song->tags->album, eof_etext8) || ustricmp(eof_song->tags->genre, eof_etext9) || ustricmp(eof_song->tags->tracknumber, eof_etext10))
		{	//If any of the text fields were changed
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
			undo_made = 1;
			if(ustricmp(eof_song->tags->title, eof_etext))
			{	//If the song title field was changed, delete the Rocksmith WAV file, since changing the title will cause a new WAV file to be written
				eof_delete_rocksmith_wav();
			}
		}
		else if(eof_is_number(eof_etext4) && (eof_song->tags->ogg[0].midi_offset != atol(eof_etext4)))
		{	//If the delay was changed
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
			undo_made = 1;
		}
		else if((eof_song->tags->lyrics != newlyrics) || (eof_song->tags->eighth_note_hopo != neweighth_note_hopo) || (eof_song->tags->eof_fret_hand_pos_1_pg != neweof_fret_hand_pos_1_pg) || (eof_song->tags->eof_fret_hand_pos_1_pb != neweof_fret_hand_pos_1_pb) || (eof_song->tags->accurate_ts != newaccurate_ts) || (eof_song->tags->foflc_export_without_pitch_shifts != newfoflc_export_without_pitch_shifts))
		{	//If any of the checkboxes were changed
			undo_made = 1;
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
		}
		if((ustrlen(eof_etext) > 255) || (ustrlen(eof_etext2) > 255) || (ustrlen(eof_etext3) > 255) || (ustrlen(eof_etext5) > 31) || (ustrlen(eof_etext6) > 511))
		{
			allegro_message("Text too large for allocated buffer!");
			return 1;
		}
		(void) ustrzcpy(eof_song->tags->title, sizeof(eof_song->tags->title), eof_etext);
		(void) ustrzcpy(eof_song->tags->artist, sizeof(eof_song->tags->artist), eof_etext2);
		(void) ustrzcpy(eof_song->tags->frettist, sizeof(eof_song->tags->frettist), eof_etext3);
		(void) ustrzcpy(eof_song->tags->year, sizeof(eof_song->tags->year), eof_etext5);
		(void) ustrzcpy(eof_song->tags->loading_text, sizeof(eof_song->tags->loading_text), eof_etext6);
		(void) ustrzcpy(eof_song->tags->album, sizeof(eof_song->tags->album), eof_etext8);
		(void) ustrzcpy(eof_song->tags->genre, sizeof(eof_song->tags->genre), eof_etext9);
		(void) ustrzcpy(eof_song->tags->tracknumber, sizeof(eof_song->tags->tracknumber), eof_etext10);
		eof_song->tags->lyrics = newlyrics;
		eof_song->tags->eighth_note_hopo = neweighth_note_hopo;
		eof_song->tags->eof_fret_hand_pos_1_pg = neweof_fret_hand_pos_1_pg;
		eof_song->tags->eof_fret_hand_pos_1_pb = neweof_fret_hand_pos_1_pb;
		eof_song->tags->accurate_ts = newaccurate_ts;
		eof_song->tags->foflc_export_without_pitch_shifts = newfoflc_export_without_pitch_shifts;
		(void) ustrzcpy(eof_last_frettist, sizeof(eof_last_frettist), eof_etext3);
		if(!eof_is_number(eof_etext4))
		{
			invalid = 1;
		}
		if(!invalid)
		{
			(void) eof_menu_edit_cut(0, 1);	//Save auto-adjust data for the entire chart
			eof_song->tags->ogg[0].midi_offset = atol(eof_etext4);
			if(eof_song->tags->ogg[0].midi_offset < 0)
			{
				invalid = 1;
			}
		}
		if(invalid)
		{
			allegro_message("Invalid MIDI offset.");
		}
		if(eof_song->beat[0]->pos != eof_song->tags->ogg[0].midi_offset)
		{	//If the first beat's position was moved at least 1ms
			for(i = 0; i < eof_song->beats; i++)
			{
				eof_song->beat[i]->fpos += (double)(eof_song->tags->ogg[0].midi_offset - old_offset);
				eof_song->beat[i]->pos = eof_song->beat[i]->fpos + 0.5;	//Round up
			}
		}
		if((eof_song->tags->ogg[0].midi_offset != old_offset) && (eof_get_chart_size(eof_song) > 0))
		{	//If the MIDI offset was changed and there is at least one note/lyric in the chart, prompt to adjust the notes/lyrics
			eof_clear_input();
			if(alert(NULL, "Adjust notes to new offset?", NULL, "&Yes", "&No", 'y', 'n') == 1)
			{
				(void) eof_adjust_notes(ULONG_MAX, eof_song->tags->ogg[0].midi_offset - old_offset);
				(void) eof_menu_edit_cut_paste(0, 1);	//Apply auto-adjust data for the entire chart
			}
			eof_clear_input();
		}
		if(eof_etext7[0] != '\0')
		{	//If the band difficulty field is populated
			difficulty = eof_etext7[0] - '0';	//Convert the ASCII character to its numerical value
		}
		else
		{
			difficulty = 0xFF;
		}
		if(!undo_made && (difficulty != eof_song->tags->difficulty))
		{	//If the band difficulty field was edited, make an undo state if one hasn't been made already
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
			undo_made = 1;
		}
		eof_song->tags->difficulty = difficulty;	//Save the value reflected by the band difficulty field
		if(eof_song->tags->accurate_ts != oldaccurate_ts)
		{	//If the time signature handling was changed
			if(eof_song->beats >= 3)
			{	//Only check this if there are more than 2 beats
				unsigned num = 4, den = 4;
				for(i = 0; i < eof_song->beats - 1; i++)
				{	//For each beat in the chart
					(void) eof_get_ts(eof_song, &num, &den, i);	//Lookup any time signature defined at the beat
					if(den != 4)
					{	//If a denominator other than 4 is in effect
						break;
					}
				}
				if(i < eof_song->beats - 1)
				{	//If this condition is met, one of the time signatures used a TS with a denominator other than 4
					eof_clear_input();
					if(alert(NULL, "Alter tempos to keep beat positions intact?", NULL, "Yes", "No", 'y', 'n') == 1)
					{	//If the user opted to keep them intact
						eof_change_accurate_ts(eof_song, newaccurate_ts);
					}
				}
			}
		}
		eof_truncate_chart(eof_song);
		eof_fixup_notes(eof_song);
		eof_window_title_dirty = 1;
	}//User clicked OK
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(NULL);
	return 1;
}

int eof_menu_song_test(char application)
{
	char *songs_path = NULL;
	char *executablepath = NULL;
	char *executablename = NULL;
	char *fofdisplayname = "FoF";
	char *psdisplayname = "Phase Shift";
	char *appdisplayname = NULL;
	char syscommand[1024] = {0};
	char temppath[1024] = {0};
	char temppath2[1024] = {0};
	int difficulty = 0;
	int part = 0;

	eof_log("eof_menu_song_test() entered", 1);

	if(!eof_song_loaded || !eof_song)
		return 1;	//Do not allow this function to run if a chart is not loaded

	if(application == 1)
	{	//If the user wants to test the chart in FoF
		/* check difficulty before allowing test */
		difficulty = eof_figure_difficulty();
		if(difficulty < 0)
		{
			(void) alert("Error", NULL, "No Notes!", "OK", NULL, 0, KEY_ENTER);
			eof_clear_input();
			return 1;
		}

		/* which part are we going to play */
		part = eof_figure_part();
		if(part < 0)
		{
			(void) alert("Error", NULL, "No Notes!", "OK", NULL, 0, KEY_ENTER);
			eof_clear_input();
			return 1;
		}

		appdisplayname = fofdisplayname;
		songs_path = eof_fof_songs_path;
		executablepath = eof_fof_executable_path;
		executablename = eof_fof_executable_name;
	}
	else
	{	//The user wants to test the chart in Phase Shift
		appdisplayname = psdisplayname;
		songs_path = eof_ps_songs_path;
		executablepath = eof_ps_executable_path;
		executablename = eof_ps_executable_name;
	}

	/* switch to songs folder */
	if(eof_chdir(songs_path))
	{
		allegro_message("Song could not be tested!\nMake sure you set the %s song folder correctly (\"Link To %s\")!", appdisplayname, appdisplayname);
		return 1;
	}

	/* create temporary song folder in library */
	(void) eof_mkdir("EOFTemp");

	/* save temporary song */
	(void) ustrzcpy(temppath, sizeof(temppath), songs_path);
	(void) ustrzcat(temppath, sizeof(temppath), "EOFTemp\\");
	(void) append_filename(temppath2, temppath, "notes.eof", sizeof(temppath2));
	eof_sort_notes(eof_song);
	eof_fixup_notes(eof_song);
	if(!eof_save_song(eof_song, temppath2))
	{
		allegro_message("Song could not be tested!\nMake sure you set the %s song folder correctly (\"Link To %s\")!", appdisplayname, appdisplayname);
		get_executable_name(temppath, sizeof(temppath));
		(void) replace_filename(temppath, temppath, "", sizeof(temppath));
		(void) eof_chdir(temppath);
		eof_show_mouse(NULL);
		eof_cursor_visible = 1;
		eof_pen_visible = 1;
		return 1;
	}
	(void) append_filename(temppath2, temppath, "notes.mid", sizeof(temppath2));
	(void) eof_export_midi(eof_song, temppath2, 0, 1, 1, 0);	//Export the temporary MIDI, make pitchless/phraseless lyric corrections automatically
	(void) append_filename(temppath2, temppath, "song.ini", sizeof(temppath2));
	(void) eof_save_ini(eof_song, temppath2, 1);
	(void) snprintf(syscommand, sizeof(syscommand) - 1, "%sguitar.ogg", eof_song_path);
	(void) snprintf(temppath2, sizeof(temppath2) - 1, "%sEOFTemp\\guitar.ogg", songs_path);
	(void) eof_copy_file(syscommand, temppath2);

	/* switch to the applicable rhythm game's program folder */
	(void) replace_filename(temppath, executablepath, "", sizeof(temppath));
	if(eof_chdir(temppath))
	{
		allegro_message("Song could not be tested!\nMake sure you set the %s song folder correctly (\"Link To %s\")!", appdisplayname, appdisplayname);
		return 1;
	}

	/* execute appropriate application to launch chart */
	if(application == 1)
	{	//If the user wants to test the chart in FoF
		(void) ustrzcpy(syscommand, sizeof(syscommand), executablename);
		(void) ustrzcat(syscommand, sizeof(syscommand), " -p \"EOFTemp\" -D ");
		(void) uszprintf(temppath, (int) sizeof(temppath) - 1, "%d", difficulty);
		(void) ustrzcat(syscommand, sizeof(syscommand), temppath);
		(void) ustrzcat(syscommand, sizeof(syscommand), " -P ");
		(void) uszprintf(temppath, (int) sizeof(temppath) - 1, "%d", part);
		(void) ustrzcat(syscommand, sizeof(syscommand), temppath);
		(void) eof_system(syscommand);
	}
	else
	{	//The user wants to test the chart in Phase Shift
		FILE *phaseshiftfp = fopen("launch_ps.bat", "wt");	//Write a batch file to launch Phase Shift

		if(phaseshiftfp)
		{
			(void) fprintf(phaseshiftfp, "cd %s\n", temppath);
			(void) replace_filename(temppath, temppath2, "", sizeof(temppath));	//Get the path to the temporary chart's folder
			if(temppath[strlen(temppath)-1] == '\\')
			{	//Remove the trailing backslash because Phase Shift doesn't handle it correctly
				temppath[strlen(temppath)-1] = '\0';
			}
			(void) snprintf(syscommand, sizeof(syscommand) - 1, "\"%s\" \"%s\" /p", executablepath, temppath);
			(void) fprintf(phaseshiftfp, "%s", syscommand);
			(void) fclose(phaseshiftfp);
			(void) eof_system("launch_ps.bat");
			(void) delete_file("launch_ps.bat");
		}
	}

	/* switch to songs folder */
	if(eof_chdir(songs_path))
	{
		allegro_message("Cleanup failed!");
		return 1;
	}

	/* delete temporary song folder */
	(void) delete_file("EOFTemp\\guitar.ogg");
	(void) delete_file("EOFTemp\\notes.mid");
	(void) delete_file("EOFTemp\\song.ini");
	(void) delete_file("EOFTemp\\notes.eof");
	(void) eof_system("rd /s /q EOFTemp");

	/* switch back to EOF folder */
	get_executable_name(temppath, sizeof(temppath));
	(void) replace_filename(temppath, temppath, "", sizeof(temppath));
	(void) eof_chdir(temppath);

	return 1;
}

int eof_menu_song_test_fof(void)
{
	return eof_menu_song_test(1);	//Launch the chart in FoF
}

int eof_menu_song_test_ps(void)
{
	return eof_menu_song_test(2);	//Launch the chart in Phase Shift
}

int eof_menu_track_selected_1(void)
{
	return eof_menu_track_selected_track_number(1, 1);
}

int eof_menu_track_selected_2(void)
{
	return eof_menu_track_selected_track_number(2, 1);
}

int eof_menu_track_selected_3(void)
{
	return eof_menu_track_selected_track_number(3, 1);
}

int eof_menu_track_selected_4(void)
{
	return eof_menu_track_selected_track_number(4, 1);
}

int eof_menu_track_selected_5(void)
{
	return eof_menu_track_selected_track_number(5, 1);
}

int eof_menu_track_selected_6(void)
{
	return eof_menu_track_selected_track_number(6, 1);
}

int eof_menu_track_selected_7(void)
{
	return eof_menu_track_selected_track_number(7, 1);
}

int eof_menu_track_selected_8(void)
{
	return eof_menu_track_selected_track_number(8, 1);
}

int eof_menu_track_selected_9(void)
{
	return eof_menu_track_selected_track_number(9, 1);
}

int eof_menu_track_selected_10(void)
{
	return eof_menu_track_selected_track_number(10, 1);
}

int eof_menu_track_selected_11(void)
{
	return eof_menu_track_selected_track_number(11, 1);
}

int eof_menu_track_selected_12(void)
{
	return eof_menu_track_selected_track_number(12, 1);
}

int eof_menu_track_selected_13(void)
{
	return eof_menu_track_selected_track_number(13, 1);
}

int eof_menu_track_selected_14(void)
{
	return eof_menu_track_selected_track_number(14, 1);
}
int eof_menu_track_selected_15(void) { return eof_menu_track_selected_track_number(15, 1); }
int eof_menu_track_selected_16(void) { return eof_menu_track_selected_track_number(16, 1); }
int eof_menu_track_selected_17(void) { return eof_menu_track_selected_track_number(17, 1); }
int eof_menu_track_selected_18(void) { return eof_menu_track_selected_track_number(18, 1); }
int eof_menu_track_selected_19(void) { return eof_menu_track_selected_track_number(19, 1); }
int eof_menu_track_selected_20(void) { return eof_menu_track_selected_track_number(20, 1); }

int eof_menu_track_selected_track_number(unsigned long tracknum, int updatetitle)
{
	unsigned long i;
	unsigned char maxdiff = 4;	//By default, each track supports 5 difficulties

	eof_log("\tChanging active track", 3);
	eof_log("eof_menu_track_selected_track_number() entered", 3);

	if(!eof_song)
		return 0;	//Error

	if((tracknum > 0) && (tracknum < eof_song->tracks))
	{	//If the specified track number is valid
		for(i = 0; i < EOF_TRACKS_MAX; i++)
		{
			eof_track_selected_menu[i].flags = 0;
		}

		if(eof_track_is_vocal_track(eof_song, tracknum))
		{
			eof_vocals_selected = 1;
			eof_note_type = eof_note_type_v;	//Retrieve the difficulty number last in effect when the vocal track was last active
			maxdiff = EOF_NOTE_HARM3;
		}
		else
		{
			eof_vocals_selected = 0;
			eof_note_type = eof_note_type_i;	//Retrieve the difficulty number last in effect when an instrument track was last active
			if(eof_song->track[tracknum]->flags & EOF_TRACK_FLAG_UNLIMITED_DIFFS)
			{	//If the track being changed to has its difficulty limit removed
				maxdiff = eof_song->track[tracknum]->numdiffs - 1;
			}
		}

		//Ensure the active difficulty is valid for the selected track
		if(eof_note_type > maxdiff)
		{
			eof_note_type = maxdiff;
		}

		//Track numbering begins at one instead of zero
		eof_track_selected_menu[tracknum-1].flags = D_SELECTED;
		eof_selected_track = tracknum;
		(void) eof_detect_difficulties(eof_song, eof_selected_track);
		if(updatetitle)
		{	//If the program window title is to be updated
			eof_window_title_dirty = 1;
		}
		eof_scale_fretboard(0);			//Recalculate the 2D screen positioning based on the current track
		eof_set_3D_lane_positions(0);
		eof_set_2D_lane_positions(0);
		if(updatetitle)
		{	//If the program window title was updated, the active track was changed instead of just changed in the background (ie. for secondary piano roll rendering)
			eof_determine_phrase_status(eof_song, eof_selected_track);
		}
		eof_chord_lookup_note = 0;	//Reset the cached chord lookup count
		eof_beat_stats_cached = 0;	//Have the beat statistics rebuilt
	}
	eof_set_color_set();

	return 1;
}

char * eof_ini_list(int index, int * size)
{
	short i;
	int ecount = 0;
	char * etextpointer[EOF_MAX_INI_SETTINGS] = {NULL};

	if(!eof_ini_dialog_count || !eof_ini_dialog_array)
		return NULL;	//Target setting array not set

	if(*eof_ini_dialog_count >= EOF_MAX_INI_SETTINGS)	//If the maximum number of settings has been met or exceeded
		eof_ini_dialog[2].flags = D_DISABLED;	//Disable the "Add" Song INI dialog button
	else
		eof_ini_dialog[2].flags = 0;	//Enable the "Add" Song INI dialog button

	for(i = 0; i < *eof_ini_dialog_count; i++)
	{
		if(ecount < EOF_MAX_INI_SETTINGS)
		{
			etextpointer[ecount] = eof_ini_dialog_array[i];
			ecount++;
		}
	}
	switch(index)
	{
		case -1:
		{
			if(size)
				*size = ecount;
			if(ecount > 0)
			{	//If there are settings in the list
				eof_ini_dialog[3].flags = 0;
				eof_ini_dialog[4].flags = 0;
			}
			else
			{
				eof_ini_dialog[3].flags = D_DISABLED;	//Disable the "Edit" Song INI dialog button
				eof_ini_dialog[4].flags = D_DISABLED;	//Disable the "Delete" Song INI dialog button
			}
			break;
		}
		default:
		{
			return etextpointer[index];
		}
	}
	return NULL;
}

int eof_menu_catalog_show(void)
{
	if(eof_song->catalog->entries > 0)
	{
		if(eof_display_catalog)
		{
			eof_display_catalog = 0;
		}
		else
		{
			eof_display_catalog = 1;
			if(!eof_music_catalog_playback)
			{
				eof_music_catalog_pos = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay;
			}
		}
	}
	else
	{
		eof_display_catalog = 0;
	}
	return 1;
}

int eof_menu_catalog_add(void)
{
	int retval = eof_menu_section_mark(EOF_FRET_CATALOG_SECTION);
	eof_music_catalog_pos = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay;	//If the first catalog entry was just created, initialize the catalog position
	return retval;
}

int eof_menu_catalog_delete(void)
{
	unsigned long i;

	if(eof_song->catalog->entries == 0)
		return 1;	//If there are no catalog entries, return immediately

	eof_prepare_undo(EOF_UNDO_TYPE_NONE);
	for(i = eof_selected_catalog_entry; i < eof_song->catalog->entries - 1; i++)
	{
		memcpy(&eof_song->catalog->entry[i], &eof_song->catalog->entry[i + 1], sizeof(EOF_PHRASE_SECTION));
	}
	eof_song->catalog->entries--;
	if((eof_selected_catalog_entry >= eof_song->catalog->entries) && (eof_selected_catalog_entry > 0))
	{
		eof_selected_catalog_entry--;
	}
	eof_music_catalog_pos = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay;
	if(eof_song->catalog->entries == 0)
	{
		eof_display_catalog = 0;
	}

	return 1;
}

DIALOG eof_menu_catalog_reorder_dialog[] =
{
	/* (proc)                          (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)           (dp2) (dp3) */
	{ eof_window_proc,  0,   48,  314, 106, 2,   23,   0,      0,      0,   0,   eof_etext,   NULL, NULL },
	{ d_agup_text_proc,        12,  84,  64,  8,    2,   23,   0,      0,      0,   0,   "#:",         NULL, NULL },
	{ eof_verified_edit_proc,  48,  80, 254, 20,  2,   23,   0,      0,      3,   0,   eof_etext2,  "0123456789", NULL },
	{ d_agup_button_proc,    67,  112, 84,  28,  2,   23,   '\r',   D_EXIT, 0,   0,   "OK",       NULL, NULL },
	{ d_agup_button_proc,  163, 112, 78,  28,  2,   23,   0,      D_EXIT, 0,   0,   "Cancel",  NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_catalog_reorder(void)
{
	EOF_PHRASE_SECTION temp;
	unsigned long firstvalid = 1, lastvalid ,newindex;

	if(eof_song->catalog->entries < 2)
		return 1;	//If there are not at least two catalog entries, return immediately

	if(eof_selected_catalog_entry == 0)
		firstvalid = 2;	//The first catalog entry can only be reordered to a later index

	if(eof_selected_catalog_entry + 1 == eof_song->catalog->entries)
		lastvalid = eof_song->catalog->entries - 1;	//The last catalog entry can only be reordered to an earlier index
	else
		lastvalid = eof_song->catalog->entries;

	(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "Reorder catalog entry from %lu to [%lu,%lu]", eof_selected_catalog_entry + 1, firstvalid, lastvalid);

	eof_cursor_visible = 0;
	eof_render();
	eof_color_dialog(eof_catalog_entry_name_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_catalog_entry_name_dialog);
	eof_etext2[0] = '\0';		//Empty this string
	if(eof_popup_dialog(eof_menu_catalog_reorder_dialog, 2) == 3)
	{	//User hit OK
		newindex = atol(eof_etext2);
		if((newindex >= firstvalid) && (newindex !=(eof_selected_catalog_entry + 1)) && (newindex < eof_song->catalog->entries + 1))
		{	//If a valid index was given and it isn't the same as the catalog entry's current order number
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
			newindex--;	//Change to 0 numbering
			while(eof_selected_catalog_entry != newindex)
			{	//Until the active catalog entry has been sorted to the target index
				if(eof_selected_catalog_entry > newindex)
				{	//Swap it with the previous entry
					temp = eof_song->catalog->entry[eof_selected_catalog_entry - 1];	//Back up the previous entry
					eof_song->catalog->entry[eof_selected_catalog_entry - 1] = eof_song->catalog->entry[eof_selected_catalog_entry];	//Overwrite it with the active catalog entry
					eof_song->catalog->entry[eof_selected_catalog_entry] = temp;		//Write the former previous entry in the active entry's old place
					eof_selected_catalog_entry--;		//Update active catalog entry's index
					if(!eof_selected_catalog_entry)
						break;	//If it is now the first catalog entry, it cannot possibly sort earlier
				}
				else
				{	//Swap it with the next entry
					temp = eof_song->catalog->entry[eof_selected_catalog_entry + 1];	//Back up the next entry
					eof_song->catalog->entry[eof_selected_catalog_entry + 1] = eof_song->catalog->entry[eof_selected_catalog_entry];	//Overwrite it with the active catalog entry
					eof_song->catalog->entry[eof_selected_catalog_entry] = temp;		//Write the former previous entry in the active entry's old place
					eof_selected_catalog_entry++;	//Update active catalog entry's index
					if(eof_selected_catalog_entry + 1 >= eof_song->catalog->entries)
						break;	//If it is now the last catalog entry, it cannot possibly sort later
				}
			}
		}
	}
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(screen);
	return D_O_K;
}

int eof_menu_catalog_previous(void)
{
	if((eof_song->catalog->entries > 0) && !eof_music_catalog_playback)
	{
		if(eof_selected_catalog_entry == 0)
		{	//Wrap around
			eof_selected_catalog_entry = eof_song->catalog->entries - 1;
		}
		else
		{
			eof_selected_catalog_entry--;
		}
		eof_music_catalog_pos = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay;
	}
	return 1;
}

int eof_menu_catalog_next(void)
{
	if((eof_song->catalog->entries > 0) && !eof_music_catalog_playback)
	{
		eof_selected_catalog_entry++;
		if(eof_selected_catalog_entry >= eof_song->catalog->entries)
		{
			eof_selected_catalog_entry = 0;
		}
		eof_music_catalog_pos = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay;
	}
	return 1;
}

int eof_ini_dialog_add(DIALOG * d)
{
	int i, overwritten = 0;
	unsigned long index;
	char tag[EOF_INI_LENGTH], value[EOF_INI_LENGTH];

	if(!d)
	{	//Satisfy Splint by checking value of d
		return D_O_K;
	}
	if(!eof_ini_dialog_array || !eof_ini_dialog_count)
		return D_O_K;	//Target setting array not set
	if(*eof_ini_dialog_count >= EOF_MAX_INI_SETTINGS)	//If the maximum number of INI settings is already defined
		return D_O_K;	//Return without adding anything

	eof_cursor_visible = 0;
	eof_render();
	eof_color_dialog(eof_ini_add_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_ini_add_dialog);
	(void) ustrzcpy(eof_etext, sizeof(eof_etext), "");
	if(!eof_song || (eof_ini_dialog_array != eof_song->tags->ini_setting))
		(void) ustrncpy(eof_ini_add_dialog_string, "Add default INI setting", EOF_INI_ADD_DIALOG_STRING_LENGTH);
	else
		(void) ustrncpy(eof_ini_add_dialog_string, "Add INI setting", EOF_INI_ADD_DIALOG_STRING_LENGTH);

	if(eof_popup_dialog(eof_ini_add_dialog, 2) == 3)
	{	//User clicked OK
		if((ustrlen(eof_etext) > 0) && eof_check_string(eof_etext))
		{
			if(eof_song && (eof_ini_dialog_array == eof_song->tags->ini_setting))
			{	//If it is the active project's INI settings that are being altered
				eof_prepare_undo(EOF_UNDO_TYPE_NONE);

				if(!eof_parse_config_entry_name(tag, sizeof(tag), value, sizeof(value), eof_etext))
				{	//If there was no error identifying the tag name and value
					if(eof_find_ini_setting_tag(eof_song, &index, tag))
					{	//If an instance of this INI tag already exists
						(void) ustrncpy(eof_song->tags->ini_setting[index], eof_etext, EOF_INI_LENGTH - 1);		//Overwrite the existing INI tag
						overwritten = 1;	//Track that this occurred
					}
				}

				if(!overwritten)
				{	//If an existing INI tag was not just edited, add a new tag
					(void) ustrncpy(eof_ini_dialog_array[*eof_ini_dialog_count], eof_etext, EOF_INI_LENGTH - 1);
					(*eof_ini_dialog_count)++;
				}
			}
			else
			{
				(void) eof_default_ini_add(eof_etext, 0);	//Use the validation logic to add a default INI setting
			}
		}
	}

	eof_render();	//Allow notes panels to redraw so INI related macros like %IF_IR_COMMENTS_DEFINED% can take visible effect right away
	(void) dialog_message(eof_ini_dialog, MSG_DRAW, 0, &i);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(screen);
	return D_O_K;
}

int eof_ini_dialog_edit(DIALOG * d)
{
	int i;

	if(!d)
	{	//Satisfy Splint by checking value of d
		return D_O_K;
	}
	if(!eof_ini_dialog_count)
		return D_O_K;	//Target setting array not set

	if((*eof_ini_dialog_count > 0) && (eof_ini_dialog[1].d1 < *eof_ini_dialog_count))
	{	//If an INI entry is selected in the list
		(void) ustrncpy(eof_etext, eof_ini_dialog_array[eof_ini_dialog[1].d1], EOF_INI_LENGTH - 1);	//Populate the dialog with the existing entry
		if(!eof_song || (eof_ini_dialog_array != eof_song->tags->ini_setting))
			(void) ustrncpy(eof_ini_add_dialog_string, "Edit default INI setting", EOF_INI_ADD_DIALOG_STRING_LENGTH);
		else
			(void) ustrncpy(eof_ini_add_dialog_string, "Edit INI setting", EOF_INI_ADD_DIALOG_STRING_LENGTH);

		eof_color_dialog(eof_ini_add_dialog, gui_fg_color, gui_bg_color);
		eof_conditionally_center_dialog(eof_ini_add_dialog);
		eof_render();
		if(eof_popup_dialog(eof_ini_add_dialog, 2) == 3)
		{	//If the user clicked OK
			if((ustrlen(eof_etext) > 0) && eof_check_string(eof_etext))
			{	//If something other than whitespace was entered
				if(ustrncmp(eof_etext, eof_ini_dialog_array[eof_ini_dialog[1].d1], EOF_INI_LENGTH - 1))
				{	//If the entry's text was changed
					if(eof_song && (eof_ini_dialog_array == eof_song->tags->ini_setting))
					{	//If it is the active project's INI settings that are being altered
						eof_prepare_undo(EOF_UNDO_TYPE_NONE);
					}
					(void) ustrncpy(eof_ini_dialog_array[eof_ini_dialog[1].d1], eof_etext, EOF_INI_LENGTH - 1);
				}
			}
		}
	}
	eof_render();	//Allow notes panels to redraw so INI related macros like %IF_IR_COMMENTS_DEFINED% can take visible effect right away
	(void) dialog_message(eof_ini_dialog, MSG_DRAW, 0, &i);
	return D_O_K;
}

void eof_ini_dialog_delete_helper(unsigned long index)
{
	unsigned short i;

	if(!eof_ini_dialog_array || !eof_ini_dialog_count)
		return;	//Target setting array not set
	if(index >= *eof_ini_dialog_count)
		return;	//Invalid parameter

	for(i = eof_ini_dialog[1].d1; i < *eof_ini_dialog_count - 1; i++)
	{
		memcpy(eof_ini_dialog_array[i], eof_ini_dialog_array[i + 1], EOF_INI_LENGTH);
	}
	(*eof_ini_dialog_count)--;
}

void eof_ini_delete(EOF_SONG * sp, unsigned long index)
{
	unsigned short i;

	if(!sp || (index >= sp->tags->ini_settings))
		return;	//Invalid parameters

	for(i = index; i < sp->tags->ini_settings - 1; i++)
	{	//For each event starting at the one being removed
		memcpy(sp->tags->ini_setting[i], sp->tags->ini_setting[i + 1], EOF_INI_LENGTH);	//Overwrite it with the next setting, if there is one
	}
	sp->tags->ini_settings--;
}

int eof_ini_dialog_delete(DIALOG * d)
{
	int i;

	if(!d)
	{	//Satisfy Splint by checking value of d
		return D_O_K;
	}
	if(!eof_ini_dialog_count)
		return D_O_K;	//Target setting array not set

	if(*eof_ini_dialog_count > 0)
	{
		if(eof_song && (eof_ini_dialog_array == eof_song->tags->ini_setting))
		{	//If it is the active project's INI settings that are being altered
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
		}
		eof_ini_dialog_delete_helper(eof_ini_dialog[1].d1);
		if(eof_ini_dialog[1].d1 >= *eof_ini_dialog_count)
		{
			eof_ini_dialog[1].d1--;
		}
	}
	eof_render();	//Allow notes panels to redraw so INI related macros like %IF_IR_COMMENTS_DEFINED% can take visible effect right away
	(void) dialog_message(eof_ini_dialog, MSG_DRAW, 0, &i);
	return D_O_K;
}

int eof_menu_song_waveform(void)
{
	if(!eof_song_loaded || eof_silence_loaded)
		return 1;	//Return error

	if(eof_display_waveform == 0)
	{
		if(eof_music_paused)
		{	//Don't try to generate the waveform data if the chart is playing
			if(eof_waveform == NULL)
			{
				eof_waveform = eof_create_waveform(eof_loaded_ogg_name,1);	//Generate 1ms waveform data from the current audio file
			}
			else if(ustricmp(eof_waveform->oggfilename,eof_loaded_ogg_name) != 0)
			{	//If the user opened a different OGG file since the waveform data was generated
				eof_destroy_waveform(eof_waveform);
				eof_waveform = eof_create_waveform(eof_loaded_ogg_name,1);	//Generate 1ms waveform data from the current audio file
			}
		}

		if(eof_waveform != NULL)
		{
			eof_display_waveform = 1;
			eof_waveform_menu[0].flags = D_SELECTED;	//Check the Show item in the Song>Waveform graph menu
		}
	}
	else
	{
		eof_display_waveform = 0;
		eof_waveform_menu[0].flags = 0;	//Clear the Show item in the Song>Waveform graph menu
	}

	if(eof_music_paused)
		eof_render();
	eof_close_menu = 1;		//Force the main menu to close, as this function had a tendency to get hung in the menu logic when activated by keyboard

	return 0;	//Return success
}

int eof_menu_song_spectrogram(void)
{
	if(!eof_song_loaded || eof_silence_loaded)
		return 1;	//Return error

	if(eof_display_spectrogram == 0)
	{
		if(eof_music_paused)
		{	//Don't try to generate the spectrogram data if the chart is playing
			if(eof_spectrogram == NULL)
			{
				eof_spectrogram = eof_create_spectrogram(eof_loaded_ogg_name);	//Generate 1ms spectrogram data from the current audio file
			}
			else if(ustricmp(eof_spectrogram->oggfilename,eof_loaded_ogg_name) != 0)
			{	//If the user opened a different OGG file since the spectrogram data was generated
				eof_destroy_spectrogram(eof_spectrogram);
				eof_spectrogram = eof_create_spectrogram(eof_loaded_ogg_name);	//Generate 1ms spectrogram data from the current audio file
			}
		}

		if(eof_spectrogram != NULL)
		{
			eof_display_spectrogram = 1;
			eof_spectrogram_menu[0].flags = D_SELECTED;	//Check the Show item in the Song>Waveform graph menu
		}
	}
	else
	{
		eof_display_spectrogram = 0;
		eof_spectrogram_menu[0].flags = 0;	//Clear the Show item in the Song>Waveform graph menu
	}

	if(eof_music_paused)
		eof_render();
	eof_window_title_dirty = 1;
	eof_close_menu = 1;		//Force the main menu to close, as this function had a tendency to get hung in the menu logic when activated by keyboard

	return 0;	//Return success
}

int eof_menu_song_heatmap(void)
{
	eof_display_heatmap ^= 1;	//Toggle this boolean variable
	eof_song_menu[7].flags = eof_display_heatmap ? D_SELECTED : 0;	//Check the Show Heatmap item in the Song menu if appropriate

	if(eof_music_paused)
		eof_render();
	eof_close_menu = 1;		//Force the main menu to close, as this function had a tendency to get hung in the menu logic when activated by keyboard

	return 0;	//Return success
}

unsigned long eof_leading_silence_dialog_amount;
DIALOG eof_leading_silence_dialog[] =
{
	/* (proc)                 (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags)    (d1)  (d2) (dp)                     (dp2) (dp3) */
	{ eof_window_proc,  	  0,   48,  200, 308, 2,   23,  0,    0,          0,   0,   "Leading Silence",       NULL, NULL },
	{ d_agup_text_proc,       16,  80,  110, 20,  2,   23,  0,    0,          0,   0,   "Add:",                  NULL, NULL },
	{ d_agup_radio_proc,      16,  100, 110, 15,  2,   23,  0,    0,          0,   0,   "Milliseconds",          NULL, NULL },
	{ d_agup_radio_proc,      16,  120, 110, 15,  2,   23,  0,    0,          0,   0,   "Beats",                 NULL, NULL },
	{ d_agup_text_proc,       16,  140, 110, 20,  2,   23,  0,    0,          0,   0,   "Pad:",                  NULL, NULL },
	{ d_agup_radio_proc,      16,  160, 110, 15,  2,   23,  0,    0,          0,   0,   "Milliseconds",          NULL, NULL },
	{ d_agup_radio_proc,      16,  180, 110, 15,  2,   23,  0,    0,          0,   0,   "Beats",                 NULL, NULL },
	{ eof_leading_silence_edit_proc, 16,  200, 74, 20,  2,   23,  0,    0,            10,  0,   eof_etext,       "1234567890", NULL },
	{ d_agup_text_proc,       100,  200, 74, 20,  2,   23,  0,    0,           10,  0,   eof_etext2,       NULL, NULL },
	{ d_agup_check_proc,      16,  226, 180, 16,  2,   23,  0,    D_SELECTED, 1,   0,   "Adjust Notes/Beats",    NULL, NULL },
	{ d_agup_check_proc,      16,  246, 174, 16,  2,   23,  0,    0, 1,   0,   "Add RS COUNT measure",    NULL, NULL },
	{ d_agup_radio_proc,      16,  266, 160, 15,  2,   23,  0,    0,          1,   0,   "Stream copy (oggCat)",  NULL, NULL },
	{ d_agup_radio_proc,      16,  286, 90,  15,  2,   23,  0,    0,          1,   0,   "Re-encode",             NULL, NULL },
	{ d_agup_button_proc,     16,  312, 68,  28,  2,   23,  '\r', D_EXIT,     0,   0,   "OK",                    NULL, NULL },
	{ d_agup_button_proc,     116, 312, 68,  28,  2,   23,  0,    D_EXIT,     0,   0,   "Cancel",                NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

static void eof_redraw_leading_silence_string(void)
{
	int junk = 0;
	unsigned long amount;

	 amount = eof_evaluate_leading_silence_dialog();
	 if(amount != eof_leading_silence_dialog_amount)
	 {	//If the dialog changed in a way that alters the amount of leading silence to be added
	 	if(amount == ULONG_MAX)
		{	//If the input field is blank or not able to be converted to a valid number
			eof_etext2[0] = '\0';
		}
		else
		{
			snprintf(eof_etext2, sizeof(eof_etext2) - 1, "-> %lums", amount);
		}
	 	eof_leading_silence_dialog_amount = amount;
	 	(void) dialog_message(eof_leading_silence_dialog, MSG_DRAW, 0, &junk);	//Redraw dialog
	 }
}

int eof_leading_silence_radio_proc(int msg, DIALOG *d, int c)
{
	int retval = d_agup_radio_proc(msg, d, c);	//Process the event

	eof_redraw_leading_silence_string();
	return retval;
}

int eof_leading_silence_edit_proc(int msg, DIALOG *d, int c)
{
	int retval = eof_verified_edit_proc(msg, d, c);		//Process the event

	eof_redraw_leading_silence_string();
	return retval;
}

unsigned long eof_evaluate_leading_silence_dialog(void)
{
	unsigned long silence_length = ULONG_MAX, input, beat_length, count_measure_length = 0;
	unsigned num = 4, den = 4;

	if(!eof_song || (eof_song->beats < 2))
		return ULONG_MAX;

	input = atoi(eof_etext);
	if(!input && !eof_string_is_zero(eof_etext))	//If atoi() returned 0, but the string does not contain a string representing zero
		return ULONG_MAX;				//Return error
	beat_length = eof_song->beat[1]->pos - eof_song->beat[0]->pos;

	if(eof_leading_silence_dialog[10].flags & D_SELECTED)
	{	//Add RS COUNT measure
		if((eof_get_ts(eof_song, &num, &den, 0) != 1) || !num)
		{	//If a time signature doesn't exist on the first beat or it couldn't be read, or if the numerator is not a valid number
			eof_log("\teof_evaluate_leading_silence_dialog() couldn't detect the time signature on beat 1, assuming 4/4", 1);
			num = 4;
		}
		count_measure_length += num * beat_length;
	}

	if(eof_leading_silence_dialog[2].flags & D_SELECTED)
	{	//Add milliseconds
		silence_length = count_measure_length + input;
	}
	else if(eof_leading_silence_dialog[3].flags & D_SELECTED)
	{	//Add beats
		silence_length = count_measure_length + (beat_length * input);
	}
	else if(eof_leading_silence_dialog[5].flags & D_SELECTED)
	{	//Pad milliseconds
		silence_length = count_measure_length + input;
		if(silence_length > eof_song->beat[0]->pos)
		{
			silence_length -= eof_song->beat[0]->pos;
		}
		else
		{
			silence_length = 0;
		}
	}
	else if(eof_leading_silence_dialog[6].flags & D_SELECTED)
	{	//Pad beats
		silence_length = count_measure_length + (beat_length * input);
		if(silence_length > eof_song->beat[0]->pos)
		{
			silence_length -= eof_song->beat[0]->pos;
		}
		else
		{
			silence_length = 0;
		}
	}

	return silence_length;
}

static long get_ogg_length(const char * fn)
{
	ALOGG_OGG * ogg;
	unsigned long length = 0;
	void * oggbuffer;

	oggbuffer = eof_buffer_file(fn, 0, 0);	//Decode the OGG from buffer instead of from file because the latter cannot support special characters in the file path due to limitations with fopen()
	if(!oggbuffer)
	{
		(void) snprintf(eof_log_string, sizeof(eof_log_string) - 1, "\tError reading OGG:  \"%s\"", strerror(errno));	//Get the Operating System's reason for the failure
		eof_log(eof_log_string, 1);
		return 0;	//Return failure
	}
	ogg = alogg_create_ogg_from_buffer(oggbuffer, (int)file_size_ex(fn));
	if(ogg == NULL)
	{
		eof_log("Error: ALOGG failed to open input audio file", 1);
		free(oggbuffer);
		return 0;	//Return failure
	}
	length = alogg_get_length_msecs_ogg_ul(ogg);
	if(length == 0)
	{
		eof_log("Error: ALOGG failed to process input audio file", 1);
	}
	alogg_destroy_ogg(ogg);
	free(oggbuffer);

	return length;
}

static void eof_mac_alert(const char *msg) {
	char cmd[2048], esc[1024];
	size_t i = 0, j = 0;
	while(msg[i] && j < sizeof(esc) - 3) {
		if(msg[i] == 34 || msg[i] == 92) esc[j++] = 92;
		esc[j++] = msg[i++];
	}
	esc[j] = 0;
	snprintf(cmd, sizeof(cmd), "osascript -e 'display dialog \"%s\" buttons {\"OK\"} default button \"OK\" with title \"EOF Leading Silence\"' >/dev/null 2>&1", esc);
	(void)system(cmd);
}

int eof_menu_song_add_silence(void)
{
	unsigned long silence_length = 0;
	long current_length = 0;
	long after_silence_length = 0;
	long adjust = 0;
	unsigned long i, x;
	char fn[1024] = {0};
	char mp3fn[1024] = {0};
	static int creationmethod = 12;	//Stores the user's last selected leading silence creation method (default to re-encode, which is menu item 10 in eof_leading_silence_dialog[])
	int retval;
	unsigned long old_eof_music_length = eof_music_length;	//Keep track of the current chart audio's length to compare with after silence was added

	eof_log("eof_menu_song_add_silence() entered", 1);

	if(eof_silence_loaded || !eof_song || (eof_song->beats < 2))
	{	//Do not allow this function to run when no audio is loaded or if there aren't at least two beats in the project
		return 1;
	}

	eof_leading_silence_dialog[11].flags = 0;
	eof_leading_silence_dialog[12].flags = 0;
	if(eof_supports_oggcat == 0)
	{	//If EOF has not found oggCat to be available, disable it in the menu and select re-encode
		creationmethod = 12;	//eof_leading_silence_dialog[12] is the re-encode option
		eof_leading_silence_dialog[11].flags = D_DISABLED;	//Disable the stream copy option
	}

	eof_leading_silence_dialog[creationmethod].flags = D_SELECTED;	//Select the last selected creation method

	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	eof_color_dialog(eof_leading_silence_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_leading_silence_dialog);

	for(x = 1; x <= 4; x++)
	{
		eof_leading_silence_dialog[x].flags = 0;
	}
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-26 00:00 CET] Load Leading Silence mode & amount from eof.cfg (default: Pad: Milliseconds + 4000 ms)
	{
		int def_radio = get_config_int("eof", "eof_leading_silence_radio", 5);
		int def_amt = get_config_int("eof", "eof_leading_silence_amount", 4000);
		if(def_radio != 2 && def_radio != 3 && def_radio != 5 && def_radio != 6) def_radio = 5;
		eof_leading_silence_dialog[2].flags = (def_radio == 2) ? D_SELECTED : 0;
		eof_leading_silence_dialog[3].flags = (def_radio == 3) ? D_SELECTED : 0;
		eof_leading_silence_dialog[5].flags = (def_radio == 5) ? D_SELECTED : 0;
		eof_leading_silence_dialog[6].flags = (def_radio == 6) ? D_SELECTED : 0;
		(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "%d", def_amt);
	}
	eof_leading_silence_dialog_amount = eof_evaluate_leading_silence_dialog();
	(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "-> %lums", (eof_leading_silence_dialog_amount == ULONG_MAX) ? 0 : eof_leading_silence_dialog_amount);
	// [END Gemini4Hydrogen&catara | 2026-11-26 00:00 CET]
	if(eof_popup_dialog(eof_leading_silence_dialog, 7) == 13)
	{	//User clicked OK
		// [BEGIN Gemini4Hydrogen&catara | 2026-11-26 00:00 CET] Persist chosen Leading Silence mode & amount in eof.cfg
		{
			int sel_radio = (eof_leading_silence_dialog[2].flags & D_SELECTED) ? 2 : (eof_leading_silence_dialog[3].flags & D_SELECTED) ? 3 : (eof_leading_silence_dialog[6].flags & D_SELECTED) ? 6 : 5;
			set_config_int("eof", "eof_leading_silence_radio", sel_radio);
			set_config_int("eof", "eof_leading_silence_amount", atoi(eof_etext));
		}
		// [END Gemini4Hydrogen&catara | 2026-11-26 00:00 CET]
		(void) eof_menu_edit_cut(0, 1);	//Save auto-adjust data for the entire chart
		eof_delete_rocksmith_wav();		//Delete the Rocksmith WAV file since changing silence will require a new WAV file to be written

		(void) snprintf(fn, sizeof(fn) - 1, "%s.backup", eof_loaded_ogg_name);
		current_length = get_ogg_length(eof_loaded_ogg_name);

		silence_length = eof_evaluate_leading_silence_dialog();
		if((silence_length == 0) || (silence_length == ULONG_MAX))
		{	//If the user entered zero or there was an error, cancel the addition of leading silence
			if((eof_leading_silence_dialog[5].flags & D_SELECTED) || (eof_leading_silence_dialog[6].flags & D_SELECTED))
			{
				{ char mbuf[512]; snprintf(mbuf, sizeof(mbuf), "No leading silence added: chart already starts at %lums (requested pad target is <= current start).", eof_song->beat[0]->pos); eof_mac_alert(mbuf); }
				return 1;
			}
			if(eof_file_compare(fn, eof_loaded_ogg_name) == 0)
			{	//If the backup audio is already loaded (the loaded file is an exact copy of the backup)
				return 1;	//Return without making any changes
			}
			if(exists(fn))
			{	//Only attempt to restore the original audio if the backup exists
				if(alert(NULL, "Revert to original chart audio?", NULL, "&Yes", "&No", 'y', 'n') == 1)
				{	//If the user opts to restore the original chart audio
					eof_prepare_undo(EOF_UNDO_TYPE_SILENCE);
					(void) eof_copy_file(fn, eof_loaded_ogg_name);
					if(eof_load_ogg(eof_loaded_ogg_name, 0))
					{	//If the audio was loaded
						eof_fix_waveform_graph();
						eof_window_title_dirty = 1;
					}
				}
			}
			else
			{
				return 1;	//Return without making any changes
			}
		}
		else
		{	//Add silence
			{
				const char *old_path = getenv("PATH");
				char new_path[2048];
				snprintf(new_path, sizeof(new_path), "/opt/homebrew/bin:/usr/local/bin:/Applications/Rocksmith/EOF-Cocoa.app/Contents/Resources/eof:%s", old_path ? old_path : "/usr/bin:/bin");
				setenv("PATH", new_path, 1);
			}
			if((eof_leading_silence_dialog[11].flags == D_SELECTED) && eof_supports_oggcat)
			{	//User opted to use oggCat
				creationmethod = 11;		//Remember this as the default next time
				retval = eof_add_silence(eof_loaded_ogg_name, silence_length);
			}
			else
			{	//User opted to re-encode, use follow up dialog to select bitrate
				(void) replace_filename(mp3fn, eof_song_path, "original.mp3", sizeof(mp3fn));
				if(exists(mp3fn))
				{
					creationmethod = 12;	//Remember this as the default next time
					retval = eof_add_silence_recode_mp3(eof_loaded_ogg_name, silence_length);
				}
				else
				{
					creationmethod = 12;	//Remember this as the default next time
					retval = eof_add_silence_recode(eof_loaded_ogg_name, silence_length);
				}
			}
			if(retval)
			{	//If silence could not be inserted
				(void) snprintf(eof_log_string, sizeof(eof_log_string) - 1, "\tError code %d when adding leading silence", retval);
				eof_log(eof_log_string, 1);
				{ char mbuf[512]; snprintf(mbuf, sizeof(mbuf), "Leading Silence failed (error %d).\nVerify oggenc / lame / oggCat are installed or bundled.", retval); eof_mac_alert(mbuf); }
				eof_show_mouse(NULL);
				eof_cursor_visible = 1;
				eof_pen_visible = 1;
				return 1;
			}
			after_silence_length = get_ogg_length(eof_loaded_ogg_name);
			eof_song->tags->ogg[0].modified = 1;
		}//Add silence

		if((eof_music_length < old_eof_music_length) || (after_silence_length > 0 && after_silence_length <= current_length))
		{	//If the operation malfunctioned (usually due to an incompatibility between OggCat and the chart audio)
			char *stream_copy_message = "Try re-doing this with the re-encode option.";

			(void) snprintf(eof_log_string, sizeof(eof_log_string) - 1, "\tLeading silence failure detected.  Chart audio went from %lums to %lums in length", old_eof_music_length, eof_music_length);
			eof_log(eof_log_string, 1);
			if(alert("Warning:  The leading silence operation seemed to have failed.", ((creationmethod == 10) ? stream_copy_message : ""), "Undo?", "&Yes", "&No", 'y', 'n') == 1)
			{	//If the user opts to undo the operation
				(void) eof_undo_apply();
			}
		}
		else
		{	//Operation succeeded, adjust notes/beats
			if(eof_leading_silence_dialog[9].flags & D_SELECTED)
			{	//If the adjust notes/beats option was enabled
				if(after_silence_length != 0)
				{
					adjust = after_silence_length - current_length;
				}
				else
				{
					adjust = get_ogg_length(fn) - current_length;
				}
				if(eof_song->tags->ogg[0].midi_offset + adjust < 0)
				{
					adjust = 0;
				}
				eof_song->tags->ogg[0].midi_offset += adjust;
				if(eof_song->beat[0]->pos != eof_song->tags->ogg[0].midi_offset)
				{	//If the first beat's position was moved at least 1ms
					for(i = 0; i < eof_song->beats; i++)
					{
						eof_song->beat[i]->fpos += (double)adjust;
						eof_song->beat[i]->pos = eof_song->beat[i]->fpos + 0.5;	//Round up
					}
				}
				(void) eof_adjust_notes(ULONG_MAX, adjust);

				//Add RS COUNT measure if applicable
				if(eof_leading_silence_dialog[10].flags & D_SELECTED)
				{	//Add RS COUNT measure
					unsigned num = 4, den = 4, added = 0;
					char undo_made = 1;
					unsigned long beat_length = eof_song->beat[1]->pos - eof_song->beat[0]->pos, ctr;

					if((eof_get_ts(eof_song, &num, &den, 0) != 1) || !num)
					{	//If a time signature doesn't exist on the first beat or it couldn't be read, or if the numerator is not a valid number
						eof_log("\eof_menu_song_add_silence() couldn't detect the time signature on beat 1, assuming 4/4", 1);
						allegro_message("No time signature detected on the first beat.  4/4 will be assumed");
					}
					else
					{
						(void) snprintf(eof_log_string, sizeof(eof_log_string) - 1, "\tInserting COUNT measure (%u beats)", num);
						eof_log(eof_log_string, 1);
					}
					if(eof_song->beat[0]->pos >= (num * beat_length))
					{	//If there is enough time before the first beat to insert one measure
						for(ctr = 0; ctr < num; ctr++)
						{	//For each of the beats that need to be added
							if(eof_menu_beat_push_offset_back(&undo_made))
							{	//If the beat was sucessfully prepended to the beginning of the chart
								eof_song->beat[1]->flags &= ~EOF_BEAT_FLAG_ANCHOR;	//Remove the anchor from the former first beat
								if(ctr + 1 >= num)
								{	//If this is the last beat that will be added (the first beat of the COUNT measure)
									(void) eof_song_add_text_event(eof_song, 0, "B0", 0, EOF_EVENT_FLAG_RS_EVENT, 0);	//Add a global high pitch tick event
									(void) eof_song_add_text_event(eof_song, 0, "COUNT", 0, EOF_EVENT_FLAG_RS_PHRASE, 0);	//Add a COUNT RS phrase
								}
								else
								{
									(void) eof_song_add_text_event(eof_song, 0, "B1", 0, EOF_EVENT_FLAG_RS_EVENT, 0);	//Add a global low pitch tick event
								}
								added++;	//Track how many beats were added
							}
						}
						if(added == num)
						{	//If the complete measure of beats was added
							eof_selected_beat = 0;						//Ensure the time signature is applied to the new first beat
							eof_menu_beat_apply_ts_logic(num, den, 1, 0);	//Apply that time signature, don't make another undo state
							eof_selected_beat = added;					//Ensure the time signature is removed from the original first beat
							eof_menu_beat_ts_off_logic(0);				//Remove that time signature, don't make another undo state
						}
						eof_sort_events(eof_song);
						eof_beat_stats_cached = 0;	//Have the beat statistics rebuilt
					}
				}
			}
			eof_fixup_notes(eof_song);
			eof_calculate_beats(eof_song);
			(void) eof_menu_edit_cut_paste(0, 1);	//Apply auto-adjust data for the entire chart
			(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update arrays for note set population and highlighting to reflect the active track
			eof_window_title_dirty = 1;
			eof_truncate_chart(eof_song);	//Update number of beats and the chart length as appropriate
			{ char mbuf[512]; snprintf(mbuf, sizeof(mbuf), "Leading silence complete!\nAdded: %ld ms (audio: %ldms -> %ldms)\nFirst beat now at: %lu ms", adjust, current_length, after_silence_length, eof_song->beat[0]->pos); eof_mac_alert(mbuf); }
		}
	}//User clicked OK
	eof_show_mouse(NULL);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	return 1;
}

#define EOF_CUE_VOLUME_STRING_LEN 10
char eof_chart_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_chart_pan_string[EOF_CUE_VOLUME_STRING_LEN] = "C";
char eof_clap_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_metronome_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_tone_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_percussion_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_midi_tone_volume_string[EOF_CUE_VOLUME_STRING_LEN] = "100%";
char eof_midi_tone_pan_string[EOF_CUE_VOLUME_STRING_LEN] = "C";
DIALOG eof_audio_cues_dialog[] =
{
/*	(proc)				(x)   (y)  (w)	(h) (fg) (bg) (key) (flags) (d1) (d2) (dp)                         (dp2) (dp3) */
	{ eof_window_proc,	        0,	 48, 310, 430,   2,  23,    0,      0,   0,   0, "Audio cues",                 NULL, NULL },
	{ d_agup_text_proc,		16,	  88,  64,   8,   2,  23,    0,      0,   0,   0, "Chart volume",               NULL, NULL },
	{ d_agup_slider_proc,	176,  88,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_chart_volume_string },
	{ d_agup_text_proc,		275,  88,  30,  16,   2,  23,    0,      0, 100,   0, eof_chart_volume_string,      NULL, NULL },
	{ d_agup_text_proc,		16,  108,  64,   8,   2,  23,    0,      0,   0,   0, "Chart pan",    NULL, NULL },
	{ eof_chart_audio_pan_button_proc,	162, 107,  12, 16, 2,  23,      0,     0,  0,   0, "C", NULL, NULL },
	{ eof_audio_cues_slider_proc,	176, 108,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_pan, eof_chart_pan_string },
	{ d_agup_text_proc,		275, 108,  30,  16,   2,  23,    0,      0, 100,   0, eof_chart_pan_string, NULL, NULL },
	{ d_agup_text_proc,		16,	 128,  64,   8,   2,  23,    0,      0,   0,   0, "Clap volume",                NULL, NULL },
	{ d_agup_slider_proc,	176, 128,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_clap_volume_string },
	{ d_agup_text_proc,		275, 128,  30,  16,   2,  23,    0,      0, 100,   0, eof_clap_volume_string,       NULL, NULL },
	{ d_agup_text_proc,		16,  148,  64,   8,   2,  23,    0,      0,   0,   0, "Metronome volume",           NULL, NULL },
	{ d_agup_slider_proc,	176, 148,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_metronome_volume_string },
	{ d_agup_text_proc,		275, 148,  30,  16,   2,  23,    0,      0, 100,   0, eof_metronome_volume_string,  NULL, NULL },
	{ d_agup_text_proc,		16,  168,  64,   8,   2,  23,    0,      0,   0,   0, "Vocal Tone volume",                NULL, NULL },
	{ d_agup_slider_proc,	176, 168,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_tone_volume_string },
	{ d_agup_text_proc,		275, 168,  30,  16,   2,  23,    0,      0, 100,   0, eof_tone_volume_string,       NULL, NULL },
	{ d_agup_text_proc,		16,  188,  64,   8,   2,  23,    0,      0,   0,   0, "Vocal Percussion volume",    NULL, NULL },
	{ d_agup_slider_proc,	176, 188,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_percussion_volume_string },
	{ d_agup_text_proc,		275, 188,  30,  16,   2,  23,    0,      0, 100,   0, eof_percussion_volume_string, NULL, NULL },
	{ d_agup_text_proc,		16,  208,  64,   8,   2,  23,    0,      0,   0,   0, "MIDI Tone volume",    NULL, NULL },
	{ d_agup_slider_proc,	176, 208,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_volume,	eof_midi_tone_volume_string },
	{ d_agup_text_proc,		275, 208,  30,  16,   2,  23,    0,      0, 100,   0, eof_midi_tone_volume_string, NULL, NULL },
	{ d_agup_text_proc,		16,  228,  64,   8,   2,  23,    0,      0,   0,   0, "MIDI Tone pan",    NULL, NULL },
	{ eof_midi_audio_pan_button_proc,	162, 227,  12, 16, 2,  23,      0,     0,  0,   0, "C", NULL, NULL },
	{ eof_audio_cues_slider_proc,	176, 228,  96,  16,   2,  23,    0,      0, 100,   0, NULL,                         (void *)eof_set_cue_pan, eof_midi_tone_pan_string },
	{ d_agup_text_proc,		275, 228,  30,  16,   2,  23,    0,      0, 100,   0, eof_midi_tone_pan_string, NULL, NULL },
	{ d_agup_text_proc,		16,  248,  64,   8,   2,  23,    0,      0,   0,   0, "Vocal Percussion sound:",    NULL, NULL },
	{ d_agup_radio_proc,	16,  268,  68,  15,   2,  23,    0,      0,   0,   0, "Cowbell",                    NULL, NULL },
	{ d_agup_radio_proc,	124, 268,  84,  15,   2,  23,    0,      0,   0,   0, "Triangle 1",                 NULL, NULL },
	{ d_agup_radio_proc,	210, 268,  30,  15,   2,  23,    0,      0,   0,   0, "2",                          NULL, NULL },
	{ d_agup_radio_proc,	16,  288, 102,  15,   2,  23,    0,      0,   0,   0, "Tambourine 1",               NULL, NULL },
	{ d_agup_radio_proc,	124, 288,  30,  15,   2,  23,    0,      0,   0,   0, "2",                          NULL, NULL },
	{ d_agup_radio_proc,	160, 288,  30,  15,   2,  23,    0,      0,   0,   0, "3",                          NULL, NULL },
	{ d_agup_radio_proc,	16,  308, 110,  15,   2,  23,    0,      0,   0,   0, "Wood Block 1",               NULL, NULL },
	{ d_agup_radio_proc,	124, 308,  30,  15,   2,  23,    0,      0,   0,   0, "2",                          NULL, NULL },
	{ d_agup_radio_proc,	160, 308,  30,  15,   2,  23,    0,      0,   0,   0, "3",                          NULL, NULL },
	{ d_agup_radio_proc,	196, 308,  30,  15,   2,  23,    0,      0,   0,   0, "4",                          NULL, NULL },
	{ d_agup_radio_proc,	16,  328,  30,  15,   2,  23,    0,      0,   0,   0, "5",                          NULL, NULL },
	{ d_agup_radio_proc,	52,  328,  30,  15,   2,  23,    0,      0,   0,   0, "6",                          NULL, NULL },
	{ d_agup_radio_proc,	88,  328,  30,  15,   2,  23,    0,      0,   0,   0, "7",                          NULL, NULL },
	{ d_agup_radio_proc,	124, 328,  30,  15,   2,  23,    0,      0,   0,   0, "8",                          NULL, NULL },
	{ d_agup_radio_proc,	160, 328,  30,  15,   2,  23,    0,      0,   0,   0, "9",                          NULL, NULL },
	{ d_agup_radio_proc,	196, 328,  40,  15,   2,  23,    0,      0,   0,   0, "10",                         NULL, NULL },
	{ d_agup_radio_proc,	16,  348,  68,  15,   2,  23,    0,      0,   0,   0, "Clap 1",                     NULL, NULL },
	{ d_agup_radio_proc,	88,  348,  30,  15,   2,  23,    0,      0,   0,   0, "2",                          NULL, NULL },
	{ d_agup_radio_proc,	124, 348,  30,  15,   2,  23,    0,      0,   0,   0, "3",                          NULL, NULL },
	{ d_agup_radio_proc,	160, 348,  30,  15,   2,  23,    0,      0,   0,   0, "4",                          NULL, NULL },
	{ d_agup_check_proc,	16,  368, 178,  16,   2,  23,    0,      0,   1,   0, "String mutes trigger clap",  NULL, NULL },
	{ d_agup_check_proc,	16,  388, 178,  16,   2,  23,    0,      0,   2,   0, "Ghost notes trigger clap",   NULL, NULL },
	{ d_agup_check_proc,	16,  408, 182,  16,   2,  23,    0,      0,   3,   0, "Use multi-pitch metronome",  NULL, NULL },
	{ d_agup_button_proc,	44,  434,  68,  28,   2,  23, '\r', D_EXIT,   0,   0, "OK",                         NULL, NULL },
	{ d_agup_button_proc,	172, 434,  68,  28,   2,  23,    0, D_EXIT,   0,   0, "Cancel",                     NULL, NULL },
	{ NULL,                   0,   0,   0,   0,   0,   0,    0,      0,   0,   0, NULL,                         NULL, NULL }
};

int eof_set_cue_volume(void *dp3, int d2)
{
	//Validate input
	if(dp3 == NULL)
		return 1;
	if((d2 < 0) || (d2 > 100))
		return 1;

	(void) snprintf((char *)dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "%3d%%", d2);	//Rewrite the specified volume slider string
	(void) object_message(&eof_audio_cues_dialog[3], MSG_DRAW, 0);			//Have Allegro redraw the volume slider strings
	(void) object_message(&eof_audio_cues_dialog[10], MSG_DRAW, 0);
	(void) object_message(&eof_audio_cues_dialog[13], MSG_DRAW, 0);
	(void) object_message(&eof_audio_cues_dialog[16], MSG_DRAW, 0);
	(void) object_message(&eof_audio_cues_dialog[19], MSG_DRAW, 0);
	(void) object_message(&eof_audio_cues_dialog[22], MSG_DRAW, 0);
	return 0;
}

int eof_audio_cues_slider_proc(int msg, DIALOG *d, int c)
{
	int recenter = 0;

	if((msg == MSG_CLICK) && KEY_EITHER_ALT)
	{	//If ALT is held while clicking on the slider
		recenter = 1;
	}
	if((msg == MSG_CHAR) && (tolower(c & 0xFF) == 'c'))
	{	//If a key was pressed, and the ASCII (lower) half of the input is the letter C in either letter case
		recenter = 1;
	}

	if(recenter)
	{	//If input to re-center the pan slider was processed
		d->d2 = 50;	//Set the slider to the center position
		(void) snprintf((char *)d->dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "C    ");	//Rewrite the specified volume slider string
		(void) object_message(d, MSG_DRAW, 0);						//Redraw the slider
		(void) object_message(&eof_audio_cues_dialog[7], MSG_DRAW, 0);	//Redraw all pan slider strings
		(void) object_message(&eof_audio_cues_dialog[26], MSG_DRAW, 0);
		return D_O_K;
	}

	return d_agup_slider_proc(msg, d, c);
}

int eof_set_cue_pan(void *dp3, int d2)
{
	//Validate input
	if(dp3 == NULL)
		return 1;
	if((d2 < 0) || (d2 > 100))
		return 1;

	//Rewrite the specified pan slider string
	if(d2 < 50)
	{	//Panning to left of center
		(void) snprintf((char *)dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "L+%2d", 50 - d2);
	}
	else if(d2 == 50)
	{	//Center
		(void) snprintf((char *)dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "C    ");
	}
	else
	{	//Panning to right of center
		(void) snprintf((char *)dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "R+%2d", d2 - 50);
	}
	(void) object_message(&eof_audio_cues_dialog[7], MSG_DRAW, 0);	//Have Allegro redraw the pan slider strings
	(void) object_message(&eof_audio_cues_dialog[26], MSG_DRAW, 0);
	return 0;
}

int eof_chart_audio_pan_button_proc(int msg, DIALOG *d, int c)
{
	if(msg == MSG_CLICK)
	{
		DIALOG *slider = &eof_audio_cues_dialog[6];	//The dialog object for the audio pan slider
		slider->d2 = 50;	//Set the slider to the center position
		(void) snprintf((char *)slider->dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "C    ");	//Rewrite the specified volume slider string
		(void) object_message(slider, MSG_DRAW, 0);	//Redraw the slider
		(void) object_message(&eof_audio_cues_dialog[7], MSG_DRAW, 0);	//Redraw audio pan slider string

		d->flags &= ~(D_GOTFOCUS | D_GOTMOUSE);	//Remove these statuses so the center button doesn't have its text label highlighted
		d->flags |= D_SELECTED;					//Toggle the button on so it is immediately toggled off when d_agup_button_proc() is called below
	}
	return d_agup_button_proc(msg, d, c);
}

int eof_midi_audio_pan_button_proc(int msg, DIALOG *d, int c)
{
	if(msg == MSG_CLICK)
	{
		DIALOG *slider = &eof_audio_cues_dialog[25];	//The dialog object for the midi pan slider
		slider->d2 = 50;	//Set the slider to the center position
		(void) snprintf((char *)slider->dp3, EOF_CUE_VOLUME_STRING_LEN - 1, "C    ");	//Rewrite the specified volume slider string
		(void) object_message(slider, MSG_DRAW, 0);	//Redraw the slider
		(void) object_message(&eof_audio_cues_dialog[26], MSG_DRAW, 0);	//Redraw midi pan slider string

		d->flags &= ~(D_GOTFOCUS | D_GOTMOUSE);	//Remove these statuses so the center button doesn't have its text label highlighted
		d->flags |= D_SELECTED;					//Toggle the button on so it is immediately toggled off when d_agup_button_proc() is called below
	}
	return d_agup_button_proc(msg, d, c);
}

int eof_menu_audio_cues(void)
{
	unsigned long x;

	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	eof_color_dialog(eof_audio_cues_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_audio_cues_dialog);
	eof_audio_cues_dialog[2].d2 = eof_chart_volume;
	eof_audio_cues_dialog[6].d2 = eof_chart_pan;
	eof_audio_cues_dialog[9].d2 = eof_clap_volume;
	eof_audio_cues_dialog[12].d2 = eof_tick_volume;
	eof_audio_cues_dialog[15].d2 = eof_tone_volume;
	eof_audio_cues_dialog[18].d2 = eof_percussion_volume;
	eof_audio_cues_dialog[21].d2 = eof_midi_tone_volume;
	eof_audio_cues_dialog[25].d2 = eof_midi_pan;

	for(x = 28; x <= 47; x++)
	{	//Deselect all vocal percussion radio buttons
		eof_audio_cues_dialog[x].flags = 0;
	}
	eof_audio_cues_dialog[eof_selected_percussion_cue].flags = D_SELECTED;	//Activate the radio button for the current vocal percussion cue

	eof_audio_cues_dialog[48].flags = eof_clap_for_mutes ? D_SELECTED : 0;	//Update the "String mutes trigger clap" option
	eof_audio_cues_dialog[49].flags = eof_clap_for_ghosts ? D_SELECTED : 0;	//Update the "Ghost notes trigger clap" option
	eof_audio_cues_dialog[50].flags = eof_multi_pitch_metronome ? D_SELECTED : 0;	//Update the "Use multi-pitch metronome" option

	//Rebuild the volume/pan slider strings, as they are not guaranteed to be all 100% on launch of EOF since EOF stores the user's last-configured volumes in the config file
	(void) eof_set_cue_volume(eof_chart_volume_string, eof_chart_volume);
	(void) eof_set_cue_pan(eof_chart_pan_string, eof_chart_pan);
	(void) eof_set_cue_volume(eof_clap_volume_string, eof_clap_volume);
	(void) eof_set_cue_volume(eof_metronome_volume_string, eof_tick_volume);
	(void) eof_set_cue_volume(eof_tone_volume_string, eof_tone_volume);
	(void) eof_set_cue_volume(eof_percussion_volume_string, eof_percussion_volume);
	(void) eof_set_cue_volume(eof_midi_tone_volume_string, eof_midi_tone_volume);
	(void) eof_set_cue_pan(eof_midi_tone_pan_string, eof_midi_pan);

	if(eof_popup_dialog(eof_audio_cues_dialog, 0) == 51)			//User clicked OK
	{
		eof_chart_volume = eof_audio_cues_dialog[2].d2;				//Store the volume set by the chart volume slider
		eof_chart_volume_multiplier = sqrt(eof_chart_volume/100.0);	//Store this math so it only needs to be performed once
		eof_chart_pan = eof_audio_cues_dialog[6].d2;				//Store the pan value set by the chart pan slider
		eof_clap_volume = eof_audio_cues_dialog[9].d2;				//Store the volume set by the clap cue volume slider
		eof_tick_volume = eof_audio_cues_dialog[12].d2;				//Store the volume set by the tick cue volume slider
		eof_tone_volume = eof_audio_cues_dialog[15].d2;			//Store the volume set by the tone cue volume slider
		eof_percussion_volume = eof_audio_cues_dialog[18].d2;		//Store the volume set by the vocal percussion cue volume slider
		eof_midi_tone_volume = eof_audio_cues_dialog[21].d2;		//Store the volume set by the MIDI tone volume slider
		eof_midi_pan = eof_audio_cues_dialog[25].d2;				//Store the pan value set by the MIDI tone pan slider
		eof_clap_for_mutes = eof_audio_cues_dialog[48].flags == D_SELECTED ? 1 : 0;	//Store the "String mutes trigger clap" option
		eof_clap_for_ghosts = eof_audio_cues_dialog[49].flags == D_SELECTED ? 1 : 0;	//Store the "Ghost notes trigger clap" option
		eof_multi_pitch_metronome = eof_audio_cues_dialog[50].flags == D_SELECTED ? 1 : 0;	//Store the "Use multi-pitch metronome" option

		for(x = 28; x <= 47; x++)
		{	//Search for the selected vocal percussion cue
			if(eof_audio_cues_dialog[x].flags == D_SELECTED)
			{
				eof_set_percussion_cue(x);
				break;
			}
		}
		eof_midi_set_volume(eof_midi_tone_volume);	//Set the MIDI tone volume
		eof_midi_set_pan(eof_midi_pan);				//Set the MIDI pan value
	}
	eof_show_mouse(NULL);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	return 1;
}

int eof_display_flats_menu(void)
{
	eof_log("eof_display_flats_menu() entered", 1);

	if(eof_display_flats)
	{
		eof_display_flats = 0;
		eof_note_names = eof_note_names_sharp;	//Switch to displaying guitar chords with sharps
		eof_slash_note_names = eof_slash_note_names_sharp;
	}
	else
	{
		eof_display_flats = 1;
		eof_note_names = eof_note_names_flat;	//Switch to displaying guitar chords with flats
		eof_slash_note_names = eof_slash_note_names_flat;
	}
	return 1;
}

DIALOG eof_waveform_settings_dialog[] =
{
	/* (proc)                        (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                        (dp2) (dp3) */
	{ eof_window_proc, 0,  48,  200, 220, 2,   23,  0,    0,      0,   0,   "Configure Waveform Graph", NULL, NULL },
	{ d_agup_text_proc,      16,  80,  64,  8,	  2,   23,  0,    0,      0,   0,   "Fit into:",                NULL, NULL },
	{ d_agup_radio_proc,    16,  100, 110, 15,  2,   23,  0,    0,      0,   0,   "Fretboard area",           NULL, NULL },
	{ d_agup_radio_proc,    16,  120, 110, 15,  2,   23,  0,    0,      0,   0,   "Editor window",            NULL, NULL },
	{ d_agup_check_proc,    16, 140, 120, 16,  2,   23,  0,    0,      1,   0,   "Scale Y axis (%)",      NULL, NULL },
	{ eof_verified_edit_proc,145,140, 30,  20,  0,   0,   0,    0,      3,   0,   eof_etext,     "0123456789", NULL },
	{ d_agup_text_proc,      16,  160, 80,  16,  2,   23,  0,    0,	  1,   0,   "Display channels:",        NULL, NULL },
	{ d_agup_check_proc,   16,  180, 45,  16,  2,   23,  0,    0,	  1,   0,   "Left",                     NULL, NULL },
	{ d_agup_check_proc,   16,  200, 55,  16,  2,   23,  0,    0,	  1,   0,   "Right",                    NULL, NULL },
	{ d_agup_button_proc, 16,  228, 68,  28,  2,   23,  '\r', D_EXIT, 0,   0,   "OK",                       NULL, NULL },
	{ d_agup_button_proc,116, 228, 68,  28,  2,   23,  0,    D_EXIT, 0,   0,   "Cancel",                   NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_song_waveform_settings(void)
{
	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	eof_color_dialog(eof_waveform_settings_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_waveform_settings_dialog);

	eof_waveform_settings_dialog[2].flags = eof_waveform_settings_dialog[3].flags = 0;
	if(eof_waveform_renderlocation == 0)
	{	//If fit into fretboard is active
		eof_waveform_settings_dialog[2].flags = D_SELECTED;
	}
	else
	{	//If fit into editor window is active
		eof_waveform_settings_dialog[3].flags = D_SELECTED;
	}
	eof_waveform_settings_dialog[4].flags = eof_waveform_renderscale_enabled ? D_SELECTED : 0;
	(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "%u", eof_waveform_renderscale);
	eof_waveform_settings_dialog[7].flags = eof_waveform_settings_dialog[8].flags = 0;
	if(eof_waveform_renderleftchannel)
	{	//If the left channel is selected to be rendered
		eof_waveform_settings_dialog[7].flags = D_SELECTED;
	}
	if(eof_waveform_renderrightchannel)
	{	//If the right channel is selected to be rendered
		eof_waveform_settings_dialog[8].flags = D_SELECTED;
	}

	if(eof_popup_dialog(eof_waveform_settings_dialog, 0) == 9)		//User clicked OK
	{
		long value;

		eof_waveform_renderlocation = (eof_waveform_settings_dialog[2].flags == D_SELECTED) ? 0 : 1;		//Render into fretboard or into editor window
		value = atol(eof_etext);
		if((value < 10) || (value > 999))
		{
			allegro_message("Only scaling values from 10 to 999 %% are allowed");
		}
		else
		{
			eof_waveform_renderscale = value;
		}
		eof_waveform_renderscale_enabled = (eof_waveform_settings_dialog[4].flags == D_SELECTED) ? 1 : 0;	//Render tall waveform graph or not
		eof_waveform_renderleftchannel = (eof_waveform_settings_dialog[7].flags == D_SELECTED) ? 1 : 0;		//Render left channel or not
		eof_waveform_renderrightchannel = (eof_waveform_settings_dialog[8].flags == D_SELECTED) ? 1 : 0;	//Render right channel or not
	}
	eof_show_mouse(NULL);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	return 1;
}

int eof_spectrogram_settings_wsize[] = {32,128,512,1024,2048};
DIALOG eof_spectrogram_settings_dialog[] =
{
	/* (proc)				(x)	(y)		(w)	(h)		(fg)(bg)(key)	(flags)	(d1)(d2)(dp)						(dp2)(dp3) */
	{ eof_window_proc,	0,	48,		260,290,	2,	23,	0,		0,		0,	0,	"Configure Spectrogram",	NULL,NULL },
	{ d_agup_text_proc,		16,	80,		64,	8,		2,	23,	0,		0,		0,	0,	"Fit into:",				NULL,NULL },
	{ d_agup_radio_proc,	16,	100,	110,15,		2,	23,	0,		0,		0,	0,	"Fretboard area",			NULL,NULL },
	{ d_agup_radio_proc,	16,	120,	110,15,		2,	23,	0,		0,		0,	0,	"Editor window",			NULL,NULL },
	{ d_agup_text_proc,		16,	140,	80,	16,		2,	23,	0,		0,		1,	0,	"Display channels:",		NULL,NULL },
	{ d_agup_check_proc,	16,	160,	45,	16,		2,	23,	0,		0,		1,	0,	"Left",						NULL,NULL },
	{ d_agup_check_proc,	16,	180,	55,	16,		2,	23,	0,		0,		1,	0,	"Right",					NULL,NULL },
	{ d_agup_text_proc,		136,80,		64,	8,		2,	23,	0,		0,		0,	0,	"Window size:",				NULL,NULL },
	{ d_agup_radio_proc,	136,100,	45,	15,		2,	23,	0,		0,		1,	0,	"128",						NULL,NULL },
	{ d_agup_radio_proc,	136,120,	45,	15,		2,	23,	0,		0,		1,	0,	"512",						NULL,NULL },
	{ d_agup_radio_proc,	136,140,	45,	15,		2,	23,	0,		0,		1,	0,	"1024",						NULL,NULL },
	{ d_agup_radio_proc,	136,160,	45,	15,		2,	23,	0,		0,		1,	0,	"2048",						NULL,NULL },
	{ d_agup_radio_proc,	136,180,	69,	15,		2,	23,	0,		0,		1,	0,	"Custom",					NULL,NULL },
	{ eof_edit_proc,		205,177,	50,	20,		0,	0,	0,		0,		255,0,	eof_etext,					NULL,NULL },
	{ d_agup_text_proc,		16,	205,	100,8,		2,	23,	0,		0,		0,	0,	"Color scheme:",			NULL,NULL },
	{ d_agup_radio_proc,	16,	225,	100,15,		2,	23,	0,		0,		2,	0,	"Grayscale",				NULL,NULL },
	{ d_agup_radio_proc,	16,	245,	100,15,		2,	23,	0,		0,		2,	0,	"Color",					NULL,NULL },
	{ d_agup_check_proc,	136,205,	100,16,		2,	23,	0,		0,		1,	0,	"Note range:",				NULL,NULL },
	{ eof_edit_proc,		136,225,	40,	15,		2,	23,	0,		0,		3,	0,	eof_etext2,					NULL,NULL },
	{ d_agup_text_proc,		180,230,	15,	8,		2,	23,	0,		0,		0,	0,	"to",						NULL,NULL },
	{ eof_edit_proc,		196,225,	40,	15,		2,	23,	0,		0,		3,	0,	eof_etext3,					NULL,NULL },
	{ d_agup_check_proc,	136,270,	120,16,		2,	23,	0,		0,		1,	0,	"Avg freq (slow)",			NULL,NULL },
	{ d_agup_check_proc,	16,	270,	100,16,		2,	23,	0,		0,		1,	0,	"Log plot",					NULL,NULL },

	{ d_agup_button_proc,	16,	298,	68,	28,		2,	23,	'\r',	D_EXIT,	0,	0,	"OK",						NULL,NULL },
	{ d_agup_button_proc,	116,298,	68,	28,		2,	23,	0,		D_EXIT,	0,	0,	"Cancel",					NULL,NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_song_spectrogram_settings(void)
{
	int i;
	int prev_windowsize;
	char custom_windowsize;
	char is_dirty = 0;
	double newfreq;
	char prevchk;

	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	eof_color_dialog(eof_spectrogram_settings_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_spectrogram_settings_dialog);

	eof_spectrogram_settings_dialog[2].flags = eof_spectrogram_settings_dialog[3].flags = 0;
	if(eof_spectrogram_renderlocation == 0)
	{	//If fit into fretboard is active
		eof_spectrogram_settings_dialog[2].flags = D_SELECTED;
	}
	else
	{	//If fit into editor window is active
		eof_spectrogram_settings_dialog[3].flags = D_SELECTED;
	}

	eof_spectrogram_settings_dialog[5].flags = eof_spectrogram_settings_dialog[6].flags = 0;
	if(eof_spectrogram_renderleftchannel)
	{	//If the left channel is selected to be rendered
		eof_spectrogram_settings_dialog[5].flags = D_SELECTED;
	}
	if(eof_spectrogram_renderrightchannel)
	{	//If the left channel is selected to be rendered
		eof_spectrogram_settings_dialog[6].flags = D_SELECTED;
	}

	eof_spectrogram_settings_dialog[8].flags
		= eof_spectrogram_settings_dialog[9].flags
		= eof_spectrogram_settings_dialog[10].flags
		= eof_spectrogram_settings_dialog[11].flags
		= eof_spectrogram_settings_dialog[12].flags
		= 0;
	eof_etext[0] = '\0';

	custom_windowsize = 1;
	for(i=8;i<12;i++)
	{
		if(eof_spectrogram_windowsize == eof_spectrogram_settings_wsize[i-8])
		{
			eof_spectrogram_settings_dialog[i].flags = D_SELECTED;
			custom_windowsize = 0;
		}
	}
	if(custom_windowsize)
	{
		eof_spectrogram_settings_dialog[12].flags = D_SELECTED;
		(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "%d", eof_spectrogram_windowsize);
	}

	//Set up the color scheme
	eof_spectrogram_settings_dialog[15].flags = eof_spectrogram_settings_dialog[16].flags = 0;
	eof_spectrogram_settings_dialog[15 + eof_spectrogram_colorscheme].flags = D_SELECTED;

	//Set up the note range
	strncpy(eof_etext2, notefunc_freq_to_note(eof_spectrogram_startfreq), 10);
	strncpy(eof_etext3, notefunc_freq_to_note(eof_spectrogram_endfreq), 10);

	if(eof_spectrogram_userange)
		eof_spectrogram_settings_dialog[17].flags = D_SELECTED;

	if(eof_spectrogram_avgbins)
		eof_spectrogram_settings_dialog[21].flags = D_SELECTED;

	if(eof_spectrogram_logplot)
		eof_spectrogram_settings_dialog[22].flags = D_SELECTED;

	if(eof_popup_dialog(eof_spectrogram_settings_dialog, 0) == 23)
	{ //User clicked OK
		if(eof_spectrogram_settings_dialog[2].flags == D_SELECTED)
		{	//User selected to render into fretboard area
			eof_spectrogram_renderlocation = 0;
		}
		else
		{	//User selected to render into editor window
			eof_spectrogram_renderlocation = 1;
		}
		if(eof_spectrogram_settings_dialog[5].flags == D_SELECTED)
		{	//User selected to render the left channel
			eof_spectrogram_renderleftchannel = 1;
		}
		else
		{
			eof_spectrogram_renderleftchannel = 0;
		}
		if(eof_spectrogram_settings_dialog[6].flags == D_SELECTED)
		{	//User selected to render the right channel
			eof_spectrogram_renderrightchannel = 1;
		}
		else
		{
			eof_spectrogram_renderrightchannel = 0;
		}

		prev_windowsize = eof_spectrogram_windowsize;
		//Run through the window sizes
		for(i=8;i<12;i++)
		{
			if(eof_spectrogram_settings_dialog[i].flags == D_SELECTED)
			{
				eof_spectrogram_windowsize = eof_spectrogram_settings_wsize[i-8];
			}
		}
		//Check for the Other box
		if(eof_spectrogram_settings_dialog[12].flags == D_SELECTED)
		{
			eof_spectrogram_windowsize = atoi(eof_etext);
			if(eof_spectrogram_windowsize < 2)
			{	//eof_spectrogram_windowsize / 2 is used later and must evaluate to at least 1 to avoid malfunction
				eof_spectrogram_windowsize = 1024;
			}
		}
		eof_half_spectrogram_windowsize = (double)eof_spectrogram_windowsize / 2.0;	//Cache this value so it isn't calculated for every rendered column of the spectrogram

		//Recreate the spectrogram if we changed the window size
		if((eof_spectrogram_windowsize != prev_windowsize) && (eof_spectrogram != NULL))
		{
			eof_destroy_spectrogram(eof_spectrogram);
			eof_spectrogram = eof_create_spectrogram(eof_loaded_ogg_name);
		}

		//Run through the color options
		for(i=15;i<17;i++)
		{
			if(eof_spectrogram_settings_dialog[i].flags == D_SELECTED)
			{
				eof_spectrogram_colorscheme = i-15;
			}
		}

		//Parse the note names
		newfreq = notefunc_note_to_freq(eof_etext2);
		if((eof_spectrogram_startfreq < newfreq) || (eof_spectrogram_startfreq > newfreq))
		{	//If the returned value is different than the old value (floating point == and != comparisons are not considered reliable)
			is_dirty = 1;
		}
		eof_spectrogram_startfreq = newfreq;

		newfreq = notefunc_note_to_freq(eof_etext3);
		if((eof_spectrogram_endfreq < newfreq) || (eof_spectrogram_endfreq > newfreq))
		{	//If the returned value is different than the old value (floating point == and != comparisons are not considered reliable)
			is_dirty = 1;
		}
		eof_spectrogram_endfreq = newfreq;

		//Set the various checkboxes
		prevchk	= eof_spectrogram_userange;
		eof_spectrogram_userange = (eof_spectrogram_settings_dialog[17].flags == D_SELECTED);
		if(eof_spectrogram_userange != prevchk) { is_dirty = 1; }

		eof_spectrogram_avgbins = (eof_spectrogram_settings_dialog[21].flags == D_SELECTED);

		prevchk = eof_spectrogram_logplot;
		eof_spectrogram_logplot = (eof_spectrogram_settings_dialog[22].flags == D_SELECTED);
		if(eof_spectrogram_logplot != prevchk) { is_dirty = 1; }

		//Check if the various things that require a re-gen of the
		//px_to_freq table, and if so set the dirty flag
		if(is_dirty && (eof_spectrogram != NULL))
		{
			eof_spectrogram->px_to_freq.dirty = 1;
		}
	}
	eof_window_title_dirty = 1;
	eof_show_mouse(NULL);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	return 1;
}

DIALOG eof_catalog_entry_name_dialog[] =
{
	/* (proc)         (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)           (dp2) (dp3) */
	{ eof_window_proc,  0,   48,  314, 106, 2,   23,   0,      0,      0,   0,   "Edit catalog entry name",               NULL, NULL },
	{ d_agup_text_proc,    12,  84,  64,  8,   2,   23,   0,      0,      0,   0,   "Text:",         NULL, NULL },
	{ eof_edit_proc,    48,  80,  254, 20,  2,   23,   0,      0,      EOF_SECTION_NAME_LENGTH,   0,   eof_etext,           NULL, NULL },
	{ d_agup_button_proc,  67,  112, 84,  28,  2,   23,   '\r',   D_EXIT, 0,   0,   "OK",               NULL, NULL },
	{ d_agup_button_proc,  163, 112, 78,  28,  2,   23,   0,      D_EXIT, 0,   0,   "Cancel",           NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_catalog_edit_name(void)
{
	if((eof_song->catalog->entries > 0) && (eof_selected_catalog_entry < eof_song->catalog->entries) && !eof_music_catalog_playback)
	{
		eof_cursor_visible = 0;
		eof_render();
		eof_color_dialog(eof_catalog_entry_name_dialog, gui_fg_color, gui_bg_color);
		eof_conditionally_center_dialog(eof_catalog_entry_name_dialog);
		(void) ustrzcpy(eof_etext, sizeof(eof_etext), eof_song->catalog->entry[eof_selected_catalog_entry].name);
		if(eof_popup_dialog(eof_catalog_entry_name_dialog, 2) == 3)	//User hit OK
		{
			if(ustrcmp(eof_song->catalog->entry[eof_selected_catalog_entry].name, eof_etext))	//If the updated string (eof_etext) is different
			{
				eof_prepare_undo(EOF_UNDO_TYPE_NONE);
				(void) ustrzcpy(eof_song->catalog->entry[eof_selected_catalog_entry].name, sizeof(eof_song->catalog->entry[0].name), eof_etext);
			}
		}
	}
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(screen);
	return D_O_K;
}

int eof_menu_song_legacy_view(void)
{
	if(!eof_track_is_pro_guitar_track(eof_song, eof_selected_track))
		return 1;	//Do not allow this function to run unless a pro guitar track is active

	if(eof_legacy_view)
	{
		eof_legacy_view = 0;
		eof_song_proguitar_menu[0].flags = 0;	//Song>Pro Guitar>Enable legacy view
		eof_scale_fretboard(0);	//Recalculate the 2D screen positioning based on the current track
	}
	else
	{
		eof_legacy_view = 1;
		eof_song_proguitar_menu[0].flags = D_SELECTED;
		eof_scale_fretboard(5);	//Recalculate the 2D screen positioning based on a 5 lane track
	}
	eof_window_title_dirty = 1;
	return 1;
}

void eof_set_percussion_cue(int cue_number)
{
	if((cue_number < 27) || (cue_number > 46))
	{	//If the cue number is out of bounds
		cue_number = 27;	//Reset to cowbell
	}

	switch(cue_number)
	{
		case 27:
			eof_sound_chosen_percussion = eof_sound_cowbell;
		break;
		case 28:
			eof_sound_chosen_percussion = eof_sound_triangle1;
		break;
		case 29:
			eof_sound_chosen_percussion = eof_sound_triangle2;
		break;
		case 30:
			eof_sound_chosen_percussion = eof_sound_tambourine1;
		break;
		case 31:
			eof_sound_chosen_percussion = eof_sound_tambourine2;
		break;
		case 32:
			eof_sound_chosen_percussion = eof_sound_tambourine3;
		break;
		case 33:
			eof_sound_chosen_percussion = eof_sound_woodblock1;
		break;
		case 34:
			eof_sound_chosen_percussion = eof_sound_woodblock2;
		break;
		case 35:
			eof_sound_chosen_percussion = eof_sound_woodblock3;
		break;
		case 36:
			eof_sound_chosen_percussion = eof_sound_woodblock4;
		break;
		case 37:
			eof_sound_chosen_percussion = eof_sound_woodblock5;
		break;
		case 38:
			eof_sound_chosen_percussion = eof_sound_woodblock6;
		break;
		case 39:
			eof_sound_chosen_percussion = eof_sound_woodblock7;
		break;
		case 40:
			eof_sound_chosen_percussion = eof_sound_woodblock8;
		break;
		case 41:
			eof_sound_chosen_percussion = eof_sound_woodblock9;
		break;
		case 42:
			eof_sound_chosen_percussion = eof_sound_woodblock10;
		break;
		case 43:
			eof_sound_chosen_percussion = eof_sound_clap1;
		break;
		case 44:
			eof_sound_chosen_percussion = eof_sound_clap2;
		break;
		case 45:
			eof_sound_chosen_percussion = eof_sound_clap3;
		break;
		case 46:
			eof_sound_chosen_percussion = eof_sound_clap4;
		break;

		default:
		break;
	}
	eof_selected_percussion_cue = cue_number;
}

void eof_seek_by_grid_snap(int dir)
{
	unsigned long adjustedpos = EOF_SEEK_POS;	//Find the actual chart position
	unsigned long originalpos = adjustedpos;
	unsigned long target = 0;

	if(!eof_find_grid_snap(adjustedpos, dir, &target))
	{	//If the seek position couldn't be found
		return;
	}
	eof_set_seek_position(target + eof_av_delay);	//Seek to the position that was determined to be the previous/next grid snap position

	if((eof_input_mode == EOF_INPUT_FEEDBACK) && (KEY_EITHER_SHIFT))
	{
		eof_shift_used = 1;	//Track that the SHIFT key was used
		if(eof_seek_selection_start == eof_seek_selection_end)
		{	//If this begins a seek selection
			eof_update_seek_selection(originalpos, EOF_SEEK_POS, 0);
		}
		else
		{
			eof_update_seek_selection(eof_seek_selection_start, EOF_SEEK_POS, 0);
		}
	}
	eof_feedback_input_mode_update_selected_beat();	//Update the selected beat and measure if Feedback input mode is in use
}

int eof_menu_song_seek_previous_grid_snap(void)
{
	eof_seek_by_grid_snap(-1);
	return 1;
}

int eof_menu_song_seek_next_grid_snap(void)
{
	eof_seek_by_grid_snap(1);
	return 1;
}

int eof_menu_song_seek_previous_anchor(void)
{
	unsigned long b;

	if(!eof_song)
		return 1;

	b = eof_get_beat(eof_song, EOF_SEEK_POS);
	if(!eof_beat_num_valid(eof_song, b))
		return 1;	//If the beta containing the seek position was not identified, return immediately

	if((eof_song->beat[b]->pos < EOF_SEEK_POS) && (eof_song->beat[b]->flags & EOF_BEAT_FLAG_ANCHOR))
	{	//If the seek position is within (but not at the start of) a beat that is an anchor
		eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);	//Seek to that beat
	}
	else
	{
		while(b > 0)
		{	//While there's a previous beat
			b--;	//Iterate to that beat
			if(eof_song->beat[b]->flags & EOF_BEAT_FLAG_ANCHOR)
			{	//If this beat is an anchor
				eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);	//Seek to that beat
				break;	//Break from loop
			}
		}
	}

	return 1;
}

int eof_menu_song_seek_next_anchor(void)
{
	unsigned long b;

	if(!eof_song)
		return 1;

	if(EOF_SEEK_POS < eof_song->beat[0]->pos)
	{	//If the seek position is before the first beat
		eof_set_seek_position(eof_song->beat[0]->pos + eof_av_delay);	//Seek to the first beat
	}
	else
	{
		b = eof_get_beat(eof_song, EOF_SEEK_POS);

		if(eof_beat_num_valid(eof_song, b))
		{	//If the beat containing the seek position was identified
			b++;	//Iterate to the next beat
			while(eof_beat_num_valid(eof_song, b))
			{	//While that next beat was found
				if(eof_song->beat[b]->flags & EOF_BEAT_FLAG_ANCHOR)
				{	//If this beat is an anchor
					eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);	//Seek to that beat
					break;	//Break from loop
				}
				b++;	//Iterate to the next beat
			}
		}
	}

	return 1;
}

int eof_menu_song_seek_first_beat(void)
{
	if(!eof_song)
		return 1;

	eof_set_seek_position(eof_song->beat[0]->pos + eof_av_delay);

	return 1;
}

int eof_menu_song_seek_previous_beat(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);

	if(!eof_song)
		return 1;

	if(eof_beat_num_valid(eof_song, b) && (b > 0))
	{
		if(eof_song->beat[b]->pos == EOF_SEEK_POS)
		{
			eof_set_seek_position(eof_song->beat[b - 1]->pos + eof_av_delay);
		}
		else
		{
			eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);
		}
	}
	else
	{
		eof_set_seek_position(eof_song->beat[0]->pos + eof_av_delay);
	}

	return 1;
}

int eof_menu_song_seek_next_beat(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);

	if(!eof_song)
		return 1;

	if(EOF_SEEK_POS < eof_song->beat[0]->pos)
	{	//If the seek position is before the first beat marker
		eof_set_seek_position(eof_song->beat[0]->pos + eof_av_delay);	//Seek to the first beat's position
	}
	else if(b < eof_song->beats - 1)
	{	//If the seek position is before the last beat marker
		eof_set_seek_position(eof_song->beat[b + 1]->pos + eof_av_delay);	//Seek to the next beat's position
	}

	return 1;
}

int eof_menu_song_seek_previous_measure(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);
	unsigned num = 0, ctr;
	unsigned long originalpos = EOF_SEEK_POS;

	if(!eof_song)
		return 1;

	while(eof_beat_num_valid(eof_song, b))
	{	//For each beat at or before the current seek position
		if(eof_get_ts(eof_song, &num, NULL, b) == 1)
		{	//If this beat has a time signature change
			break;	//Break from the loop
		}
		if(!b)
			break;	//If there are no previous beat, break from loop
		b--;	//Otherwise check the previous beat during the next loop
	}
	if(!eof_beat_num_valid(eof_song, b))
	{	//If no time signature was found
		num = 4;	//Assume 4/4
	}
	for(ctr = 0; ctr < num; ctr++)
	{	//Seek backward by a number of beats equal to the TS numerator
		(void) eof_menu_song_seek_previous_beat();
	}
	if(eof_input_mode == EOF_INPUT_FEEDBACK)
	{	//If Feedback input method is in effect
		if(KEY_EITHER_SHIFT)
		{	//If the user held the SHIFT key down, update the seek selection
			eof_shift_used = 1;	//Track that the SHIFT key was used
			if(eof_seek_selection_start == eof_seek_selection_end)
			{	//If this begins a seek selection
				eof_update_seek_selection(originalpos, EOF_SEEK_POS, 0);
			}
			else
			{
				eof_update_seek_selection(eof_seek_selection_start, EOF_SEEK_POS, 0);
			}
		}
	}
	eof_feedback_input_mode_update_selected_beat();	//Update the selected beat and measure if Feedback input mode is in use
	return 1;
}

int eof_menu_song_seek_next_measure(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);
	unsigned num = 0, ctr;
	unsigned long originalpos = EOF_SEEK_POS;

	if(!eof_song)
		return 1;

	while(eof_beat_num_valid(eof_song, b))
	{	//For each beat at or before the current seek position
		if(eof_get_ts(eof_song, &num, NULL, b) == 1)
		{	//If this beat has a time signature change
			break;	//Break from the loop
		}
		if(!b)
			break;	//If there are no previous beat, break from loop
		b--;	//Otherwise check the previous beat during the next loop
	}
	if(!eof_beat_num_valid(eof_song, b))
	{	//If no time signature was found
		num = 4;	//Assume 4/4
	}
	for(ctr = 0; ctr < num; ctr++)
	{	//Seek backward by a number of beats equal to the TS numerator
		(void) eof_menu_song_seek_next_beat();
	}
	if(eof_input_mode == EOF_INPUT_FEEDBACK)
	{	//If Feedback input method is in effect
		if(KEY_EITHER_SHIFT)
		{	//If the user held the SHIFT key down, update the seek selection
			eof_shift_used = 1;	//Track that the SHIFT key was used
			if(eof_seek_selection_start == eof_seek_selection_end)
			{	//If this begins a seek selection
				eof_update_seek_selection(originalpos, EOF_SEEK_POS, 0);
			}
			else
			{
				eof_update_seek_selection(eof_seek_selection_start, EOF_SEEK_POS, 0);
			}
		}
	}
	eof_feedback_input_mode_update_selected_beat();	//Update the selected beat and measure if Feedback input mode is in use
	return 1;
}

int eof_menu_song_seek_previous_ts_change(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);

	if(!eof_song)
		return 1;

	while(eof_beat_num_valid(eof_song, b))
	{	//For each beat at or before the current seek position
		if(eof_get_ts(eof_song, NULL, NULL, b) == 1)
		{	//If this beat has a time signature change
			if(eof_song->beat[b]->pos < EOF_SEEK_POS)
			{	//If this beat is before the existing seek position
				break;	//Break from the loop
			}
		}
		if(!b)
			break;	//If there are no previous beat, break from loop
		b--;	//Otherwise check the previous beat during the next loop
	}

	if(eof_beat_num_valid(eof_song, b))
	{	//If a time signature change was found
		eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);
		eof_feedback_input_mode_update_selected_beat();	//Update the selected beat and measure if Feedback input mode is in use
	}

	return 1;
}

int eof_menu_song_seek_next_ts_change(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);

	if(!eof_song)
		return 1;

	while(eof_beat_num_valid(eof_song, b))
	{	//For each beat at or before the current seek position
		if(eof_get_ts(eof_song, NULL, NULL, b) == 1)
		{	//If this beat has a time signature change
			if(eof_song->beat[b]->pos > EOF_SEEK_POS)
			{	//If this beat is after the existing seek position
				break;	//Break from the loop
			}
		}
		b++;	//Check next beat
	}

	if(eof_beat_num_valid(eof_song, b))
	{	//If a time signature change was found
		eof_set_seek_position(eof_song->beat[b]->pos + eof_av_delay);
		eof_feedback_input_mode_update_selected_beat();	//Update the selected beat and measure if Feedback input mode is in use
	}

	return 1;
}

int eof_menu_previous_chord_result(void)
{
	if(eof_enable_chord_cache && (eof_chord_lookup_count > 1))
	{	//If an un-named note is selected and it has at least two chord matches
		if(eof_selected_chord_lookup)
		{	//If any except the first lookup is selected for display
			eof_selected_chord_lookup--;
		}
		else
		{	//Otherwise cycle to the last lookup
			eof_selected_chord_lookup = eof_chord_lookup_count - 1;
		}
	}
	return 1;
}

int eof_menu_next_chord_result(void)
{
	if(eof_enable_chord_cache && (eof_chord_lookup_count > 1))
	{	//If an un-named note is selected and it has at least two chord matches
		eof_selected_chord_lookup++;
		if(eof_selected_chord_lookup >= eof_chord_lookup_count)
		{	//If the selected chord number exceeded the number of chord matches
			eof_selected_chord_lookup = 0;	//Revert to showing the first match
		}
	}
	return 1;
}

int eof_menu_song_raw_MIDI_tracks(void)
{
	eof_cursor_visible = 0;
	eof_render();
	eof_color_dialog(eof_raw_midi_tracks_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_raw_midi_tracks_dialog);
	eof_MIDI_track_list_to_enumerate = eof_song->midi_data_head;	//This is the list that the dialog should enumerate
	if(eof_popup_dialog(eof_raw_midi_tracks_dialog, 0) == 5)
	{	//User clicked done
	}
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(NULL);
	return 1;
}

DIALOG eof_raw_midi_tracks_dialog[] =
{
	/* (proc)            (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)            (dp2) (dp3) */
	{ eof_window_proc,0,   48,  500, 232, 2,   23,  0,    0,      0,   0,   "Stored MIDI tracks",    NULL, NULL },
	{ d_agup_list_proc,  12,  84,  400, 138, 2,   23,  0,    0,      0,   0,   (void *)eof_raw_midi_tracks_list,NULL, NULL },
	{ d_agup_push_proc,  425, 84,  68,  28,  2,   23,  'a',  D_EXIT, 0,   0,   "&Add",         NULL, (void *)eof_raw_midi_dialog_add },
//	{ d_agup_push_proc,  425, 124, 68,  28,  2,   23,  'd',  D_EXIT, 0,   0,   "&Desc",        NULL, eof_raw_midi_dialog_desc },
	{ d_agup_push_proc,  425, 164, 68,  28,  2,   23,  'l',  D_EXIT, 0,   0,   "De&lete",      NULL, (void *)eof_raw_midi_dialog_delete },
	{ d_agup_button_proc,12,  235, 240, 28,  2,   23,  '\r', D_EXIT, 0,   0,   "Done",         NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

struct eof_MIDI_data_track * eof_MIDI_track_list_to_enumerate;
char * eof_raw_midi_tracks_list(int index, int * size)
{
	struct eof_MIDI_data_track *trackptr;
	unsigned long ctr;

	if(index < 0)
	{	//Return a count of the number of tracks
		if(!size)
			return NULL;	//Invalid parameter

		if(!eof_MIDI_track_list_to_enumerate)
		{
			*size = 0;
			return NULL;
		}

		for(ctr = 0, trackptr = eof_MIDI_track_list_to_enumerate; trackptr != NULL; ctr++, trackptr = trackptr->next);	//Count the number of tracks in this list
		if(ctr > 0)
		{	//If there is at least stored MIDI track
			eof_raw_midi_tracks_dialog[3].flags = 0;	//Enable the Delete button
		}
		else
		{
			eof_raw_midi_tracks_dialog[3].flags = D_DISABLED;
		}
		*size = ctr;
	}
	else
	{
		if(!eof_MIDI_track_list_to_enumerate)
			return eof_raw_midi_track_error;

		for(ctr = 0, trackptr = eof_MIDI_track_list_to_enumerate; (trackptr != NULL) && (ctr < (unsigned long)index); ctr++, trackptr = trackptr->next);	//Seek to the appropriate track link
		if(!trackptr)
			return eof_raw_midi_track_error;

		return trackptr->trackname;
	}
	return NULL;
}

int eof_raw_midi_dialog_delete(DIALOG * d)
{
	struct eof_MIDI_data_track *trackptr, *prevptr = NULL, *tempptr;
	unsigned long ctr;

	if(!d)
	{	//Satisfy Splint by checking value of d
		return D_O_K;
	}
	if(!eof_song->midi_data_head)
	{	//If there are no stored MIDI tracks
		return D_O_K;
	}
	if(eof_raw_midi_tracks_dialog[1].d1 < 0)
	{	//If there isn't a valid selection
		return D_O_K;
	}
	for(ctr = 0, trackptr = eof_song->midi_data_head; trackptr != NULL; ctr++, trackptr = trackptr->next)
	{	//For each stored MIDI track
		if((unsigned long)eof_raw_midi_tracks_dialog[1].d1 == ctr)
		{	//If this is the track to be removed
			eof_prepare_undo(EOF_UNDO_TYPE_NONE);
			tempptr = trackptr->next;
			if(trackptr->trackname)
				free(trackptr->trackname);
			if(trackptr->description)
				free(trackptr->description);
			eof_MIDI_empty_event_list(trackptr->events);
			free(trackptr);

			if(prevptr)
			{	//If there was a previous pointer
				prevptr->next = tempptr;	//It will point to the next link
			}
			else
			{	//The head link was just deleted
				eof_song->midi_data_head = tempptr;	//The new head link is the one that follows the deleted link
				eof_MIDI_track_list_to_enumerate = tempptr;	//Update the head pointer used by eof_raw_midi_tracks_list()
			}
			if(!tempptr)
			{	//If the last list entry was deleted
				eof_raw_midi_tracks_dialog[1].d1--;	//Re-select the new last entry in the list
			}
			(void) object_message(&eof_raw_midi_tracks_dialog[1], MSG_DRAW, 0);	//Redraw the tracks list
			return D_O_K;
		}
		prevptr = trackptr;	//Keep track of this so the next link's previous link is known
	}
	return D_O_K;
}

DIALOG eof_raw_midi_add_track_dialog[] =
{
	/* (proc)            (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)            (dp2) (dp3) */
	{ eof_window_proc, 0,  48,  500, 232, 2,   23,  0,    0,      0,   0,   "Select MIDI track to import",    NULL, NULL },
	{ d_agup_list_proc,  12,  84,  400, 138, 2,   23,  0,    0,      0,   0,   (void *)eof_raw_midi_tracks_list,NULL, NULL },
	{ d_agup_push_proc,  12,  235, 68,  28,  2,   23,  'i',  D_EXIT, 0,   0,   "&Import",      NULL, (void *)eof_raw_midi_track_import },
	{ d_agup_button_proc,120, 235, 68,  28,  2,   23,  '\r', D_EXIT, 0,   0,   "Done",         NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_raw_midi_track_import(DIALOG * d)
{
	unsigned long ctr;
	struct eof_MIDI_data_track *ptr, *selected = NULL, *prev = NULL;
	char canceled = 0;
	int junk;

	if(!eof_parsed_MIDI || !eof_song || !d || (eof_raw_midi_add_track_dialog[1].d1 < 0))
		return D_O_K;

	//Find the selected track in the linked list
	for(ctr = 0, ptr = eof_parsed_MIDI; ptr != NULL; ctr++, ptr = ptr->next)
	{	//For each track in the user-selected MIDI
		if((eof_raw_midi_add_track_dialog[1].d1 > 0) && ((unsigned long)eof_raw_midi_add_track_dialog[1].d1 - 1 == ctr))
		{	//If the next track is the one to import
			prev = ptr;	//Keep track of the link prior to the one that is kept (for modifying the linked list)
		}
		else if((unsigned long)eof_raw_midi_add_track_dialog[1].d1 == ctr)
		{	//If this is the track to import
			selected = ptr;	//Keep track of the link that is to be kept
			break;
		}
	}
	if(!selected)
	{	//If the link wasn't found for some reason
		return D_O_K;	//Error
	}

	//Validate the user's selection
	if(!selected->trackname)
	{	//If this track has no name, don't allow it to be imported
		selected = NULL;
		canceled = 1;
	}
	else if((selected->timedivision) || !ustricmp(selected->trackname, "BEAT"))
	{	//If the user selected the tempo track or the beat track
		allegro_message("Import of this track is not allowed because it is written during save");
		selected = NULL;
		canceled = 1;
	}
	else if(!ustricmp(selected->trackname, "EVENTS"))
	{
		eof_clear_input();
		if(alert("Warning:  This track contains the chart's text events.", "Importing it will cause it to replace the project's events track", "in the MIDI created during save.  Continue?", "&Yes", "&No", 'y', 'n') != 1)
		{	//If user did not opt to override the project's events track with that of the external MIDI
			selected = NULL;
			canceled = 1;
		}
	}
	else
	{
		for(ctr = 0; ctr < EOF_TRACKS_MAX; ctr++)
		{	//For each of EOF's supported tracks
			if(!ustricmp(selected->trackname, eof_midi_tracks[ctr].name))
			{	//If the user selected a track with a name that EOF natively supports
				eof_clear_input();
				if(alert("Warning:  This is a track supported natively by EOF.", "Importing it will cause it to replace the project's related track", "in the MIDI created during save.  Continue?", "&Yes", "&No", 'y', 'n') != 1)
				{	//If user did not opt to override the project's native track with that of the external MIDI
					selected = NULL;
					canceled = 1;
				}
				break;
			}
		}
	}
	if(!canceled)
	{
		struct eof_MIDI_data_track *prevptr = NULL, *next = NULL;
		for(ptr = eof_song->midi_data_head; ptr != NULL; ptr = ptr->next)
		{	//For each MIDI track already being stored in the project
			next = ptr->next;
			if(!ustricmp(selected->trackname, ptr->trackname))
			{	//If the user selected a track with a name matching a track already being stored in the project
				eof_clear_input();
				if(alert("A track with this name is already being stored:", selected->trackname, "Replace it?", "&Yes", "&No", 'y', 'n') != 1)
				{	//If the user declined to replace the previously-stored track with the newly-selected track
					selected = NULL;
					canceled = 1;
				}
				else
				{	//Remove the existing track
					if(!eof_raw_midi_track_undo_made)
					{	//If an undo state hasn't already been made
						eof_prepare_undo(EOF_UNDO_TYPE_NONE);
						eof_raw_midi_track_undo_made = 1;
					}
					if(ptr->trackname)
						free(ptr->trackname);
					if(ptr->description)
						free(ptr->description);
					eof_MIDI_empty_event_list(ptr->events);
						free(ptr);
					if(prevptr)
					{	//If there was a previous pointer
						prevptr->next = next;	//It will point to the next link
					}
					else
					{	//The head link was just deleted
						if(eof_MIDI_track_list_to_enumerate == eof_song->midi_data_head)
						{	//If the calling function was enumerating this list
							eof_MIDI_track_list_to_enumerate = next;	//It needs to have the updated head pointer
						}
						eof_song->midi_data_head = next;	//The new head link is the one that follows the deleted link
					}
				}
				break;
			}
			prevptr = ptr;	//Keep track of this so the next link's previous link is known
		}
	}

//Remove the selected track from the linked list, add it to the project and redraw eof_raw_midi_add_track_dialog
	if(canceled || !selected)
		return D_O_K;	//If the user canceled or didn't select a track, return immediately

	if(!eof_raw_midi_track_undo_made)
	{	//If any undo state wasn't already made
		eof_prepare_undo(EOF_UNDO_TYPE_NONE);
		eof_raw_midi_track_undo_made = 1;
	}
	if(prev)
	{	//If there was a link before the one that was imported into the project
		prev->next = selected->next;	//It points forward to what this link points forward to
	}
	else
	{	//Otherwise the next link becomes the new head of the list
		if(eof_MIDI_track_list_to_enumerate == eof_parsed_MIDI)
		{	//If the calling dialog was enumerating the list of tracks parsed in the MIDI
			eof_MIDI_track_list_to_enumerate = selected->next;	//Update the list to reflect the new head
		}
		eof_parsed_MIDI = selected->next;
	}
	selected->next = NULL;
	eof_MIDI_add_track(eof_song, selected);
	(void) dialog_message(eof_raw_midi_add_track_dialog, MSG_DRAW, 0, &junk);	//Redraw the dialog since the list's contents have changed

	return D_O_K;
}

int eof_raw_midi_dialog_add(DIALOG * d)
{
	char * returnedfn;
	char tempfilename[1024] = {0};
	MIDI * eof_work_midi = NULL;
	struct eof_MIDI_data_track *tail = NULL, *ptr, *next;
	unsigned long ctr;
	int junk;

	if(!d)
	{	//Satisfy Splint by checking value of d
		return D_O_K;
	}
	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	returnedfn = ncd_file_select(0, eof_last_eof_path, "Import raw MIDI track", eof_filter_midi_files);
	eof_clear_input();
	if(returnedfn)
	{	//If the user selected a file
		int delay;

		eof_log("\tImporting raw MIDI track", 1);

//Have user browse for a MIDI/RBA file
		if(!ustricmp(get_extension(returnedfn), "rba"))
		{	//If the selected file has a .rba extension, extract the MIDI file
			(void) replace_filename(tempfilename, returnedfn, "eof_rba_import.tmp", sizeof(tempfilename));
			if(eof_extract_rba_midi(returnedfn,tempfilename) == 0)
			{	//If this was an RBA file and the MIDI was extracted successfully
				eof_work_midi = load_midi(tempfilename);	//Buffer extracted MIDI file
				(void) delete_file(tempfilename);	//Delete temporary file
			}
		}
		else
		{	//Buffer MIDI file
			eof_work_midi = load_midi(returnedfn);
		}
		if(!eof_work_midi)
		{
			allegro_message("Error:  Invalid MIDI file");
			(void) dialog_message(eof_raw_midi_tracks_dialog, MSG_DRAW, 0, &junk);	//Redraw the Manage raw MIDI tracks dialog
			return 0;
		}

//Parse the MIDI delay from song.ini if it exists in the same folder as the MIDI
		(void) replace_filename(tempfilename, returnedfn, "song.ini", sizeof(tempfilename));
		set_config_file(tempfilename);
		delay = get_config_int("song", "delay", 0);
		if(delay)
		{	//If a nonzero delay was read from song.ini
			(void) snprintf(tempfilename, sizeof(tempfilename) - 1, "%d", delay);
			eof_clear_input();
			if(alert("Import this MIDI delay from song.ini?", tempfilename, NULL, "&Yes", "&No", 'y', 'n') != 1)
			{	//If the user declined using the MIDI delay from the MIDI's song.ini file
				delay = 0;	//Set the delay back to 0
			}
		}

//Build a linked list of track information
		eof_parsed_MIDI = NULL;
		for(ctr = 0; ctr < MIDI_TRACKS; ctr++)
		{
			if(!eof_work_midi->track[ctr].data)
				continue;	//If this buffered MIDI track is not populated, skip it

			ptr = eof_get_raw_MIDI_data(eof_work_midi, ctr, delay);
			if(!ptr)
			{	//If the track was not read
				allegro_message("Error parsing MIDI track");
				(void) dialog_message(eof_raw_midi_tracks_dialog, MSG_DRAW, 0, &junk);	//Redraw the Manage raw MIDI tracks dialog
				return 0;
			}
			if(!ptr->trackname)
			{	//If the track has no name
				eof_MIDI_empty_track_list(ptr);	//Delete it
			}
			else
			{	//Add the track to the list
				if(eof_parsed_MIDI == NULL)
				{	//If the list is empty
					eof_parsed_MIDI = ptr;	//The new link is now the first link in the list
				}
				else if(tail != NULL)
				{	//If there is already a link at the end of the list
					tail->next = ptr;	//Point it forward to the new link
				}
				tail = ptr;	//The new link is the new tail of the list
			}
		}

//Launch dialog to allow the user to import one or more tracks
		eof_raw_midi_track_undo_made = 0;
		eof_MIDI_track_list_to_enumerate = eof_parsed_MIDI;	//eof_raw_midi_tracks_list() will enumerate this list
		eof_clear_input();
		eof_cursor_visible = 0;
		eof_render();
		eof_color_dialog(eof_raw_midi_add_track_dialog, gui_fg_color, gui_bg_color);
		eof_conditionally_center_dialog(eof_raw_midi_add_track_dialog);
		(void) eof_popup_dialog(eof_raw_midi_add_track_dialog, 0);
		eof_cursor_visible = 1;
		eof_pen_visible = 1;
		eof_show_mouse(NULL);

//Remove all tracks (that weren't stored) from memory
		for(ptr = eof_parsed_MIDI; ptr != NULL; ptr = next)
		{	//For each track stored from the user-selected MIDI
			next = ptr->next;
			if(ptr->trackname)
				free(ptr->trackname);
			if(ptr->description)
				free(ptr->description);
			eof_MIDI_empty_event_list(ptr->events);
			free(ptr);
		}
	}//If the user selected a file
	eof_MIDI_track_list_to_enumerate = eof_song->midi_data_head;	//This is the list that the dialog should enumerate
	(void) dialog_message(eof_raw_midi_tracks_dialog, MSG_DRAW, 0, &junk);	//Redraw the Manage raw MIDI tracks dialog
	return 0;
}

DIALOG eof_seek_beat_measure_dialog[] =
{
	/* (proc) 		        (x)	(y)	(w)	(h)	(fg) (bg) (key) (flags)	(d1)(d2)(dp)						(dp2) (dp3) */
	{ eof_window_proc,  	0,	48,	180,157,2,   23,  0,    0,      0,	0,	"Seek to beat/measure",	NULL, NULL },
	{ d_agup_text_proc,		16,	80,	64,	8,	2,   23,  0,    0,      0,	0,	"Seek to:",				NULL, NULL },
	{ d_agup_radio_proc,	16,	100,110,15,	2,   23,  0,    0,      0,	0,	eof_etext,				NULL, NULL },
	{ d_agup_radio_proc,	16,	120,160,15,	2,   23,  0,    0,      0,	0,	eof_etext2,				NULL, NULL },
	{ d_agup_text_proc,		16,	140,80,16,	2,   23,  0,    0,		1,	0,	"Number:",				NULL, NULL },
	{ eof_custom_seek_beat_measure_edit_proc,70,140,66,20,2,23,0,D_GOTFOCUS,4,0,eof_etext3,			"1234567890", NULL },
	{ d_agup_button_proc,	16,	164,68,	28,	2,   23,  '\r',	D_EXIT, 0,	0,	"OK",             		NULL, NULL },
	{ d_agup_button_proc,	96, 164,68,	28,	2,   23,  0,	D_EXIT, 0,	0,	"Cancel",         		NULL, NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_custom_seek_beat_measure_edit_proc(int msg, DIALOG *d, int c)
{
	//Check ASCII code input
	if(msg == MSG_CHAR)
	{
		unsigned c2 = (c & 255);	//The lower 8 bits is the scan code of the key press

		if((c2 == 'b') || (c2 == 'B'))
		{	//The user pressed b
			eof_seek_beat_measure_dialog[2].flags = D_SELECTED;	//Select the beat radio button
			eof_seek_beat_measure_dialog[3].flags = 0;			//Clear the measure radio button
			(void) object_message(&eof_seek_beat_measure_dialog[2], MSG_DRAW, 0);		//Have Allegro redraw the radio buttons
			(void) object_message(&eof_seek_beat_measure_dialog[3], MSG_DRAW, 0);
			return D_USED_CHAR;	//Input processed
		}
		else if((c2 == 'm') || (c2 == 'M'))
		{	//The user pressed m
			eof_seek_beat_measure_dialog[3].flags = D_SELECTED;	//Select the measure radio button
			eof_seek_beat_measure_dialog[2].flags = 0;			//Clear the beat radio button
			(void) object_message(&eof_seek_beat_measure_dialog[2], MSG_DRAW, 0);		//Have Allegro redraw the radio buttons
			(void) object_message(&eof_seek_beat_measure_dialog[3], MSG_DRAW, 0);
			return D_USED_CHAR;	//Input processed
		}
	}

	return eof_verified_edit_proc(msg, d, c);	//Allow the rest of the input to be filtered normally
}

int eof_menu_song_seek_beat_measure(void)
{
	unsigned long measurecount;
	int retval, done = 0;
	static unsigned long lastselected = 3;	//By default, select the seek to measure option, which is probably going to be used more when using musical composition as a charting aid

	if(!eof_song)
		return 1;

	eof_cursor_visible = 0;
	eof_pen_visible = 0;
	eof_render();
	eof_color_dialog(eof_seek_beat_measure_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_seek_beat_measure_dialog);

	//Create the beat and measure strings
	eof_seek_beat_measure_dialog[2].flags = 0;	//Clear these so they can be selected/disabled below as applicable
	eof_seek_beat_measure_dialog[3].flags = 0;
	measurecount = eof_get_measure(0, 1);	//Count the number of measures
	eof_etext3[0] = '\0';	//Empty the input field
	(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "&Beat [0 - %lu]", eof_song->beats - 1);
	if(measurecount)
	{	//If there is at least one measure
		(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "&Measure [1 - %lu]", measurecount);
		eof_seek_beat_measure_dialog[3].flags = 0;	//Enable the measure radio button
	}
	else
	{
		(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "&Measure (no TS)");
		lastselected = 2;	//Have the beat option selected instead
		eof_seek_beat_measure_dialog[3].flags = D_DISABLED;	//Disable the measure radio button
	}
	if(lastselected == 2)
	{	//If the "beat" radio button was selected last time the menu was open
		eof_seek_beat_measure_dialog[2].flags = D_SELECTED;	//Ensure it's selected now
	}
	else
	{	//If the "measure" radio button was selected last time the menu was open
		eof_seek_beat_measure_dialog[3].flags = D_SELECTED;	//Ensure it's selected now
	}

	while(!done)
	{
		retval = eof_popup_dialog(eof_seek_beat_measure_dialog, 5);
		if(retval == 6)
		{	//User clicked OK
			unsigned long input = atol(eof_etext3);
			if(eof_seek_beat_measure_dialog[2].flags & D_SELECTED)
			{	//User opted to seek to a beat
				lastselected = 2;
				if(input < eof_song->beats)
				{	//The specified beat is valid
					eof_set_seek_position(eof_song->beat[input]->pos + eof_av_delay);
					done = 1;
				}
			}
			else
			{	//User opted to seek to a measure
				lastselected = 3;
				if(input && (input <= measurecount))
				{	//The specified measure is valid
					measurecount = eof_get_measure(input, 0);	//Get the beat number for the start of this measure
					eof_set_seek_position(eof_song->beat[measurecount]->pos + eof_av_delay);
					done = 1;
				}
			}
		}
		else if((retval == 7) || (retval == -1) || (retval == 5))
		{	//User clicked cancel (or pressed escape)
			done = 1;
		}
	}
	eof_show_mouse(NULL);
	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	return 1;
}

int eof_menu_song_disable_click_drag(void)
{
	if(eof_song)
		eof_song->tags->click_drag_disabled ^= 1;	//Toggle this boolean variable
	eof_window_title_dirty = 1;
	return 1;
}

int eof_menu_song_seek_catalog_entry(void)
{
	if(eof_song && eof_song->catalog->entries && (eof_selected_catalog_entry < eof_song->catalog->entries))
	{	//If a catalog entry is selected
		eof_set_seek_position(eof_song->catalog->entry[eof_selected_catalog_entry].start_pos + eof_av_delay);
	}
	return 1;
}

DIALOG eof_song_seek_timestamp_dialog[] =
{
	/* (proc)                 (x)  (y)  (w)  (h)  (fg) (bg)  (key)   (flags) (d1) (d2) (dp)       (dp2)             (dp3) */
	{ eof_window_proc,     0,   48,  314, 106, 2,   23,   0,      0,      0,   0,   "Seek to", NULL,             NULL },
	{ eof_verified_edit_proc, 12,  80,  254, 20,  2,   23,   0,      0,      15,  0,   eof_etext, "0123456789ms:.", NULL },
	{ d_agup_button_proc,     67,  112, 84,  28,  2,   23,   '\r',   D_EXIT, 0,   0,   "OK",      NULL,             NULL },
	{ d_agup_button_proc,     163, 112, 78,  28,  2,   23,   0,      D_EXIT, 0,   0,   "Cancel",  NULL,             NULL },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};

int eof_menu_song_seek_timestamp(void)
{
	unsigned long sum = 0, number = 0, digit, leadingzeroes = 0, index, nonzero = 0;
	char ch, invalid = 0, period = 0, colon = 0;
	char min_encountered = 0, sec_encountered = 0, ms_encountered = 0;

	if(!eof_song_loaded || !eof_song)
		return 1;	//Do not allow this function to run if a chart is not loaded

	eof_render();
	eof_color_dialog(eof_song_seek_timestamp_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_song_seek_timestamp_dialog);
	eof_etext[0] = '\0';	//Empty the input field

	if(eof_popup_dialog(eof_song_seek_timestamp_dialog, 1) == 2)
	{	//User clicked OK
		for(index = 0; eof_etext[index] != '\0'; index++)
		{	//For each character in the input field
			ch = eof_etext[index];	//Simplify

			if(isdigit(ch))
			{	//If this is a numerical character
				digit = ch - '0';	//Convert to numerical value
				number *= 10;		//Another digit means the previously read digits are worth ten times as much
				number += digit;	//Add to the value of this digit to the number being parsed
				if(period)
				{	//If tracking the number after a period, count any leading zeroes
					if(digit)
					{	//If this is a nonzero digit
						nonzero = 1;	//Track that there are no more leading zeroes after the period
					}
					else if(!nonzero)
					{	//If it's a zero digit and no nonzero digits have been encountered since the period
						leadingzeroes++;
						if(leadingzeroes > 2)
						{	//More than 2 leading zeroes is not valid
							invalid = 1;
							break;
						}
					}
				}
			}
			else
			{	//This is a separator
				if(period && (ch == 's') && (eof_etext[index + 1] == '\0'))
				{	//If this is a seconds separator that followed a period separator and is at the end of the input
					break;	//End the parsing since #.# will be treated as seconds anyway
				}
				period = 0;	//Reset these conditions
				colon = 0;
				if(ch == 'm')
				{	//Either minutes or milliseconds designation
					if(eof_etext[index + 1] == 's')
					{	//If there's another character and it is 's', it's a milliseconds designation
						if(ms_encountered)
						{	//If a milliseconds separator was already reached, the timestamp is invalid
							invalid = 1;
							break;
						}
						ms_encountered = 1;
						index++;	//Seek past the 's' for the next loop iteration
						sum += number;	//Add this number of milliseconds to the sum
						number = 0;	//Reset the value of the number being parsed
					}
					else
					{	//It's a minutes designation
						if(min_encountered)
						{	//If a minutes separator was already reached, the timestamp is invalid
							invalid = 1;
							break;
						}
						min_encountered = 1;
						sum += (number * 60000);	//Add this number of minutes' worth of milliseconds to the sum
						number = 0;	//Reset the value of the number being parsed
					}
				}
				else if((ch == 's') || (ch == '.'))
				{	//Seconds designation
					if(sec_encountered)
					{	//If a seconds separator was already reached, the timestamp is invalid
						invalid = 1;
						break;
					}
					sec_encountered = 1;
					if(ch == '.')
					{	//If this is a period
						if(ms_encountered)
						{	//The period removes the ability to separately specify milliseconds.  If a milliseconds separator was already reached, the timestamp is invalid
							invalid = 1;
							break;
						}
						ms_encountered = 1;
						period = 1;	//The next number that is parsed will have special handling unless it also has a separator
						leadingzeroes = nonzero = 0;	//Used to track the number of leading zeroes between a decimal and the next non-zero digit
					}
					sum += (number * 1000);		//Add this number of seconds' worth of milliseconds to the sum
					number = 0;	//Reset the value of the number being parsed
				}
				else if(ch == ':')
				{	//Minutes designation
					if(min_encountered)
					{	//If a minutes separator was already reached, the timestamp is invalid
						invalid = 1;
						break;
					}
					min_encountered = 1;
					if(sec_encountered)
					{	//If a seconds separator was already reached, the timestamp is invalid
						invalid = 1;
						break;
					}
					colon = 1;	//The next number that is parsed will be treated as seconds instead of milliseconds
					sum += (number * 60000);	//Add this number of minutes' worth of milliseconds to the sum
					number = 0;	//Reset the value of the number being parsed
				}
				else
				{	//Invalid character
					invalid = 1;
					break;
				}
			}
		}

		//Handle any remaining number that didn't end with a designation
		if(period)
		{	//If the previous number ended with a period separator, the remaining number is a variable fraction of a second
			if(number < 10)
			{	//A single digit number
				if(leadingzeroes == 2)
				{	//If there are two leading zeroes (#.00#), this single digit is the number of milliseconds
					sum += number;
				}
				else if(leadingzeroes == 1)
				{	//If there is one leading zero (#.0#), this single digit is tens of milliseconds
					sum+= (number * 10);
				}
				else
				{	//A single digit number after a period with no leading zeroes (#.#) is hundreds of milliseconds
					sum += (number * 100);
				}
			}
			else if(number < 100)
			{	//A two digit number
				if(leadingzeroes == 2)
				{	//Four digit designations (#.00##) are invalid
					invalid = 1;
				}
				else if(leadingzeroes == 1)
				{	//If there is one leading zero (#.0##), these two digits are the number of milliseconds
					sum += number;
				}
				else
				{	//A two digit number after a period (#.##) is tens of milliseconds
					sum += (number * 10);
				}
			}
			else if(number < 1000)
			{	//A three digit number
				if(leadingzeroes)
				{	//Four or more digit designations (#.00###) and (#.0###) are not valid
					invalid = 1;
				}
				else
				{	//A three digit number after a period (#.###) is milliseconds
					sum += number;
				}
			}
			else
			{	//Any other number of digits is not valid
				invalid = 1;
			}
		}
		else if(colon)
		{	//If the previous number ended with a colon separator, the remaining number is in seconds
			sum += (number * 1000);
		}
		else
		{	//Otherwise it's just the number of milliseconds
			sum += number;
		}
	}
	else
	{	//User cancelled
		invalid = 1;	//Avoid seeking
	}

	if(!invalid)
	{	//If the input was considered valid
		if(eof_song->beats > 0)
		{
			unsigned long lastbeat, lastpos;

			lastbeat = eof_song->beats - 1;
			lastpos = eof_song->beat[lastbeat]->pos + eof_get_beat_length(eof_song, lastbeat);
			if(sum <= lastpos)
			{	//If the specified timestamp is within the chart
				eof_set_seek_position(sum + eof_av_delay);	//Seek to the specified timestamp
			}
		}
	}

	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(NULL);
	return 1;
}

int eof_menu_song_seek_start_point(void)
{
	if(eof_song && (eof_song->tags->start_point != ULONG_MAX))
		eof_set_seek_position(eof_song->tags->start_point + eof_av_delay);	//If the start point is defined, seek to it

	return 1;
}

int eof_menu_song_seek_end_point(void)
{
	if(eof_song && (eof_song->tags->end_point != ULONG_MAX))
		eof_set_seek_position(eof_song->tags->end_point + eof_av_delay);	//If the end point is defined, seek to it

	return 1;
}

int eof_find_note_sequence(EOF_SONG *sp, unsigned long target_track, unsigned long target_start, unsigned long target_size, unsigned long input_track, unsigned long input_diff, unsigned long start_pos, char direction, unsigned long *hit_pos)
{
	long input_note, next_note, next_target_note = target_start, match_pos = 0;
	unsigned long match_count = 0;
	char start_found = 0, match;

	if(!sp || !hit_pos || (target_track >= sp->tracks) || (input_track >= sp->tracks))
		return 0;	//Return error

	//Find the first input note before/after the starting timestamp, depending on the search direction
	for(input_note = 0; input_note < eof_get_track_size(sp, input_track); input_note++)
	{	//For each note in the input track
		if(eof_get_note_type(sp, input_track, input_note) != input_diff)
			continue;	//If the note is not in the target difficulty, skip it

		if(direction < 0)
		{	//If searching for the previous match
			if(eof_get_note_pos(sp, input_track, input_note) < start_pos)
			{	//And this note is before the starting timestamp
				next_note = eof_track_fixup_next_note(sp, input_track, input_note);
				if((next_note < 0) || (eof_get_note_pos(sp, input_track, next_note) >= start_pos))
				{	//And there is no next note, or the next note is at or after the starting timestamp, this is the first note before the timestamp
					start_found = 1;
					break;
				}
			}
		}
		else
		{	//If searching for the next match
			if(eof_get_note_pos(sp, input_track, input_note) > start_pos)
			{	//And this is the first note after the starting timestamp
				start_found = 1;
				break;
			}
		}
	}

	//Search until the first/last note for a match, depending on the search direction
	while(start_found && (input_note < eof_get_track_size(sp, input_track)))
	{
		match = 0;
		if(!eof_note_compare(sp, input_track, input_note, target_track, next_target_note, 0))
		{	//If the next note of the target has been found, next pass of the loop will look for the next note in the target
			match = 1;
			if(!match_count)
			{	//The match was the first note in the target
				match_pos = input_note;	//Store the note number of the match
			}
			match_count++;	//Track the number of notes matched
			if(match_count == target_size)
			{	//If all notes in the target have been matched
				*hit_pos = eof_get_note_pos(sp, input_track, match_pos);	//Store the timestamp of the first note in the match
				return 1;	//Return match found
			}
			input_note = eof_track_fixup_next_note(sp, input_track, input_note);	//Next pass of the loop will examine the next note in the input
			next_target_note = eof_track_fixup_next_note(sp, target_track, next_target_note);	//Next pass of the loop will examine the next note in the target
			if((input_note < 0) || (next_target_note < 0))
			{	//If the input/target notes were exhausted during a partial match
				match = 0;	//This is not a match
			}
		}

		if(!match)
		{	//The note did not match, resume search starting from where the partial match began
			if(match_count != 0)
			{	//If a partial match had been found
				input_note = match_pos;	//Reset the input position to the start of the partial match
			}
			match_count = 0;
			if(direction < 0)
			{	//If searching for the previous match
				input_note = eof_track_fixup_previous_note(sp, input_track, input_note);	//Adjust the input position to the previous note
			}
			else
			{	//If searching for the next match
				input_note = eof_track_fixup_next_note(sp, input_track, input_note);		//Adjust the input position to the next note
			}
			next_target_note = target_start;	//Next pass of the loop will look for the first note in the target
		}
		if(input_note < 0)
		{	//If the input notes were exhausted
			return 0;	//Return no match found
		}
	}
	return 0;	//Return no match found
}

int eof_find_note_sequence_time_range(EOF_SONG *sp, unsigned long target_track, unsigned long target_diff, unsigned long target_start_pos, unsigned long target_end_pos, unsigned long input_track, unsigned long input_diff, unsigned long start_pos, char direction, unsigned long *hit_pos)
{
	unsigned long ctr, target_start = 0, target_size = 0, notepos;

	if(!sp || !hit_pos || (target_track >= sp->tracks) || (input_track >= sp->tracks))
		return 0;	//Return error

	//Find the first note and count the total number of notes within the specified time span
	for(ctr = 0; ctr < eof_get_track_size(sp, target_track); ctr++)
	{	//For each note in the target track
		if(eof_get_note_type(sp, target_track, ctr) == target_diff)
		{	//If the note is in the target difficulty
			notepos = eof_get_note_pos(sp, target_track, ctr);
			if((notepos >= target_start_pos) && (notepos <= target_end_pos))
			{	//If the note is within the target time span
				if(!target_size)
				{	//If this is the first note found in the time span
					target_start = ctr;	//Remember which note it was
				}
				target_size++;	//Count the number of notes found within the time span
			}
		}
	}

	if(!target_size)	//If there were no notes within the target time span
		return 0;	//Return no match found

	//Perform the search
	return eof_find_note_sequence(sp, target_track, target_start, target_size, input_track, input_diff, start_pos, direction, hit_pos);
}

int eof_menu_catalog_find(char direction)
{
	EOF_PHRASE_SECTION *entry;
	unsigned long hit_pos = 0;

	if(!eof_song || !eof_song->catalog->entries || (eof_selected_catalog_entry >= eof_song->catalog->entries))
		return 1;

	entry = &eof_song->catalog->entry[eof_selected_catalog_entry];	//Simplify the code below
	if(eof_find_note_sequence_time_range(eof_song, entry->flags, entry->difficulty, entry->start_pos, entry->end_pos, eof_selected_track, eof_note_type, EOF_SEEK_POS, direction, &hit_pos))
	{	//If a match was found
		eof_set_seek_position(hit_pos + eof_av_delay);	//Seek to the match position
	}
	return 1;
}

int eof_menu_catalog_find_prev(void)
{
	return eof_menu_catalog_find(-1);
}

int eof_menu_catalog_find_next(void)
{
	return eof_menu_catalog_find(1);
}

int eof_menu_catalog_toggle_full_width(void)
{
	eof_catalog_full_width ^= 1;	//Toggle this boolean variable

	return 1;
}

unsigned long eof_phrase_edit_timing_original_start;	//Track the start and end timestamps for the phrase whose timing is being edited, so they can be restored during radio button changes
unsigned long eof_phrase_edit_timing_original_end;
DIALOG eof_phrase_edit_timing_dialog[] =
{
	/* (proc)                         (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                  (dp2) (dp3) */
	{ eof_window_proc,  0,   0,   200, 228, 0,   0,   0,    0,      0,   0,   eof_etext3,           NULL, NULL },
	{ d_agup_text_proc,      12,  40,  60,  12,  0,   0,   0,    0,      0,   0,   "Start position (ms)",                NULL, NULL },
	{ eof_phrase_edit_timing_edit_proc,12,  56,  50,  20,  0,   0,   0,    0,      7,   0,   eof_etext,     "0123456789", NULL },
	{ d_agup_text_proc,       12,  88,  60,  12,  0,   0,   0,    0,      0,   0,   "End position (ms)",  NULL, NULL },
	{ eof_phrase_edit_timing_edit_proc,12,  104, 50,  20,  0,   0,   0,    0,      7,   0,   eof_etext2,     "0123456789", NULL },
	{ d_agup_text_proc,       12,  136,  60,  12,  0,   0,   0,    0,      0,   0,   "Seek pos defines",                NULL, NULL },
	{ eof_phrase_edit_timing_radio_proc,  12, 155, 60,  15,  2,   23,  0,  0,  0,   0,   "&Start",           (void *)6,    NULL },	//Use dp2 to store the object number, for use in eof_phrase_edit_timing_radio_proc()
	{ eof_phrase_edit_timing_radio_proc,  65, 155, 55,  15,  2,   23,  0,  0, 0,   0,   "&End",           (void *)7,    NULL },
	{ eof_phrase_edit_timing_radio_proc,  115, 155, 75,  15,  2,   23,  0, D_SELECTED,0,   0,   "&Neither", (void *)8,    NULL },
	{ d_agup_button_proc,    12,  188, 84,  28,  2,   23,  '\r', D_EXIT, 0,   0,   "OK",                 NULL, NULL },
	{ d_agup_button_proc,    110, 188, 78,  28,  2,   23,  0,    D_EXIT, 0,   0,   "Cancel",             NULL, NULL },
	{ d_agup_button_proc,    110, 56, 78,  28,  2,   23,  0,    D_EXIT, 0,   0,   "Copy",             NULL, NULL },
	{ NULL,                  0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                 NULL, NULL }
};

int eof_phrase_edit_timing_edit_proc(int msg, DIALOG *d, int c)
{
	int junk = 0;

	if(msg == MSG_CHAR)
	{
		char input_char = tolower(c & 0xFF);
		if((input_char == 's') && !(eof_phrase_edit_timing_dialog[6].flags & D_DISABLED))
		{	//User pressed S key and the Start radio button is not disabled
			eof_phrase_edit_timing_dialog[6].flags = D_SELECTED;	//Select the Start radio button
			eof_phrase_edit_timing_dialog[7].flags &= ~D_SELECTED;	//Unselect the End radio button (keeping any disabled status it may have)
			eof_phrase_edit_timing_dialog[8].flags = 0;			//Unselect the Neither radio button
			(void) object_message(&eof_phrase_edit_timing_dialog[6], MSG_CLICK, 0);	//Send click event to the Start radio button
			(void) dialog_message(eof_phrase_edit_timing_dialog, MSG_DRAW, 0, &junk);	//Redraw dialog
			return D_USED_CHAR;	//Drop the character
		}
		else if((input_char == 'e') && !(eof_phrase_edit_timing_dialog[7].flags & D_DISABLED))
		{	//User pressed E key and the End radio button is not disabled
			eof_phrase_edit_timing_dialog[6].flags &= ~D_SELECTED;	//Unselect the Start radio button (keeping any disabled status it may have)
			eof_phrase_edit_timing_dialog[7].flags = D_SELECTED;	//Select the End radio button
			eof_phrase_edit_timing_dialog[8].flags = 0;			//Unselect the Neither radio button
			(void) object_message(&eof_phrase_edit_timing_dialog[7], MSG_CLICK, 0);	//Send click event to the End radio button
			(void) dialog_message(eof_phrase_edit_timing_dialog, MSG_DRAW, 0, &junk);	//Redraw dialog
			return D_USED_CHAR;	//Drop the character
		}
		else if(input_char == 'n')
		{	//User pressed N key
			eof_phrase_edit_timing_dialog[6].flags &= ~D_SELECTED;	//Unselect the Start radio button (keeping any disabled status it may have)
			eof_phrase_edit_timing_dialog[7].flags &= ~D_SELECTED;	//Unselect the End radio button (keeping any disabled status it may have)
			eof_phrase_edit_timing_dialog[8].flags = D_SELECTED;		//Select the Neither radio button
			(void) object_message(&eof_phrase_edit_timing_dialog[8], MSG_CLICK, 0);	//Send click event to the Neither radio button
			(void) dialog_message(eof_phrase_edit_timing_dialog, MSG_DRAW, 0, &junk);	//Redraw dialog
			return D_USED_CHAR;	//Drop the character
		}
	}

	return eof_verified_edit_proc(msg, d, c);	//Allow the input character to be returned to the verified edit proc to filter characters as per usual
}

int eof_phrase_edit_timing_radio_proc(int msg, DIALOG *d, int c)
{
	uintptr_t selected_option;

	if(msg != MSG_CLICK)
		return d_agup_radio_proc(msg, d, c);	//If this isn't a click message, allow the input to be processed

	if(!d)	//If this pointer is NULL for any reason
		return d_agup_radio_proc(msg, d, c);	//Allow the input to be processed

	selected_option = (uintptr_t)d->dp2;	//Find out which radio button was clicked on
	if(selected_option == 6)
	{	//Start radio button
		eof_phrase_edit_timing_dialog[2].flags = D_DISABLED;	//Start position input field
		snprintf(eof_etext, sizeof(eof_etext) - 1, "%lu", EOF_SEEK_POS);	//Populate the start field with the current seek position
		eof_phrase_edit_timing_dialog[4].flags = 0;			//End position input field
		snprintf(eof_etext2, sizeof(eof_etext2) - 1, "%lu", eof_phrase_edit_timing_original_end);	//Populate the end field with the phrase's original end time
	}
	else if(selected_option == 7)
	{	//End radio button
		eof_phrase_edit_timing_dialog[2].flags = 0;			//Start position input field
		snprintf(eof_etext, sizeof(eof_etext) - 1, "%lu", eof_phrase_edit_timing_original_start);	//Populate the start field with the phrase's original start time
		eof_phrase_edit_timing_dialog[4].flags = D_DISABLED;	//End position input field
		snprintf(eof_etext2, sizeof(eof_etext2) - 1, "%lu", EOF_SEEK_POS);	//Populate the end field with the current seek position
	}
	else
	{	//Neither
		eof_phrase_edit_timing_dialog[2].flags = 0;	//Start position input field
		snprintf(eof_etext, sizeof(eof_etext) - 1, "%lu", eof_phrase_edit_timing_original_start);	//Populate the start field with the phrase's original start time
		eof_phrase_edit_timing_dialog[4].flags = 0;	//End position input field
		snprintf(eof_etext2, sizeof(eof_etext2) - 1, "%lu", eof_phrase_edit_timing_original_end);	//Populate the end field with the phrase's original end time
	}

	(void) d_agup_radio_proc(msg, d, c);	//Allow the input to be processed
	return D_REDRAW;
}

int eof_phrase_edit_timing(unsigned long *start, unsigned long *end, unsigned long startval, unsigned long endval)
{
	unsigned long newstart, newend;
	int retval;

	if(!eof_song_loaded || !start || !end)
		return 1;	//Invalid parameters

	eof_phrase_edit_timing_original_start = *start;
	eof_phrase_edit_timing_original_end = *end;
	eof_render();
	eof_color_dialog(eof_phrase_edit_timing_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_phrase_edit_timing_dialog);
	(void) snprintf(eof_etext, sizeof(eof_etext) - 1, "%lu", startval);
	(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "%lu", endval);

	eof_phrase_edit_timing_dialog[6].flags = (EOF_SEEK_POS >= *end) ? D_DISABLED : 0;	//If the seek position is at/after the end timestamp, disable the Start radio button
	eof_phrase_edit_timing_dialog[7].flags = (EOF_SEEK_POS <= *start) ? D_DISABLED : 0;	//If the seek position is at/before the start timestamp, disable the End radio button
	eof_phrase_edit_timing_dialog[8].flags = D_SELECTED;	//Always select the "Neither" radio option by default
	eof_phrase_edit_timing_dialog[2].flags = 0;			//Enable Start position input field
	eof_phrase_edit_timing_dialog[4].flags = 0;			//Enable End position input field

	do{
		retval = eof_popup_dialog(eof_phrase_edit_timing_dialog, 2);
		newstart = atol(eof_etext);
		newend = atol(eof_etext2);
		if(retval == 9)
		{	//User clicked OK
			if(newstart >= newend)
			{	//If the given timing is not valid
				allegro_message("The entry must end after it begins");
			}
			else if((*start != newstart) || (*end != newend))
			{	//If the timing was changed
				eof_prepare_undo(EOF_UNDO_TYPE_NONE);
				*start = newstart;
				*end = newend;
			}
		}
		else if(retval == 11)
		{	//User clicked "Copy" button
			if(newstart < newend)
			{
				eof_song->tags->start_point = newstart;
				eof_song->tags->end_point = newend;
				eof_render();	//Redraw the screen to show the start and end markers
			}
		}
	}while(retval == 11);	//Run the dialog again if the Copy button was clicked

	eof_cursor_visible = 1;
	eof_pen_visible = 1;
	eof_show_mouse(NULL);
	return 1;
}

int eof_menu_song_catalog_edit_timing(void)
{
	int note_selection_updated;
	unsigned long start, end;

	if(!eof_song_loaded || !eof_song || (eof_selected_catalog_entry >= eof_song->catalog->entries))
		return 1;	//Do not allow this function to run if a chart is not loaded or if an invalid catalog entry is selected

	note_selection_updated = eof_update_implied_note_selection();	//If no notes are selected, take start/end selection and Feedback input mode into account)
	if(note_selection_updated)
	{	//If notes were selected based on start/end points, use these for the section timings
		start = eof_song->tags->start_point;
		end = eof_song->tags->end_point;
	}
	else
	{
		start = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos;
		end = eof_song->catalog->entry[eof_selected_catalog_entry].end_pos;
	}
	snprintf(eof_etext3, sizeof(eof_etext3) - 1, "Edit catalog entry");	//Set the title of the dialog
	eof_phrase_edit_timing(&eof_song->catalog->entry[eof_selected_catalog_entry].start_pos, &eof_song->catalog->entry[eof_selected_catalog_entry].end_pos, start, end);
	if(note_selection_updated)
	{	//If the note selection was originally empty and was dynamically updated
		(void) eof_menu_edit_deselect_all();	//Clear the note selection
	}

	return 1;
}

int eof_menu_song_catalog_copy(void)
{
	unsigned long i;
	unsigned long first_pos = 0, note_pos, end_pos = 0;
	char first_pos_read = 0;
	unsigned long first_beat = 0;
	char first_beat_read = 0;
	unsigned long copy_notes = 0;
	PACKFILE * fp;
	char clipboard_path[50];
	unsigned long track, start, end;
	unsigned char type;

	if(!eof_song_loaded || !eof_song || (eof_selected_catalog_entry >= eof_song->catalog->entries))
		return 1;	//Do not allow this function to run if a chart is not loaded or if an invalid catalog entry is selected

	/* first, count the applicable notes */
	track = eof_song->catalog->entry[eof_selected_catalog_entry].flags;	//Simplify
	type = eof_song->catalog->entry[eof_selected_catalog_entry].difficulty;
	start = eof_song->catalog->entry[eof_selected_catalog_entry].start_pos;
	end = eof_song->catalog->entry[eof_selected_catalog_entry].end_pos;
	for(i = 0; i < eof_get_track_size(eof_song, track); i++)
	{	//For each note in the catalog entry's track
		if(eof_get_note_type(eof_song, track, i) == type)
		{	//If this note is in the song catalog entry's difficulty
			if((eof_get_note_pos(eof_song, track, i) >= start) && (eof_get_note_pos(eof_song, track, i) + eof_get_note_length(eof_song, track, i) <= end))
			{	//If this note is fully contained within the catalog entry
				copy_notes++;
				note_pos = eof_get_note_pos(eof_song, track, i);
				if(!first_pos_read || (note_pos < first_pos))
				{	//Track the position of the first note in the selection
					first_pos = note_pos;
					first_pos_read = 1;
				}
				if(!first_beat_read)
				{
					first_beat = eof_get_beat(eof_song, eof_get_note_pos(eof_song, track, i));
					first_beat_read = 1;
				}
				end_pos = note_pos + eof_get_note_length(eof_song, track, i);	//Track the position of the last note in the selection
			}
		}
	}
	if(copy_notes == 0)
	{
		return 1;
	}

	/* get ready to write clipboard to disk */
	if(eof_validate_temp_folder())
	{	//Ensure the correct working directory and presence of the temporary folder
		eof_log("\tCould not validate working directory and temp folder", 1);
		return 1;
	}

	(void) snprintf(clipboard_path, sizeof(clipboard_path) - 1, "%seof.clipboard", eof_temp_path_s);
	fp = pack_fopen(clipboard_path, "w");
	if(!fp)
	{
		allegro_message("Clipboard error!");
		return 1;
	}
	(void) pack_iputl(eof_log_id, fp);			//Store the source EOF instance number
	(void) pack_iputl(track, fp);				//Store the source track number
	(void) pack_putc(eof_note_type, fp);		//Store the source difficulty
	(void) pack_iputl(first_pos, fp);			//Store the first copied note's original timestamp
	(void) pack_iputl(end_pos, fp);			//Store the last copied note's end timestamp
	(void) pack_putc(eof_track_is_ghl_mode(eof_song, track), fp);	//Store the GHL mode status
	(void) pack_iputl(copy_notes, fp);			//Store the number of notes that will be stored to clipboard
	(void) pack_iputl(first_beat, fp);			//Store the beat number of the first note that will be stored to clipboard

	for(i = 0; i < eof_get_track_size(eof_song, track); i++)
	{	//For each note in the active track
		if(eof_get_note_type(eof_song, track, i) == type)
		{	//If this note is in the song catalog entry's difficulty
			if((eof_get_note_pos(eof_song, track, i) >= start) && (eof_get_note_pos(eof_song, track, i) + eof_get_note_length(eof_song, track, i) <= end))
			{	//If this note is fully contained within the catalog entry
				/* write note data to disk */
				eof_write_clipboard_note(fp, eof_song, track, i, first_pos);
				eof_write_clipboard_position_snap_data(fp, eof_get_note_pos(eof_song, track, i));	//Write the grid snap position data for this note's position
			}
		}
	}
	(void) pack_fclose(fp);

	return 1;
}

int eof_menu_song_toggle_second_piano_roll(void)
{
	eof_display_second_piano_roll ^= 1;	//Toggle this setting
	return 1;
}

int eof_menu_song_swap_piano_rolls(void)
{
	int temp_track, temp_type, temp_pos;

	if(eof_note_type2 > 255)
	{	//If the difficulty hasn't been initialized
		eof_note_type2 = eof_note_type;
	}
	if(eof_selected_track2 == 0)
	{	//If the track hasn't been initialized
		eof_selected_track2 = eof_selected_track;
	}
	if(eof_music_pos2 < 0)
	{	//If the position hasn't been initialized
		eof_music_pos2 = eof_music_pos.value;
	}
	eof_display_second_piano_roll = 1;	//Enable the display of the secondary piano roll
	temp_track = eof_selected_track;	//Remember the active track difficulty
	temp_type = eof_note_type;
	temp_pos = eof_music_pos.value;			//And remember the position
	eof_note_type = eof_note_type2;		//Update the active difficulty before updating the title bar
	if(eof_track_is_vocal_track(eof_song, eof_selected_track2))
	{	//If the secondary piano roll is the vocal track
		eof_note_type_v = eof_note_type2;	//Update the vocal difficulty specific active difficulty variable, which will take precedence in eof_menu_track_selected_track_number()
	}
	(void) eof_menu_track_selected_track_number(eof_selected_track2, 1);	//Change to the track difficulty of the secondary piano roll and update title bar
	if(!eof_sync_piano_rolls)
	{	//If the secondary piano roll is tracking its own position
		eof_set_seek_position(eof_music_pos2);	//Seek to the secondary piano roll's position
	}
	eof_selected_track2 = temp_track;		//Set the secondary piano roll's track difficulty
	eof_note_type2 = temp_type;
	eof_music_pos2 = temp_pos;				//And set the secondary piano roll's position
	eof_beat_stats_cached = 0;				//Mark the cached beat stats as not current
	return 1;
}

int eof_menu_song_toggle_piano_roll_sync(void)
{
	if(eof_sync_piano_rolls)
	{	//If this setting is being turned off
		eof_music_pos2 = eof_music_pos.value;	//Synchronize the piano rolls
	}
	eof_sync_piano_rolls ^= 1;	//Toggle this setting
	return 1;
}

int eof_menu_song_rocksmith_fingering_view(void)
{
	eof_fingering_view ^= 1;	//Toggle this boolean variable
	eof_window_title_dirty = 1;
	return 1;
}

int eof_menu_song_flat_dd_view(void)
{
	eof_flat_dd_view ^= 1;	//Toggle this boolean variable
	eof_window_title_dirty = 1;
	return 1;
}

int eof_menu_song_rocksmith_export_chord_techniques(void)
{
	if(eof_song)
		eof_song->tags->rs_chord_technique_export ^= 1;	//Toggle this boolean variable
	return 1;
}

int eof_menu_song_rocksmith_suppress_dynamic_difficulty_warnings(void)
{
	if(eof_song)
		eof_song->tags->rs_export_suppress_dd_warnings ^= 1;	//Toggle this boolean variable
	return 1;
}

int eof_check_fret_hand_positions(void)
{
	char undo_made = 0;

	return eof_check_fret_hand_positions_option(0, &undo_made);	//Correct fret hand positions, don't report to user if no corrections were needed
}

int eof_check_fret_hand_positions_menu(void)
{
	char undo_made = 0;

	return eof_check_fret_hand_positions_option(1, &undo_made);	//Correct fret hand positions, report to user if no corrections were needed
}

int eof_check_fret_hand_positions_option(char report, char *undo_made)
{
	EOF_PRO_GUITAR_TRACK *tp;
	unsigned long tracknum, ctr, ctr2, ctr3, bitmask, startpos = 0, endpos;
	unsigned char position, lowest, highest;
	char width_warning = 0, problem_found = 0, started = 0, phrase_warning, unset_warning = 0;
	unsigned long ignorewarning = 0;	//Tracks which warnings the user has suppressed by answering "Ignore" to a prompt
	int ret = 0;
	unsigned limit = 21;	//Rocksmith 2's fret hand position limit is 21
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered

	if(!eof_song || !undo_made)
		return 0;	//Invalid parameter

	if(eof_write_rs_files || eof_write_rb_files)
	{	//If Rocksmith 1 or Rock Band export is enabled
		limit = 19;	//The highest fret hand position change is 19 instead
	}
	eof_log("eof_check_fret_hand_positions_option() entered", 1);

	for(ctr = 1; ctr < eof_song->tracks; ctr++)
	{	//For each track in the project
		if(!eof_track_is_pro_guitar_track(eof_song, ctr))
			continue;	//If this is not a pro guitar/bass track, skip it

		tracknum = eof_song->track[ctr]->tracknum;
		tp = eof_song->pro_guitar_track[tracknum];
		unset_warning = 0;

		restore_tech_view = eof_menu_track_get_tech_view_state(eof_song, ctr);
		eof_menu_track_set_tech_view_state(eof_song, ctr, 0);	//Disable tech view if applicable

		//Check to ensure that defined fret hand positions don't conflict with defined notes
		if(tp->handpositions)
		{	//If this track has any manually defined fret hand positions
			for(ctr2 = 0; ctr2 < tp->notes; ctr2++)
			{	//For each note in the track
				position = eof_pro_guitar_track_find_effective_fret_hand_position(tp, tp->note[ctr2]->type, tp->note[ctr2]->pos);	//Get the fret hand position in effect
				lowest = eof_pro_guitar_note_lowest_fret(tp, ctr2);		//Determine the lowest fret value in the note
				highest = eof_pro_guitar_note_highest_fret(tp, ctr2);	//And the highest fret value
				if(!position)
				{	//If no fret hand position is in effect yet
					if(!unset_warning)
					{	//If the user hasn't been warned about this issue yet
						if(report)
						{	//If the calling function wanted to prompt the user about each issue found
							unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

							eof_2d_render_top_option = 7;			//Display fret hand positions at the top of the piano roll
							eof_seek_and_render_position(ctr, tp->note[ctr2]->type, tp->note[ctr2]->pos);

							if(alert("Warning:  A fret hand position was not defined at/before the first note in this track difficulty.", "You should correct this by setting the fret hand position at or before this note,", "or by deleting/regenerating the fret hand positions.  Continue?", "&Yes", "&No", 'y', 'n') != 1)
							{	//If the user does not opt to continue looking for errors
								eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
								(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
								eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
								eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
								return 1;	//Return user cancellation
							}
							eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
						}
						unset_warning = 1;
						problem_found = 1;
					}
				}
				else if(position + tp->capo > limit)
				{	//If an invalid fret hand position is in effect
					if(!report)
					{	//If the calling function wanted to just check for presence of errors
						problem_found = 1;
					}
					else if(!(ignorewarning & 1))
					{	//If the calling function wanted to prompt the user about each issue found, and this warning message hasn't been suppressed
						unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference
						char triggered = 0;

						eof_2d_render_top_option = 7;			//Display fret hand positions at the top of the piano roll
						eof_seek_and_render_position(ctr, tp->note[ctr2]->type, tp->note[ctr2]->pos);

						if(eof_write_rs_files || eof_write_rb_files)
						{	//If Rocksmith 1 files are to be exported
							ret = alert3("Warning (RS1 and RB3):  Fret hand positions higher than 19 (considering any capo in use) are invalid.", "You should change this to a lower number or delete/regenerate the fret hand positions.", "Continue?", "&Yes", "&No", "&Ignore", 'y', 'n', 'i');
							problem_found = 1;
							triggered = 1;
						}
						else if(eof_write_rs2_files)
						{	//If Rocksmith 2 files are to be exported
							if(position + tp->capo > 21)
							{	//If the effective position is above fret 21
								ret = alert3("Warning (RS2):  Fret hand positions higher than 21 (considering any capo in use) are invalid.", "You should change this to a lower number or delete/regenerate the fret hand positions.", "Continue?", "&Yes", "&No", "&Ignore", 'y', 'n', 'i');
								problem_found = 1;
								triggered = 1;
							}
						}
						else
						{
							ret = alert3("Warning:  None of the supported rhythm games support fret hand positions higher than 21 (considering any capo in use) are invalid.", "You should change this to a lower number or delete/regenerate the fret hand positions.", "Continue?", "&Yes", "&No", "&Ignore", 'y', 'n', 'i');
							problem_found = 1;
							triggered = 1;
						}
						if(triggered)
						{	//If the prompt was triggered
							if(ret == 2)
							{	//If the user does not opt to continue looking for errors
								eof_process_beat_statistics(eof_song, eof_selected_track);		//Cache section name information into the beat structures (from the perspective of the active track)
								(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
								eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
								eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
								return 1;	//Return user cancellation
							}
							if(ret == 3)
							{	//If the user chose to ignore instances of this issue
								ignorewarning |= 1;
							}
							eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
						}
					}
				}
				else
				{	//A valid fret hand position is in effect, run other checks
					if((lowest != 0) && ((eof_write_rs_files && (highest > position + 3)) || (lowest < position)))
					{	//If the note is not open, and its fret value goes outside of the highlighted fret range based on the current fret hand position in place (too far above current FHP is only an error in Rocksmith 1)
						unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

						if(report)
						{	//If the calling function wanted to prompt the user about each issue found
							eof_2d_render_top_option = 7;			//Display fret hand positions at the top of the piano roll
							eof_selection.current = ctr2;			//Select the note in question
							eof_selection.track = ctr;
							eof_selection.multi[ctr2] = 1;
							eof_seek_and_render_position(ctr, tp->note[ctr2]->type, tp->note[ctr2]->pos);
						}
						if(highest - lowest + 1 > 4)
						{	//If this note is a chord, and its fret range is too large to fit into Rocksmith's chord box
							if(!width_warning && report)
							{	//If the user wasn't warned about this yet, and this validation function was manually invoked through the menu
								if(alert("Warning (RS1):  At least one chord is too wide to fit into a chord box.", "It may be a good idea to change its fretting.", "Continue?", "&Yes", "&No", 'y', 'n') != 1)
								{	//If the user does not opt to continue looking for errors
									eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
									(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
									eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
									eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
									return 1;	//Return user cancellation
								}
								eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
							}
							width_warning = 1;
						}
						if(report)
						{	//If the calling function wanted to prompt the user about each issue found
							char *warning = NULL;
							char warning1[] = "Warning:  This note is lower than the highlighted range of the fretboard.";
							char warning2[] = "Warning (RS1):  This note is higher than the highlighted range of the fretboard.";

							if(lowest < position)
							{	//If there is a fretted note lower than the fret hand position
								if(!(ignorewarning & 2))
								{	//If this warning message hasn't been suppressed
									warning = warning1;	//Select the appropriate warning message
								}
							}
							else if(eof_write_rs_files)
							{	//There is a fretted note more than 3 frets higher than the fret hand position and Rocksmith 1 files are to be exported
								if(!(ignorewarning & 4))
								{	//If this warning message hasn't been suppressed
									warning = warning2;	//Select the appropriate warning message
								}
							}
							if(warning)
							{	//If a warning is being displayed instead of suppressed
								ret = alert3(warning, "You should correct this by setting the fret hand position at or before this note,", "or by deleting/regenerating the fret hand positions.  Continue?", "&Yes", "&No", "&Ignore", 'y', 'n', 'i');
								if(ret == 2)
								{	//If the user does not opt to continue looking for errors
									eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
									(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
									eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
									return 1;	//Return user cancellation
								}
								if(ret == 3)
								{	//If the user chose to ignore instances of this issue
									if(warning == warning1)
									{
										ignorewarning |= 2;
									}
									else
									{
										ignorewarning |= 4;
									}
								}
							}
						}//If the calling function wanted to prompt the user about each issue found
						problem_found = 1;
					}//If the note is not open, and its fret value goes outside of the highlighted fret range based on the current fret hand position in place
					else
					{	//The note stays within the highlighted fret range
						for(ctr3 = 0, bitmask = 1; ctr3 < 6; ctr3++, bitmask <<= 1)
						{	//For each of the 6 usable strings
							if(!(tp->note[ctr2]->note & bitmask) || (tp->note[ctr2]->finger[ctr3] != 1) || ((tp->note[ctr2]->frets[ctr3] & 0x7F) == position))
								continue;	//If this string isn't defined as being fretted by the index finger, or the fret hand position in effect is already at that note's fret, skip it

							if(report && !(ignorewarning & 8))
							{	//If the calling function wanted to prompt the user about each issue found, and this warning message hasn't been suppressed
								unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

								eof_2d_render_top_option = 7;			//Display fret hand positions at the top of the piano roll
								eof_selection.current = ctr2;			//Select the note in question
								eof_selection.track = ctr;
								eof_selection.multi[ctr2] = 1;
								eof_seek_and_render_position(ctr, tp->note[ctr2]->type, tp->note[ctr2]->pos);
								ret = alert3("Warning:  This note is specified as using the index finger,", "but the fret hand position is on a different fret.", "It's recommended to change the fret hand position to match.  Continue?", "&Yes", "&No", "&Ignore", 'y', 'n', 'i');
								if(ret == 2)
								{	//If the user does not opt to continue looking for errors
									eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
									(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
									eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
									eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
									return 1;	//Return user cancellation
								}
								if(ret == 3)
								{	//If the user chose to ignore instances of this issue
									ignorewarning |= 8;
								}
								eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
							}
							problem_found = 1;
							break;
						}
					}
				}//A fret hand position is in effect
				eof_selection.multi[ctr2] = 0;	//Deselect the note
			}//For each note in the track

			//Check to ensure that each difficulty of an RS phrase defines a fret hand position
			phrase_warning = 0;
			eof_process_beat_statistics(eof_song, ctr);	//Cache section name information into the beat structures (from the perspective of the specified track)
			(void) eof_detect_difficulties(eof_song, ctr);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for this track
			for(ctr2 = 0; ctr2 < eof_song->beats; ctr2++)
			{	//For each beat in the project
				if((eof_song->beat[ctr2]->contained_section_event >= 0) || ((ctr2 + 1 >= eof_song->beats) && started))
				{	//If this beat has a section event (RS phrase) or a phrase is in progress and this is the last beat, it marks the end of any current phrase and the potential start of another
					//Take moveR into account
					unsigned long event_pos = eof_song->beat[ctr2]->pos;	//The effective position of the examined phrase/section, depending on the presence of a moveR phrase
					unsigned long mover_pos = eof_beat_contains_mover_rs_phrase(eof_song, ctr2, ctr, NULL);	//Determine if this beat has a "moveR" phrase

					if(mover_pos)
					{	//If this beat has a "moveR" phrase to displace itself and any sections on that beat
						mover_pos = eof_get_pos_num_notes_after_timestamp(eof_song, ctr, eof_song->beat[ctr2]->pos, mover_pos);	//Determine the position the phrase/section are being moved to
						if(mover_pos)
						{	//If that position was determined
							event_pos = mover_pos;		//That is the timestamp of the RS phrase
						}
					}

					if(started)
					{	//If the first phrase marker has been encountered, this beat marks the end of a phrase
						endpos = event_pos - 1;	//Track this as the end position of the phrase
						for(ctr3 = 0; ctr3 < 256; ctr3++)
						{	//For each of the 255 possible difficulties
							if(!eof_track_diff_populated_status[ctr3])
								continue;	//If this difficulty is not populated, skip it
							if(!eof_time_range_is_populated(eof_song, ctr, startpos, endpos, ctr3))
								continue;	//If there isn't at least one note in this RS phrase in this difficulty, skip it

							if(!phrase_warning && !eof_enforce_rs_phrase_begin_with_fret_hand_position(eof_song, ctr, ctr3, startpos, endpos, undo_made, 1))
							{	//If the user hasn't been warned about this issue yet for this track, check to see if a fret hand position was NOT defined at or before the first note in the phrase
								problem_found = 1;
								if(report)
								{	//If the calling function wanted to prompt the user about each issue found
									unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

									eof_2d_render_top_option = 7;			//Display fret hand positions at the top of the piano roll
									eof_selected_beat = ctr2;				//Change the selected beat
									eof_seek_and_render_position(ctr, ctr3, startpos);
									eof_clear_input();
									phrase_warning = alert3("The fret hand position is not redefined at each difficulty of each phrase.", "This can prevent the positions from working in dynamic difficulty charts.", "Correct this issue?", "&Yes", "&No", "Cancel", 'y', 'n', 0);
									if(phrase_warning == 3)
									{	//If the user does not opt to continue looking for errors
										eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
										(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
										eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
										eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
										return 1;	//Return user cancellation
									}
									eof_2d_render_top_option = original_eof_2d_render_top_option;	//Restore the user's preference
									if(phrase_warning == 2)
									{	//If the user declined to fix this issue
										break;
									}
								}
							}
							if(report && (phrase_warning == 1))
							{	//If the user opted to correct this issue, ensure each difficulty of each phrase defines a fret hand position
								(void) eof_enforce_rs_phrase_begin_with_fret_hand_position(eof_song, ctr, ctr3, startpos, endpos, undo_made, 0);	//Add a fret hand position to this phrase if one is not defined already
							}
						}//For each of the 255 possible difficulties
					}//If the first phrase marker has been encountered, this beat marks the end of a phrase
					if(phrase_warning == 2)
					{	//If the user declined to fix this issue
						break;
					}

					started = 1;	//Track that a phrase has been encountered
					startpos = event_pos;	//Track the starting position of the phrase
				}//If this beat has a section event (RS phrase) or a phrase is in progress and this is the last beat, it marks the end of any current phrase and the potential start of another
			}//For each beat in the project
		}//If this track has any manually defined fret hand positions

		eof_menu_track_set_tech_view_state(eof_song, ctr, restore_tech_view);	//Re-enable tech view if applicable
	}//For each track in the project

	if(report && !problem_found)
	{	//If the calling function wanted to report if no errors were found, and none were
		allegro_message("No fret hand position errors were found");
	}

	eof_process_beat_statistics(eof_song, eof_selected_track);	//Cache section name information into the beat structures (from the perspective of the active track)
	(void) eof_detect_difficulties(eof_song, eof_selected_track);	//Update eof_track_diff_populated_status[] to reflect all populated difficulties for the active track
	if(!report)
	{	//If the calling function was only checking for errors
		return problem_found;
	}

	return 0;	//Return completion
}

DIALOG eof_menu_song_time_range_dialog[] =
{
	/* (proc)                (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                   (dp2) (dp3) */
	{ eof_window_proc,    0,   0,   200, 190, 0,   0,   0,    0,      0,   0,   eof_etext,             NULL, NULL },
	{ d_agup_text_proc,      12,  28,  60,  12,  0,   0,   0,    0,      0,   0,   eof_etext4, NULL, NULL },
	{ d_agup_text_proc,      12,  56,  60,  12,  0,   0,   0,    0,      0,   0,   "Start position (ms)", NULL, NULL },
	{ eof_verified_edit_proc,12,  72,  50,  20,  0,   0,   0,    0,      7,   0,   eof_etext2,     "0123456789", NULL },
	{ d_agup_text_proc,      12,  100, 60,  12,  0,   0,   0,    0,      0,   0,   "Stop position (ms)",  NULL, NULL },
	{ eof_verified_edit_proc,12,  120, 50,  20,  0,   0,   0,    0,      7,   0,   eof_etext3,     "0123456789", NULL },
	{ d_agup_button_proc,    12,  150, 84,  28,  2,   23,  '\r', D_EXIT, 0,   0,   "OK",                  NULL, NULL },
	{ d_agup_button_proc,    110, 150, 78,  28,  2,   23,  0,    D_EXIT, 0,   0,   "Cancel",              NULL, NULL },
	{ NULL,                  0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                  NULL, NULL }
};

int eof_run_time_range_dialog(unsigned long *start, unsigned long *end)
{
	unsigned long newstart, newend;

	if(!start || !end)
		return 0;	//Invalid parameters

	(void) snprintf(eof_etext2, sizeof(eof_etext2) - 1, "%lu", *start);	//Initialize the start time string
	(void) snprintf(eof_etext3, sizeof(eof_etext3) - 1, "%lu", *end);	//Initialize the end time string

	eof_render();
	eof_color_dialog(eof_menu_song_time_range_dialog, gui_fg_color, gui_bg_color);
	eof_conditionally_center_dialog(eof_menu_song_time_range_dialog);
	if(eof_popup_dialog(eof_menu_song_time_range_dialog, 2) == 6)
	{	//User clicked OK
		if(!eof_check_string(eof_etext2) || !eof_check_string(eof_etext3))
		{	//If either the start or stop fields had no non-space characters
			return 0;	//Invalid input
		}
		newstart = atol(eof_etext2);
		newend = atol(eof_etext3);
		if(newstart == newend)
			return 0;	//This isn't a valid preview time range

		*start = newstart;
		*end = newend;
		return 1;
	}

	eof_render();
	return 0;	//User cancellation
}

int eof_menu_song_highlight_non_grid_snapped_notes(void)
{
	if(!eof_song)
		return 1;	//Invalid parameters

	eof_song->tags->highlight_unsnapped_notes ^= 1;	//Toggle this setting
	eof_song_reapply_all_dynamic_highlighting();
	return 1;
}

void eof_song_highlight_non_grid_snapped_notes(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, ctr2, loopcount = 1, tflags, thispos, lastpos = 0;
	int thisisgridsnapped, lastisgridsnapped = 0;

	if(!sp || (track >= sp->tracks) || !track)
		return;	//Invalid parameters

	if(eof_track_is_pro_guitar_track(sp, track))
	{	//If this is a pro guitar track
		loopcount = 2;	//The main loop will run a second time to process the inactive note set
	}

	for(ctr2 = 0; ctr2 < loopcount; ctr2++)
	{	//For each note set in the specified track
		for(ctr = 0; ctr < eof_get_track_size(sp, track); ctr++)
		{	//For each note in the specified track
			thispos = eof_get_note_pos(sp, track, ctr);
			if(ctr && (thispos == lastpos))
			{	//If this isn't the first note, but it is at the same timestamp as the last examined note
				thisisgridsnapped = lastisgridsnapped;	//Skip the number crunching and automatically assume the same highlighting status
			}
			else
			{	//Otherwise do it the hard way
				thisisgridsnapped = eof_is_any_beat_interval_position(thispos, NULL, NULL, NULL, NULL, eof_prefer_midi_friendly_grid_snapping);
			}
			if(!thisisgridsnapped)
			{	//If this note position does not match that of any grid snap
				tflags = eof_get_note_tflags(sp, track, ctr);
				tflags |= EOF_NOTE_TFLAG_HIGHLIGHT;	//Highlight the note with the temporary flag
				eof_set_note_tflags(sp, track, ctr, tflags);
			}
			lastpos = thispos;					//Track the timestamp of the last examined note
			lastisgridsnapped = thisisgridsnapped;	//And whether it was grid snapped
		}
		eof_menu_track_toggle_tech_view_state(sp, track);	//Toggle to the other note set as applicable
	}

	eof_grid_snap_data_generated = 1;	//Track that the grid snap information is now known for notes
}

unsigned long eof_song_count_non_grid_snapped_notes(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, thispos, lastpos = 0, notecount = 0;
	int thisisgridsnapped, lastisgridsnapped = 0;
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered

	if(!sp || (track >= sp->tracks) || !track)
		return 0;	//Invalid parameters
	if(!eof_blclick_released)
		return 0;	//Suppress this count if beats are actively being clicked and drug

	restore_tech_view = eof_menu_track_get_tech_view_state(sp, track);
	eof_menu_track_set_tech_view_state(sp, track, 0);	//Disable tech view if applicable

	for(ctr = 0; ctr < eof_get_track_size(sp, track); ctr++)
	{	//For each note in the specified track
		thispos = eof_get_note_pos(sp, track, ctr);
		if(ctr && (thispos == lastpos))
		{	//If this isn't the first note, but it is at the same timestamp as the last examined note
			thisisgridsnapped = lastisgridsnapped;	//Skip the number crunching and automatically assume the same highlighting status
		}
		else
		{	//Otherwise do it the hard way
			thisisgridsnapped = eof_is_any_beat_interval_position(thispos, NULL, NULL, NULL, NULL, eof_prefer_midi_friendly_grid_snapping);
		}
		if(!thisisgridsnapped)
		{	//If this note position does not match that of any grid snap
			notecount++;
		}
		lastpos = thispos;					//Track the timestamp of the last examined note
		lastisgridsnapped = thisisgridsnapped;	//And whether it was grid snapped
	}

	eof_menu_track_set_tech_view_state(sp, track, restore_tech_view);	//Re-enable tech view if applicable
	return notecount;
}

int eof_menu_song_highlight_arpeggios(void)
{
	if(!eof_song)
		return 1;	//Invalid parameters

	eof_song->tags->highlight_arpeggios ^= 1;	//Toggle this setting
	eof_song_reapply_all_dynamic_highlighting();
	return 1;
}

void eof_song_highlight_arpeggios(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, ctr2, ctr3, tracknum, loopcount = 2;
	EOF_PRO_GUITAR_TRACK *tp;

	if(!sp || (track >= sp->tracks) || !track)
		return;	//Invalid parameters
	if(!eof_track_is_pro_guitar_track(sp, track))
		return;	//Do not allow this function to run on a non pro guitar track

	tracknum = sp->track[track]->tracknum;
	tp = sp->pro_guitar_track[tracknum];
	if(!tp->arpeggios)
		return;	//Do not proceed further if there aren't even any arpeggios
	for(ctr2 = 0; ctr2 < loopcount; ctr2++)
	{	//For each note set in the specified track
		for(ctr = 0; ctr < tp->notes; ctr++)
		{	//For each note in the active pro guitar track
			for(ctr3 = 0; ctr3 < tp->arpeggios; ctr3++)
			{	//For each arpeggio section in the track
				if((tp->note[ctr]->pos >= tp->arpeggio[ctr3].start_pos) && (tp->note[ctr]->pos <= tp->arpeggio[ctr3].end_pos) && (tp->note[ctr]->type == tp->arpeggio[ctr3].difficulty))
				{	//If the note is within the arpeggio phrase
					tp->note[ctr]->tflags |= EOF_NOTE_TFLAG_HIGHLIGHT2;	//Highlight it with the temporary flag denoting this condition
				}
			}
		}
		eof_menu_track_toggle_tech_view_state(sp, track);	//Toggle to the other note set as applicable
	}
}

unsigned long eof_menu_song_compare_difficulties(unsigned long track1, unsigned diff1, unsigned long track2, unsigned diff2, int function)
{
	unsigned long ctr, ctr2;
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered
	char restore_tech_view2 = 0;
	unsigned long diffcount = 0;

	if(!eof_song || (track1 >= eof_song->tracks) || (track2 >= eof_song->tracks))
		return 0;	//Invalid parameters
	if(!eof_display_second_piano_roll)	//If the secondary piano roll isn't displayed
		return 0;
	if((track1 == track2) && (diff1 == diff2))
		return 0;			//Don't compare a track difficulty against itself
	if(eof_song->track[track1]->track_format != eof_song->track[track2]->track_format)
		return 0;			//Don't compare tracks of different types

	//Compare normal notes
	restore_tech_view = eof_menu_track_get_tech_view_state(eof_song, track1);
	restore_tech_view2 = eof_menu_track_get_tech_view_state(eof_song, track2);
	eof_menu_track_set_tech_view_state(eof_song, track1, 0);	//Disable tech view if applicable
	eof_menu_track_set_tech_view_state(eof_song, track2, 0);
	for(ctr = 0; ctr < eof_get_track_size(eof_song, track1); ctr++)
	{	//For each note in the first track
		unsigned long pos1, pos2;
		int match = 0, timematch = 0;

		if(eof_get_note_type(eof_song, track1, ctr) != diff1)	//If this note isn't in the first track difficulty
			continue;	//Skip it

		pos1 = eof_get_note_pos(eof_song, track1, ctr);
		for(ctr2 = 0; ctr2 < eof_get_track_size(eof_song, track2); ctr2++)
		{	//For each note in the second track
			if(eof_get_note_type(eof_song, track2, ctr2) != diff2)	//If this note isn't in the second track difficulty
				continue;	//Skip it

			pos2 = eof_get_note_pos(eof_song, track2, ctr2);
			if(pos2 > pos1)	//If this and all other notes in the second track are after the note from the first track
				break;	//Exit inner loop
			if(pos1 != pos2)
				continue;	//If this note isn't in the same position as the one from the first track, skip it

			timematch = 1;	//Note that there was a note at the same timestamp in both track difficulties
			if(eof_note_compare(eof_song, track1, ctr, track2, ctr2, 4) == 0)
			{	//If the notes match a thorough comparison
				if(eof_track_is_pro_guitar_track(eof_song, track1))
				{	//If pro guitar tracks are being compared
					EOF_PRO_GUITAR_NOTE *np1 = eof_song->pro_guitar_track[eof_song->track[track1]->tracknum]->note[ctr];
					EOF_PRO_GUITAR_NOTE *np2 = eof_song->pro_guitar_track[eof_song->track[track2]->tracknum]->note[ctr2];
					if(eof_pro_guitar_note_compare_fingerings(np1, np2))
					{	//If the fingerings of these chords do not match
						break;	//The match failed
					}
				}
				match = 1;
				break;	//Exit inner loop
			}
		}

		if(!match)
		{	//If a match wasn't determined
			eof_or_note_flags(eof_song, track1, ctr, EOF_NOTE_FLAG_HIGHLIGHT);	//Highlight the note in the first track
			if(!timematch || !function)
			{	//If the note in the first track difficulty was in a unique position, or the calling function is allowing counting for dislike notes at the same timestamp in each of the track difficulties
				diffcount++;
			}
		}
	}

	//Compare tech notes if applicable
	if(eof_track_is_pro_guitar_track(eof_song, track1))
	{	//If pro guitar tracks are being compared
		EOF_PRO_GUITAR_TRACK *tp1, *tp2;
		unsigned long technotepos, notepos, techflags, techeflags, ctr3;

		eof_menu_track_set_tech_view_state(eof_song, track1, 1);	//Enable tech view
		eof_menu_track_set_tech_view_state(eof_song, track2, 1);
		tp1 = eof_song->pro_guitar_track[eof_song->track[track1]->tracknum];
		tp2 = eof_song->pro_guitar_track[eof_song->track[track2]->tracknum];

		for(ctr = 0; ctr < tp1->technotes; ctr++)
		{	//For each tech note in the first track, find any normal note that overlaps its affected timestamp in the comparison track difficulty
			int match = 0;
			unsigned long flags = 0, eflags = 0;

			if(tp1->technote[ctr]->type != diff1)	//If this tech note isn't in the designated comparison difficulty
				continue;	//Skip it

			//Look for a matching tech note in the comparison track
			for(ctr2 = 0; ctr2 < tp2->technotes; ctr2++)
			{	//For each tech note in the second track
				if(tp2->technote[ctr2]->pos > tp1->technote[ctr]->pos)	//If this tech note and all that follow are beyond the comparison tech note's position
					break;	//Stop checking for matching for matching tech notes
				if(tp2->technote[ctr2]->pos < tp1->technote[ctr]->pos)	//If this tech note is before the comparison tech note's position
					continue;	//Skip it
				if(tp2->technote[ctr]->type != diff2)	//If this tech note isn't in the designated comparison difficulty
					continue;	//Skip it
				if(eof_note_compare(eof_song, track1, ctr, track2, ctr2, 4) == 0)
				{	//If the tech notes match
					match = 1;
					break;
				}
			}

			//Look for matching techniques on a normal note in the comparison track
			if(!match)
			{	//If the above check didn't find a match
				technotepos = tp1->technote[ctr]->pos;
				techflags = tp1->technote[ctr]->flags;
				techeflags = tp1->technote[ctr]->eflags;
				for(ctr2 = 0; ctr2 < tp2->pgnotes; ctr2++)
				{	//For each normal note in the second track
					notepos = tp2->pgnote[ctr2]->pos;
					if(notepos > technotepos)	//If this note and all that follow are beyond the tech note's position
						break;	//Stop checking for normal notes that overlap the tech note's position
					if(tp2->pgnote[ctr2]->type != diff2)	//If this normal note isn't in the designated comparison difficulty
						continue;	//Skip it
					if(technotepos >= notepos + tp2->pgnote[ctr2]->length)	//If this normal note's timing isn't overlapped by this tech note
						continue;	//Skip it

					//Determine the entire set of flags and extended flags applied to the matching gems in the normal note
					(void) eof_pro_guitar_lookup_combined_tech_flags(tp2, ctr2, tp1->technote[ctr]->note, &flags, &eflags);	//Find flags applied by tech notes
					flags |= tp2->pgnote[ctr2]->flags;	//Add the flags applied directly to the normal note
					eflags |= tp2->pgnote[ctr2]->eflags;
					if((flags & techflags) != techflags)	//If the normal note doesn't have all flags that the tech note applies
						break;	//This normal note fails match, stop processing it
					if((eflags & techeflags) != techeflags)	//If the normal note doesn't have all extended flags that the tech note applies
						break;	//This normal note fails match, stop processing it

					//Compare timing specific techniques if applicable
					if((techflags & EOF_PRO_GUITAR_NOTE_FLAG_BEND) || (techeflags & EOF_PRO_GUITAR_NOTE_EFLAG_STOP))
					{	//If the tech note applies bend or stop status, a tech note at a matching timestamp applying the same is required in the comparison track difficulty
						for(ctr3 = 0; ctr3 < tp2->technotes; ctr3++)
						{	//For each tech note in the second track
							if(tp2->technote[ctr3]->pos > technotepos)	//If this tech note and all that follow are beyond the target timestamp
								break;	//Stop checking for matching tech notes
							if(tp2->technote[ctr3]->type != diff2)		//If this tech note isn't in the designated comparison difficulty
								continue;	//Skip it
							if(tp2->technote[ctr3]->pos < technotepos)	//If this tech note is before the target timestamp
								continue;	//Skip it
							if(techflags & EOF_PRO_GUITAR_NOTE_FLAG_BEND)
							{	//If the tech note needs to apply bend status
								if(!(tp2->technote[ctr3]->flags & EOF_PRO_GUITAR_NOTE_FLAG_BEND))
								{	//And it does not
									break;	//This tech note fails match, stop processing it
								}
								if(tp1->technote[ctr]->note != tp2->technote[ctr3]->note)
								{	//If the tech notes at this position doesn't apply bend status to the same strings in each track
									break;	//This tech note fails match, stop processing it
								}
							}
							if(techeflags & EOF_PRO_GUITAR_NOTE_EFLAG_STOP)
							{	//If the tech note needs to apply stop status
								if(!(tp2->technote[ctr3]->eflags & EOF_PRO_GUITAR_NOTE_EFLAG_STOP))
								{	//And it does not
									break;	//This tech note fails match, stop processing it
								}
								if(tp1->technote[ctr]->note != tp2->technote[ctr3]->note)
								{	//If the tech notes at this position doesn't apply stop status to the same strings in each track
									break;	//This tech note fails match, stop processing it
								}
							}
							match = 1;	//The tech note's technique was matched against the note at the comparable timestamp in comparison track
						}
					}
					else
					{
						match = 1;	//The tech note's technique was matched against the note at the comparable timestamp in comparison track
					}
					break;
				}
			}

			if(!match)
			{	//If a match wasn't determined
				tp1->technote[ctr]->flags |= EOF_NOTE_FLAG_HIGHLIGHT;	//Highlight the tech note in the first track
				diffcount++;
			}
		}
	}

	eof_menu_track_set_tech_view_state(eof_song, track1, restore_tech_view);	//Re-enable tech view if applicable
	eof_menu_track_set_tech_view_state(eof_song, track2, restore_tech_view2);
	return diffcount;
}

int eof_menu_song_compare_piano_rolls(int function)
{
	unsigned long diffcount;
	char *plural = "s";
	char *singular = "";
	char *plurality = plural;

	if(!eof_display_second_piano_roll)	//If the secondary piano roll isn't displayed
		return 1;
	if((eof_selected_track == eof_selected_track2) && (eof_note_type == eof_note_type2))
		return 1;			//Don't compare a track difficulty against itself
	if(eof_song->track[eof_selected_track]->track_format != eof_song->track[eof_selected_track2]->track_format)
		return 1;			//Don't compare tracks of different types

	//Compare the secondary piano roll against the first and highlight the secondary track's differences
	diffcount = eof_menu_song_compare_difficulties(eof_selected_track2, eof_note_type2, eof_selected_track, eof_note_type, 0);

	//Compare the primary piano roll against the secondary piano roll
	if(function)
	{	//But only if the calling function specified to do so
		diffcount += eof_menu_song_compare_difficulties(eof_selected_track, eof_note_type, eof_selected_track2, eof_note_type2, 1);
	}

	if(diffcount == 1)
		plurality = singular;
	allegro_message("%lu difference%s found.", diffcount, plurality);

	return 1;
}

int eof_menu_song_singly_compare_piano_rolls(void)
{
	return eof_menu_song_compare_piano_rolls(0);
}

int eof_menu_song_doubly_compare_piano_rolls(void)
{
	return eof_menu_song_compare_piano_rolls(1);
}

int eof_menu_song_add_floating_text_event_at_timestamp(unsigned long timestamp)
{
	EOF_TEXT_EVENT *ptr = NULL;
	unsigned long ctr;
	char undo_made = 0;

	if(!eof_song)
		return 0;

	///Check if there is already a floating text event at this position
	for(ctr = 0; ctr < eof_song->text_events; ctr++)
	{	//For each text event
		if(eof_song->text_event[ctr]->flags & EOF_EVENT_FLAG_FLOATING_POS)
		{	//If this is a floating text event
			if(eof_song->text_event[ctr]->pos == timestamp)
			{	//If this text event is at the specified position
				ptr = eof_song->text_event[ctr];
			}
		}
	}

	///Check if the specified position is on a beat marker
	for(ctr = 0; ctr < eof_song->beats; ctr++)
	{	//For each beat in the project
		if(eof_song->beat[ctr]->pos == timestamp)
		{	//If the specified position is on a beat marker
			allegro_message("Note:  Placing a floating event at a beat marker position will not assign it to that beat and it will not move with the beat.");
			break;
		}
	}

	eof_add_or_edit_floating_text_event_at_timestamp(ptr, timestamp, EOF_EVENT_FLAG_FLOATING_POS, &undo_made);
	return 1;
}

int eof_menu_song_add_floating_text_event(void)
{
	return eof_menu_song_add_floating_text_event_at_timestamp(EOF_SEEK_POS);
}

int eof_menu_song_add_floating_text_event_at_mouse(void)
{
	if(eof_pen_note.pos < eof_chart_length)
	{	//If the pen note is at a valid position
		return eof_menu_song_add_floating_text_event_at_timestamp(eof_pen_note.pos);
	}

	return 0;
}
