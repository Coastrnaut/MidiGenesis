# Research: MG-668 adherence instrument

No NEEDS CLARIFICATION remained after /speckit-clarify. Decisions:

1. **Where the report is built** - Decision: one builder in mg_core (`brief_adherence` unit) used by the studio
   handler and the MCP tool. Rationale: one implementation, identical output on both routes; mg_core already hosts the
   Round 5 brief-adherence route it extends. Alternatives: duplicate code in src/cli and src/mcp (drift risk, rejected).
2. **Key evidence** - Decision: verdict from `estimateKey(c, KeyEvidence::NotesOnly)`; `NotesAndFinalChord` printed as
   `shipped`. Rationale: clarify Q2; the shipped default boosts the last chord-map root and would make the check read
   the chord map. Alternatives: declared key (circular, rejected by the failure line).
3. **Tempo tolerance** - Decision: 0.5 BPM, the shipped promptAdherence rule. Rationale: MIDI stores tempo as whole
   microseconds per quarter; planted changes are >= 1 BPM. Alternatives: bitwise equality (fails MIDI round trips).
4. **Chord comparison** - Decision: plan compiled once (seed 1); each plan chord vs the score chord sounding at its start
   tick, root plus pitch-class set. Rationale: the chord map is what a planted chord change alters; a per-chord count is
   a natural margin. Alternatives: symbol text compare (spelling differences such as Am vs A:min, rejected).
5. **Brief formats** - Decision: accept the R6 sidecar `midigenesis.r6.brief_targets.v1` and `midigenesis.brief/1`.
   Rationale: experiments use the frozen sidecars; MCP callers already use brief/1.
6. **MCP surface** - Decision: extend `evaluate.adherence` with optional `plan`; no new tool. Rationale: plan scope and
   clarify Q4 as reconciled; role subsets keep their tool count.
7. **Song input** - Decision: `--score FILE` opens the song exactly like `--input FILE`. Rationale: R6-061 already has
   one song-opening path (MG-667 uses the same pattern for `--spec`).
