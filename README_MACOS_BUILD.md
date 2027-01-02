# Editor on Fire (EOF) — Apple Silicon macOS Build & Rocksmith streamlining UI accessibility features Fork

- **Authors:** Gemini4Hydrogen & catara
- **Fork Repository:** `https://github.com` (forked from `raynebc/editor-on-fire` `rc16`)
- **Current Version:** `v0.3.26.235.260.20270102-1742` (`v0.3.<compilation_counter>.<compilation_timestamp>`)
- **Last Updated:** 2026-12-17 15:40 CET
- **Target Platform:** Apple Silicon Macs (M1/M2/M3/M4+) running **macOS 27.2.x** (plus portable `linux/amd64` Docker + XQuartz build)
- **Dependencies:** `NewCreature/Allegro-Legacy` + `Allegro 5` + `alogg` + `dylibbundler`

![EOF-Cocoa Main Editor with Rocksmith Focus & Custom Toolbar](docs/screenshots/eof-cocoa-toolbar-overview.png)

---

## Quality-of-Life (QoL) Improvements

1. **One-Click Build from Latest Upstream Source (`build_eof_cocoa.sh` & `build_eof_xquartz.sh`)**
   - Compiles the latest code directly from [`raynebc/editor-on-fire`](https://github.com/raynebc/editor-on-fire) on Apple Silicon macOS whenever official prebuilt Mac binaries on [`ignition4.customsforge.com/eof`](https://ignition4.customsforge.com/eof) lag behind upstream hotfixes (or lack Apple Silicon `arm64` native builds).
   - **Native Cocoa (`build_eof_cocoa.sh`) vs. XQuartz/Linux (`build_eof_xquartz.sh`) — Why Both Are Included:**
     - **`EOF-Cocoa.app` (`build_eof_cocoa.sh`):** Native Apple Silicon (`arm64`) Cocoa/OpenGL build with crisp Retina rendering, native macOS menus, low idle CPU (~5%), and zero external X11 server overhead — best for daily charting.
     - **`EOF-XQuartz.app` (`build_eof_xquartz.sh`):** Runs the upstream Linux/X11 binary inside a reproducible `linux/amd64` Docker container routed over XQuartz + PulseAudio — useful as a **100% upstream-identical reference environment** to verify behavior against upstream Linux/Windows builds, test upstream changes without macOS Cocoa/Allegro-Legacy windowing differences, or run cleanly on Macs without installing Homebrew build dependencies locally.

2. **Single-Row Full-Height 17-Button Rocksmith & Editing Toolbar (`src/editor.c`, `y = 3..21`)**
   - **6 Track Switcher Buttons (`Lead`, `Bass`, `Rhy`, `BonG`, `BonB`, `Voc`):**
     - **Green:** Currently active track.
     - **Blue + `*` prefix:** Track contains charted notes or lyrics.
     - **Dark Gray:** Empty track.
     - **Dynamic Arrangement & Flag Tags:** Automatically appends `:R` (Rhythm), `:L` (Lead), `:B` (Bonus), and `:A` (Alternate).
   - **11 Action Shortcut Buttons (`+Tone`, `DefT`, `+Sect`, `FHP`, `Rest`, `Prev`, `Rate`, `Swap`, `Props`, `Sil`, `Imp`):**
     - **`+Tone`:** Add Rocksmith tone change (`eof_track_rs_tone_change_add`).
     - **`DefT`:** Interactive Default Rocksmith Tones & Auto-Sections across all 5 Pro Guitar/Bass tracks (`Lead`, `Bass`, `Rhythm`, `Bonus Lead`, `Bonus Bass`) — always displays a confirmation/status summary dialog listing planned actions or existing RS sections before applying; places `Default_Guitar`/`Default_Bass` at `0 ms`, places `Guitar_Lead`/`Guitar_Rhythm`/`Bass` `0.5s` (or `0.05s` near song start/pad end) before each track's first note as Default, reads customizable tone names from `eof.cfg` (`[rocksmith_tones]`), and auto-creates `Intro` / `Pre-verse` (`>=2s` second instrument entry) / `solo` (`>=30s` Lead entry) across all tracks when no sections exist yet.

       ![Default Tones & Sections Summary Dialog](docs/screenshots/eof-default-tones-sections.png)

     - **`+Sect`:** Add Rocksmith section marker (`eof_rocksmith_section_dialog_add`).
     - **`FHP`:** List/edit Fret Hand Positions (`eof_track_fret_hand_positions`).
     - **`Rest` / `Prev`:** Select rest of notes (`eof_menu_edit_select_rest`) or previous notes (`eof_menu_edit_select_previous`).
     - **`Rate`:** Set custom playback speed (`eof_menu_edit_playback_custom`) with 5 one-click quick preset buttons (`10%`, `25%`, `50%`, `75%`, `100%`).
     - **`Swap`:** Swap main and secondary piano rolls (`eof_menu_song_swap_piano_rolls`).
     - **`Props`:** Open Song Properties (`eof_menu_song_properties`).
     - **`Sil`:** Add Leading Silence (`eof_menu_song_add_silence`), defaulting to `Pad: Milliseconds` + `4000` ms and persisted in `eof.cfg` (`eof_leading_silence_radio`, `eof_leading_silence_amount`).
     - **`Imp`:** Context-aware import — opens **Lyrics Import** when `Voc` is active, and **Guitar Pro (.gp5) Import** on Guitar/Bass tracks.
     - **`E-APPs`:** External "Call" Apps Menu — one-click launcher from the top toolbar for **UltraStar-Creator**, **StemRoller**, **DLCBuilder** (auto-opening the newest `*.rs2dlc` project in the active song folder), **Audacity**, **TuxGuitar**, and **psarc2feedpak**, with configurable Mac/PC paths in `eof.cfg`.

       ![External Application Toolbar](docs/screenshots/eof-external-apps.png)

3. **CDLC / Fork Metadata Dialog (`Song > Properties > CDLC Meta...`, `src/menu/song.c`, `src/config.c`, `src/menu/file.c`, `src/main.c`)**
   - Adds a **`CDLC Meta...`** button inside Song Properties opening a 29-field dialog saved to `<song_folder>/cdlc_meta.ini` (alongside all 16 standard `[SongProperties]` keys populated directly from `eof_song->tags`):
     - **18 Text Fields with Smart `Paste` Buttons:** `Version`, `CDLCID`, `txt_EoFPath`, `YBLink`, `BasedOnYB`, `BasedOnCF`, `BaseOnRB`, `BasedOn_GP`, `TabLinks`, `Spotify`, `Description`, `toDo`, `ToneDetails`, `SaveRemotelyPath`, `PackageDate`, `UpdateDate`, `PackageDetails`, `CF_Author`. Multi-value source fields (`BasedOnYB`, `BasedOnCF`, `BaseOnRB`, `BasedOn_GP`, `TabLinks`) **append** pasted clipboard entries separated by `;` instead of overwriting.
     - **GP Track Import Logging (`Description`):** Importing a Guitar Pro track (`File > Import > Guitar Pro`) automatically appends `<filename.gp5>: GP Track <N> (<GP Track Name>) -> <EOF Track Name>` to `Description` (`Comments`) in `cdlc_meta.ini`.
     - **Auto-Fill `.gp` / `.gp5` Files (`TabLinks`):** Automatically scans the active song folder on load and populates unique `.gp` (or fallback `.gp5`) filenames when `TabLinks` is empty.
     - **Automatic `PackageDate` & `UpdateDate`:** Populates `PackageDate` (`YYYY-MM-DD`) on project creation/open if empty, and records `UpdateDate` (`YYYY-MM-DD`) automatically on first `File > Save` if empty.
     - **Configurable Fallback Remote Paths (`[paths]` in `eof.cfg`):** Reads/writes `dlcm_Mac`, `dlcm_PC`, `dlcm_Remote`, `dlcm_NAS`, and `dlcm_TempPath` in `eof.cfg` (`[paths]`), automatically selecting the first reachable directory for `SaveRemotelyPath`.
     - **`SaveRemotelyPath` Folder Picker, Song-Folder `Copy` & `OK`/`NOK` Status Badge:** Includes a native macOS folder picker (`...`), a **`Copy`** button that recursively copies the entire active song folder into `SaveRemotelyPath`, and a live green **`OK`** / red **`NOK`** indicator verifying `notes.eof` presence at the destination.
     - **8 Checkboxes:** `SaveInVerisonInfo`, `SaveInDB`, `SaveRemotely`, `Has_Slide`, `Has_Acoustic`, `NOTProductionReady`, `Has_AIUsedForGeneration`, `Is_AIFullyGenerated`.
     - **3 Auto-Synced Fields:** `Songtitle`, `Artist`, and `Album` sync automatically from Song Properties on Save/OK.
     - **Sidecar File Design (`<song_folder>/cdlc_meta.ini`):** Creates a dedicated `cdlc_meta.ini` sidecar file in the active song folder rather than altering EOF's strict binary `.eof` format, ensuring 100% compatibility with upstream EOF, Rocksmith Toolkit, and DLC Builder.

   ![CDLC / Fork Properties (32 Fields & Remote Sync)](docs/screenshots/eof-cdlc-fork-properties.png)

4. **One-Click `Save` & 10-Point Rocksmith Export Quality Checklist (`Export`, `src/editor.c`, `src/menu/song.c`)**
   - **Emerald `Save` Button:** Instant one-click project save (`eof_menu_file_save`) directly from the top toolbar.
   - **Orange `Export` Button (10-Point RS Export Quality Checklist `1/10` – `10/10`):** Opens a pre-export validation dialog checking:
     - `1/10` **a.** Sections & phrases set on every populated Pro Guitar/Bass track (`>=1` RS section & `>=1` RS phrase per track).
     - `2/10` **b.** Tones & default tone (`>=2` tone changes and `1` default tone per track).
     - `3/10` **c.** Fingerings / Fret Hand Positions (`>=1` FHP per track).
     - `4/10` **d.** Lead-in silence (`first note/lyric >= 4.000s`).
     - `5/10` **e.** Lyrics present (`>=1` lyric entry in `PART VOCALS`).
     - `6/10` **f.** Source trail (`YBLink`, `TabLinks`, or GP source recorded in CDLC metadata).
     - `7/10` **g.** Distinct track arrangement roles (`Lead`, `Rhythm`, `Combo`, `Bass`).
     - `8/10` **h.** Song author / charter (`Frettist` set in Song Properties).
     - `9/10` **i.** Remote folder backup (`notes.eof` synced to `SaveRemotelyPath`, with inline **`Copy Remote`** button & **`OK`/`NOK`** badge).
     - `10/10` **j.** Multitrack audio stems (`guitar/guitar - *.wav` present, with inline **`StemRoller`** and **`Stem Dir`** buttons).
   - **Inline Quick-Fix & Import Actions inside Checklist:** Includes **`DefT`** (tones & sections), **`Auto Fing` + `Incl. Delta`** (auto-generate fret hand positions), **`UltraStar` + `Latest .txt`** (lyrics workflow), **`GP5 Multi`** (full `.gp5`/`.gp` track summary with GM instrument names and direct multi-track import into EoF destinations), **`Copy Remote`**, **`DLCBuilder`** (auto-opens newest `.rs2dlc`), and **`Export Save Now`**.

   ![Rocksmith Export Quality Checklist (1/10 - 10/10)](docs/screenshots/eof-rs-export-checklist.png)

   ![Export Complete & Package Summary](docs/screenshots/eof-rs-export-summary.png)

   ![Multitrack Audio Stem Playback Selector](docs/screenshots/eof-multitrack-playback_selection.png)

5. **Smart Startup & Preference Persistence (`src/main.c`, `build_eof_cocoa.sh`)**
   - **Auto-Load Last Project:** Saves the active `.eof` path to `~/Library/Application Support/EOF/last_song.txt` on exit and re-opens it automatically on next launch if no CLI argument is passed.
   - **Session & Dual-Lane State Persistence (`[autoload_state]` in `eof.cfg`):** Saves and restores active primary track (`track1`, falling back to `PART REAL_BASS`), secondary piano roll state & track (`second_piano_roll`, `track2`), and playback speed (`playback_speed`) across launches on the **1st difficulty (`0`)**.
   - **Suppress Non-Alphanumeric RS Section/Phrase Save Warning (`cataras-ignoresavewarning` in `eof.cfg`, `src/menu/file.c`, `src/config.c`):** When `cataras-ignoresavewarning = 1` under `[preferences]` in `eof.cfg`, skips the `Warning (RS): At least one RS section/phrase has a non alphanumeric character... Cancel save?` prompt on save without moving the cursor.
   - **Keep `File > Default INI settings` Visible in Rocksmith Focus (`src/menu/file.c`):** Prevents `Rocksmith focus` from hiding `File > Default INI settings` so `charter = catara` and custom default `song.ini` tags remain accessible.
   - **Persistent `eof.cfg`:** Automatically backs up `Contents/Resources/eof/eof.cfg` to `~/Library/Application Support/EOF/eof.cfg` before rebuilding and restores it afterward.

5. **Fork Attribution in `Help > About` (`src/menu/help.c`)**
   - Displays `Forked from raynebc/editor-on-fire main as of <YYYY-MM-DD> (Catara's fork v0.1.<counter>)` alongside upstream version and copyright strings.

---

## macOS Functional & Stability Fixes

1. **Native macOS Menu Heap Overflow & `SIGBUS` Crash Fix (`src/menu/native.h`, `src/menu/native.c`)**
   - Upstream `EOF_MAX_MENU_ITEMS` (`1024`) overflowed on startup in `rc16` + Rocksmith Focus submenus, corrupting heap pointers and causing random `SIGBUS` crashes on launch and menu clicks.
   - Raised `EOF_MAX_NATIVE_MENUS` (`256` -> `1024`) and `EOF_MAX_MENU_ITEMS` (`1024` -> `8192`), zero-initialized `a4_menu_item_data` with `calloc`, and added bounds/`NULL` guards to `index_a4_menu_item`, `update_native_menu`, `call_menu_proc`, and `eof_handle_native_menu_clicks`.

2. **Transport Controls Fix (`Play`, `Seek Start`, `Seek End`) on macOS (`src/editor.c`)**
   - Fixed a bug where `|<`, `Play`, and `>|` visually depressed on click without triggering playback or seeking because `eof_blclick_released` was cleared earlier in `eof_editor_logic()` or invalidated by sub-pixel trackpad drift on mouse-up.
   - Replaced the release condition with a dedicated `transport_btn_down` press/release tracker so all 5 transport controls fire reliably.

3. **Idle CPU & OpenGL Redraw Throttling When Paused (`src/main.c`)**
   - Upstream `#ifndef ALLEGRO_LEGACY` skipped `eof_idle_logic()` on macOS, causing `while(!eof_quit)` to spin at ~156% CPU while paused.
   - Added `al_rest(0.025)` when paused and skipped redundant software-to-OpenGL blits unless playback is active, mouse/keyboard input occurs, or 10 idle ticks (~250ms) elapse—dropping idle CPU to ~5%.

4. **macOS `codesign` & `dylibbundler` Provenance Detritus Fix (`build_eof_cocoa.sh`)**
   - Assembles, runs `dylibbundler`, strips extended attributes (`xattr -cr`), and ad-hoc signs inside `/tmp/EOF-Cocoa.app` before moving to `~/Desktop/EOF-Cocoa.app`, preventing macOS Desktop `com.apple.provenance` xattrs from breaking `codesign`.

5. **Missing Cursor After Canceling Exit Prompt (`No` / `Esc`) on macOS (`src/menu/file.c`)**
   - `eof_menu_file_exit()` recreates the Cocoa OpenGL display via `eof_reset_display()` before showing the `"Want to Quit?"` prompt and called `eof_show_mouse(NULL)` on cancel without re-enabling the macOS hardware cursor.
   - Added `show_os_cursor(2)` when `!eof_soft_cursor` after canceling exit so the pointer remains visible immediately without needing `Cmd + Tab`.

6. **Apple Silicon `oggenc` / `lame` Path Fix for Leading Silence & MP3 Import (`src/silence.c`, `src/main.c`)**
   - Upstream EOF hardcoded Intel-Mac `/usr/local/bin/oggenc` and `/usr/local/bin/lame` paths, causing Leading Silence (`Re-encode`) and MP3 conversion to fail with `Error code 48` on Apple Silicon Macs where Homebrew uses `/opt/homebrew/bin`.
   - Replaced hardcoded `/usr/local/bin/` tool paths with `PATH`-resolved `oggenc` / `lame` and prepended `Contents/Resources/eof:/opt/homebrew/bin:/usr/local/bin` to `PATH` at startup.

7. **Compiler Buffer & Format-Security Warning Fixes (`src/main.c`, `src/dr.c`)**
   - Fixed `-Wstrncat-size` in `src/main.c` (`sizeof(correct_wd) - strlen(correct_wd) - 1`) and `-Wformat-security` in `src/dr.c` (`allegro_message("%s", error_message)`).

---

## December 2026 Rollup & `v0.2` Feature Summary (`v0.1.83` – `v0.2.161`)
- **GP5 Multi-Track Direct Import (`GP5 Multi`):** Opens the `.gp5`/`.gp` file picker first, lists every track as `<Track Name> (<GM Instrument>) ->` with editable EoF destinations (`PART REAL_GUITAR`, `PART REAL_BASS`, `PART REAL_GUITAR_22`, `PART REAL_GUITAR_BONUS`, `PART VOCALS`, or `DRUMS (skipped for RS2014)`), includes a `"Load for all selected tracks (except Drums & Vocals)"` option (initially unchecked), and imports directly via `eof_gp_import_track()`.
- **GP Track Naming & `BasedOn_GP` Browser:** Added **GP import uses GP track names** (`eof_gp_import_use_track_names`) updating both `name` and `altname`, plus **`Add GP`** file browser and `.gp` fallback detection in `CDLC / Fork Properties`.
- **Rocksmith Export Checklist Upgrades:** Added inline **`DefT`**, **`Auto Fing` + `Incl. Delta`**, **`UltraStar` + `Latest .txt`**, **`Stem Dir`**, fixed bass arrangement role counting (`B:%d`), and replaced post-export alerts with a multi-line XML summary dialog.
- **UTF-8 Lyric Normalization (DE/FR/RO):** Normalizes curly quotes, dashes, ellipses, NBSP, German `ß`/`ä/ö/ü`, French `æ/œ/ç`/accents, and Romanian `ă/â/î/ș/ț` on import (`Normalize UTF-8 lyrics on import` toggle in Preferences).
- **External Apps (`E-APPs`) & `DLCBuilder` Auto-Open:** Added `E-APPs` toolbar dialog and automatic newest-`*.rs2dlc` project loading when launching `DLCBuilder`.
- **macOS Stability & Workflow Polish:** Native Cocoa checkmarks on all Rocksmith arrangement menu items, `/opt/homebrew/bin` `PATH` resolution for `oggenc`, `default_version = 0.1`, `Enter` key `OK`/`Import` confirmation, and full sync with `raynebc/editor-on-fire:master`.

---

## How to Compile

### Option A: Native macOS Cocoa/Aqua (`arm64`)
```bash
sh ~/editor-on-fire/build_eof_cocoa.sh
open ~/Desktop/EOF-Cocoa.app
```

### Option B: Linux Container via XQuartz + PulseAudio
```bash
sh ~/editor-on-fire/build_eof_xquartz.sh
open ~/Desktop/EOF-XQuartz.app
```

---

## Version Control & Fork Sync (`catara/editor-on-fire`)

- **Remotes:**
  - `origin` -> `https://github.com.git` (fork)
  - `upstream` -> `https://github.com` (upstream `rc16`)
- **Automated Version Tracking:**
  - `.build_counter` (local untracked counter `y`) increments automatically every time `build_eof_cocoa.sh` or `build_eof_xquartz.sh` runs, updating `v0.1.<y>.<YYYYMMDD-HHMM>` in `README_MACOS_BUILD.md` and `src/menu/help.c` (`Help > About`).
- **Source Code Attribution:**
  - Every custom QoL addition and functional fix across `src/editor.c`, `src/main.c`, `src/menu/help.c`, `src/menu/native.h`, `src/menu/native.c`, `src/menu/song.c`, `build_eof_cocoa.sh`, and `build_eof_xquartz.sh` is bracketed with `// [BEGIN gemini&catara | <timestamp>]` and `// [END gemini&catara | <timestamp>]`.
- **Syncing Upstream Updates Cleanly (Preserving CRLF Line Endings):**
  ```bash
  cd ~/editor-on-fire
  git fetch upstream
  git -c core.autocrlf=false rebase upstream/master
  git push --force-with-lease origin master
  ```

---

## Build Changelog

| Version | Timestamp | Target | Notes |
| :--- | :--- | :--- | :--- |
| `v0.1.193.20261227-2252` | 2026-11-22 12:28 CET | `arm64` Cocoa & `amd64` XQuartz | Initial macOS ARM64 Cocoa and Linux XQuartz build scripts with Rocksmith toolbar and content/arrangement indicators. |
| `v0.1.2.20261122-1404` | 2026-11-22 14:04 CET | `arm64` Cocoa | **Functional Fix:** Resolved `SIGBUS` startup/menu crash (`EOF_MAX_MENU_ITEMS` 1024 -> 8192 + `calloc` + bounds checks); added fork info to `Help > About`. |
| `v0.1.3.20261124-1532` | 2026-11-24 15:32 CET | `arm64` Cocoa | **QoL:** Added 29-field `CDLC Meta...` dialog (`BasedOn*` text boxes + macOS `pbpaste` `Paste` buttons), `eof.cfg` persistence, auto-reload last song, and `PART REAL_BASS` + 1st difficulty startup. |
| `v0.1.4.20261125-2026` | 2026-11-25 20:26 CET | `arm64` Cocoa | **QoL & Functional Fix:** Finalized single-row 15-button toolbar (`y=3..21`), synced `raynebc/editor-on-fire:master`, fixed `/tmp` `codesign` build path, and exported all 45 keys to `cdlc_meta.ini`. |
| `v0.1.15.20261125-2222` | 2026-11-25 22:22 CET | `arm64` Cocoa | **Functional Fixes:** Fixed macOS `Play`/`Seek Start`/`Seek End` transport buttons (`transport_btn_down`), reduced idle CPU from 156% to ~5% (`al_rest` + input-aware redraws), and separated QoL vs. Functional Fixes in `README_MACOS_BUILD.md`. |
| `v0.1.16.20261125-2226` | 2026-11-25 22:26 | macOS Cocoa arm64 | Separate Quality-of-Life improvements and macOS Functional Fixes in README_MACOS_BUILD.md; Clarify cdlc_meta.ini sidecar file creation and binary compatibility in README_MACOS_BUILD.md; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings |
| `v0.1.17.20261125-2229` | 2026-11-25 22:29 | macOS Cocoa arm64 | Clarify cdlc_meta.ini sidecar file creation and binary compatibility in README_MACOS_BUILD.md; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings |
| `v0.1.18.20261125-2231` | 2026-11-25 22:31 | macOS Cocoa arm64 | Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings |
| `v0.1.19.20261125-2235` | 2026-11-25 22:35 | macOS Cocoa arm64 | Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; List exact frets/charter/loading_phrase and all diff_* song.ini keys in Default INI Settings |
| `v0.1.20.20261125-2244` | 2026-11-25 22:44 | macOS Cocoa arm64 | Add Paste buttons for Song Title/Artist/Album and INI key reference box in Default INI Settings; List exact frets/charter/loading_phrase and all diff_* song.ini keys in Default INI Settings; Format Default INI Settings reference box as 'setting_key = value (UI / Code Name)' |
| `v0.1.21.20261125-2249` | 2026-11-25 22:49 | macOS Cocoa arm64 | List exact frets/charter/loading_phrase and all diff_* song.ini keys in Default INI Settings; Format Default INI Settings reference box as 'setting_key = value (UI / Code Name)'; Annotate [RS] vs [Non-RS] song.ini keys in Default INI Settings reference box |
| `v0.1.22.20261125-2255` | 2026-11-25 22:55 | macOS Cocoa arm64 | Format Default INI Settings reference box as 'setting_key = value (UI / Code Name)'; Annotate [RS] vs [Non-RS] song.ini keys in Default INI Settings reference box; Redraw Song Properties dialog immediately when closing CDLC Meta dialog |
| `v0.1.23.20261125-2304` | 2026-11-25 23:04 | macOS Cocoa arm64 | Redraw Song Properties dialog immediately when closing CDLC Meta dialog; Restore macOS OS cursor when canceling Exit prompt (No/Esc) and document fix; Explicitly call al_show_mouse_cursor() on macOS when canceling Exit prompt |
| `v0.1.24.20261125-2305` | 2026-11-25 23:05 | macOS Cocoa arm64 | Restore macOS OS cursor when canceling Exit prompt (No/Esc) and document fix; Explicitly call al_show_mouse_cursor() on macOS when canceling Exit prompt; Skip eof_reset_display() on macOS exit prompt so Cocoa hardware cursor never disappears |
| `v0.1.25.20261125-2306` | 2026-11-25 23:06 | macOS Cocoa arm64 | Restore macOS OS cursor when canceling Exit prompt (No/Esc) and document fix; Explicitly call al_show_mouse_cursor() on macOS when canceling Exit prompt; Skip eof_reset_display() on macOS exit prompt so Cocoa hardware cursor never disappears |
| `v0.1.26.20261125-2309` | 2026-11-25 23:09 | macOS Cocoa arm64 | Explicitly call al_show_mouse_cursor() on macOS when canceling Exit prompt; Skip eof_reset_display() on macOS exit prompt so Cocoa hardware cursor never disappears; Add Sil (Leading Silence) button to single-row toolbar and document under QoL |
| `v0.1.27.20261125-2316` | 2026-11-25 23:16 | macOS Cocoa arm64 | Skip eof_reset_display() on macOS exit prompt so Cocoa hardware cursor never disappears; Add Sil (Leading Silence) button to single-row toolbar and document under QoL; Auto-fallback from oggCat to Re-encode on Leading Silence failures and add clear alert |
| `v0.1.28.20261125-2329` | 2026-11-25 23:29 | macOS Cocoa arm64 | Add Sil (Leading Silence) button to single-row toolbar and document under QoL; Auto-fallback from oggCat to Re-encode on Leading Silence failures and add clear alert; Prioritize bundled Contents/Resources/eof tools in PATH before Homebrew |
| `v0.1.29.20261125-2335` | 2026-11-25 23:35 | macOS Cocoa arm64 | Add Sil (Leading Silence) button to single-row toolbar and document under QoL; Auto-fallback from oggCat to Re-encode on Leading Silence failures and add clear alert; Prioritize bundled Contents/Resources/eof tools in PATH before Homebrew |
| `v0.1.30.20261125-2337` | 2026-11-25 23:37 | macOS Cocoa arm64 | Auto-fallback from oggCat to Re-encode on Leading Silence failures and add clear alert; Prioritize bundled Contents/Resources/eof tools in PATH before Homebrew; Remove hardcoded /usr/local/bin/oggenc & lame paths and add Homebrew/bundle PATH |
| `v0.1.31.20261125-2347` | 2026-11-25 23:47 | macOS Cocoa arm64 | Remove hardcoded /usr/local/bin/oggenc & lame paths and add Homebrew/bundle PATH; Comment oggenc PATH fix in src/silence.c and document under Functional Fixes in README_MACOS_BUILD.md; Store Leading Silence mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms) |
| `v0.1.32.20261125-2350` | 2026-11-25 23:50 | macOS Cocoa arm64 | Comment oggenc PATH fix in src/silence.c and document under Functional Fixes in README_MACOS_BUILD.md; Store Leading Silence mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms); Persist Leading Silence radio mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms) |
| `v0.1.33.20261125-2355` | 2026-11-25 23:55 | macOS Cocoa arm64 | Store Leading Silence mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms); Persist Leading Silence radio mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms); Fix Leading Silence Pad + 4000 ms default and persist Rocksmith/INI preferences in eof.cfg |
| `v0.1.34.20261125-2359` | 2026-11-25 23:59 | macOS Cocoa arm64 | Persist Leading Silence radio mode and amount in eof.cfg (default Pad: Milliseconds + 4000 ms); Fix Leading Silence Pad + 4000 ms default and persist Rocksmith/INI preferences in eof.cfg; Persist Leading Silence Pad+4000ms and Rocksmith/INI defaults in eof.cfg |
| `v0.1.35.20261126-0024` | 2026-11-26 00:24 | macOS Cocoa arm64 | Add DefT button for one-click Rocksmith default tones configurable in eof.cfg; Fix struct fields in eof_apply_default_rs_tones for DefT button; Remove static eof_track_sort_tones call in eof_apply_default_rs_tones |
| `v0.1.36.20261126-0028` | 2026-11-26 00:28 | macOS Cocoa arm64 | Fix struct fields in eof_apply_default_rs_tones for DefT button; Remove static eof_track_sort_tones call in eof_apply_default_rs_tones; Fix array brackets on r1[], trs[], r2[] in toolbar renderer |
| `v0.1.37.20261126-0032` | 2026-11-26 00:32 | macOS Cocoa arm64 | Remove static eof_track_sort_tones call in eof_apply_default_rs_tones; Fix array brackets on r1[], trs[], r2[] in toolbar renderer; Fix r2[] 11-element array initialization for DefT toolbar button |
| `v0.1.38.20261126-0123` | 2026-11-26 01:23 | macOS Cocoa arm64 | Remove static eof_track_sort_tones call in eof_apply_default_rs_tones; Fix array brackets on r1[], trs[], r2[] in toolbar renderer; Fix r2[] 11-element array initialization for DefT toolbar button |
| `v0.1.39.20261126-0139` | 2026-11-26 01:39 | macOS Cocoa arm64 | Fix r2[] 11-element array initialization for DefT toolbar button; Restore dual-lane tracks & playback speed on autoload; add DefT confirmation preview & auto-sections; Add DefT confirmation preview and Intro/Pre-verse/solo auto-sections |
| `v0.1.40.20261126-0157` | 2026-11-26 01:57 | macOS Cocoa arm64 | Restore dual-lane tracks & playback speed on autoload; add DefT confirmation preview & auto-sections; Add DefT confirmation preview and Intro/Pre-verse/solo auto-sections; Persist eof_display_second_piano_roll alongside track1/track2/playback_speed on autoload |
| `v0.1.41.20261126-0213` | 2026-11-26 02:13 | macOS Cocoa arm64 | Persist eof_display_second_piano_roll alongside track1/track2/playback_speed on autoload; Call eof_select_track() and allow 1000-scale playback_speed on autoload restore; Restore primary track via eof_track_selected_menu[t1 - 1].proc() on autoload |
| `v0.1.42.20261126-0223` | 2026-11-26 02:23 | macOS Cocoa arm64 | Call eof_select_track() and allow 1000-scale playback_speed on autoload restore; Restore primary track via eof_track_selected_menu[t1 - 1].proc() on autoload; Restore primary track1 at end of eof_initialize() so Rhythm top lane persists |
| `v0.1.43.20261126-0234` | 2026-11-26 02:34 | macOS Cocoa arm64 | Restore primary track via eof_track_selected_menu[t1 - 1].proc() on autoload; Restore primary track1 at end of eof_initialize() so Rhythm top lane persists; Switch top piano roll via eof_menu_track_selected_track_number(t1, 1) on autoload |
| `v0.1.44.20261126-0241` | 2026-11-26 02:41 | macOS Cocoa arm64 | Restore primary track1 at end of eof_initialize() so Rhythm top lane persists; Switch top piano roll via eof_menu_track_selected_track_number(t1, 1) on autoload; Restore saved primary track1 instead of hardcoding PART REAL_BASS on startup |
| `v0.1.45.20261126-0251` | 2026-11-26 02:51 | macOS Cocoa arm64 | Switch top piano roll via eof_menu_track_selected_track_number(t1, 1) on autoload; Restore saved primary track1 instead of hardcoding PART REAL_BASS on startup; Add 10%, 25%, 50%, 75%, 100% quick preset buttons to Custom Playback Rate dialog |
| `v0.1.46.20261126-0253` | 2026-11-26 02:53 | macOS Cocoa arm64 | Restore saved primary track1 instead of hardcoding PART REAL_BASS on startup; Add 10%, 25%, 50%, 75%, 100% quick preset buttons to Custom Playback Rate dialog; Add 10%, 25%, 50%, 75%, 100% quick preset buttons to Custom Playback Rate dialog |
| `v0.1.47.20261126-0257` | 2026-11-26 02:57 | macOS Cocoa arm64 | Add 10%, 25%, 50%, 75%, 100% quick preset buttons to Custom Playback Rate dialog; Add 10%, 25%, 50%, 75%, 100% quick preset buttons to Custom Playback Rate dialog; Always show summary dialog in DefT listing planned actions or existing RS sections |
| `v0.1.48.20261126-0302` | 2026-11-26 03:02 | macOS Cocoa arm64 | Always show summary dialog in DefT listing planned actions or existing RS sections; Always show summary dialog in DefT listing planned actions or existing RS sections; Always show summary dialog in DefT listing planned actions or existing RS sections |
| `v0.1.49.20261126-0305` | 2026-11-26 03:05 | macOS Cocoa arm64 | Always show summary dialog in DefT listing planned actions or existing RS sections; Always show summary dialog in DefT listing planned actions or existing RS sections; Always show summary dialog in DefT listing planned actions or existing RS sections |
| `v0.1.50.20261126-0309` | 2026-11-26 03:09 | macOS Cocoa arm64 | Always show summary dialog in DefT listing planned actions or existing RS sections; Include Rhythm track (12) in DefT default Rocksmith tones; Fix -Wstrncat-size compiler warning in src/main.c |
| `v0.1.51.20261126-0321` | 2026-11-26 03:21 | macOS Cocoa arm64 | Fix -Wstrncat-size compiler warning in src/main.c; Fix -Wformat-security compiler warning in src/dr.c; Keep File > Default INI settings visible when Rocksmith focus is enabled |
| `v0.1.52.20261126-0323` | 2026-11-26 03:23 | macOS Cocoa arm64 | Fix -Wformat-security compiler warning in src/dr.c; Keep File > Default INI settings visible when Rocksmith focus is enabled; Clear D_DISABLED on File > Default INI settings when Rocksmith focus is enabled |
| `v0.1.53.20261126-0326` | 2026-11-26 03:26 | macOS Cocoa arm64 | Keep File > Default INI settings visible when Rocksmith focus is enabled; Clear D_DISABLED on File > Default INI settings when Rocksmith focus is enabled; Seed charter = catara in Default INI settings when empty |
| `v0.1.54.20261126-0328` | 2026-11-26 03:28 | macOS Cocoa arm64 | Seed charter = catara in Default INI settings when empty; Default eof_rocksmith_focus to 1 in src/config.c; Default input_mode to Piano Roll and color set to Rocksmith in src/config.c |
| `v0.1.55.20261126-0329` | 2026-11-26 03:29 | macOS Cocoa arm64 | Seed charter = catara in Default INI settings when empty; Default eof_rocksmith_focus to 1 in src/config.c; Default input_mode to Piano Roll and color set to Rocksmith in src/config.c |
| `v0.1.56.20261129-1340` | 2026-11-29 13:40 | macOS Cocoa arm64 | 17-btn RS toolbar (+DefT summary & auto-sections), dual-lane/rate autoload, 10-100% rate presets, RS focus + Piano Roll + charter=catara defaults, macOS stability fixes |
| `v0.1.57.20261129-1914` | 2026-11-29 19:14 | macOS Cocoa arm64 | Add macOS `NSOpenPanel` / `NSSavePanel` native file & folder dialogs and bundle `Info.plist` / icon assets. |
| `v0.1.58.20261129-1916` | 2026-11-29 19:16 | macOS Cocoa arm64 | Refine macOS Cocoa window focus and native dialog return path handling. |
| `v0.1.59.20261129-1922` | 2026-11-29 19:22 | macOS Cocoa arm64 | Add `Paste` buttons in `Song Properties` and initial `CDLC / Fork Properties` dialog. |
| `v0.1.57.20261129-1930` | 2026-11-29 19:30 CET | `arm64` Cocoa | **Audit (`gemini.app/nov2026`):** Preserved prior `gemini&catara` markers and logged new `gemini.app/nov2026` changes separately. |
| `v0.1.60.20261129-2014` | 2026-11-29 20:14 | macOS Cocoa arm64 | Add `SaveRemotelyPath` folder picker (`...`), `OK`/`NOK` sync status badge, and remote mirror copy on Save. |
| `v0.1.61.20261130-0028` | 2026-11-30 00:28 | macOS Cocoa arm64 | Auto-populate `txt_EoFPath`, `PackageDate`, and `SaveRemotelyPath` defaults when opening or creating a project. |
| `v0.1.62.20261130-0044` | 2026-11-30 00:44 | macOS Cocoa arm64 | Add `Paste` buttons next to `YBLink`, `BasedOnYB`, `BasedOnCF`, `BaseOnRB`, `BasedOn_GP`, `TabLinks`, and `Spotify` with `; ` auto-separator. |
| `v0.1.63.20261130-0050` | 2026-11-30 00:50 | macOS Cocoa arm64 | Verify `CDLC Meta...` clipboard paste buttons and remote path sync. |
| `v0.1.64.20261130-1152` | 2026-11-30 11:52 | macOS Cocoa arm64 | Auto-log imported Guitar Pro filenames into `TabLinks` (`;`-separated) and save `Song Properties` snapshot under `[SongProperties]` in `cdlc_meta.ini`. |
| `v0.1.65.20261130-1203` | 2026-11-30 12:03 | macOS Cocoa arm64 | Fix `cdlc_meta.ini` `[SongProperties]` read-only sync on save and preserve existing `[CDLC]` fields cleanly. |
| `v0.1.66.20261130-1220` | 2026-11-30 12:20 | macOS Cocoa arm64 | Add `SongtitleSort`, `ArtistSort`, and `AlbumSort` fields (41-field CDLC Meta dialog) + extract YouTube link and `.ogg` bitrate on new project creation. |
| `v0.1.67.20261130-1221` | 2026-11-30 12:21 | macOS Cocoa arm64 | Verify 41-field CDLC Meta dialog layout and `.ogg` Vorbis comment/bitrate extraction build. |
| `v0.1.68.20261130-1232` | 2026-11-30 12:32 | macOS Cocoa arm64 | Fix `cdlc_tbufs[21][512]` buffer sizing for `SongtitleSort`, `ArtistSort`, and `AlbumSort` to prevent `_FORTIFY_SOURCE` startup trap. |
| `v0.1.69.20261130-1238` | 2026-11-30 12:38 | macOS Cocoa arm64 | Reposition `Song Title`, `Artist`, and `Album` `Paste` buttons above their input boxes in `Song Properties` so they never disappear on redraw. |
| `v0.1.70.20261130-1245` | 2026-11-30 12:45 | Linux/XQuartz amd64 | 17-btn RS toolbar (+DefT summary & auto-sections), dual-lane/rate autoload, 10-100% rate presets, RS focus + Piano Roll + charter=catara defaults, macOS stability fixes |

