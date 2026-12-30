# Contract: Q10 case directory (NE5' input)

One directory per initiated song. All JSON Lines files: one JSON object per line, UTF-8, LF or CRLF. A file named
below as required and absent is a `missing_record` failure, not a refusal. Field meanings: data-model.md.

```text
<case>/
├── song.json          # song_id, arm (GEN | P+), end_tick E, division, role map (role -> track, channel), tick rounding
├── run.json           # run_label (real | mock), binary_identity, the run's actual binary identity and label facts
├── answers.jsonl      # accepted answers: window, request_id, attempt, bytes_file, response_sha256, accepted, answer_source
├── answers/<w>.txt    # accepted answer bytes per window (read by NE5''s own answer reader)
├── wire.jsonl         # wire result records: request_id, success, response_sha256, stop_reason, usage
├── receipts.jsonl     # delivered tool results: result_id, tool, args_sha256, handler_digest, result_sha256,
│                      #   delivered_before_answer, song_id, arm, revision, draft_state, notes[]
├── snapshot.jsonl     # declared initial notes (may be empty)
├── supersede.jsonl    # supersession records: note_id, superseded_by | deleted (may be empty)
├── sidecar.jsonl      # MG-1134 lineage sidecar: note_id, origin, cause_ref, transform_chain[], parent_note_id,
│                      #   multiplicity_index, state, binary_identity, run_label
├── windows.json       # declared window list (MG-1148 missing-window check)
├── hex/song.hex       # hand-typed SMF bytes (fixtures only)
└── song.mid           # exported SMF (derived from hex/song.hex by --hex2mid; pinned in manifest.sha256)
```

## Answer note subset (NE5''s own reader)

Line-oriented text; one statement per line; `#` comments.

| Statement | Meaning |
|---|---|
| `note <role> <channel> <on> <dur> <pitch> <vel> [id=<n>]` | explicit note (`model_direct`) |
| `repeat <times> { ... }` / `loop <until_tick> { ... }` / `pattern <name> <offsets...> { ... }` | whitelisted expansion (`deterministic_expansion`) |
| `tool_ref <result_id>` | select a delivered tool result by id (`model_selected_tool`) |
| `tool_copy <result_id> <note_index>` | re-emit one note of a delivered tool result (`model_selected_tool`) |
| `merge <window> ...`, `tickconv <from> <to>`, `clamp_end` | whitelisted transforms (declared) |

Anything else makes the notes it would produce `unattributed` (`undeclared_construct`). The subset is NE5''s own and is
not the product MGL grammar.

## MG-1134 field map

MG-1134's list is fixed (its data-model.md, "Records folder"), and no field has another name. Compared on 2026-12-30 with MG-5365, which closed the gaps marked so:

| MG-1134 | NE5' |
|---|---|
| windows in `song.json`, each with `key` (`piano@1-8`) | read there; a window with a key holds only the notes of its track (MG-5365). **Limit**: two tracks whose names give the same key part ("Lead 1" and "Lead-1") get one key and so one window number from MG-1134's writer; NE5' then reports `duplicate_record`, and such a song can't pass |
| `answers/<window>-<attempt>.txt` | read through `bytes_file` |
| the answer text is a role-result document (`mg.role.result/1` or `/2`), bare, in a fence or with text around it | read (MG-5365): `patch.add` only. `remove` and `modify` name notes that the records don't hold: no note, so what they changed stays unattributed |
| `track` in an answer can be a stand-in name, or absent | the song's track of that name, else the window's own track (MG-5365) |
| a note that a tool offered isn't marked in the answer | `model_selected_tool` when the latest current receipt of the window offers the identical note (MG-5365) |
| `answer_source` `provider`, `checkpoint` | read alike; the hashes of answer and wire record are equal |
| `answer_source` `check` with `from_check` (MG-1342) | the hashes differ rightly; accepted with a current `window_check_draft` receipt of the window (MG-5365) |
| `transform_chain` `smf_overlap_trim`, `smf_overlap_shift` | worked out by NE5' from MG-1038 FR-001 and compared (MG-5365); only for folders with role-result answers |
| `native.jsonl` has the kind `offline_window` only | the other kinds are for planted cases |
| "mock" is never an `answer_source` | a mock run is seen by `run_label` alone |
| `song.json` `arm` can be a variant name | only `GEN` and `P+` are judged; another arm is refused |
| no `ne5-song.json` | optional; without it the MG-1148 files aren't written |

Limits that stay: the wire record doesn't hold the draft of a check-built answer, so its link to the model rests on the answer record and the receipt. Research has to confirm that the overlap rule is a
declared export rule of q10-rule-v2 section 4(2); until then NE5' isn't run on a real folder (ruling 385).

Fields and files NE5' reads beyond the first table (implement, 2026-12-10; each is a field MG-1134 must provide or map):

| File / field | Use |
|---|---|
| `song.json`: `windows` [{`window`, `start_tick`, `end_tick`, `route` provider or offline}], `roles` {role: {`track`, `channel`}}, `end_tick`, `tick_rounding`, `division` | replaces `windows.json`; an offline-route window needs no answer |
| `ne5-song.json` | the MG-1148 song input (`ne5-song-v1`) for the same SMF; the `q10` step writes the MG-1148 multiset files from it |
| `wire.jsonl`: `window` | ties a wire record to its window when the answer record is missing (B13, R7-6c, X05) |
| `merged.jsonl`: {`note` [role, on, off, pitch, vel], `transforms` []} | the product's merged score before export; only used to place a rebuild difference before or after export (flag `product_defect` vs `product_defect_exporter`), never to give an origin |
| `native.jsonl`: {`kind` offline_window, native_fill, critique_revision, unselected_suggestion or fallback, `announced`, `window`, `notes` []} | engine output records; a matching exported note is `native_autonomous` (or `silent_fallback` for an unannounced fallback) |
| `snapshot.jsonl`: {`note` [role, on, off, pitch, vel]} | declared skeleton notes (`native_autonomous`) |
| `run.json`: `actual_run_label`, `actual_binary_identity`, `events` ["crash_merge_export"] | the run's facts for the label and identity check; a crash between merge and export marks a partial export |
| `sidecar.jsonl`: `tuple` [role, channel, track, on, off, pitch, vel] | ties a sidecar record to an exported event (private note ids need not survive export) |

Answer subset as implemented: `note <role> <on> <dur> <pitch> <vel> [id=<x>]` (track and channel come from the
song's role map, so the statement carries no channel), `repeat <times> <every> {`, `loop <until> <every> {`,
`pattern <name> <offset>... {`, `merge {`, `}`, `tickconv <from> <to>`, `clamp_end`, `tool_ref <result_id>`,
`tool_copy <result_id> <index>`. A repeat or loop needs its step in ticks, which the first table left implicit.
