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

MG-1134's record field list is not yet fixed. When it is, any field whose name differs from this contract is listed
here as `MG-1134 name -> NE5' name` (read-only rename, no product code read). Until then this contract is the source of
truth for the fixtures. If MG-1134 lacks a field named here, that is raised to MG-1134 (its sidecar AC) before
MG-1149 implement starts.
