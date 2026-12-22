# Contract: stated orders (MG-3466)

New declarations (pure, Qt-free):
- `std::vector<Note> mg::analysis::albumMotifRetrograde(const std::vector<Note>& motif)` (album_motif_map.h): the reversed form; equal new starts keep the prime order.
- `std::vector<Note> mg::evo::labTopVoice(std::vector<Note> notes)` (lab_commands.h): highest note per onset, onset order; of equal onset and pitch the first input note; zero-length notes dropped.
- `std::vector<SuiteNote> mg::analysis::suiteNotesInOrder(const Json& notes, Tick base, const char* role = nullptr)` (transform_suite.h): onset, pitch, duration, velocity.

Unchanged signatures: `semanticDescriptor`, `roundtripProjection`, `originalityScreenJson` (row order as in data-model).
Tests: `backlog.mg3466.<site>` for site in motif, originality, suite, lab, semantic, sections, chords; each prints
`tie_order_check: OK <site>`.
