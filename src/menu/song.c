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















char (*eof_ini_dialog_array)[EOF_INI_LENGTH] = NULL;	//Used to point to whichever array of strings is to be edited by the INI dialog functions
unsigned short *eof_ini_dialog_count = NULL;			//Used to point to the counter tracking the number of strings in the above array
// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] Clipboard Paste helper for Song Properties & Default INI reference text
static const char eof_ini_reference_text[] = "";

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
	/* (proc)             (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                 (dp2) (dp3) */
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] INI key reference box
{
	// [END Gemini4Hydrogen&catara | 2026-11-25 22:32 CET]
	{ NULL,               0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                NULL, NULL }
};

char eof_ini_add_dialog_string[EOF_INI_ADD_DIALOG_STRING_LENGTH + 1] = {0};
DIALOG eof_ini_add_dialog[] =
{
	/* (proc)             (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)              (dp2) (dp3) */
	{ NULL,               0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                NULL, NULL }
};

///When inserting items into this dialog menu that are before the loading text, update eof_popup_dialog() with the new indexes for the loading text related fields

// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 20:20 CET] CDLC & Fork Metadata dialog
#include <dirent.h>
#include <sys/stat.h>
extern char eof_dlcm_mac[1024], eof_dlcm_pc[1024], eof_dlcm_remote[1024], eof_dlcm_nas[1024], eof_dlcm_temppath[1024];
static char cdlc_tbufs[21][512], cdlc_remote_status_txt[8] = "NOK";
static int cdlc_remote_status_ok = 0;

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
	char dir[1024], sdir[1024], probe[1200]; struct stat st;
	eof_cdlc_expand_path(cdlc_tbufs[13], dir, sizeof(dir));
	size_t len = strlen(dir);
	while(len > 1 && (dir[len - 1] == '/' || dir[len - 1] == '\\')) dir[--len] = 0;
	cdlc_remote_status_ok = 0;
	if(dir[0]) {
		snprintf(probe, sizeof(probe), "%s/notes.eof", dir);
		if(stat(probe, &st) == 0 && S_ISREG(st.st_mode)) cdlc_remote_status_ok = 1;
		if(!cdlc_remote_status_ok && eof_song_path[0]) {
			snprintf(sdir, sizeof(sdir), "%s", eof_song_path);
			size_t slen = strlen(sdir);
			while(slen > 1 && (sdir[slen - 1] == '/' || sdir[slen - 1] == '\\')) sdir[--slen] = 0;
			const char *base = strrchr(sdir, '/');
			base = base ? base + 1 : sdir;
			if(base[0]) {
				snprintf(probe, sizeof(probe), "%s/%s/notes.eof", dir, base);
				if(stat(probe, &st) == 0 && S_ISREG(st.st_mode)) cdlc_remote_status_ok = 1;
	strcpy(cdlc_remote_status_txt, cdlc_remote_status_ok ? "OK" : "NOK");
}
}
}
}
static int eof_cdlc_status_proc(int msg, DIALOG *d, int c) {
	if(msg == MSG_DRAW) {
		int fg = cdlc_remote_status_ok ? makecol(0, 150, 0) : makecol(200, 0, 0);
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
	if(fp && idx >= 0 && idx < 18) {
		size_t n = fread(clip, 1, sizeof(clip) - 1, fp); clip[n] = 0;
		while(n > 0 && (clip[n - 1] == '\n' || clip[n - 1] == '\r')) clip[--n] = 0;
		pclose(fp);
		if(clip[0]) {
			if(idx >= 4 && idx <= 8 && cdlc_tbufs[idx][0]) {
				size_t cur = strlen(cdlc_tbufs[idx]);
				if(cdlc_tbufs[idx][cur - 1] != ';') strncat(cdlc_tbufs[idx], ";", 510 - cur);
				strncat(cdlc_tbufs[idx], clip, 510 - strlen(cdlc_tbufs[idx]));
			} else snprintf(cdlc_tbufs[idx], 511, "%s", clip);
			if(idx == 13) eof_cdlc_update_remote_status();
	return D_REDRAW;
}
}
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
	eof_cdlc_update_remote_status();
	allegro_message(rc == 0 ? "Song folder copied to:\n%s" : "Failed to copy song folder to:\n%s", dst);
	return D_REDRAW;
}
static void eof_cdlc_meta_rw(DIALOG *dlg, int save) {
	char path[1024];
	const char *tkeys[] = {"Version","CDLCID","txt_EoFPath","YBLink","BasedOnYB","BasedOnCF","BaseOnRB","BasedOn_GP","TabLinks","Spotify","Description","toDo","ToneDetails","SaveRemotelyPath","PackageDate","UpdateDate","PackageDetails","CF_Author","SongtitleSort","ArtistSort","AlbumSort"};
	const char *legacy[] = {"","","","","BasedOnYB -s (sepBy\";\"):","BasedOnCF -s (sepBy\";\"):","BaseOnRB -s (sepBy\";\"):","BasedOn_GP -s (sepBy\";\"):","TabLinks -s (sepBy\";\"):","","","","","","","","","","Songtitle","Artist","Album"};
	const char *ckeys[] = {"SaveInVerisonInfo","SaveInDB","SaveRemotely","Has_Slide","Has_Acoustic","NOTProductionReady","Has_AIUsedForGeneration","Is_AIFullyGenerated"};
	int i; eof_cdlc_meta_filepath(path, sizeof(path));
	if(!save) {
		const char *dt = (eof_song && eof_song->tags && eof_song->tags->title[0]) ? eof_song->tags->title : eof_etext;
		const char *da = (eof_song && eof_song->tags && eof_song->tags->artist[0]) ? eof_song->tags->artist : eof_etext2;
		const char *dl = (eof_song && eof_song->tags && eof_song->tags->album[0]) ? eof_song->tags->album : eof_etext8;
		push_config_state(); set_config_file(path);
		for(i = 0; i < 21; i++) {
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
		eof_cdlc_scan_gp_files(cdlc_tbufs[7], 510);
		if(!cdlc_tbufs[13][0]) eof_cdlc_pick_default_remote_path(cdlc_tbufs[13], 510);
		if(!cdlc_tbufs[14][0]) eof_cdlc_today_str(cdlc_tbufs[14], 510);
		if(dlg) for(i = 0; i < 8; i++) dlg[55 + i].flags = get_config_int("CDLC", ckeys[i], 0) ? D_SELECTED : 0;
		pop_config_state(); eof_cdlc_update_remote_status();
	} else {
		int cvals[8] = {0};
		if(!dlg) { push_config_state(); set_config_file(path); for(i = 0; i < 8; i++) cvals[i] = get_config_int("CDLC", ckeys[i], 0); pop_config_state(); }
		FILE *f = fopen(path, "w");
		if(f) {
			fprintf(f, "[CDLC]\n");
			for(i = 0; i < 21; i++) fprintf(f, "%s=%s\n", tkeys[i], cdlc_tbufs[i]);
			for(i = 0; i < 8; i++) fprintf(f, "%s=%d\n", ckeys[i], dlg ? ((dlg[55 + i].flags & D_SELECTED) ? 1 : 0) : cvals[i]);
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
// [END Gemini4Hydrogen&catara | 2026-11-30 01:23 CET]
}
}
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
	{ eof_window_proc, 0, 0, 820, 460, 0, 0, 0, 0, 0, 0, "CDLC / Fork Properties (32 Fields)", NULL, NULL },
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
	{ d_agup_button_proc, 608, 416, 92, 28, 0, 0, 13, D_EXIT, 0, 0, "Save", NULL, NULL },
	{ d_agup_button_proc, 712, 416, 92, 28, 0, 0, 0, D_EXIT, 0, 0, "Cancel", NULL, NULL },
	{ d_agup_push_proc, 472, 299, 32, 18, 0, 0, 0, 0, 0, 0, "...", NULL, (void *)eof_cdlc_browse_remote_btn },
	{ d_agup_push_proc, 508, 299, 44, 18, 0, 0, 0, 0, 0, 0, "Copy", NULL, (void *)eof_cdlc_copy_remote_btn },
	{ eof_cdlc_status_proc, 556, 299, 38, 18, 0, 0, 0, 0, 0, 0, cdlc_remote_status_txt, NULL, NULL },
	{ d_agup_text_proc, 608, 210, 198, 12, 0, 0, 0, 0, 0, 0, "SongtitleSort", NULL, NULL },
	{ d_agup_push_proc, 760, 224, 44, 18, 0, 0, 0, 0, 18, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 608, 254, 198, 12, 0, 0, 0, 0, 0, 0, "ArtistSort", NULL, NULL },
	{ d_agup_push_proc, 760, 268, 44, 18, 0, 0, 0, 0, 19, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ d_agup_text_proc, 608, 298, 198, 12, 0, 0, 0, 0, 0, 0, "AlbumSort", NULL, NULL },
	{ d_agup_push_proc, 760, 312, 44, 18, 0, 0, 0, 0, 20, 0, "Paste", NULL, (void *)eof_cdlc_paste_btn },
	{ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL }
};
// [BEGIN Gemini4Hydrogen&catara | 2026-11-30 18:08 CET] 10-point RS Export Quality Checklist (1/10 - 10/10)
extern char eof_stemroller_path[512];
extern int eof_menu_file_save(void);
static char chk_lines[10][160];
static int chk_pass[10];
}
}

