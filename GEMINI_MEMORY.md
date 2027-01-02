# Gemini Project Memory — Editor on Fire (macOS / Rocksmith Workflow)

## 1. Repository & Build Context
- **Fork:** `catara/editor-on-fire` (native Apple Silicon `arm64` Cocoa/Aqua build `EOF-Cocoa.app` + Rocksmith toolbar & 10-point Export checklist).
- **Source & Build Scripts:** C sources live in `src/`; macOS build scripts are `./build_eof_cocoa.sh` and `./build_eof_xquartz.sh`; build notes are in `README_MACOS_BUILD.md`.
- **External Tools:** `DLCBuilder.app` lives at `/Users/ladmin/Rocksmith2014.NET/artifacts/osx-arm64/DLCBuilder.app` (binary: `Contents/MacOS/DLCBuilder`).

## 2. Shell & Code-Pasting Rules (CRITICAL)
- **Never paste raw C code into `zsh`:** Pasting C declarations/expressions (`char buf[PATH_MAX];`, `*ptr`, `=`, `snprintf(...)`) into `zsh` causes globbing and syntax errors (`no matches found`, `= not found`, `bad pattern`).
- **Always apply C edits via files or Python/heredoc scripts:** When modifying `.c` files from Terminal, use an editor, `git apply`, or a quoted `python3 - << 'EOF'` script—never raw C in `zsh`.
- **File Extensions:** Watch out for double extensions such as `.rs2dlc.rs2dlc` when resolving project files.

## 3. Character Encoding / Unicode Conventions
- **EOF C UI & Allegro/Cocoa Text:** Keep C string literals and UI labels compatible with EOF's bitmap/font rendering (prefer plain ASCII or verified glyphs used by existing toolbar/dialog strings unless UTF-8 rendering is confirmed in that widget).

## 4. Files Modified & Maintained in This Workflow
- `GEMINI_MEMORY.md` — Persistent context & lessons learned for new Gemini chat threads.
- *(Add modified `src/*.c` / `src/*.h` files here as we update them, e.g., Rocksmith Export / `DLCBuilder` launcher).*

## 5. Current Active Task
- Update EOF's `DLCBuilder` launch logic so it scans the current project folder for the newest `*.rs2dlc` file by modification time (`mtime`), avoids `.rs2dlc.rs2dlc` mismatches, and passes it to `DLCBuilder` (falling back to launching `DLCBuilder.app` empty if none exists).

## Confirmed .rs2dlc Path Behavior
- Project files in EOF folders may use `.rs2dlc.rs2dlc` (e.g., `Pascow-Featuring-SamKat_Big-Pump-Goes-My-Heart.rs2dlc.rs2dlc`) inside iCloud-synced `Desktop` folders.
- `find "$PROJECT_DIR" -maxdepth 1 -name "*.rs2dlc"` with `stat -f "%m %N"` and `sort -nr` reliably finds the latest file when filtering out `.rs2dlc.rs2dlc` is not used.
- `src/menu/song.c` — Rocksmith export checklist, XML summary dialog, and `DLCBuilder` launch handling.
- Updated `eof_launch_dlcbuilder_tool()` and added `eof_resolve_latest_rs2dlc()` in `src/menu/song.c` (2026-12-14) to pass the newest `*.rs2dlc` file (including `*.rs2dlc.rs2dlc`) from the active project folder when opening `DLCBuilder`.
- Updated `eof_launch_external_tool()` in `src/menu/song.c` (2026-12-14) so launching `DLCBuilder` from External Apps (E-APPs) also resolves and passes the latest `*.rs2dlc` file from the song folder.
- Placed `eof_resolve_latest_rs2dlc()` above its callers in `src/menu/song.c` (2026-12-14) to fix the implicit non-`static` declaration compile error.

## DLCBuilder .rs2dlc & E-APPs Update (2026-12-14)
- Logged `eof_resolve_latest_rs2dlc()` and `DLCBuilder` `.rs2dlc` auto-open across both export/checklist and External Apps (`E-APPs`) in `README_MACOS_BUILD.md`.
- Note: Keep new `// [BEGIN ...]` / `// [END ...]` blocks cleanly paired and non-overlapping when editing `src/menu/song.c`.