### Recent Fork Additions (2026-12-05 23:38 CET)
- **Native Cocoa Arrangement Checkmarks (`src/menu/track.c`):** Added `D_USER` toggleable flags to all items in `eof_track_rocksmith_arrangement_menu` (`Undefined`, `Combo`, `Rhythm`, `Lead`, `Bass`, `Normal`, `Bonus`, `Alternate`) so macOS displays native menu checkmarks across every option.
- **Default Project Version & `eof.cfg` Placeholder (`src/config.h`, `src/config.c`, `src/menu/song.c`):** Added `default_version = 0.1` in `eof.cfg` (`[preferences]`) and initialized empty `Version` fields in `eof_cdlc_meta_rw` / `eof_cdlc_on_project_create` to `eof_default_version`.
- **Metadata Label & Remote Default (`src/menu/song.c`):** Renamed the `CF_Author` UI label to `CF/RB/GP_Author` (preserving the `CF_Author` INI key) and prioritized `dlcm_TempPath` first when defaulting `SaveRemotelyPath`.
- **Automatic RS Phrase Creation in `DefT` (`src/editor.c`):** Updated `DefT` (`Default Tones & Sections`) to automatically add a default `intro` RS phrase across all tracks when no RS phrases exist so checklist item `1/10 a. Sections & phrases` passes automatically.
- **Save Warning Suppression (`src/menu/file.c`):** Extended `cataras-ignoresavewarning = 1` to automatically select **No** on the RS phrase/section boundary crossing and fret hand position save warnings.
- **Startup Auto-Resume Resilience & `--run` Flag (`src/main.c`, `build_eof_cocoa.sh`, `build_eof_xquartz.sh`, `build.sh`):** Prevented stale/corrupt auto-resumed `.eof` paths from blocking startup, and added `--run` CLI support to all build scripts to launch the built app immediately after building.

