<<<<<<< HEAD
<!-- CATARA_FORK_SHOWCASE -->
# Editor on Fire — Catara's macOS Cocoa & Rocksmith Workflow Fork

![EOF-Cocoa Main Editor with Rocksmith Focus & Custom Toolbar](docs/screenshots/eof-cocoa-toolbar-overview.png)

### What's Different in This Fork
- **Native Apple Silicon (`arm64`) Cocoa/Aqua App (`EOF-Cocoa.app`)**: Built natively for macOS with bundled dylibs, no XQuartz required, and a crisp Rocksmith-focused workspace.
- **One-Click Rocksmith Toolbar**:
  - **Track Switchers**: `*Lead`, `*Bass`, `*Rhy.B`, `Bon.G`, `Bon.B`, `*Voc` (auto-highlighted when populated).
  - **Authoring Helpers**: `+Tone` (auto-creates `Default_Guitar`/`Default_Bass` + `Guitar_Lead`/`Guitar_Rhythm`/`Bass` tones & RS sections), `Def.T` (set default tone), `+Sect` (add RS section), `FHP` (generate Fret Hand Positions), `Rest` (RS rest toggle), `Prev` (3D preview), `Rate` (playback speed), `Swap` (swap 3D/Info panels), `Props` (Song Properties), `Meta` (32-field CDLC metadata & Remote folder sync), `Save` (instant emerald quick-save), and `Export` (10-point Rocksmith Export Quality Checklist with Remote sync & StemRoller launcher).
- **Pre-Export Quality Gate & CDLC Metadata**: Built-in 10-point Rocksmith Export Quality Checklist (`1/10`–`10/10`), `notes.eof` Remote backup sync (`OK`/`NOK`), and multitrack stem verification.

See [README_MACOS_BUILD.md](README_MACOS_BUILD.md) for full build instructions, feature screenshots, and version history.
<!-- CATARA_FORK_SHOWCASE -->

---

EOF is a song editor for Rocksmith, IMMERROCK, Drums Rock, YARG, Clone Hero, Rock Band, Phase Shift, Frets On Fire and similar rhythm games. The aim of EOF is to provide a simple process with which to create songs. Just provide an OGG file and spend a little time designing note charts and EOF will save files in the appropriate format for immediate use with Frets on Fire, Phase Shift, Clone Hero, Performous and similar games.  Combined with other game-specific tools, you can author charts for games such as Rock Band and Rocksmith.


# Getting EOF #

Binaries are provided for Windows and Mac OS on a somewhat regular basis and can be downloaded from here:\
https://ignition4.customsforge.com/eof

Just click the Apple or Windows logo for your OS and download the relevant files.

The Windows version is distributed as an older release candidate (a full, standalone build) and a "hotfix" containing all files that have changed since that release candidate.  To install the latest release of EOF, extract the release candidate to a folder for which you have write permissions (ie. not within "Program Files" or "Program Files (x86)" ), then extract the hotfix into the release candidate folder (the one that contains eof.exe), allowing it to merge folders and replace existing files.  If you do this correctly, EOF should be able launch and you can verify the hotfix build date by opening its Help menu and selecting About.  For any subsequent hotfix, you can just extract over the previous EOF installation and it will include all updates before and since the previously installed hotfix.

The Mac version is distributed as just the current build.  Do make sure to download and install the Utilities offered on the download page, as this will install the capability to convert chart audio from MP3 and encode OGG audio in various scenarios (converting from MP3 or WAV when creating a new chart, re-encoding audio when adding leading silence, etc).


# Building EOF #

If you're using Linux or if you want to experiment with the source code yourself, there are platform specific build instructions for Windows, Mac OS and Linux available here:\
https://github.com/raynebc/editor-on-fire/tree/wiki

MP3 decoding and OGG encoding capabilities will require LAME and Vorbis Tools to be installed manually, otherwise EOF will warn that applicable features are disabled.


# catara's Fork of EOF #