static int chk_pass[10] = {0};
static char chk_lines[10][160] = {{0}};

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
static int eof_chk_multitracks_exist(char *found_detail, size_t sz) {
	const char *subdirs[2] = {"guitar", ""};
	char base_dir[1024] = {0}, dir_path[1100], probe[1400];
	DIR *dirp; struct dirent *ent; struct stat st_buf;
	int d, count = 0;
	found_detail[0] = 0;
	if(eof_song_path[0]) {
		snprintf(base_dir, sizeof(base_dir), "%s", eof_song_path);
	} else if(eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sizeof(base_dir)) n = sizeof(base_dir) - 1;
			memcpy(base_dir, eof_filename, n);
			base_dir[n] = 0;
	if(!base_dir[0]) {
		snprintf(found_detail, sz, "need >=1 stem WAV in guitar/");
		return 0;
	}
	size_t blen = strlen(base_dir);
	while(blen > 1 && base_dir[blen - 1] == '/') base_dir[--blen] = 0;
	for(d = 0; d < 2; d++) {
		if(subdirs[d][0]) snprintf(dir_path, sizeof(dir_path), "%s/%s", base_dir, subdirs[d]);
		else snprintf(dir_path, sizeof(dir_path), "%s", base_dir);
		dirp = opendir(dir_path);
		if(!dirp) continue;
		count = 0;
		while((ent = readdir(dirp)) != NULL) {
			size_t nlen = strlen(ent->d_name);
			if(nlen < 5) continue;
			if(strcasecmp(ent->d_name + nlen - 4, ".wav") != 0) continue;
			snprintf(probe, sizeof(probe), "%s/%s", dir_path, ent->d_name);
			if(stat(probe, &st_buf) == 0 && S_ISREG(st_buf.st_mode) && st_buf.st_size > 0) count++;
		}
		closedir(dirp);
		if(count > 0) {
			snprintf(found_detail, sz, "%d stem WAV(s) in %s/", count, subdirs[d][0] ? subdirs[d] : ".");
			return 1;
	snprintf(found_detail, sz, "need >=1 stem WAV in guitar/");
	return 0;
}
// [END Gemini4Hydrogen&catara | 2026-12-13 18:05 CET]
}
}
}
}

static void eof_chk_evaluate_all(void) {
	int i, pg_tracks = 0, all_sect_phr = 1, all_tones = 1, all_fhp = 1, roles_ok = 1, lead_cnt = 0, rhy_cnt = 0, combo_cnt = 0, bass_cnt = 0;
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
	if((flg & 16) || eof_song->track[i]->track_type == EOF_TRACK_PRO_BASS || eof_song->track[i]->track_type == EOF_TRACK_PRO_BASS_22 || strcasestr(eof_song->track[i]->name, "BASS")) bass_cnt++; else if(arr == 1) combo_cnt++; else if(arr == 2) rhy_cnt++; else if(arr == 3) lead_cnt++; else roles_ok = 0;
					// [END Gemini4Hydrogen&catara | 2026-12-16]
				if(tp) for(j = 0; j < tp->notes; j++) if(tp->note[j]->pos < earliest_pos) earliest_pos = tp->note[j]->pos;
			} else if(i == EOF_TRACK_VOCALS && eof_song->vocal_track[0]) {
				unsigned long j; for(j = 0; j < eof_song->vocal_track[0]->lyrics; j++) if(eof_song->vocal_track[0]->lyric[j]->pos < earliest_pos) earliest_pos = eof_song->vocal_track[0]->lyric[j]->pos;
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
	chk_pass[6] = roles_ok; snprintf(chk_lines[6], 160, "7/10 g. Track roles (L:%d R:%d C:%d B:%d) | OK: distinct roles", lead_cnt, rhy_cnt, combo_cnt, bass_cnt);
	chk_pass[7] = ((eof_song && eof_song->tags && eof_song->tags->frettist[0]) || cdlc_tbufs[17][0]) ? 1 : 0;
	snprintf(chk_lines[7], 160, "8/10 h. Author (%s) | OK: Charter/Frettist set in Song Props", (eof_song && eof_song->tags && eof_song->tags->frettist[0]) ? eof_song->tags->frettist : (cdlc_tbufs[17][0] ? cdlc_tbufs[17] : "missing"));
	chk_pass[8] = cdlc_remote_status_ok ? 1 : 0;
	snprintf(chk_lines[8], 160, "9/10 i. Remote copy (%s) | OK: notes.eof synced to Remote", cdlc_remote_status_txt);
	chk_pass[9] = eof_chk_multitracks_exist(stem_info, sizeof(stem_info));
	snprintf(chk_lines[9], 160, "10/10 j. Multitracks (%s)", stem_info);
}
}
}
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
	size_t len = strlen(out);
	while(len > 1 && out[len - 1] == '/') out[--len] = 0;
}
}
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
		if(buf[0] && stat(buf, &st_b) == 0) {
			snprintf(out, sz, "%s", buf);
			return 1;
		}
		if(!semi) break;
		p = semi + 1;
	}
	return 0;
}
}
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
	closedir(dirp);
	return found;
}
// [END Gemini4Hydrogen&catara | 2026-12-14]
}
}
}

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
		if(eof_resolve_latest_rs2dlc(sdir, rs2dlc_path, sizeof(rs2dlc_path))) {
			has_rs2dlc = 1;
	if(eof_ends_with_dot_app(resolved)) {
		if(has_ogg && has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a \"%s\" --args --ogg \"%s\" \"%s\"", resolved, ogg_path, rs2dlc_path);
		else if(has_ogg) snprintf(cmd, sizeof(cmd), "open -a \"%s\" --args --ogg \"%s\"", resolved, ogg_path);
		else if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a \"%s\" --args \"%s\"", resolved, rs2dlc_path);
		else snprintf(cmd, sizeof(cmd), "open -a \"%s\"", resolved);
	} else {
		if(has_ogg && has_rs2dlc) snprintf(cmd, sizeof(cmd), "\"\"%s\" --ogg \"%s\" \"%s\" &", resolved, ogg_path, rs2dlc_path);
		else if(has_ogg) snprintf(cmd, sizeof(cmd), "\"\"%s\" --ogg \"%s\" &", resolved, ogg_path);
		else if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "\"\"%s\" \"%s\" &", resolved, rs2dlc_path);
		else snprintf(cmd, sizeof(cmd), "\"\"%s\" &", resolved);
	}
	(void)system(cmd);
}