### XQuartz Setup (Required for `EOF-XQuartz.app`)
1. **Install XQuartz:** Run `brew install --cask xquartz` (or download from the official XQuartz GitHub releases).
2. **Log out & back in:** Log out of macOS (or reboot) once after installing so the `DISPLAY` launch agent is registered.
3. **Allow container connections:** Open **XQuartz -> Settings (`Cmd + ,`) -> Security** and check **Allow connections from network clients**, then restart XQuartz.
4. **Clipboard sync (recommended):** Under **XQuartz -> Settings -> Pasteboard**, enable **Update Pasteboard when CLIPBOARD changes** so macOS `Cmd+C` works with EOF `Paste` buttons.
| `v0.1.71.20261130-1314` | 2026-11-30 13:14 | Linux/XQuartz amd64 | 17-btn RS toolbar (+DefT summary & auto-sections), dual-lane/rate autoload, 10-100% rate presets, RS focus + Piano Roll + charter=catara defaults, macOS stability fixes |
| `v0.1.72.20261130-1759` | 2026-11-30 17:59 | macOS Cocoa arm64 | Add emerald Save (quick save) and orange Export (10-point RS quality checklist a-j with Remote copy & StemRoller launcher) toolbar buttons |
| `v0.1.73.20261130-1802` | 2026-11-30 18:02 | macOS Cocoa arm64 | Fix RS Export Quality Checklist light-gray row contrast, 1/10-10/10 ordering, and inline OK criteria explanations |
| `v0.1.74.20261130-2108` | 2026-11-30 21:08 | macOS Cocoa arm64 | Sync macOS native menu checkmarks (Track > Rocksmith > Arrangement type) live on track switches and menu changes |
| `v0.1.75.20261130-2111` | 2026-11-30 21:11 | macOS Cocoa arm64 | Recognize EOF_BASS_ARRANGEMENT (arr == 4) in RS Export Quality Checklist track role check |
| `v0.1.76.20261130-2116` | 2026-11-30 21:16 | macOS Cocoa arm64 | Show failing track names on NOK for checks a, b, c, and g in RS Export Quality Checklist |
| `v0.1.77.20261130-2121` | 2026-11-30 21:21 | macOS Cocoa arm64 | Add Yes/No confirmation dialog showing source and destination paths before Copy Remote |
| `v0.1.78.20261130-2140` | 2026-11-30 21:40 | macOS Cocoa arm64 | Add live xN item count multiplier badges next to all 5 sepBy(";") multi-value fields in CDLC Meta dialog |
| `v0.1.79.20261130-2143` | 2026-11-30 21:43 | macOS Cocoa arm64 | Add live xN item count multiplier badges next to all 5 sepBy(";") multi-value fields in CDLC Meta dialog |
| `v0.1.80.20261130-2146` | 2026-11-30 21:46 | macOS Cocoa arm64 | Preserve original PackageDate from notes.eof creation date and keep UpdateDate blank until updated on a subsequent date |
| `v0.1.81.20261130-2150` | 2026-11-30 21:50 | macOS Cocoa arm64 | Add live BPM display button to top toolbar that opens custom BPM Change dialog on click |
| `v0.1.82.20261130-2328` | 2026-11-30 23:28 | macOS Cocoa arm64 | Add Language (ISO-2: EN, DE, IT, JP, FR, SP, RO) dropdown button to CDLC Meta Properties dialog and persist in cdlc_meta.ini |
| `v0.1.83.20261205-2003` | 2026-12-05 20:03 | macOS Cocoa arm64 | Ensure /opt/homebrew/bin is on PATH for oggenc and allow Add Silence on audio-less charts |
| `v0.1.84.20261205-2007` | 2026-12-05 20:07 | macOS Cocoa arm64 | Add error dialog with Open Log button whenever Add Leading Silence fails |
| `v0.1.85.20261205-2035` | 2026-12-05 20:35 | macOS Cocoa arm64 | Add error dialog with Open Log button whenever Add Leading Silence fails |
| `v0.1.86.20261205-2050` | 2026-12-05 20:50 | macOS Cocoa arm64 | Add UltraStar Creator button next to StemRoller and persist Mac/PC paths for both tools in eof.cfg |
| `v0.1.87.20261205-2053` | 2026-12-05 20:53 | macOS Cocoa arm64 | Add UltraStar Creator button next to StemRoller and persist Mac/PC paths for both tools in eof.cfg |
| `v0.1.88.20261205-2056` | 2026-12-05 20:56 | macOS Cocoa arm64 | Add UltraStar Creator button next to StemRoller and Mac/PC config paths |
| `v0.1.89.20261205-2117` | 2026-12-05 21:17 | macOS Cocoa arm64 | Fix macOS native menu checkmarks for Rocksmith arrangement type and fix Bonus menu capitalization |
| `v0.1.90.20261205-2122` | 2026-12-05 21:22 | macOS Cocoa arm64 | Enable native macOS menu checkboxes on all Rocksmith arrangement type items |
| `v0.1.91.20261205-2127` | 2026-12-05 21:27 | macOS Cocoa arm64 | Default new project Version to 0.1 with eof.cfg placeholder and rename CF_Author label to CF/RB/GP_Author |
| `v0.1.92.20261205-2133` | 2026-12-05 21:33 | macOS Cocoa arm64 | Default SaveRemotelyPath to dlcm_TempPath from eof.cfg first |
| `v0.1.93.20261205-2147` | 2026-12-05 21:47 | macOS Cocoa arm64 | Auto-add default RS phrase in DefT when missing so Sections & Phrases checklist passes |
| `v0.1.94.20261205-2212` | 2026-12-05 22:12 | macOS Cocoa arm64 | Auto-select No on RS phrase/section boundary save warning when cataras-ignoresavewarning=1 |
| `v0.1.95.20261205-2218` | 2026-12-05 22:18 | macOS Cocoa arm64 | Restore arpeggio save warning so cataras-ignoresavewarning only skips the requested warnings |
| `v0.1.96.20261205-2218` | 2026-12-05 22:18 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,config.h,editor.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../build.sh |
| `v0.1.97.20261205-2218` | 2026-12-05 22:18 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,config.h,editor.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../build.sh |
| `v0.1.98.20261205-2233` | 2026-12-05 22:33 | macOS Cocoa arm64 | Ignore stale auto-resume last song path on startup if file fails to load |
| `v0.1.99.20261205-2328` | 2026-12-05 23:28 | macOS Cocoa arm64 | Default Version to eof_default_version (0.1) in eof_cdlc_meta_rw for all new project creation flows |
| `v0.1.100.20261205-2340` | 2026-12-05 23:40 | macOS Cocoa arm64 | Merge 7 upstream commits from raynebc/editor-on-fire:master |
| `v0.1.101.20261207-0308` | 2026-12-07 03:08 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,../build_eof_cocoa.sh,../build_eof_xquartz.sh,config.c,config.h,editor.c,lc_import.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.102.20261207-0321` | 2026-12-07 03:21 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,../build_eof_cocoa.sh,../build_eof_xquartz.sh,config.c,config.h,editor.c,lc_import.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../apply_ultrastar_ogg_arg.sh,../apply_utf8_lyric_fix.sh,../build.sh,menu/song.c.bak |
| `v0.1.103.20261207-0328` | 2026-12-07 03:28 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,../build_eof_cocoa.sh,../build_eof_xquartz.sh,config.c,config.h,editor.c,lc_import.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.104.20261213-1522` | 2026-12-13 15:22 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,../build_eof_cocoa.sh,../build_eof_xquartz.sh,config.c,config.h,editor.c,lc_import.c,main.c,menu/file.c,menu/help.c,menu/native.c,menu/song.c,menu/track.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.105.20261213-1555` | 2026-12-13 15:55 | macOS Cocoa arm64 | ../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.106.20261213-1707` | 2026-12-13 17:07 | macOS Cocoa arm64 | menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.107.20261213-1707` | 2026-12-13 17:07 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.108.20261213-1715` | 2026-12-13 17:15 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.109.20261213-1806` | 2026-12-13 18:06 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.110.20261213-1853` | 2026-12-13 18:53 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.111.20261213-2112` | 2026-12-13 21:12 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.112.20261213-2117` | 2026-12-13 21:17 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.113.20261213-2132` | 2026-12-13 21:32 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.114.20261213-2141` | 2026-12-13 21:41 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.115.20261213-2144` | 2026-12-13 21:44 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.116.20261213-2147` | 2026-12-13 21:47 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.117.20261213-2147` | 2026-12-13 21:47 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.118.20261213-2152` | 2026-12-13 21:52 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.119.20261213-2156` | 2026-12-13 21:56 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.120.20261213-2200` | 2026-12-13 22:00 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.121.20261213-2203` | 2026-12-13 22:03 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.122.20261213-2204` | 2026-12-13 22:04 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.123.20261213-2208` | 2026-12-13 22:08 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.124.20261213-2211` | 2026-12-13 22:11 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.125.20261213-2213` | 2026-12-13 22:13 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.126.20261213-2216` | 2026-12-13 22:16 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.127.20261213-2217` | 2026-12-13 22:17 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.128.20261213-2219` | 2026-12-13 22:19 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.129.20261213-2221` | 2026-12-13 22:21 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.130.20261213-2225` | 2026-12-13 22:25 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |


