# Research: MG-2377

- Decision: target profile = first in the before-ranking (after index 0) whose tempo range excludes the song tempo and
  for which proposeGenre(targets = tempo) returns a tempo candidate. Rationale: deterministic, independent of catalog
  edits. Alternative: a fixed profile id (rejected: breaks if the catalog changes).
- Decision: the full ranking is read with rankGenreProfiles, the review ranking with analyseGenre and its JSON.
  Rationale: both are MG-215 outputs the person sees.
- Decision: planted variant = the review ranking from before the change shown after it. Rationale: the failure the AC
  guards against (a ranking that ignores the change).
