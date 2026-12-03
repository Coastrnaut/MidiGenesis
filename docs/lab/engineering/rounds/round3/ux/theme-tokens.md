# Themes, semantic icons and track colours (MG-403)

## Themes

View offers **Follow system theme** (the default), **Light theme**, **Dark theme** and **High contrast**; the four
are exclusive and the current one is checked. The choice is stored per user (setting `ui/theme`: `system`, `light`,
`dark` or `high-contrast`; anything else counts as `system`) and applied when the studio opens. Follow system theme
uses High contrast while Windows high contrast is on, else Dark while the Windows colour scheme is dark, else Light,
and follows a change of the system setting; an explicit choice ignores the system.

Every theme takes its colours from the MG-312 design tokens (MG-533 palettes). The palette is set on the window and
application-wide, so menus, popups and dialogs opened later match. In the Studio 2.0 shell the layered roll and its
lanes, both arrangement timelines and the track manager take the same theme; custom track colours chosen in the track
manager reach the layered roll (with the MG-410 contrast fallback). The classic single-track roll keeps its own
colours.

Before this feature no theme was applied at start: on a Windows host in dark mode the menus and the header were dark
while the canvases stayed light (seen in the MG-402 real-host renders). After it, the same host (Windows in dark mode,
1728x1084 screen at 100%) shows the whole Studio 2.0 window in the dark token theme with the icons beside the transport
words and the save state: window renders made on the host's Windows platform, `.autonomy/evidence/MG-403/screenshots/`
(`mg-403-dark-host-*.png`, renamed from the MG-402 capture mode's file names in `capture-scale1.txt`, 1280x720; the critical-control check of the live window found 0 inaccessible controls).

## Semantic icons

The only icons are the 16 original MG-312 drawings (`docs/lab/engineering/rounds/round3/design/icons/`), embedded at build time and drawn as
vectors in the text colour of the control that shows them, at the display's device pixel ratio. An icon never stands
alone:

| Control | Icon | Text kept |
|---|---|---|
| `transportPlay` | play | "Play" / "Pause" |
| `transportStop` | stop | "Stop" |
| `transportLoop` | loop | "Loop" |
| `headerSaveIcon` beside `headerSaveState` | saved (saved, saved to file), saving, not-saved, save-failed, lock (read-only); none for "No changes" | the save-state word (also the icon's spoken name) |

Contrast: icons use the button or label text colour, so they inherit the audited text contrast (MG-533: at least
4.5:1); `test_theme_tokens` measures at least 3:1 against the button background in all three themes and checks that
every fully drawn icon pixel is in the text colour. Design targets only; no conformance claim.

No copied artwork: CTest `docs.artwork` fails on any image, icon, cursor, font or Qt resource file under `src/` and
`include/`, and on any icon file that is not named in the tokens or not titled as a MidiGenesis original.

## Track colours

A track's colour, pattern and number follow its stable ID (MG-410 rule), never its position. `test_theme_tokens`
reorders, adds and removes tracks 200 times (1,536 comparisons) and compares the layered roll's colour of every track
with the rule, in the light and dark themes.

## Evidence and limits

CTest `core.shell_icons`, `core.shell_theme`, `docs.artwork`, `test_theme_tokens` (scale 1) and
`test_theme_tokens_200` (scale 2). Logs: `.autonomy/evidence/MG-403/`. Windows high-contrast themes are mapped to the
token high-contrast theme; using the system's own high-contrast colours, and Narrator or real-monitor checks, are
owner-pending.