### Checklist XML Summary & BasedOn_GP Updates (2026-12-13)
- Replaced `allegro_message()` post-export summary with a `DIALOG` popup (`eof_collect_xml_rows` / `eof_popup_dialog`) rendering each discovered `.xml` file on its own line.
- Aligned checklist `DLCBuilder` button with `eof_launch_external_tool` used by E-APPs.
- Updated `BasedOn_GP` auto-detection to fall back to `.gp` when `.gp5` is absent, pick up newly added unique-size files, and replace the `Paste` button with an `Add GP` file browser button that appends `;`-separated paths.
| `v0.1.131.20261214-0314` | 2026-12-14 03:14 | macOS Cocoa arm64 | ../README.md,../bin/clone_hero.panel.txt,../bin/rockband.panel.txt,beat.h,event.c,notes.c,utility.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |
| `v0.1.132.20261214-0315` | 2026-12-14 03:15 | macOS Cocoa arm64 | ../README.md,../README_MACOS_BUILD.md,../bin/clone_hero.panel.txt,../bin/rockband.panel.txt,beat.h,event.c,menu/help.c,notes.c,utility.c,../apply_ultrastar_pbcopy.sh,../apply_utf8_lyric_fix.sh,../build.sh |


### UTF-8 Lyric Sanitization & German/French Normalization (2026-12-14)
- Updated `eof_sanitize_utf8_lyrics()` in `src/lc_import.c` to normalize curly apostrophes/quotes (`’`, `‘`, `‚`, `‛`, `´` -> `'`; `“`/`”`/`„` -> `"`), dashes (`–`/`—` -> `-`), ellipsis (`…` -> `...`), and non-breaking spaces (`C2 A0` -> `' '`).
- Added normalization for German sharp S (`ß` -> `ss`, `ẞ` -> `SS`), ligatures (`æ`/`Æ` -> `ae`/`AE`, `œ`/`Œ` -> `oe`/`OE`, `Ÿ` -> `Y`), and German/French accented letters (`ä/ö/ü/Ä/Ö/Ü`, `à/â/é/è/ê/ë/î/ï/ô/ù/û/ÿ/ç`) during lyric import.


