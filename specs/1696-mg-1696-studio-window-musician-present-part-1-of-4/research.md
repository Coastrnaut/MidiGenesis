# Research: MG-1696 AC-1

## R1. Source of the facts
- Decision: gen::ComposeReport::fallbacks (track, section, EngineFallback{requested, used}) from composeSong.
- Rationale: it is the record the CLI already prints (`fallback:` lines, MG-636); the studio then says the same facts.
- Alternatives: parsing ComposeReport::notes text (fragile); adding metadata to the song (changes saved files, FR-005).

## R2. Where the person reads it
- Decision: the window's notice list (one notice per line) plus a status-line count; ProofEPanel's result text.
- Rationale: notices are non-modal (MG notifications rule: routine work is not modal) and stay readable after the status
  line changes.
- Alternatives: a dialog (modal, interrupts playback; rejected).

## R3. Test fixture
- Decision: progressive_trance, sections intro 2 bars and verse 8, Lead override af_rondo, seed 3.
- Rationale: the same request already proves a fallback in the intro in `engine_robustness_check` case 8.