static const char *eof_eapps_list_multi[6];
static const char *eof_eapps_list_names[6] = {
	"UltraStar-Creator", "StemRoller", "DLCBuilder", "Audacity", "TuxGuitar", "psarc2feedpak"
};
static char eof_eapps_row_text[6][260];
}
}
}
}
}
}

static int eof_eapp_launch_0(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[0], eof_eapps_list_multi[0], 1); return D_O_K; }
static int eof_eapp_launch_1(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[1], eof_eapps_list_multi[1], 1); return D_O_K; }
static int eof_eapp_launch_2(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[2], eof_eapps_list_multi[2], 0); return D_O_K; }
static int eof_eapp_launch_3(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[3], eof_eapps_list_multi[3], 0); return D_O_K; }
static int eof_eapp_launch_4(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[4], eof_eapps_list_multi[4], 0); return D_O_K; }
static int eof_eapp_launch_5(DIALOG *d) { (void)d; eof_launch_external_tool(eof_eapps_list_names[5], eof_eapps_list_multi[5], 0); return D_O_K; }

static int eof_chk_open_stemroller_btn(DIALOG *d) {
	(void)d; char app[1024] = {0}, ogg_path[1200] = {0}, cmd[2600];
	struct stat st_buf;
	if(!eof_resolve_first_path(eof_extapp_stemroller, app, sizeof(app))) {
		snprintf(app, sizeof(app), "%s", eof_stemroller_path);
		if(stat(app, &st_buf) != 0) {
			if(stat("/Applications/Rocksmith/StemRoller.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/Rocksmith/StemRoller.app");
			else if(stat("/Applications/StemRoller.app", &st_buf) == 0) snprintf(app, sizeof(app), "/Applications/StemRoller.app");
	if(!app[0] || stat(app, &st_buf) != 0) {
		allegro_message("StemRoller.app not found.\nSet StemRoller under [paths] in eof.cfg.");
		return D_O_K;
	}
	eof_resolve_song_ogg(ogg_path, sizeof(ogg_path));
	if(eof_ends_with_dot_app(app)) {
		if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "open -a \"%s\" \"%s\"", app, ogg_path);
		else snprintf(cmd, sizeof(cmd), "open -a \"%s\"", app);
	} else {
		if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "\"\"%s\" \"%s\" &", app, ogg_path);
		else snprintf(cmd, sizeof(cmd), "\"\"%s\" &", app);
	}
	(void)system(cmd);
	eof_chk_evaluate_all(); return D_REDRAW;
}
}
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
	if(eof_ends_with_dot_app(app)) {
		if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "open -a \"%s\" --args --ogg \"%s\"", app, ogg_path);
		else snprintf(cmd, sizeof(cmd), "open -a \"%s\"", app);
	} else {
		if(ogg_path[0]) snprintf(cmd, sizeof(cmd), "\"\"%s\" --ogg \"%s\" &", app, ogg_path);
		else snprintf(cmd, sizeof(cmd), "\"\"%s\" &", app);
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
	edlg[13] = (DIALOG){ d_agup_button_proc, 644, 214, 96, 26, 0, 0, 27, D_EXIT, 0, 0, "Close", NULL, NULL };
	edlg[14] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	centre_dialog(edlg);
	eof_popup_dialog(edlg, 13);
	return D_REDRAW;
// [END Gemini4Hydrogen&catara | 2026-12-13 21:30 CET]

static int eof_chk_refresh_btn(DIALOG *d) { (void)d; eof_chk_evaluate_all(); return D_REDRAW; }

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
	if(!eof_ends_with_dot_app(resolved)) {
		snprintf(app_cand, sizeof(app_cand), "%s.app", resolved);
		if(stat(app_cand, &st_b) == 0 && S_ISDIR(st_b.st_mode)) {
			snprintf(resolved, sizeof(resolved), "%s", app_cand);
	eof_resolve_song_dir(sdir, sizeof(sdir));
	if(!sdir[0] && eof_filename[0]) {
		const char *slash = strrchr(eof_filename, '/');
		if(slash) {
			size_t n = (size_t)(slash - eof_filename);
			if(n >= sizeof(sdir)) n = sizeof(sdir) - 1;
			memcpy(sdir, eof_filename, n);
			sdir[n] = 0;
	int has_rs2dlc = eof_resolve_latest_rs2dlc(sdir, rs2dlc_path, sizeof(rs2dlc_path));
	if(eof_ends_with_dot_app(resolved)) {
		if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "open -a \"%s\" --args \"%s\"", resolved, rs2dlc_path);
		else snprintf(cmd, sizeof(cmd), "open -a \"%s\"", resolved);
	} else {
		if(has_rs2dlc) snprintf(cmd, sizeof(cmd), "\"\"%s\" \"%s\" &", resolved, rs2dlc_path);
		else snprintf(cmd, sizeof(cmd), "\"\"%s\" &", resolved);
	}
	(void)system(cmd);
}
// [END Gemini4Hydrogen&catara | 2026-12-13 21:40 CET]

static int eof_chk_open_dlcbuilder_btn(DIALOG *d) {
	(void)d;
	eof_launch_dlcbuilder_tool();
	return D_O_K;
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
	closedir(dirp);
	if(!found) { allegro_message("No .txt file found in project folder:\n%s", sdir); return D_O_K; }
	snprintf(cmd, sizeof(cmd), "open \"%s\"", newest_path);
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
	snprintf(cmd, sizeof(cmd), "open \"%s\"", target);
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
			closedir(dirp);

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

static int eof_chk_any_track_has_fingerings(void) {
	unsigned long t, n;
	int f;
	if(!eof_song) return 0;
	for(t = 0; t < eof_song->pro_guitar_tracks; t++) {
		EOF_PRO_GUITAR_TRACK *tp = eof_song->pro_guitar_track[t];
		if(!tp) continue;
		for(n = 0; n < tp->notes; n++) {
			if(!tp->note[n]) continue;
			// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Check EOF_PRO_GUITAR_NOTE.finger[8] instead of non-existent finger_mask
			for(f = 0; f < 8; f++) {
				if(tp->note[n]->finger[f] != 0) return 1;
			}
			// [END Gemini4Hydrogen&catara | 2026-12-16]
	return 0;
}

static int eof_chk_deft_btn(DIALOG *d) {
	(void)d;
	extern void eof_apply_default_rs_tones(void);
	eof_apply_default_rs_tones();
	eof_chk_evaluate_all();
	return D_REDRAW;
}

static int eof_chk_auto_fingerings_btn(DIALOG *d) {
	unsigned long t, orig_track = eof_selected_track;
	int has_fing = eof_chk_any_track_has_fingerings();
	int incl_delta = (has_fing && eof_chk_incl_delta_selected) ? 1 : 0;
	(void)d;
	if(!eof_song || !eof_song_loaded) return D_O_K;
	for(t = 1; t < eof_song->tracks; t++) {
		if(eof_song->track[t] && eof_track_is_pro_guitar_track(eof_song, t) && eof_get_track_size_all(eof_song, t) > 0) {
			unsigned long tnum = eof_song->track[t]->tracknum;
			if(tnum < eof_song->pro_guitar_tracks && eof_song->pro_guitar_track[tnum]) {
				eof_pro_guitar_track_fix_fingerings(eof_song->pro_guitar_track[tnum], NULL, incl_delta);
				eof_selected_track = t;
				(void)eof_track_fret_hand_positions_generate_all();
	eof_selected_track = orig_track;
	eof_chk_evaluate_all();
	return D_REDRAW;
}

static void eof_gp5_default_dest_for_track(const char *gp_name, int gp_idx, char *out, size_t sz) {
	const char *piano_cfg = get_config_string("gp_track_mapping", "piano", "PART REAL_GUITAR_22,PART REAL_GUITAR,PART REAL_GUITAR_BONUS");
	const char *sax_cfg = get_config_string("gp_track_mapping", "sax", "PART REAL_GUITAR");
	const char *gtr_cfg = get_config_string("gp_track_mapping", "guitar", "PART REAL_GUITAR");
	const char *bass_cfg = get_config_string("gp_track_mapping", "bass", "PART REAL_BASS");
	const char *src_map = gtr_cfg;
	if(!gp_name) gp_name = "";
	if(strcasestr(gp_name, "piano") || strcasestr(gp_name, "keys") || strcasestr(gp_name, "rhodes") || strcasestr(gp_name, "rhythm")) {
		char copy[256], *tok, *saveptr = NULL;
		snprintf(copy, sizeof(copy), "%s", piano_cfg);
		for(tok = strtok_r(copy, ",;", &saveptr); tok != NULL; tok = strtok_r(NULL, ",;", &saveptr)) {
			while(*tok == ' ') tok++;
			if(*tok) { snprintf(out, sz, "%s", tok); return; }
		}
		snprintf(out, sz, "PART REAL_GUITAR_22");
		return;
	}
	if(strcasestr(gp_name, "sax") || strcasestr(gp_name, "lead") || strcasestr(gp_name, "solo")) {
		src_map = sax_cfg;
	} else if(strcasestr(gp_name, "bass") || gp_idx == 1) {
		src_map = bass_cfg;
	}
	snprintf(out, sz, "%s", src_map);
}

	// [END Gemini4Hydrogen&catara | 2026-12-17]
// [END Gemini4Hydrogen&catara | 2026-12-16]
// [END Gemini4Hydrogen&catara | 2026-12-16]


	// [BEGIN Gemini4Hydrogen&catara | 2026-12-17] Parse selected .gp5 track names + (instrument) and map REAL + Vocals tracks with per-track checkboxes
static const char *eof_gp5_gm_instrument_name(int program_or_type, const char *tname) {
	static const char * const gm_names[128] = {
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
	if(program_or_type >= 0 && program_or_type < 128) return gm_names[program_or_type];
	if(tname) {
		if(strcasestr(tname, "bass")) return "Fingered Electric Bass";
		if(strcasestr(tname, "vocal")) return "Voice Oohs";
		if(strcasestr(tname, "keys") || strcasestr(tname, "piano")) return "Acoustic Grand Piano";
	}
	return "Electric Guitar (clean)";
}

static int eof_gp5_extract_tracks_from_file(const char *gp_path, char out_names[][64], char out_insts[][64], int max_items) {
	FILE *fp;
	long fsz, pos;
	unsigned char *buf;
	int found = 0;
	if(!gp_path || !gp_path[0] || max_items <= 0) return 0;
	fp = fopen(gp_path, "rb");
	if(!fp) return 0;
	if(fseek(fp, 0, SEEK_END) != 0) { fclose(fp); return 0; }
	fsz = ftell(fp);
	if(fsz <= 32 || fsz > 16 * 1024 * 1024) { fclose(fp); return 0; }
	rewind(fp);
	buf = (unsigned char *)malloc((size_t)fsz);
	if(!buf) { fclose(fp); return 0; }
	if(fread(buf, 1, (size_t)fsz, fp) != (size_t)fsz) { free(buf); fclose(fp); return 0; }
	fclose(fp);

	/* Scan 1-byte length-prefixed printable strings (GP3/GP4/GP5 track names) and pair with nearby MIDI patch byte */
	for(pos = 24; pos + 3 < fsz && found < max_items; pos++) {
		unsigned int slen = (unsigned int)buf[pos];
		if(slen >= 2 && slen <= 40 && pos + 1 + (long)slen + 8 < fsz) {
			int ok = 1, k;
			for(k = 0; k < (int)slen; k++) {
				unsigned char ch = buf[pos + 1 + k];
				if(ch < 32 || ch >= 127) { ok = 0; break; }
			}
			if(ok) {
				char cand[48];
				memcpy(cand, buf + pos + 1, slen);
				cand[slen] = 0;
				if(strcasestr(cand, "guitar") || strcasestr(cand, "bass") || strcasestr(cand, "vocal") ||
				   strcasestr(cand, "keys") || strcasestr(cand, "piano") || strcasestr(cand, "lead") ||
				   strcasestr(cand, "rhythm") || strcasestr(cand, "synth") || strcasestr(cand, "horn") ||
				   strcasestr(cand, "strings") || strcasestr(cand, "acoustic") || strcasestr(cand, "electric") ||
				   strcasestr(cand, "organ") || strcasestr(cand, "sax") || strcasestr(cand, "solo") || strcasestr(cand, "clean")) {
					if(!strcasestr(cand, "drum")) {
						int dup = 0, u, patch = -1;
						for(u = 0; u < found; u++) {
							if(strcasecmp(out_names[u], cand) == 0) { dup = 1; break; }
						}
						if(!dup) {
							long scan_end = pos + 1 + (long)slen + 32;
							long q;
							if(scan_end > fsz - 4) scan_end = fsz - 4;
							for(q = pos + 1 + (long)slen; q < scan_end; q++) {
								unsigned int dw = (unsigned int)buf[q] | ((unsigned int)buf[q + 1] << 8) | ((unsigned int)buf[q + 2] << 16) | ((unsigned int)buf[q + 3] << 24);
								if(dw < 128 && buf[q + 1] == 0 && buf[q + 2] == 0 && buf[q + 3] == 0) {
									patch = (int)dw;
									break;
							snprintf(out_names[found], 64, "%s", cand);
							snprintf(out_insts[found], 64, "%s", eof_gp5_gm_instrument_name(patch, cand));
							found++;
	free(buf);
	return found;
}

	// [END Gemini4Hydrogen&catara | 2026-12-17]

static int eof_chk_gp5_multi_import_btn(DIALOG *d);

int eof_menu_rocksmith_export_checklist(void) {
	DIALOG dlg[29]; int i, ret, open_dlc_after = 1;
	eof_chk_evaluate_all(); memset(dlg, 0, sizeof(dlg));
	dlg[0] = (DIALOG){ eof_window_proc, 0, 0, 760, 360, 0, 0, 0, 0, 0, 0, "Rocksmith Export Quality Checklist (1/10 - 10/10)", NULL, NULL };
	for(i = 0; i < 10; i++) {
		int y = 34 + i * 24, w = (i == 1) ? 662 : (i == 2) ? 404 : (i == 6) ? 606 : ((i == 4 || i == 8 || i == 9) ? 520 : 736);
		// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Keep row 3/10 text at x=12 on the left with width ending before right-side controls
		int lw = (i == 2) ? 520 : w;
		dlg[1 + i] = (DIALOG){ eof_chk_draw_line_proc, 12, y, lw, 20, 0, 0, 0, 0, i, 0, chk_lines[i], NULL, NULL };
		// [END Gemini4Hydrogen&catara | 2026-12-16]
	}
	dlg[11] = (DIALOG){ d_agup_push_proc, 538, 34 + 8 * 24, 140, 20, 0, 0, 0, 0, 0, 0, "Copy Remote", NULL, (void *)eof_chk_copy_remote_btn };
	dlg[12] = (DIALOG){ eof_cdlc_status_proc, 684, 34 + 8 * 24, 64, 20, 0, 0, 0, 0, 0, 0, cdlc_remote_status_txt, NULL, NULL };
	dlg[13] = (DIALOG){ d_agup_push_proc, 538, 34 + 9 * 24, 98, 20, 0, 0, 0, 0, 0, 0, "StemRoller", NULL, (void *)eof_chk_open_stemroller_btn };
	dlg[14] = (DIALOG){ d_agup_push_proc, 642, 34 + 9 * 24, 106, 20, 0, 0, 0, 0, 0, 0, "Stem Dir", NULL, (void *)eof_chk_open_multitrack_dir_btn };
	dlg[15] = (DIALOG){ d_agup_push_proc, 538, 34 + 4 * 24, 98, 20, 0, 0, 0, 0, 0, 0, "UltraStar", NULL, (void *)eof_chk_open_ultrastar_btn };
	dlg[16] = (DIALOG){ d_agup_push_proc, 642, 34 + 4 * 24, 106, 20, 0, 0, 0, 0, 0, 0, "Latest .txt", NULL, (void *)eof_chk_open_latest_txt_btn };
	dlg[17] = (DIALOG){ d_agup_push_proc, 12, 282, 96, 24, 0, 0, 0, 0, 0, 0, "Refresh", NULL, (void *)eof_chk_refresh_btn };
	dlg[18] = (DIALOG){ d_agup_push_proc, 116, 282, 108, 24, 0, 0, 0, 0, 0, 0, "DLCBuilder", NULL, (void *)eof_chk_open_dlcbuilder_btn };
	dlg[19] = (DIALOG){ d_agup_check_proc, 234, 313, 220, 24, 0, 0, 0, D_SELECTED, 0, 0, "Open DLCBuilder after export", NULL, NULL };
	dlg[20] = (DIALOG){ d_agup_button_proc, 460, 312, 180, 26, 0, 0, 13, D_EXIT, 0, 0, "Export & Save Now", NULL, NULL };
	dlg[21] = (DIALOG){ d_agup_button_proc, 648, 312, 100, 26, 0, 0, 27, D_EXIT, 0, 0, "Cancel", NULL, NULL };
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Inline controls for 2/10 (DefT), 3/10 (Auto Fing + Incl. Delta), and 7/10 (GP5 Multi)
	dlg[22] = (DIALOG){ d_agup_push_proc, 678, 34 + 1 * 24, 70, 20, 0, 0, 0, 0, 0, 0, "DefT", NULL, (void *)eof_chk_deft_btn };
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-16] Place Auto Fing and Incl. Delta on the right side of row 3/10 aligned with right column
	dlg[23] = (DIALOG){ d_agup_push_proc, 538, 34 + 2 * 24, 104, 20, 0, 0, 0, 0, 0, 0, "Auto Fing", NULL, (void *)eof_chk_auto_fingerings_btn };
	dlg[24] = (DIALOG){ d_agup_check_proc, 648, 34 + 2 * 24, 100, 20, 0, 0, 0, eof_chk_any_track_has_fingerings() ? (eof_chk_incl_delta_selected ? D_SELECTED : 0) : D_DISABLED, 0, 0, "Incl. Delta", NULL, NULL };
	// [END Gemini4Hydrogen&catara | 2026-12-16]
	dlg[25] = (DIALOG){ d_agup_push_proc, 644, 34 + 6 * 24, 104, 20, 0, 0, 0, 0, 0, 0, "GP5 Multi", NULL, (void *)eof_chk_gp5_multi_import_btn };
	dlg[26] = (DIALOG){ NULL, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, NULL, NULL, NULL };
	// [END Gemini4Hydrogen&catara | 2026-12-16]
	centre_dialog(dlg);
	ret = eof_popup_dialog(dlg, 20);
	open_dlc_after = (dlg[19].flags & D_SELECTED) ? 1 : 0;
	// [BEGIN Gemini4Hydrogen&catara | 2026-12-16]
	if(eof_chk_any_track_has_fingerings()) eof_chk_incl_delta_selected = (dlg[24].flags & D_SELECTED) ? 1 : 0;
	// [END Gemini4Hydrogen&catara | 2026-12-16]
	if(ret == 20) {
		int save_rc = eof_menu_file_save();
		if(save_rc == 0) {
			eof_show_export_xml_summary_and_dlcbuilder(open_dlc_after);
		}
		return save_rc;
	}
	return D_O_K;
}
// [END Gemini4Hydrogen&catara | 2026-12-13 21:29 CET]
// [END Gemini4Hydrogen&catara | 2026-12-13 21:16 CET]
// [END Gemini4Hydrogen&catara | 2026-11-30 18:08 CET]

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
	/* (proc)              (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                    (dp2) (dp3) */
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-24 15:42 CET] CDLC Meta button in Song Properties
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-25 22:32 CET] Paste buttons for Song Title, Artist & Album
	// [END Gemini4Hydrogen&catara | 2026-11-25 22:32 CET]
	// [END Gemini4Hydrogen&catara | 2026-11-24 15:42 CET]
	{ NULL,                0,   0,   0,   0,   0,   0,   0,    0,      0,   0,   NULL,                   NULL, NULL }
};

void eof_prepare_song_menu(void)
{
	unsigned long i;
	int seekp = 0, seekph = 0, seekn = 0, seeknh = 0;
	unsigned long totalnotecount = 0;

		char bmcount = 0;


		}

		}

			unsigned char type;
			unsigned long pos;


		/* track */
		}

		//For the Rocksmith focus Song>Track> menu, replicate the checked/unchecked status for each track entry

		/* seek start */


		/* Song>Catalog>Show */
		/* Song>Catalog>Edit name */
		/* Song>Catalog>Edit timing */
		/* seek catalog entry */



			/* seek first note */

			/* seek last note */


		/* previous/next grid snap/anchor */

		/* seek bookmark # */

		/* seek bookmark */

		/* Previous TS change */

		/* seek to start and end points */



		//Update Song>Catalog>Add enable status, depending on whether any notes are selected (explicitly or implicitly)

		/* copy */
		/* remove catalog entry */
		/* find previous */
		/* find next */

		/* previous/next catalog entry */

		/* catalog */

		/* track */


		/* enable pro guitar and rocksmith submenus */




		/* Second piano roll>Compare */

	}//If a chart is loaded
}

int eof_menu_song_seek_start(void)
{
	char wasplaying = 0;



}

int eof_menu_song_seek_end(void)
{

int eof_menu_song_seek_chart_end(void)
{

int eof_menu_song_seek_rewind(void)
{
		}


int eof_menu_song_seek_first_note(void)
{
	unsigned long i;
	unsigned long first_pos = 0;
	char firstfound = 0;


int eof_menu_song_seek_last_note(void)
{
	unsigned long i;
	unsigned long last_pos = 0;
	char firstfound = 0;


int eof_menu_song_seek_previous_note(void)
{
	unsigned long i;


int eof_menu_song_seek_previous_highlighted_note(void)
{
	unsigned long i;


int eof_menu_song_seek_next_note(void)
{
	unsigned long i;


int eof_menu_song_seek_next_highlighted_note(void)
{
	unsigned long i;


int eof_menu_song_seek_previous_screen(void)
{

int eof_menu_song_seek_next_screen(void)
{

DIALOG eof_song_seek_note_index_dialog[] =
	/* (proc)                          (x)  (y)  (w)  (h)  (fg) (bg)  (key)   (flags) (d1) (d2) (dp)       (dp2)             (dp3) */

int eof_menu_song_seek_note_index(void)
	unsigned long i, index;


		}


				}


}

void eof_song_seek_partial_screen(int direction)
{
	unsigned long amount = ((double)SCREEN_W * (double)eof_zoom);	//The seek amount for one full screen


int eof_menu_song_seek_bookmark_help(int b)
{


int eof_menu_song_seek_bookmark_0(void)
{
}

int eof_menu_song_seek_bookmark_1(void)
{
}

int eof_menu_song_seek_bookmark_2(void)
{
}

int eof_menu_song_seek_bookmark_3(void)
{
}

int eof_menu_song_seek_bookmark_4(void)
{
}

int eof_menu_song_seek_bookmark_5(void)
{
}

int eof_menu_song_seek_bookmark_6(void)
{
}

int eof_menu_song_seek_bookmark_7(void)
{
}

int eof_menu_song_seek_bookmark_8(void)
{
}

int eof_menu_song_seek_bookmark_9(void)
{
}

int eof_menu_song_file_info(void)
{
}

int eof_menu_song_ini_settings(void)
{




int eof_is_number(char * buffer)
{
	int i;



// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 19:12]
#include <dirent.h>
#include <sys/stat.h>

static int cdlc_has_ext_ci(const char *name, const char *ext)
{
		char a = name[nlen - elen + i];
		char b = ext[i];

static int cdlc_seen_filesize(const off_t *sizes, int count, off_t sz)
{
	int i;

static void cdlc_populate_default_tablinks(const char *song_path_or_dir, char *out_buf, size_t out_size)
{
	const char *exts[2] = { ".gp", ".gp5" };
	char dir_buf[1024];
	char *last_slash;
	struct stat st_in;
	int pass;


	}

		struct dirent *ent;
		int seen_count = 0, seen_cap = 0, found_any = 0;

			char full_path[1024];
			struct stat st;
				int next_cap = seen_cap == 0 ? 16 : seen_cap * 2;

static void cdlc_append_paste_semicolon(char *dst, size_t dst_size, const char *clip)
{
// [END Gemini4Hydrogen&catara | 2026-11-29 19:12]

// [BEGIN Gemini4Hydrogen&catara | 2026-11-29 19:26]
#include <dirent.h>
#include <sys/stat.h>

static int cdlc_ci_ends_with(const char *name, const char *ext)
{
		char a = name[nlen - elen + i];
		char b = ext[i];

static int cdlc_size_already_seen(const off_t *sizes, int count, off_t sz)
{
	int i;

static void cdlc_scan_gp_dir_pass(const char *dir_path, const char *ext,
					char *out_buf, size_t out_size,
					int *found_any)
	struct dirent *ent;
		char full_path[1200];
		struct stat st;
		}
			int ncap = (*seen_cap == 0) ? 16 : (*seen_cap * 2);
			*seen_sizes = tmp;
			*seen_cap = ncap;
		*found_any = 1;

static void cdlc_fill_gp_list(const char *project_path_or_dir, char *out_buf, size_t out_size)
{
	const char *exts[2] = { ".gp", ".gp5" };
	char dir_buf[1024];
	char *sep;
	struct stat st_in;
	int pass;


	}

		int seen_count = 0, seen_cap = 0, found_any = 0;

static void cdlc_append_field_paste(char *dst, size_t dst_size, const char *pasted)
{
	/* Trim trailing CR/LF from clipboard if present */
	char *tmp = (char *)malloc(len + 1);
// [END Gemini4Hydrogen&catara | 2026-11-29 19:26]

int eof_menu_song_properties(void)
{
	int old_offset = 0;
	unsigned long i, invalid = 0;
	unsigned long difficulty, undo_made = 0;
	char newlyrics, neweighth_note_hopo, neweof_fret_hand_pos_1_pg, neweof_fret_hand_pos_1_pb, oldaccurate_ts, newaccurate_ts, newfoflc_export_without_pitch_shifts;



				unsigned num = 4, den = 4;
	}//User clicked OK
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



		/* check difficulty before allowing test */
		}

		/* which part are we going to play */
		}


	/* switch to songs folder */
	}

	/* create temporary song folder in library */

	/* save temporary song */
	}

	/* switch to the applicable rhythm game's program folder */
	}

	/* execute appropriate application to launch chart */
	}


	/* switch to songs folder */
	}

	/* delete temporary song folder */

	/* switch back to EOF folder */

}

int eof_menu_song_test_fof(void)
{
}

int eof_menu_song_test_ps(void)
{
}

int eof_menu_track_selected_1(void)
{
}

int eof_menu_track_selected_2(void)
{
}

int eof_menu_track_selected_3(void)
{
}

int eof_menu_track_selected_4(void)
{
}

int eof_menu_track_selected_5(void)
{
}

int eof_menu_track_selected_6(void)
{
}

int eof_menu_track_selected_7(void)
{
}

int eof_menu_track_selected_8(void)
{
}

int eof_menu_track_selected_9(void)
{
}

int eof_menu_track_selected_10(void)
{
}

int eof_menu_track_selected_11(void)
{
}

int eof_menu_track_selected_12(void)
{
}

int eof_menu_track_selected_13(void)
{
}

int eof_menu_track_selected_14(void)
{
}

int eof_menu_track_selected_track_number(unsigned long tracknum, int updatetitle)
{
	unsigned long i;
	unsigned char maxdiff = 4;	//By default, each track supports 5 difficulties



		}


		//Ensure the active difficulty is valid for the selected track
		}

		//Track numbering begins at one instead of zero

}

char * eof_ini_list(int index, int * size)
{
	int ecount = 0;
	char * etextpointer[EOF_MAX_INI_SETTINGS] = {NULL};



				*size = ecount;

int eof_menu_catalog_show(void)
{

int eof_menu_catalog_add(void)
{
	int retval = eof_menu_section_mark(EOF_FRET_CATALOG_SECTION);
}

int eof_menu_catalog_delete(void)
{
	unsigned long i;



}

DIALOG eof_menu_catalog_reorder_dialog[] =
	/* (proc)                          (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)           (dp2) (dp3) */

int eof_menu_catalog_reorder(void)
	unsigned long firstvalid = 1, lastvalid ,newindex;






int eof_menu_catalog_previous(void)
{

int eof_menu_catalog_next(void)
{

int eof_ini_dialog_add(DIALOG * d)
	int i, overwritten = 0;
	unsigned long index;
	char tag[EOF_INI_LENGTH], value[EOF_INI_LENGTH];

	}





}

int eof_ini_dialog_edit(DIALOG * d)
	int i;

	}



void eof_ini_dialog_delete_helper(unsigned long index)
{
	unsigned short i;



void eof_ini_delete(EOF_SONG * sp, unsigned long index)
{
	unsigned short i;



int eof_ini_dialog_delete(DIALOG * d)
	int i;

	}


int eof_menu_song_waveform(void)
{




}

int eof_menu_song_spectrogram(void)
{




}

int eof_menu_song_heatmap(void)
{


}

unsigned long eof_leading_silence_dialog_amount;
DIALOG eof_leading_silence_dialog[] =
	/* (proc)                 (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags)    (d1)  (d2) (dp)                     (dp2) (dp3) */

static void eof_redraw_leading_silence_string(void)
	int junk = 0;
	unsigned long amount;


int eof_leading_silence_radio_proc(int msg, DIALOG *d, int c)
	int retval = d_agup_radio_proc(msg, d, c);	//Process the event

}

int eof_leading_silence_edit_proc(int msg, DIALOG *d, int c)
	int retval = eof_verified_edit_proc(msg, d, c);		//Process the event

}

unsigned long eof_evaluate_leading_silence_dialog(void)
{
	unsigned long silence_length = ULONG_MAX, input, beat_length, count_measure_length = 0;
	unsigned num = 4, den = 4;





}

static long get_ogg_length(const char * fn)
{
	unsigned long length = 0;
	void * oggbuffer;


}

int eof_menu_song_add_silence(void)
{
	unsigned long silence_length = 0;
	unsigned long i, x;
	char fn[1024] = {0};
	char mp3fn[1024] = {0};
	static int creationmethod = 12;	//Stores the user's last selected leading silence creation method (default to re-encode, which is menu item 10 in eof_leading_silence_dialog[])
{
	int retval;
	unsigned long old_eof_music_length = eof_music_length;	//Keep track of the current chart audio's length to compare with after silence was added


	}

	}



	}
	// [BEGIN Gemini4Hydrogen&catara | 2026-11-26 00:00 CET] Load Leading Silence mode & amount from eof.cfg (default: Pad: Milliseconds + 4000 ms)
		int def_radio = get_config_int("eof", "eof_leading_silence_radio", 5);
		int def_amt = get_config_int("eof", "eof_leading_silence_amount", 4000);
	}
	// [END Gemini4Hydrogen&catara | 2026-11-26 00:00 CET]
		// [BEGIN Gemini4Hydrogen&catara | 2026-11-26 00:00 CET] Persist chosen Leading Silence mode & amount in eof.cfg
			int sel_radio = (eof_leading_silence_dialog[2].flags & D_SELECTED) ? 2 : (eof_leading_silence_dialog[3].flags & D_SELECTED) ? 3 : (eof_leading_silence_dialog[6].flags & D_SELECTED) ? 6 : 5;
		}
		// [END Gemini4Hydrogen&catara | 2026-11-26 00:00 CET]


		}//Add silence

			char *stream_copy_message = "Try re-doing this with the re-encode option.";


				//Add RS COUNT measure if applicable
					unsigned num = 4, den = 4, added = 0;
					char undo_made = 1;
					unsigned long beat_length = eof_song->beat[1]->pos - eof_song->beat[0]->pos, ctr;

	}//User clicked OK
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
/*	(proc)				(x)   (y)  (w)	(h) (fg) (bg) (key) (flags) (d1) (d2) (dp)                         (dp2) (dp3) */

int eof_set_cue_volume(void *dp3, int d2)
	//Validate input

}

int eof_audio_cues_slider_proc(int msg, DIALOG *d, int c)
	int recenter = 0;


	}

}

int eof_set_cue_pan(void *dp3, int d2)
	//Validate input

	//Rewrite the specified pan slider string

int eof_chart_audio_pan_button_proc(int msg, DIALOG *d, int c)
		DIALOG *slider = &eof_audio_cues_dialog[6];	//The dialog object for the audio pan slider


int eof_midi_audio_pan_button_proc(int msg, DIALOG *d, int c)
		DIALOG *slider = &eof_audio_cues_dialog[25];	//The dialog object for the midi pan slider


int eof_menu_audio_cues(void)
	unsigned long x;


	}


	//Rebuild the volume/pan slider strings, as they are not guaranteed to be all 100% on launch of EOF since EOF stores the user's last-configured volumes in the config file



int eof_display_flats_menu(void)
{


DIALOG eof_waveform_settings_dialog[] =
	/* (proc)                        (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                        (dp2) (dp3) */

int eof_menu_song_waveform_settings(void)




int eof_spectrogram_settings_wsize[] = {32,128,512,1024,2048};
DIALOG eof_spectrogram_settings_dialog[] =
	/* (proc)				(x)	(y)		(w)	(h)		(fg)(bg)(key)	(flags)	(d1)(d2)(dp)						(dp2)(dp3) */


int eof_menu_song_spectrogram_settings(void)
{
	int i;
	int prev_windowsize;
	char custom_windowsize;
	char is_dirty = 0;
	char prevchk;






	//Set up the color scheme

	//Set up the note range





		//Run through the window sizes
		//Check for the Other box

		//Recreate the spectrogram if we changed the window size
		}

		//Run through the color options

		//Parse the note names
		}

		}

		//Set the various checkboxes



		//Check if the various things that require a re-gen of the
		//px_to_freq table, and if so set the dirty flag

DIALOG eof_catalog_entry_name_dialog[] =
	/* (proc)         (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)           (dp2) (dp3) */

int eof_menu_catalog_edit_name(void)

int eof_menu_song_legacy_view(void)
{


void eof_set_percussion_cue(int cue_number)
{
	}



void eof_seek_by_grid_snap(int dir)
{
	unsigned long adjustedpos = EOF_SEEK_POS;	//Find the actual chart position
	unsigned long originalpos = adjustedpos;
	unsigned long target = 0;

	}


int eof_menu_song_seek_previous_grid_snap(void)
{
}

int eof_menu_song_seek_next_grid_snap(void)
{
}

int eof_menu_song_seek_previous_anchor(void)
{
	unsigned long b;




}

int eof_menu_song_seek_next_anchor(void)
{
	unsigned long b;


	}


}

int eof_menu_song_seek_first_beat(void)
{


}

int eof_menu_song_seek_previous_beat(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);



}

int eof_menu_song_seek_next_beat(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);



}

int eof_menu_song_seek_previous_measure(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);
	unsigned num = 0, ctr;
	unsigned long originalpos = EOF_SEEK_POS;



int eof_menu_song_seek_next_measure(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);
	unsigned num = 0, ctr;
	unsigned long originalpos = EOF_SEEK_POS;



int eof_menu_song_seek_previous_ts_change(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);



	}

}

int eof_menu_song_seek_next_ts_change(void)
{
	unsigned long b = eof_get_beat(eof_song, EOF_SEEK_POS);



	}

}

int eof_menu_previous_chord_result(void)
{

int eof_menu_next_chord_result(void)
{

int eof_menu_song_raw_MIDI_tracks(void)
{

DIALOG eof_raw_midi_tracks_dialog[] =
	/* (proc)            (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)            (dp2) (dp3) */
//	{ d_agup_push_proc,  425, 124, 68,  28,  2,   23,  'd',  D_EXIT, 0,   0,   "&Desc",        NULL, eof_raw_midi_dialog_desc },

struct eof_MIDI_data_track * eof_MIDI_track_list_to_enumerate;
char * eof_raw_midi_tracks_list(int index, int * size)
{
	struct eof_MIDI_data_track *trackptr;
	unsigned long ctr;


			*size = 0;
		}

		*size = ctr;
	}



int eof_raw_midi_dialog_delete(DIALOG * d)
	struct eof_MIDI_data_track *trackptr, *prevptr = NULL, *tempptr;
	unsigned long ctr;



DIALOG eof_raw_midi_add_track_dialog[] =
	/* (proc)            (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)            (dp2) (dp3) */

int eof_raw_midi_track_import(DIALOG * d)
	unsigned long ctr;
	struct eof_MIDI_data_track *ptr, *selected = NULL, *prev = NULL;
	char canceled = 0;
	int junk;


	//Find the selected track in the linked list

	//Validate the user's selection
		struct eof_MIDI_data_track *prevptr = NULL, *next = NULL;

//Remove the selected track from the linked list, add it to the project and redraw eof_raw_midi_add_track_dialog


}

int eof_raw_midi_dialog_add(DIALOG * d)
	char * returnedfn;
	char tempfilename[1024] = {0};
	struct eof_MIDI_data_track *tail = NULL, *ptr, *next;
	unsigned long ctr;
	int junk;

	}
		int delay;


//Have user browse for a MIDI/RBA file

//Parse the MIDI delay from song.ini if it exists in the same folder as the MIDI

//Build a linked list of track information


//Launch dialog to allow the user to import one or more tracks

//Remove all tracks (that weren't stored) from memory
		}
	}//If the user selected a file
}

