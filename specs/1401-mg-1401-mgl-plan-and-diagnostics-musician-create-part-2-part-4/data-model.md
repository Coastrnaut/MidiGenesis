# Data model: MG-1401

No stored data changes. One diagnostic shape (existing `Diagnostic`):

| Construct | Severity | Code | Path |
|---|---|---|---|
| FOLLOW TRACK t | warning | mgl.compile.no_effect | /tracks/i/follow |
| FOLLOW HARMONY on an ENGINE track, other harmony, a mode, or theme cells | warning | mgl.compile.no_effect | /tracks/i/follow |
| THEME beside ENGINE (track) | warning | mgl.compile.no_effect | /tracks/i/theme |
| THEME beside ENGINE (IN block k) | warning | mgl.compile.no_effect | /tracks/i/overrides/k/theme |
| PHRASE played by no track | warning | mgl.compile.no_effect | /phrases/i |
| GENRE | note | mgl.compile.unrealized | /genre |
