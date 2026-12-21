# Contract: `melody.harmonize`

Candidate write; needs `candidate.write` and `score.read`.

Input (closed object):

| Field | Required | Meaning |
|---|---|---|
| `session_id`, `project_id`, `base_revision` | yes | as in `melody.apply_motif` |
| `melody` | yes | melody track, a name or `id:<n>` |
| `candidate_id` | no | build on this candidate; `base_revision` is then its revision |
| `grammar` | no | `pop` (default), `classical`, `jazz`, `trance`, `ambient`, `modal` |
| `split` | no | allow two chords in a bar (default true) |
| `name` | no | name of the chord track, 1 to 64 characters (default `Harmony`) |

Output: `candidate_id`, `project_id`, `base_revision`, `revision`, `track` (name of the chord track), `bars` {`first`, `last`}, `progression`
(one roman numeral per span, at most 512, with `progression_total`), `strong_notes`, `strong_chord_tones`, `distinct_chords`,
`chords_replaced`, `protected_spans`, `notes_added`, `old_players` (track names, at most 64), `note`, `provenance`.

`note` says that nothing is changed until the person accepts, that the chord track is in the notes and not in the plan, the
assumed key when the song declares none, and that no share was measured when no note is on a strong beat.

Refusals, with nothing stored: `mcp.workspace.*` (session, project, candidate), `mcp.workspace.transaction_refused` with
`mgl.tx.stale_revision` or the lock check's code, `lane.*` (track), and those of the command: `harmonize.drum_melody`, `harmonize.empty`,
`harmonize.name_taken`, `harmonize.no_channel`, `harmonize.bad_key`, `harmonize.bad_grammar`, `harmonize.bad_span`.

A call past its time limit gives `mcp.tool.timeout` and stores nothing. Names in the answer are plain lines (MG-3551).