DIALOG eof_seek_beat_measure_dialog[] =
	/* (proc) 		        (x)	(y)	(w)	(h)	(fg) (bg) (key) (flags)	(d1)(d2)(dp)						(dp2) (dp3) */

int eof_custom_seek_beat_measure_edit_proc(int msg, DIALOG *d, int c)
	//Check ASCII code input
		unsigned c2 = (c & 255);	//The lower 8 bits is the scan code of the key press


}

int eof_menu_song_seek_beat_measure(void)
{
	unsigned long measurecount;
	int retval, done = 0;
	static unsigned long lastselected = 3;	//By default, select the seek to measure option, which is probably going to be used more when using musical composition as a charting aid



	//Create the beat and measure strings

			unsigned long input = atol(eof_etext3);

int eof_menu_song_disable_click_drag(void)
{
}

int eof_menu_song_seek_catalog_entry(void)
{

DIALOG eof_song_seek_timestamp_dialog[] =
	/* (proc)                 (x)  (y)  (w)  (h)  (fg) (bg)  (key)   (flags) (d1) (d2) (dp)       (dp2)             (dp3) */

int eof_menu_song_seek_timestamp(void)
	unsigned long sum = 0, number = 0, digit, leadingzeroes = 0, index, nonzero = 0;
	char ch, invalid = 0, period = 0, colon = 0;
	char min_encountered = 0, sec_encountered = 0, ms_encountered = 0;





		//Handle any remaining number that didn't end with a designation

			unsigned long lastbeat, lastpos;


}

int eof_menu_song_seek_start_point(void)
{

}

int eof_menu_song_seek_end_point(void)
{

}

int eof_find_note_sequence(EOF_SONG *sp, unsigned long target_track, unsigned long target_start, unsigned long target_size, unsigned long input_track, unsigned long input_diff, unsigned long start_pos, char direction, unsigned long *hit_pos)
{
	unsigned long match_count = 0;
	char start_found = 0, match;


	//Find the first input note before/after the starting timestamp, depending on the search direction


	//Search until the first/last note for a match, depending on the search direction
			}
				*hit_pos = eof_get_note_pos(sp, input_track, match_pos);	//Store the timestamp of the first note in the match


int eof_find_note_sequence_time_range(EOF_SONG *sp, unsigned long target_track, unsigned long target_diff, unsigned long target_start_pos, unsigned long target_end_pos, unsigned long input_track, unsigned long input_diff, unsigned long start_pos, char direction, unsigned long *hit_pos)
{
	unsigned long ctr, target_start = 0, target_size = 0, notepos;


	//Find the first note and count the total number of notes within the specified time span


	//Perform the search
}

int eof_menu_catalog_find(char direction)
{
	unsigned long hit_pos = 0;



int eof_menu_catalog_find_prev(void)
{
}

int eof_menu_catalog_find_next(void)
{
}

int eof_menu_catalog_toggle_full_width(void)
{

}

unsigned long eof_phrase_edit_timing_original_start;	//Track the start and end timestamps for the phrase whose timing is being edited, so they can be restored during radio button changes
unsigned long eof_phrase_edit_timing_original_end;
DIALOG eof_phrase_edit_timing_dialog[] =
	/* (proc)                         (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                  (dp2) (dp3) */

int eof_phrase_edit_timing_edit_proc(int msg, DIALOG *d, int c)
	int junk = 0;

		char input_char = tolower(c & 0xFF);

}

int eof_phrase_edit_timing_radio_proc(int msg, DIALOG *d, int c)




}