## GP Import Uses GP Track Names (2026-12-16)
- Added `eof_gp_import_use_track_names` preference with `eof.cfg` persistence, Import/Export preferences checkbox, and GP track name application in `src/gp_import.c`, wrapped in `// [BEGIN Gemini4Hydrogen&catara | 2026-12-16]` / `// [END Gemini4Hydrogen&catara | 2026-12-16]` markers and logged in `README_MACOS_BUILD.md`.
- Updated `src/gp_import.c` (2026-12-16) so `eof_gp_import_use_track_names` also sets `altname` and `EOF_TRACK_FLAG_ALT_NAME` on destination tracks.
### Checklist DefT, Auto Fingerings + Incl. Delta, Import Enter & GP5 Multi-Track Mapping (2026-12-16 16:37)
- **Items 1/10 & 2/10 (`DefT`):** Added a `DefT` button in `eof_menu_rocksmith_export_checklist()` (`src/menu/song.c`) invoking `eof_apply_default_rs_tones()` (`src/editor.c`) and refreshing checklist status.
- **Item 3/10 (`Auto Fing` + `Incl. Delta`):** Added an `Auto Fing` button alongside an `Incl. Delta` checkbox (`src/menu/song.c`) that stays disabled (`D_DISABLED`) when no track has fingerings and stays enabled (preserving selection) when fingerings exist.
- **Import `Enter` behavior:** Configured `eof_import_to_track_dialog` (`src/main.c`) so pressing `Enter` activates `Import`/`OK` rather than `Cancel`.
- **Item 7/10 (`B:%d` fix & `GP5 Multi`):** Fixed bass role counting (`bass_cnt`) in `eof_chk_evaluate_all()` and added `GP5 Multi` with a pre-import summary & editable per-track destination dialog, a `"Load for all selected tracks (except Drums & Vocals)"` checkbox (always initially unselected), default mappings (`Piano` -> Rhythm `PART REAL_GUITAR_22` / `PART REAL_GUITAR` / `PART REAL_GUITAR_BONUS`, `Sax` -> `PART REAL_GUITAR`), and `[gp_track_mapping]` entries in `eof.cfg` (`src/config.c`).
- **Settings/Dialog Checkboxes:** Always verify target `DIALOG` struct/indices, parent window bounds and button `y` positions, config persistence (`src/config.c`), and delete stale `.o` files before `./build_eof_cocoa.sh`.

### GP5 Multi Direct Track Import & Full GP5 Track Summary (2026-12-17 14:12)
- Updated `eof_chk_gp5_multi_import_btn()` in `src/menu/song.c` (`// [BEGIN Gemini4Hydrogen&catara | 2026-12-17]`) to always open the `.gp5`/`.gp` file selector first, display all GP5 tracks as `<Track Name> (<Instrument>) ->` mapped to editable EoF destinations, and import checked tracks directly via `eof_gp_import_track()` (without calling `free(gp->measure)`).


## 6. Build & GitHub Push Safety Rules (CRITICAL)
- **Strict `&&` Command Chaining:** Always put `&& \` on the opening `python3 - << 'EOF' && \` line and `EOF` alone on the closing line, so any failed `assert` or patch error aborts immediately before compiling or pushing to GitHub.
- **No Empty Commits/Pushes:** Never run `build_eof_cocoa.sh` or `git push` unless source/doc changes were actually written and verified.

### 21-Track Compatibility, Crash-Log Diagnostics & CDLC Language/Live/Cover Fields (2027-01-02 01:32)
- **21-Track Layout (`B33/G33/B44/G44/B55/G55`) & `.eof` Backward Compatibility (`src/song.c`):** `EOF_TRACKS_MAX` is `22` (`0..21`), where track `21` is unimplemented `PART REAL_KEYS` (`EOF_PRO_KEYS_TRACK_FORMAT`). `eof_save_song()` must cap `track_count` at `EOF_TRACK_PRO_GUITAR_55 + 1` (`21`) and omit trailing empty bonus/extended tracks (`14..20`) when unpopulated; `eof_load_song_pf()` must cleanly skip `EOF_PRO_KEYS_TRACK_FORMAT` (`13` header bytes) rather than aborting so previously saved 22-track `.eof` projects remain loadable.
- **Guard `eof_song->track[tr]` Bounds (`src/editor.c`):** Older `.eof` files have `eof_song->tracks == 14` or `19`, leaving `eof_song->track[19..20]` `NULL`. Always check `tr < (int)eof_song->tracks && eof_song->track[tr] != NULL` before dereferencing `flags` or `name`.
- **Crash-Log-First Diagnostics:** When investigating crashes or load failures, check `~/Library/Logs/DiagnosticReports/eof*.ips` and `~/Library/Logs/eof_log.txt` first.
- **`last_song.txt` & Native Menu Startup (`src/main.c`):** Save `last_song.txt` from `eof_song_path + eof_loaded_song_name` (never `eof_filename`, which lyric/GP imports overwrite), and call `eof_prepare_menus()` before `eof_set_up_native_menus(eof_main_menu)` so `File -> Load` (`Cmd+O`) binds to `eof_filtered_file_menu`.
- **CDLC / Fork Properties (41 Fields) & Semantic Version Counter:** Added `Language` dropdown (`EN`, `DE`, `FR`, `IT`, `JP`, `CH`, `RO`), `Is_Live`, and `Is_Cover` checkboxes to `eof_cdlc_metadata_dialog` (`src/menu/song.c`, persisted in `cdlc_meta.ini`), and upgraded `build_eof_cocoa.sh` to `v0.2.<newfeatures>.<fixes>.<compilation_counter>.<compilation_timestamp>`.
