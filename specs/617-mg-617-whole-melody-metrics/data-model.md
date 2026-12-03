# Data Model: Whole-melody metrics

## MelodySource (analysis, transient)
| field | type | rule |
|---|---|---|
| kind | lead / theme / fallback / none | first rule that yields at least one track |
| tracks | ordered track names | score order |
| note | text | contains "no Lead-role track" for theme, fallback and none |

## SectionOverride (MGL document, owned by the plan)
| field | type | rule |
|---|---|---|
| theme | optional theme or phrase name | must resolve; THEME at most once per IN block |

## ArrangementCell (derived)
| field | rule |
|---|---|
| theme | override theme, else track theme, else empty |
| engine | override engine, else "" when the override has a theme, else track engine |

No persistence change: .mgproj stores notes with motif ids (MG-615); plans store the override in MGL text/JSON.