int eof_phrase_edit_timing(unsigned long *start, unsigned long *end, unsigned long startval, unsigned long endval)
{
	unsigned long newstart, newend;
	int retval;




			}
				*start = newstart;
				*end = newend;
	}while(retval == 11);	//Run the dialog again if the Copy button was clicked

}

int eof_menu_song_catalog_edit_timing(void)
{
	int note_selection_updated;
	unsigned long start, end;



}

int eof_menu_song_catalog_copy(void)
{
	unsigned long i;
	unsigned long first_pos = 0, note_pos, end_pos = 0;
	char first_pos_read = 0;
	unsigned long first_beat = 0;
	char first_beat_read = 0;
	unsigned long copy_notes = 0;
	char clipboard_path[50];
	unsigned long track, start, end;
	unsigned char type;


	/* first, count the applicable notes */

	/* get ready to write clipboard to disk */
	}

	}

				/* write note data to disk */

}

int eof_menu_song_toggle_second_piano_roll(void)
{
}

int eof_menu_song_swap_piano_rolls(void)
{
	int temp_track, temp_type, temp_pos;


int eof_menu_song_toggle_piano_roll_sync(void)
{

int eof_menu_song_rocksmith_fingering_view(void)
{
}

int eof_menu_song_flat_dd_view(void)
{
}

int eof_menu_song_rocksmith_export_chord_techniques(void)
{
}

int eof_menu_song_rocksmith_suppress_dynamic_difficulty_warnings(void)
{
}

int eof_check_fret_hand_positions(void)
{
	char undo_made = 0;

}

int eof_check_fret_hand_positions_menu(void)
{
	char undo_made = 0;

}

int eof_check_fret_hand_positions_option(char report, char *undo_made)
{
	unsigned long tracknum, ctr, ctr2, ctr3, bitmask, startpos = 0, endpos;
	unsigned char position, lowest, highest;
	char width_warning = 0, problem_found = 0, started = 0, phrase_warning, unset_warning = 0;
	unsigned long ignorewarning = 0;	//Tracks which warnings the user has suppressed by answering "Ignore" to a prompt
	int ret = 0;
	unsigned limit = 21;	//Rocksmith 2's fret hand position limit is 21
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered


	}




		//Check to ensure that defined fret hand positions don't conflict with defined notes
							unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference


						unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference
						char triggered = 0;


						unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

							char *warning = NULL;
							char warning1[] = "Warning:  This note is lower than the highlighted range of the fretboard.";
							char warning2[] = "Warning (RS1):  This note is higher than the highlighted range of the fretboard.";

						}//If the calling function wanted to prompt the user about each issue found
					}//If the note is not open, and its fret value goes outside of the highlighted fret range based on the current fret hand position in place

								unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

				}//A fret hand position is in effect
			}//For each note in the track

			//Check to ensure that each difficulty of an RS phrase defines a fret hand position
					//Take moveR into account
					unsigned long event_pos = eof_song->beat[ctr2]->pos;	//The effective position of the examined phrase/section, depending on the presence of a moveR phrase
					unsigned long mover_pos = eof_beat_contains_mover_rs_phrase(eof_song, ctr2, ctr, NULL);	//Determine if this beat has a "moveR" phrase



									unsigned char original_eof_2d_render_top_option = eof_2d_render_top_option;	//Back up the user's preference

						}//For each of the 255 possible difficulties
					}//If the first phrase marker has been encountered, this beat marks the end of a phrase
					}

				}//If this beat has a section event (RS phrase) or a phrase is in progress and this is the last beat, it marks the end of any current phrase and the potential start of another
			}//For each beat in the project
		}//If this track has any manually defined fret hand positions

	}//For each track in the project

	}

	}

}

