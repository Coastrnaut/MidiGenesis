# Data model: MG-596

All view state; nothing is stored in the song.

## StudioPage
| Page | id | Key | Workspace(s) | Centre widget |
|---|---|---|---|---|
| Create | create | Ctrl+1 | Compose | createPage (createAiCard + composePage) |
| Edit | edit | Ctrl+2 | Edit | editPage |
| Arrange | arrange | Ctrl+3 | Arrange | arrangePage |
| Review | review | Ctrl+4 (Ctrl+5 History) | Analyze (overview and other sections), History | reviewPage > reviewSections |

## Page table (default docks; Professional is a superset of Simple)
| Workspace | Simple | Professional adds |
|---|---|---|
| Compose (Create) | (none: the Create page with its Compose with AI card, which opens the AI composer) | dockComposer, dockJobs, dockNotifications |
| Edit | dockTracks | dockTrackManager, dockChords, dockSectionEdit, dockInspector, dockRegionLocks |
| Arrange | dockTracks, instrumentPreviewDock | dockTrackManager, dockSectionEdit, dockInspector, dockArrangementTemplates, dockHarmonyLane, dockMotifLane, dockEnergyCurve, instrumentBrowserDock, trackMixerDock, dockAgentOverlay |
| Analyze (Review overview) | dockQuality | dockEvaluation, dockVariations, dockCompare |
| History (Review > History) | dockLibrary | dockJobs, dockNotifications, dockTimelineCompare |

Panels-tab-only docks (no page default): dockMgl, dockGenerators, dockRoles, dockProviders (Settings > AI after MG-601).
Invariant: every managed dock is on a page or Panels-tab-only.

## Catalogue item fields used
id, kind, name, purpose, help, keys, home {type,target}, panels_group, current, reachable_today, moved_by, covers.
MG-596 updates `current`/`reachable_today` of its moved items.

## Settings
- `shell/workspace` (unchanged ids), `shell/level`, `shell/layout/<ws>/<level>` (dock state, version 596).