Custom Fork to add some quality of life tinny features (e.g. Compile latest version, on ARM4Mac as CustomForge linked one is somtimes out of date by almost a year; adding buttons for most common Rocksmith functions to reduce menu dependency)
For a complete set of details check https://github.com/catara/editor-on-fire/blob/master/README_MACOS_BUILD.md
(vibe codded, using gemini prompt coding #ai #100#ai)

=======
EOF is a chart editor for Rocksmith, IMMERROCK, Drums Rock, BEATABLE, DrumBeats, Smash Drums, YARG, Clone Hero, Guitar Hero, Phase Shift, Rock Band, Frets On Fire and similar rhythm games. The aim of EOF is to provide a simple process with which to create charts. Just provide an audio file and spend a little time designing note charts and EOF will save files in the appropriate format for immediate use with IMMERROCK, YARG, Clone Hero, Phase Shift, Performous and similar games.  Combined with other game-specific tools, you can author charts for games such as Rock Band and Rocksmith.


# Getting EOF #

Binaries are provided for Windows and Mac OS on a somewhat regular basis and can be downloaded from here:\
https://ignition4.customsforge.com/eof

Just click the Apple or Windows logo for your OS and download the relevant files.

The Windows version is distributed as an older release candidate (a full, standalone build) and a "hotfix" containing all files that have changed since that release candidate.  To install the latest release of EOF, extract the release candidate to a folder for which you have write permissions (ie. not within "Program Files" or "Program Files (x86)" ), then extract the hotfix into the release candidate folder (the one that contains eof.exe), allowing it to merge folders and replace existing files.  If you do this correctly, EOF should be able launch and you can verify the hotfix build date by opening its Help menu and selecting About.  For any subsequent hotfix, you can just extract over the previous EOF installation and it will include all updates before and since the previously installed hotfix.

The Mac version is distributed as just the current build.  Do make sure to download and install the Utilities offered on the download page, as this will install the capability to convert chart audio from MP3 and encode OGG audio in various scenarios (converting from MP3 or WAV when creating a new chart, re-encoding audio when adding leading silence, etc).


# Building EOF #

If you're using Linux or if you want to experiment with the source code yourself, there are platform specific build instructions for Windows, Mac OS and Linux available here:\
https://github.com/raynebc/editor-on-fire/tree/wiki

MP3 decoding and OGG encoding capabilities will require LAME and Vorbis Tools to be installed manually, otherwise EOF will warn that applicable features are disabled.
>>>>>>> upstream/master
### Checklist DefT, Auto Fingerings + Incl. Delta, Import Enter & GP5 Multi-Track Mapping (2026-12-16 16:37)
- **Items 1/10 & 2/10 (`DefT`):** Added a `DefT` button in `eof_menu_rocksmith_export_checklist()` (`src/menu/song.c`) invoking `eof_apply_default_rs_tones()` (`src/editor.c`) and refreshing checklist status.
- **Item 3/10 (`Auto Fing` + `Incl. Delta`):** Added an `Auto Fing` button alongside an `Incl. Delta` checkbox (`src/menu/song.c`) that stays disabled (`D_DISABLED`) when no track has fingerings and stays enabled (preserving selection) when fingerings exist.
- **Import `Enter` behavior:** Configured `eof_import_to_track_dialog` (`src/main.c`) so pressing `Enter` activates `Import`/`OK` rather than `Cancel`.
- **Item 7/10 (`B:%d` fix & `GP5 Multi`):** Fixed bass role counting (`bass_cnt`) in `eof_chk_evaluate_all()` and added `GP5 Multi` with a pre-import summary & editable per-track destination dialog, a `"Load for all selected tracks (except Drums & Vocals)"` checkbox (always initially unselected), default mappings (`Piano` -> Rhythm `PART REAL_GUITAR_22` / `PART REAL_GUITAR` / `PART REAL_GUITAR_BONUS`, `Sax` -> `PART REAL_GUITAR`), and `[gp_track_mapping]` entries in `eof.cfg` (`src/config.c`).
- **Settings/Dialog Checkboxes:** Always verify target `DIALOG` struct/indices, parent window bounds and button `y` positions, config persistence (`src/config.c`), and delete stale `.o` files before `./build_eof_cocoa.sh`.
