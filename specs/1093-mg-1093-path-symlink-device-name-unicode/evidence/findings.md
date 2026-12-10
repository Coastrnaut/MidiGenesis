# Findings: MG-1093, for F08 (file I/O and names), with the request for one shared name rule

Source: `core.r8_reliability_paths_*` on Windows x64 (slot-8 Release, 2026-12-10; symbolic links were permitted, so no
case was skipped). Every line below is printed by the cases as `FINDING <rule> <input> <outcome>`.

## Request to F08

One shared file-name rule used by both the export name rule (`exporter::safeFileName`) and the archive import name rule
(`ws::validateArchiveEntryName`), so that every exported name can be imported again, and a UTF-8-aware length cut.

## Findings

| # | Rule | Finding | Inputs |
|---|------|---------|--------|
| 1 | containment (`mg::isInsideDir`) | A dangling folder link inside the folder that points outside it is judged inside (the missing target is appended lexically). Writing through it now fails and creates nothing (checked), but once the target exists a write would land outside. | `root/dead/x.mid` with `dead -> ../missing` |
| 2 | export cut (`safeFileName`) | The 100-byte cut splits UTF-8 sequences: the result is invalid UTF-8. | 4 of 7 long names: 2-byte after 1 ASCII, 3-byte x50, 3-byte after 2 ASCII, 4-byte after 3 ASCII |
| 3 | shared rule | The export rule passes names the import rule refuses as device names, so an exported file cannot be imported: superscript-digit COM/LPT, `COM0`, `LPT0`, and a device name followed by a space before the extension. | `COM\xC2\xB9`, `LPT\xC2\xB2.mid`, `com\xC2\xB3`, `COM0`, `LPT0.mid`, `CON .mid`, `nul .txt` |
| 4 | both rules | `CONIN$` and `CONOUT$` (console device names) are accepted by both rules. | `CONIN$`, `CONOUT$`, `conin$.mid` |
| 5 | import rule documentation | The import rule also refuses superscript digits, `COM0`/`LPT0` and a trailing space before the extension, which its header comment does not list. | as in 3 |

Informational (no defect): the export rule trims a trailing dot or space (`song.` -> `song`), prefixes `_` to a reserved
name with a trailing dot (`CON.` -> `_CON`), removes `..` (`AUX..mid` -> `AUXmid`), and both rules accept `CLOCK$`
(not a device on current Windows).

## What held

27 of 27 containment rows (traversal, separators, trailing separators, letter case, relative forms); 4 of 4 link rows
(outside, inside, chain; dangling as finding 1); the MCP listing returned exactly `song.mgl` of 4 planted entries
(no link followed, nothing above the root); relative, UNC, whole-drive and missing roots refused with
`mcp.workspace.bad_root`; 135 of 135 documented device-name checks; 9 of 9 Unicode names saved, listed (folder and MCP)
and read back byte for byte, 2 projects loaded unchanged.