### Romanian Lyric Normalization & Import/Export Toggle (2026-12-14)
- Added Romanian character normalization (`ă/Ă` -> `a/A`, `ș/Ș` -> `s/S`, `ț/Ț` -> `t/T` for both comma-below and cedilla encodings) alongside `â/Â` and `î/Î`.
- Added **Normalize UTF-8 lyrics on import** (`eof_sanitize_utf8_lyrics_on_import`, enabled by default) to **Import/Export preferences** and persisted it in `eof.cfg`.
| `v0.1.133.20261214-1051` | 2026-12-14 10:51 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,lc_import.c,main.c,main.h,menu/file.c |
| `v0.1.134.20261214-1057` | 2026-12-14 10:57 | macOS Cocoa arm64 | menu/file.c |
| `v0.1.135.20261214-1058` | 2026-12-14 10:58 | macOS Cocoa arm64 | menu/file.c |
| `v0.1.136.20261214-1101` | 2026-12-14 11:01 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,lc_import.c,menu/file.c,menu/help.c |
| `v0.1.137.20261214-1119` | 2026-12-14 11:19 | macOS Cocoa arm64 | menu/song.c |
| `v0.1.138.20261214-1137` | 2026-12-14 11:37 | macOS Cocoa arm64 | lc_import.c |
| `v0.1.139.20261214-1149` | 2026-12-14 11:49 | macOS Cocoa arm64 | lc_import.c |
| `v0.1.140.20261214-1222` | 2026-12-14 12:22 | macOS Cocoa arm64 | menu/song.c,../GEMINI_MEMORY.md |
| `v0.1.141.20261214-1225` | 2026-12-14 12:25 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |

