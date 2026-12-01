# Data model: MG-387 History search

No stored data is added or changed. In-memory read model only.

- **HistoryEntry**: sequence, revision id, branch id, author kind, role (agents), author label, operation, provider
  (profile, model; optional), created time, touched tracks (id, name as stored, program), touched sections (label as
  stored, start bar), decision kinds (result of the version; `reject` when a proposal was rejected on it), change summary
  (MG-383 summary text), recorded (metadata recorded vs derived).
- **HistoryQuery**: optional author kind, role, provider profile, model, from/to time (inclusive), instrument (track id
  "trk:<n>", program "program:<0..127>", or name), section (start bar "bar:<n>" or label), decision kind, branch; limit
  1..1000 (default 200); optional cursor (sequence; results strictly older).
- **HistoryPage**: entries (newest first), next cursor (when more remain), examined (entries read; for the index test).
- **HistoryIndex**: entries by sequence and lookup lists per filter value (ascending sequences); built from one graph
  snapshot; `extend()` adds versions with higher sequences only.

Validation: role/profile/model/name/label comparisons trim ASCII spaces and ignore ASCII case; program 0..127; from <= to;
cursor >= 1.
