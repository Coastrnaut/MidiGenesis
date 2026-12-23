# Data model: MG-3935

## Kept song (memory only, `MainWindow`)

| Field | Meaning |
|---|---|
| job | number of the job that composed it |
| name | name of the job, for the texts |
| song | the composed song, unchanged |
| fallbacks, repairs | the lines that the success text adds |

At most one. Set when a composed song is not put in place. Cleared when it is used or when another composition ends well.

## State of the Compose page (`shell::FlowState`)

| From | Event | To |
|---|---|---|
| Creating, Created (same job) | the song was not replaced | Kept |
| Kept | the kept song was used | Created |
| Kept | used again, still refused | Kept, with the new reason |
| Kept | the brief is edited | Kept (the song is still there) |
| Kept | Create is pressed | Creating |

`Kept`: next action `use` "Use the composed song", second way `retry` "Compose again"; no export, no listening.