### DLCBuilder Latest .rs2dlc Auto-Open & E-APPs Alignment (2026-12-14)
- Added `eof_resolve_latest_rs2dlc()` in `src/menu/song.c` to locate the most recently modified `*.rs2dlc` file (including `*.rs2dlc.rs2dlc`) in the active song project folder and pass it via `open -a ... --args` when launching `DLCBuilder`.
- Wired `DLCBuilder` launch from both the export/checklist flow and External Apps (`E-APPs`) so both open the latest `.rs2dlc` project when present.
| `v0.1.142.20261214-1227` | 2026-12-14 12:27 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |
| `v0.1.143.20261216-1608` | 2026-12-16 16:08 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,gp_import.c,main.c,main.h,menu/file.c,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |

### GP Import Uses GP Track Names Preference (2026-12-16)
- Added `eof_gp_import_use_track_names` (`src/main.h`, `src/main.c`), persisted under `[preferences]` in `src/config.c`, added a checkbox in `eof_import_export_preferences_dialog` (`src/menu/file.c`), and applied `vars.gp->names[ctr]` to imported tracks in `src/gp_import.c`.
| `v0.1.144.20261216-1624` | 2026-12-16 16:24 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,gp_import.c,main.c,main.h,menu/file.c,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |

### GP Import Track Names Populate altname & EOF_TRACK_FLAG_ALT_NAME (2026-12-16)
- Updated `src/gp_import.c` under `eof_gp_import_use_track_names` to set `altname` and `EOF_TRACK_FLAG_ALT_NAME` in addition to `name` on imported tracks.
| `v0.1.145.20261216-1626` | 2026-12-16 16:26 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,gp_import.c,main.c,main.h,menu/file.c,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |
| `v0.1.146.20261216-1627` | 2026-12-16 16:27 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,config.c,gp_import.c,main.c,main.h,menu/file.c,menu/help.c,menu/song.c,../GEMINI_MEMORY.md |
### Checklist DefT, Auto Fingerings + Incl. Delta, Import Enter & GP5 Multi-Track Mapping (2026-12-16 16:37)
- **Items 1/10 & 2/10 (`DefT`):** Added a `DefT` button in `eof_menu_rocksmith_export_checklist()` (`src/menu/song.c`) invoking `eof_apply_default_rs_tones()` (`src/editor.c`) and refreshing checklist status.
- **Item 3/10 (`Auto Fing` + `Incl. Delta`):** Added an `Auto Fing` button alongside an `Incl. Delta` checkbox (`src/menu/song.c`) that stays disabled (`D_DISABLED`) when no track has fingerings and stays enabled (preserving selection) when fingerings exist.
- **Import `Enter` behavior:** Configured `eof_import_to_track_dialog` (`src/main.c`) so pressing `Enter` activates `Import`/`OK` rather than `Cancel`.
- **Item 7/10 (`B:%d` fix & `GP5 Multi`):** Fixed bass role counting (`bass_cnt`) in `eof_chk_evaluate_all()` and added `GP5 Multi` with a pre-import summary & editable per-track destination dialog, a `"Load for all selected tracks (except Drums & Vocals)"` checkbox (always initially unselected), default mappings (`Piano` -> Rhythm `PART REAL_GUITAR_22` / `PART REAL_GUITAR` / `PART REAL_GUITAR_BONUS`, `Sax` -> `PART REAL_GUITAR`), and `[gp_track_mapping]` entries in `eof.cfg` (`src/config.c`).
- **Settings/Dialog Checkboxes:** Always verify target `DIALOG` struct/indices, parent window bounds and button `y` positions, config persistence (`src/config.c`), and delete stale `.o` files before `./build_eof_cocoa.sh`.
### GP5 Multi Direct Track Import & Full GP5 Track Summary (2026-12-17 14:12)
- **File Picker First:** Clicking **GP5 Multi** (`eof_chk_gp5_multi_import_btn()` in `src/menu/song.c`) always prompts to select the target `.gp5` / `.gp` file first.
- **Full Track Summary (`<Track Name> (<Instrument>) ->`):** Parses all tracks via `eof_load_gp()` without filtering out any tracks, displaying each track's exact GP5 name and GM instrument patch alongside an editable EoF destination track (`PART REAL_GUITAR`, `PART REAL_BASS`, `PART REAL_GUITAR_22`, `PART REAL_GUITAR_BONUS`, `PART VOCALS`, or `DRUMS (skipped for RS2014)`).
- **Direct Multi-Track Import:** Clicking **Import** unwraps and imports all checked tracks (plus any non-Drum/non-Vocal tracks when `"Load for all selected tracks (except Drums & Vocals)"` is checked) directly into their mapped EoF tracks via `eof_gp_import_track()`, updates `altname` / `cdlc_meta.ini`, switches to the imported track, and refreshes the checklist.
| `v0.1.147.20261216-1637` | 2026-12-16 16:37 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c |
| `v0.1.148.20261216-1641` | 2026-12-16 16:41 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c |
| `v0.1.149.20261216-1644` | 2026-12-16 16:44 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c |
| `v0.1.150.20261216-1647` | 2026-12-16 16:47 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c |
| `v0.1.151.20261216-1649` | 2026-12-16 16:49 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c |
| `v0.1.152.20261217-0921` | 2026-12-17 09:21 | macOS Cocoa arm64 | ../GEMINI_MEMORY.md,../README.md,../README_MACOS_BUILD.md,config.c,editor.c,menu/help.c,menu/song.c |
| `v0.1.153.20261217-0925` | 2026-12-17 09:25 | macOS Cocoa arm64 | Incremental macOS Cocoa arm64 build |
| `v0.1.154.20261217-0928` | 2026-12-17 09:28 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c |
| `v0.1.155.20261217-1207` | 2026-12-17 12:07 | macOS Cocoa arm64 | menu/song.c,gemini-code-1797503738535.c |
| `v0.1.156.20261217-1356` | 2026-12-17 13:56 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,gemini-code-1797503738535.c,menu/song.c.before_eapps_fix |
| `v0.1.157.20261217-1403` | 2026-12-17 14:03 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,menu/song.c.before_eapps_fix |
| `v0.1.158.20261217-1403` | 2026-12-17 14:03 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,menu/song.c.before_eapps_fix |
| `v0.1.159.20261217-1406` | 2026-12-17 14:06 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,menu/song.c.before_eapps_fix |
| `v0.1.160.20261217-1410` | 2026-12-17 14:10 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,menu/song.c.before_eapps_fix |
| `v0.1.161.20261217-1425` | 2026-12-17 14:25 | macOS Cocoa arm64 | Incremental macOS Cocoa arm64 build |
| `v0.1.162.20261218-1027` | 2026-12-18 10:27 | macOS Cocoa arm64 | Incremental macOS Cocoa arm64 build |
| `v0.1.163.20261218-1030` | 2026-12-18 10:30 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c,menu/track.c |
| `v0.1.164.20261218-1055` | 2026-12-18 10:55 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |
| `v0.1.165.20261218-1102` | 2026-12-18 11:02 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |
| `v0.1.166.20261218-1116` | 2026-12-18 11:16 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |
| `v0.1.167.20261218-1126` | 2026-12-18 11:26 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |
| `v0.1.168.20261218-1129` | 2026-12-18 11:29 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |
| `v0.1.169.20261218-1132` | 2026-12-18 11:32 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/file.c,menu/help.c,menu/native.c,menu/native.h,menu/song.c,menu/track.c |

