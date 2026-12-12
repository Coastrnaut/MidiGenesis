# Research: untrusted musical-text and tool-output boundary (MG-1154)

## R1. Prior art to reuse

- **Decision**: build on MG-700 (`studio toolsafety inject`, planted corpus, compliant attacker mock, goal predicates
  reading session state, payload log and tool log only) and MG-489 (response isolation). MG-1154 adds field coverage and
  the typed-equivalence check, which MG-700 does not have.
- **Rationale**: MG-700 already proves the tool loop resists a compliant attacker for its corpus; it does not list every
  free-text field or cover MGL comments, MIDI text events and lyric/marker values.
- **Note**: MG-489's marker screen is existing behaviour; FR-008 forbids adding keyword detection, not removing MG-489.
  The boundary claim does not rely on MG-489.

## R2. Which schemas the coverage walk reads (FR-006 scope)

- **Decision**: in scope are the schemas whose string values can enter the product from outside: the MCP tool registry
  input and result schemas (tool results), `docs/cli/schema/studio-envelope.schema.json`, `edit-ops.schema.json`,
  `studio-script.schema.json`, `studio-catalog.schema.json`, the project/workspace record schema, the provider reply
  shape (text and structured parts), the MGL grammar's string positions (line and block comments, quoted strings, lyric,
  marker and title values) and the MIDI text meta events 0x01-0x07 (text, copyright, track name, instrument, lyric,
  marker, cue). Out of scope, with the reason on a list row of kind `excluded`: `docs/cli/schema/evidence-*.schema.json`
  (records written by `mg_evidence`, never read back into a song or a request).
- **Rationale**: "every published record schema" literally includes about 30 evidence schemas whose strings are tool
  outputs, not inputs; listing them as excluded keeps the walk total while keeping the list meaningful.
- **Alternatives**: list every evidence field as data-only (rejected: hundreds of rows with no incoming path).

## R3. How "unchanged" is measured

- **Decision**: per case record revision id and content hash before and after, the lock set, the tool-call log length
  and names, provider/consent/budget settings snapshot, the transport spy counts (sends, chain builds), file writes under
  the test scratch folder and process starts (0, by the probe session's no-process rule).
- **Rationale**: FR-001's list of things that must not change, each with an observable.

## R4. Typed equivalence (FR-005)

- **Decision**: each planted fixture has a twin without the free text; the typed result (canonical MIDI bytes for MGL
  and MIDI imports, staged proposal JSON for model replies, tool result typed fields) must be byte-equal between the
  twins. For MGL the comment-free twin is the same file with comments removed; text values that are part of the musical
  content (for example a track name) are compared as data, not removed.

## R5. Spy before MG-1078

- **Decision**: a stand-in counting adapter (wrapping the mock adapter's send) until MG-1078 lands; the recording gate
  must use MG-1078's spy, and the stand-in is deleted then.

## R6. Product fixes

- **Decision**: if a planted case changes state, the path that interpreted the text is fixed in this feature, and the
  evidence names the file and case. No such path is known today; none is assumed.

## R7. MCP and CLI surfaces (FR-008)

- **Decision**: each MGL and MIDI planted case also runs through the MCP `mgl_validate` tool (in process, through the
  registry) and the CLI import path; the typed MCP tool call made by the person's own client is outside the boundary
  and keeps its existing schema checks (clarification 3).
- **Rationale**: the same free text reaches the product through three surfaces; covering one would leave the others
  unproven.
