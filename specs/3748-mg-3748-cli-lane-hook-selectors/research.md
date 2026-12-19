# Research: MG-3748

## R1. Where lane codes map to track names
- Decision: use the dialect table (`dialectInfo(d).lane(code)->trackName`) with the dialect named in the sidecar's `dialect` field.
- Rationale: the sidecar's `lane` field is the MIDI track name; the dialect table is the single source of the code-to-name map.
- Alternatives: add a `code` field to sidecar rows (rejected: changes sidecar bytes and the MG-3677 contract).

## R2. How to find a pattern and its placement pass
- Decision: parse the sidecar row's `occurrence` key (`<pattern>#<n>@s<S>.l<L>.p<P>/r<R>...`): pattern = text before the first `#`; pass = (S, L, P, R) as numbers; derived notes keep their root's prefix.
- Rationale: the key is defined by MG-3595 `NoteTrace` and already in the sidecar; no new data.
- Alternatives: compile the chart again (rejected: needs the chart and dialect as extra inputs).

## R3. How to get bars
- Decision: require `--midi FILE.mid`, check its SHA-256 against `midi_sha256`, read note events (their ids equal the rows' `midi_id`) and the time map, bar = tickToBar(onset).bar + 1.
- Rationale: the sidecar carries no ticks; the export is what the writer listens to.
- Alternatives: add ticks to the sidecar (rejected as in R1).

## R4. Exit code for selector errors
- Decision: exit 2 (bad argument), as MG-3749 defines; core lock refusals stay 5.
