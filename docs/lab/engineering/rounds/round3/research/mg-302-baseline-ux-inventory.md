# MG-302 research note: baseline UX inventory

Sources: S300, S301, S302 (full records in [register/sources.jsonl](../../../../../../tools/repo_check/data/research/register/sources.jsonl) and the
[source register](../../../../../../tools/repo_check/data/research/source-register.md)). All three are official Qt 6 reference pages,
read live on 2026-11-30. They are vendor documentation, not usability evidence.

| Source | Section | Paraphrase | Design hypothesis | Alternative considered | Test |
|---|---|---|---|---|---|
| S300 QWidget | `grab()`; `accessibleName` property | `grab()` paints a widget and its children into a pixmap. `accessibleName` is what assistive technology announces. It is empty by default and needed for controls without text. | Captures of the live widgets are honest "actual" screenshots, and no desktop interaction is needed. Controls with neither text nor an accessible name are an accessibility gap. | `QScreen::grabWindow` needs a visible window and may capture other applications, so it was rejected. | Screenshot manifest labels; `gaps.controls_without_accessible_name` |
| S301 QGuiApplication | Supported Command Line Options; `platformName` | `-platform` and `QT_QPA_PLATFORM` select the platform plugin, including `windows` and `offscreen`. | Structure is enumerated under `offscreen`, which is deterministic and safe for CI. Screenshots are taken under both `offscreen` and `windows`, labelled with the plugin actually reported. | A visible desktop session was rejected as not reproducible. | `ux.inventory_drift`; the manifest records `platform` |
| S302 QKeySequence | Standard Shortcuts; `SequenceFormat` | PortableText is for files and NativeText is what users see. Standard key bindings depend on the platform. | Committing PortableText keeps drift stable, and NativeText documents the Windows view. | Reading shortcuts from source text was rejected because it misses StandardKey resolution. | Shortcut table and duplicate-shortcut gap |

Limitations: captures depend on host fonts, DPI and Qt version (6.11.1 on the capture host), so they are
evidence, not a pixel oracle. The inventory is valid only for the platform and Qt build it ran on. This is
an automated structural inventory, not user research. No human evaluated the UI here.

Deviation from the initial plan (both platforms for captures): offscreen captures were taken and inspected on
2026-11-30; their text rendered as boxes on this host, so only `windows`-platform captures are committed. The
`-DMODE=screenshots -DPLATFORMS=...` run of `tests/repo_check/r6-268/ux_inventory_driver.cmake` can still produce
offscreen captures.