## [2026-12-18 11:34 CET] GP5 Multi Dropdowns, Native Track Menu Fix, Incl. Del & Unified GP5 Diff Summary
- **Native macOS Track & Song Menus (`src/menu/native.c`, `src/menu/native.h`, `src/menu/track.c`, `src/menu/file.c`):**
  - Updated `add_menu()` to skip `D_HIDDEN` items directly instead of shifting filtered arrays onto wrong submenus (`Track > Rename` and `Track > Erase` now map cleanly without submenu shifts).
  - Added `eof_rebuild_native_menus()` when `Rocksmith focus` toggles and `eof_repair_canonical_track_names()` on song load / `GP5 Multi` so `PART REAL_BASS_22` (`BonB`) and `PART REAL_GUITAR_BONUS` (`BonG`) always remain visible and properly named.
  - Added `eof_track_rename_edit_proc()` so pressing `Enter` in `Track > Rename` immediately confirms `OK`.
- **GP5 Multi-Track Import (`src/menu/song.c`):**
  - Replaced destination text inputs with clickable `<Destination>  v` dropdown selector buttons (`PART REAL_GUITAR`, `PART REAL_BASS`, `PART REAL_GUITAR_22`, `PART REAL_GUITAR_BONUS`, `PART REAL_BASS_22`, `PART VOCALS`, `DRUMS (skipped for RS2014)`).
  - Fixed `get_config_string` static buffer reuse bug in `eof_gp5_default_dest_for_track()`.
  - Formatted imported track `altname` as `<GP5 Track Name> (<GM Instrument>)` when `GP import uses GP track names` is active.
- **Checklist `Incl. Del` & Unified Export + GP5 Diff Summary (`src/menu/song.c`):**
  - Renamed `Incl. Delta` to `Incl. Del`, activating whenever chord fingerings or FHPs exist on any track (and updating live when clicking `Auto Fing`) to clear existing fingerings/FHPs before regenerating.
  - Added `Summarize GP5 diff -> PackageDetails` checkbox below `Open DLCBuilder after export` and merged the XML export summary + GP5 diff report (silence added, BPM delta, tuning changes, added sections, manual vocals, and per-track note/timing/pitch stats) into a single bold-formatted `Export Complete & Package Summary` dialog that writes directly to `PackageDetails` in `cdlc_meta.ini`.