DIALOG eof_menu_song_time_range_dialog[] =
	/* (proc)                (x)  (y)  (w)  (h)  (fg) (bg) (key) (flags) (d1) (d2) (dp)                   (dp2) (dp3) */

int eof_run_time_range_dialog(unsigned long *start, unsigned long *end)
{
	unsigned long newstart, newend;



		}

		*start = newstart;
		*end = newend;
	}

}

int eof_menu_song_highlight_non_grid_snapped_notes(void)
{

}

void eof_song_highlight_non_grid_snapped_notes(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, ctr2, loopcount = 1, tflags, thispos, lastpos = 0;
	int thisisgridsnapped, lastisgridsnapped = 0;


	}


}

unsigned long eof_song_count_non_grid_snapped_notes(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, thispos, lastpos = 0, notecount = 0;
	int thisisgridsnapped, lastisgridsnapped = 0;
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered




}

int eof_menu_song_highlight_arpeggios(void)
{

}

void eof_song_highlight_arpeggios(EOF_SONG *sp, unsigned long track)
{
	unsigned long ctr, ctr2, ctr3, tracknum, loopcount = 2;



unsigned long eof_menu_song_compare_difficulties(unsigned long track1, unsigned diff1, unsigned long track2, unsigned diff2, int function)
{
	unsigned long ctr, ctr2;
	char restore_tech_view = 0;		//If tech view is in effect, it is temporarily disabled until after the secondary piano roll has been rendered
	char restore_tech_view2 = 0;
	unsigned long diffcount = 0;


	//Compare normal notes
		unsigned long pos1, pos2;
		int match = 0, timematch = 0;






	//Compare tech notes if applicable
		unsigned long technotepos, notepos, techflags, techeflags, ctr3;


			int match = 0;
			unsigned long flags = 0, eflags = 0;


			//Look for a matching tech note in the comparison track

			//Look for matching techniques on a normal note in the comparison track

					//Determine the entire set of flags and extended flags applied to the matching gems in the normal note

					//Compare timing specific techniques if applicable


}

int eof_menu_song_compare_piano_rolls(int function)
{
	unsigned long diffcount;
	char *plural = "s";
	char *singular = "";
	char *plurality = plural;


	//Compare the secondary piano roll against the first and highlight the secondary track's differences

	//Compare the primary piano roll against the secondary piano roll
	}


}

int eof_menu_song_singly_compare_piano_rolls(void)
{
}

int eof_menu_song_doubly_compare_piano_rolls(void)
{
}

int eof_menu_song_add_floating_text_event_at_timestamp(unsigned long timestamp)
{
	unsigned long ctr;
	char undo_made = 0;


	///Check if there is already a floating text event at this position

	///Check if the specified position is on a beat marker

}

int eof_menu_song_add_floating_text_event(void)
{
}

int eof_menu_song_add_floating_text_event_at_mouse(void)
{
	}

}
