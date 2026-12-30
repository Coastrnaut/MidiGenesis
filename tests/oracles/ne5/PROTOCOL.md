# Protocol: independent NE5' endpoint `mg_oracle_ne5` (MG-1148, NE5' slices E1 and E2)

Author: S2 slot agent session (Round 8 group S2); did not write the product SMF reader or writer, the product export
code or any product Q10 check
Date: 2026-12-10
Sources read: `docs/lab/research-review-audit/agents-1210b/q9-q11/q10-rule-v2.md` §4 at research/paper (the canonical
event tuple (role, channel, track, on, off, pitch, velocity) and the multiset with multiplicity), as quoted in
`specs/1148-mg-1148-ne5-a-independent-endpoint-harness-and-smf/spec.md`; the published SMF 1.0 structure (MThd, MTrk,
variable-length delta times, running status, meta and SysEx events); MG-1037's independent oracle sources
`tests/oracles/fileformat/smf.h`, `smf.cpp`, `tuples.h`, `tuples.cpp`, `sha256.h`, `sha256.cpp` (read and reused; one
unprinted field added, below); `tests/oracles/metric_family/json.h` (the oracle family's own JSON reader)
Not read: the product SMF reader and writer (`src/midi/**`, `include/midigenesis/midi/**`), `src/core/**`, the product
export code (`src/export/**`), the product run-record writers (MG-1133, MG-1134); no product output was used to set an
expected value

## Independence statement (FR-001)

`mg_oracle_ne5` is built only from the sources in this folder, the MG-1037 reader, reporting pairing and SHA-256
sources (`tests/oracles/fileformat`) and the oracle JSON reader (`tests/oracles/metric_family/json.cpp`). It links no
product library (`mg_*` other than `mg_oracle_*`, or Qt), has no product include directory (`include/`, `src/`) and
includes no product header. Three checks enforce this:

1. `IndependenceCheck.cmake` stops configuration when the target's link closure or include directories reach a
   product library or product include path (configure time, FR-002).
2. `ne5.link_check` configures three planted projects (clean, a stand-in `mg_core` link, the product include folder)
   and requires the two planted ones to fail naming the item.
3. `governance.oracle_independence` requires `target=mg_oracle_ne5` in the real oracle list and detects the planted
   never-built `mg_oracle_planted_ne5` (links mg_core, includes a product header).

## Shared code (disclosed)

- `tests/oracles/fileformat/smf.cpp`, `tuples.cpp` and `sha256.cpp` (MG-1037) are compiled into this target. They are
  independent oracle sources, not product code; MG-1037's contract and parity tests cover them. A defect there would
  hit every oracle that reuses them; MG-1037's byte fixtures are the shared anchor.
- `tests/oracles/metric_family/json.cpp` is the oracle family's own JSON reader (MG-843).
- One addition to the MG-1037 pairing (MG-1148): `oracle::Flag` carries the channel (`ch`) of an `unmatched_off` or
  `unclosed_note` flag, set by `pairNotes`. It is not printed by the MG-1037 modes, so their outputs are unchanged
  (`oracle.smf_contract`, `governance.r6_oracle_smf_parity`); NE5' needs it for the failure's channel field.

## Rules

| Rule | Algorithm |
|---|---|
| pairing | MG-1037 reporting pairing per track: velocity-0 note-on is a note-off; first in, first out per (channel, key) |
| canonical event | (role, channel, track, on, off, pitch, velocity) in raw source ticks at the SMF division; no rescale |
| track identity | first FF 03 text of the track; two note tracks with one name, or a note track with none: `track_id_ambiguous` |
| unpaired notes | a note closed only at end of track is no event and fails `unclosed_note`; an unmatched off fails `unmatched_off` |
| roles | from the song's role map; a note track missing from it keeps role `unmapped` and fails `unmapped_role` |
| windows | covered when a paired note's on tick lies in [start, end); otherwise `missing_window` |
| identity | `endpoint_hash = sha256("ne5-endpoint-v1\n" + binary_sha256 + "\n" + sources_sha256 + "\n")` |

## MG-5365 addition: folders in MG-1134's form (2026-12-30)

Added: `q10_role_result.cpp`, the check rule in `q10_classify.cpp`, the overlap rule and the window's track in `q10_rebuild.cpp`; test `ne5.role_results` with `q10_role/`.

Read for it: q10-rule-v2.md; the public spec texts of MG-1134, MG-1342, MG-362, MG-173, MG-375, MG-4717 and MG-1038; hand-written expected rows in three product tests
(`tests/core_standalone/fullsong_records_check.cpp`, `tests/qt/fs/fsc_records.cpp`, `tests/qt/fs/fsd_same_call.cpp`). Not read: the record writer (`src/orchestration/fullsong_records.cpp`).

**The author isn't a clean outsider for the overlap rule.** They had read the export's overlap code in `src/midi/smf.cpp` the same day for MG-5363, and had changed the whole-song compose for MG-5362. The rule here is
written from the text of MG-1038 FR-001 and its two examples, and the values in `q10_role/README.md` were worked out by hand from that text. Another reader works them out again before the feature passes
(tasks.md T013). No product output set an expected value.

MG-1038's text leaves open what happens to two notes one tick apart. The first version left the second note where it was. The independent reader (reads-5365.md, F1) found that the
export moves it, and MG-1038 says that its rule is what the export does today. So for this one point the rule follows the export's code; folder R-24 holds it.

| Rule | Algorithm |
|---|---|
| role-result answer | the first JSON object of the text that parses, when it has a `patch`; nesting at most 32; only `patch.add` |
| tool copy | the latest current receipt of the same window, song and arm that offers the identical note; never in arm P+ |
| check-built answer | bytes match the answer record, the request succeeded and has a hash, `from_check` >= 1, a current `window_check_draft` receipt of the window; never in arm P+ |
| overlap | per track, channel and pitch, in order of start: the earlier note ends one tick before the next start (at least one tick long); a next note that starts at or before that new end starts one tick after it |