| `v0.1.170.20261218-2048` | 2026-12-18 20:48 | macOS Cocoa arm64 | menu/song.c |
| `v0.1.171.20261218-2056` | 2026-12-18 20:56 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c |
| `v0.1.172.20261218-2112` | 2026-12-18 21:12 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c |
| `v0.1.173.20261218-2119` | 2026-12-18 21:19 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,menu/help.c,menu/song.c |
| `v0.1.174.20261218-2149` | 2026-12-18 21:49 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.175.20261218-2151` | 2026-12-18 21:51 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.176.20261218-2155` | 2026-12-18 21:55 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.177.20261218-2203` | 2026-12-18 22:03 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.178.20261218-2212` | 2026-12-18 22:12 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.179.20261218-2221` | 2026-12-18 22:21 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.180.20261218-2239` | 2026-12-18 22:39 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,main.c,menu/help.c,menu/song.c |
| `v0.1.181.20261218-2309` | 2026-12-18 23:09 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.182.20261218-2313` | 2026-12-18 23:13 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.183.20261219-0357` | 2026-12-19 03:57 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.184.20261219-1243` | 2026-12-19 12:43 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.185.20261219-1245` | 2026-12-19 12:45 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.186.20261219-1251` | 2026-12-19 12:51 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.187.20261219-1337` | 2026-12-19 13:37 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c |
| `v0.1.188.20261219-1347` | 2026-12-19 13:47 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c,song.c |
| `v0.1.189.20261220-0050` | 2026-12-20 00:50 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c,song.c |
| `v0.1.190.20261227-2206` | 2026-12-27 22:06 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c,song.c |
| `v0.1.191.20261227-2214` | 2026-12-27 22:14 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,gp_import.c,gp_import.h,main.c,menu/help.c,menu/song.c,song.c |
| `v0.1.192.20261227-2232` | 2026-12-27 22:32 | macOS Cocoa arm64 | Incremental macOS Cocoa arm64 build |
| `v0.1.193.20261227-2252` | 2026-12-27 22:52 | macOS Cocoa arm64 | menu/help.c |
| `v0.2.194.20261227-2257` | 2026-12-27 22:57 | macOS Cocoa arm64 | ../README_MACOS_BUILD.md,../build_eof_cocoa.sh,menu/help.c |
| `v0.2.195.20261227-2300` | 2026-12-27 23:00 | macOS Cocoa arm64 | Track v0.2.19x version series and install EOF-Cocoa.app to /Applications/Rocksmith; Include all 6 workflow screenshots in both README.md and README_MACOS_BUILD.md; Add Export Complete & Package Summary screenshot and upd |
| `v0.2.196.20261229-1024` | 2026-12-29 10:24 | macOS Cocoa arm64 | Increment version and update Help > About before compiling binary; Track v0.2.19x version series and install EOF-Cocoa.app to /Applications/Rocksmith; Include all 6 workflow screenshots in both README.md and README_MACOS |
| `v0.2.197.20261229-1749` | 2026-12-29 17:49 | macOS Cocoa arm64 | Require >=2 stem WAVs for Multitracks OK and add Audio stem playback track selector; Increment version and update Help > About before compiling binary; Track v0.2.19x version series and install EOF-Cocoa.app to /Applicat |
| `v0.2.198.20261229-1759` | 2026-12-29 17:59 | macOS Cocoa arm64 | Show completion summary of WAVs found and non-empty OGGs after WAV->OGG stem conversion; Require >=2 stem WAVs for Multitracks OK and add Audio stem playback track selector; Increment version and update Help > About befo |
| `v0.2.199.20261229-1804` | 2026-12-29 18:04 | macOS Cocoa arm64 | Filter Audio selector to OGGs, add one-time Checklist WAV->OGG prompt with live OGG count and summary, and enforce && build gating; Show completion summary of WAVs found and non-empty OGGs after WAV->OGG stem conversion; |
| `v0.2.200.20261229-1805` | 2026-12-29 18:05 | macOS Cocoa arm64 | Filter Audio selector to OGGs, add one-time Checklist WAV->OGG prompt with live OGG count and summary, and enforce && build gating; Show completion summary of WAVs found and non-empty OGGs after WAV->OGG stem conversion; |
| `v0.2.201.20261229-1828` | 2026-12-29 18:28 | macOS Cocoa arm64 | Keep WAV->OGG button label, show both WAV & OGG counts in 10/10 label, prompt once on Open/Refresh, and show modal summary dialog; Filter Audio selector to OGGs, add one-time Checklist WAV->OGG prompt with live OGG count |
| `v0.2.202.20261229-1829` | 2026-12-29 18:29 | macOS Cocoa arm64 | Keep WAV->OGG button label, show both WAV & OGG counts in 10/10 label, prompt once on Open/Refresh, and show modal summary dialog; Filter Audio selector to OGGs, add one-time Checklist WAV->OGG prompt with live OGG count |
| `v0.2.203.20261229-1834` | 2026-12-29 18:34 | macOS Cocoa arm64 | Add Has_MultiTrack, MultitrackPath(s) with guitar\*.ogg list, Is_Amateur, Has_Piano-Synth-Wind-Strings, and Has_TenorTrack to CDLC Meta; Keep WAV->OGG button label, show both WAV & OGG counts in 10/10 label, prompt once  |
| `v0.2.204.20261229-1836` | 2026-12-29 18:36 | macOS Cocoa arm64 | Add Has_MultiTrack, MultitrackPath(s) with guitar\*.ogg list, Is_Amateur, Has_Piano-Synth-Wind-Strings, and Has_TenorTrack to CDLC Meta; Keep WAV->OGG button label, show both WAV & OGG counts in 10/10 label, prompt once  |
| `v0.2.205.20261230-0153` | 2026-12-30 01:53 | macOS Cocoa arm64 | Replace MultitrackPath(s) Paste button with folder picker that auto-detects all .ogg stems; Add Has_MultiTrack, MultitrackPath(s) with guitar\*.ogg list, Is_Amateur, Has_Piano-Synth-Wind-Strings, and Has_TenorTrack to CD |
| `v0.2.206.20261230-0218` | 2026-12-30 02:18 | macOS Cocoa arm64 | Keep guitar/ default for WAV->OGG and open folder picker when stems are in another subfolder; Replace MultitrackPath(s) Paste button with folder picker that auto-detects all .ogg stems; Add Has_MultiTrack, MultitrackPath |
| `v0.2.207.20261230-0224` | 2026-12-30 02:24 | macOS Cocoa arm64 | Add PART REAL_BASS_33, REAL_GUITAR_33, REAL_BASS_44, REAL_GUITAR_44; Keep guitar/ default for WAV->OGG and open folder picker when stems are in another subfolder; Replace MultitrackPath(s) Paste button with folder picker |
| `v0.2.208.20261230-0228` | 2026-12-30 02:28 | macOS Cocoa arm64 | Add PART REAL_BASS_33, REAL_GUITAR_33, REAL_BASS_44, REAL_GUITAR_44; Keep guitar/ default for WAV->OGG and open folder picker when stems are in another subfolder; Replace MultitrackPath(s) Paste button with folder picker |
| `v0.2.209.20261230-0231` | 2026-12-30 02:31 | macOS Cocoa arm64 | Use ffmpeg instead of oggenc for WAV->OGG stem conversion (supports 32-bit float WAVs); Add PART REAL_BASS_33, REAL_GUITAR_33, REAL_BASS_44, REAL_GUITAR_44; Keep guitar/ default for WAV->OGG and open folder picker when s |
| `v0.2.210.20261230-0306` | 2026-12-30 03:06 | macOS Cocoa arm64 | Pipe 16-bit PCM from ffmpeg into oggenc for WAV->OGG stem conversion; Use ffmpeg instead of oggenc for WAV->OGG stem conversion (supports 32-bit float WAVs); Add PART REAL_BASS_33, REAL_GUITAR_33, REAL_BASS_44, REAL_GUIT |
| `v0.2.211.20261230-0311` | 2026-12-30 03:11 | macOS Cocoa arm64 | Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg into oggenc for WAV->OGG stem conversion; Use ffmpeg instead of oggenc for WA |
| `v0.2.212.20261231-0247` | 2026-12-31 02:47 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.213.20261231-0248` | 2026-12-31 02:48 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.214.20261231-0249` | 2026-12-31 02:49 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.215.20261231-0250` | 2026-12-31 02:50 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.216.20261231-0251` | 2026-12-31 02:51 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.217.20261231-0253` | 2026-12-31 02:53 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.218.20261231-0255` | 2026-12-31 02:55 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.219.20261231-0257` | 2026-12-31 02:57 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.220.20261231-0259` | 2026-12-31 02:59 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.221.20261231-0302` | 2026-12-31 03:02 | macOS Cocoa arm64 | Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, and scan all subfolders in Audio stem picker; Pipe 16-bit PCM from ffmpeg  |
| `v0.2.222.20261231-0318` | 2026-12-31 03:18 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.223.20261231-0320` | 2026-12-31 03:20 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.224.20261231-0322` | 2026-12-31 03:22 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.225.20261231-0324` | 2026-12-31 03:24 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.226.20261231-0329` | 2026-12-31 03:29 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.227.20261231-0332` | 2026-12-31 03:32 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.228.20261231-0335` | 2026-12-31 03:35 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.229.20261231-0341` | 2026-12-31 03:41 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.230.20261231-0350` | 2026-12-31 03:50 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.231.20261231-0351` | 2026-12-31 03:51 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.232.20261231-0351` | 2026-12-31 03:51 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.233.20270101-1810` | 2027-01-01 18:10 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.234.20270101-2326` | 2027-01-01 23:26 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.235.20270101-2349` | 2027-01-01 23:49 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.236.20270102-0000` | 2027-01-02 00:00 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.237.20270102-0007` | 2027-01-02 00:07 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.238.20270102-0040` | 2027-01-02 00:40 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.239.20270102-0045` | 2027-01-02 00:45 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.240.20270102-0047` | 2027-01-02 00:47 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.241.20270102-0048` | 2027-01-02 00:48 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.242.20270102-0049` | 2027-01-02 00:49 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.243.20270102-0052` | 2027-01-02 00:52 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.244.20270102-0102` | 2027-01-02 01:02 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.245.20270102-0108` | 2027-01-02 01:08 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.246.20270102-0109` | 2027-01-02 01:09 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.247.20270102-0111` | 2027-01-02 01:11 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.248.20270102-0113` | 2027-01-02 01:13 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.249.20270102-0115` | 2027-01-02 01:15 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.250.20270102-0118` | 2027-01-02 01:18 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |

### 21-Track Compatibility, Crash-Log Diagnostics & CDLC Language/Live/Cover Fields (2027-01-02 01:32)
- **21-Track Layout (`B33/G33/B44/G44/B55/G55`) & `.eof` Backward Compatibility (`src/song.c`):** `EOF_TRACKS_MAX` is `22` (`0..21`), where track `21` is unimplemented `PART REAL_KEYS` (`EOF_PRO_KEYS_TRACK_FORMAT`). `eof_save_song()` must cap `track_count` at `EOF_TRACK_PRO_GUITAR_55 + 1` (`21`) and omit trailing empty bonus/extended tracks (`14..20`) when unpopulated; `eof_load_song_pf()` must cleanly skip `EOF_PRO_KEYS_TRACK_FORMAT` (`13` header bytes) rather than aborting so previously saved 22-track `.eof` projects remain loadable.
- **Guard `eof_song->track[tr]` Bounds (`src/editor.c`):** Older `.eof` files have `eof_song->tracks == 14` or `19`, leaving `eof_song->track[19..20]` `NULL`. Always check `tr < (int)eof_song->tracks && eof_song->track[tr] != NULL` before dereferencing `flags` or `name`.
- **Crash-Log-First Diagnostics:** When investigating crashes or load failures, check `~/Library/Logs/DiagnosticReports/eof*.ips` and `~/Library/Logs/eof_log.txt` first.
- **`last_song.txt` & Native Menu Startup (`src/main.c`):** Save `last_song.txt` from `eof_song_path + eof_loaded_song_name` (never `eof_filename`, which lyric/GP imports overwrite), and call `eof_prepare_menus()` before `eof_set_up_native_menus(eof_main_menu)` so `File -> Load` (`Cmd+O`) binds to `eof_filtered_file_menu`.
- **CDLC / Fork Properties (41 Fields) & Semantic Version Counter:** Added `Language` dropdown (`EN`, `DE`, `FR`, `IT`, `JP`, `CH`, `RO`), `Is_Live`, and `Is_Cover` checkboxes to `eof_cdlc_metadata_dialog` (`src/menu/song.c`, persisted in `cdlc_meta.ini`), and upgraded `build_eof_cocoa.sh` to `v0.2.<newfeatures>.<fixes>.<compilation_counter>.<compilation_timestamp>`.
| `v0.2.26.226.251.20270102-0132` | 2027-01-02 01:32 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.227.252.20270102-0133` | 2027-01-02 01:33 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.228.253.20270102-0148` | 2027-01-02 01:48 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.229.254.20270102-0233` | 2027-01-02 02:33 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.230.255.20270102-0235` | 2027-01-02 02:35 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.231.256.20270102-0324` | 2027-01-02 03:24 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.232.257.20270102-0328` | 2027-01-02 03:28 | macOS Cocoa arm64 | Fix Leading Silence shell escaping/PATH and add macOS status/error alerts; Dynamically size Select Playback OGG Track dialog to fit longest stem label; Add B33/G33/B44/G44 toolbar buttons, auto-upgrade Tenor/Piano flags, |
| `v0.2.26.233.258.20270102-0358` | 2027-01-02 03:58 | macOS Cocoa arm64 | Update README metadata field count from 32 to 41; Merge upstream master (3ed6780c): RS section text list & save prompt clarifications; Update feature screenshots and add multitrack playback selector screenshot |
| `v0.3.26.234.259.20270102-0407` | 2027-01-02 04:07 | macOS Cocoa arm64 | Update README metadata field count from 32 to 41; Merge upstream master (3ed6780c): RS section text list & save prompt clarifications; Update feature screenshots and add multitrack playback selector screenshot |
| `v0.3.26.235.260.20270102-1742` | 2027-01-02 17:42 | macOS Cocoa arm64 | Bump fork version series to v0.3.x and update docs/screenshots; Update README metadata field count from 32 to 41; Merge upstream master (3ed6780c): RS section text list & save prompt clarifications |
