# Contract: professional level and layouts (MG-395)

| Workspace | Simple panels | Professional panels | Professional centre parts |
|---|---|---|---|
| Compose | (page only) | workbench, session, MGL plan, generators, models, provider studio, variations, jobs | - |
| Edit | Tracks | Tracks, Track manager, Chords, Section inspector | arrangement timeline above the roll; velocity and expression lanes below |
| Arrange | Tracks, Instrument preview | Tracks, Track manager, Section inspector, Harmony, Motif, Energy, Instrument preview, Instrument browser, Track mixer | - |
| Analyze | Quality | Quality, Evaluation | - |
| History | Library | Library, Jobs | - |

Commands: `actionToggleLevel` (Ctrl+Shift+L, View > Professional level), `actionResetLayout` (View > Reset layout),
View > Save layout (existing) also stores the current workspace/level arrangement; View > Panels opens every panel.
Invariant: level and workspace changes never touch the document, its history, revision, selection or transport.
