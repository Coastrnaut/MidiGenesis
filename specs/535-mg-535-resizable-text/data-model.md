# Data model: MG-535 Resizable text

| Item | Values | Storage |
|---|---|---|
| Text size preference `ui/textScale` | 0 = follow Windows, or 100..225 (clamped) | per-user studio settings file (QSettings), written on change |
| System text size | 100..225, 100 when unknown | read from the Windows per-user accessibility setting, never written |
| Effective size | preference, or the system size when following | derived |

No song, workspace or project data changes.
