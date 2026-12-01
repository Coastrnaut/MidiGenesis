# MG-534 DPI scaling: research notes

Two new sources (S693, S694) and two registered sources (S428, S424) inform MG-534.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S693 | Microsoft Learn, High DPI Desktop Application Development on Windows | DPI Awareness Mode; Updating Existing Applications; Testing Your Changes | Per-monitor-aware apps lay out for each DPI, avoid sizes that assume 96 DPI and are tested at several scale factors. | If no control is below its minimum size at 100..200%, fixed sizes are not clipping anything. | Testing at 100% only (rejected). | `test_dpi_scaling` x4 |
| S694 | Microsoft Learn, Text scaling (Windows apps) | Overview; UX guidance | Users can enlarge text 100%..225%; controls must resize; trimmed text needs another way to read it. | A 1.5x application font exposes the same layout pressure. | Reading the Windows setting (not available offscreen). | `test_dpi_scaling` (font x1.5) |
| S428 | Qt, High DPI | Qt High DPI support | Qt widgets use device-independent pixels and scale painting by the device pixel ratio. | Hit tests in logical coordinates stay on the drawn item. | Physical-pixel hit tests (rejected). | `test_dpi_scaling` hit probes |
| S424 | Qt, Coordinate System | Rendering, window-viewport | QPainter maps logical to device coordinates. | Pixel probes at logical x device-pixel-ratio find the item. | Screenshot diffs (rejected: font hinting varies). | `test_dpi_scaling` pixel probes |

Limitations:

- Toolkit scale factor on the offscreen platform, not real monitors; per-monitor changes while running and the real Windows text-scale setting are owner-pending.
