# Data model (MG-4768)

- **Declared scope of a job** (`IngestScope`, exists): role, whole song or bars from..to, parts (none = every part). For the check a whole-song
  scope becomes bars 1 to the largest bar any job names.
- **ParallelOptions.allowDeclaredOverlap** (new): bool, false. True only in tests of the merge rule.
- **FullSongOptions.planWindows** (new): function from the reference song to the window list; empty = `studyWindows`. Test seam.
- **RealisationOptions.declaredScope** (new): function from a part and its scope to the scope the task declares; empty = the part, whole song. Test
  seam.
- **Window's own bars**: `fromBar..toBar`. **Declared bars**: own bars plus the bars a note rings into, never beyond the section.
