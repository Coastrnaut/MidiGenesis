# REV-02 fixes for C09

| link | reason | work_key | fields changed | note |
|---|---|---|---|---|
| 193 | C09-R1 | doi:10.1145/289.291 | limitations | audit: limitation |
| 194 | C09-R1 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | limitations | audit: limitation |
| 195 | C09-R1 | doi:10.1145/2517349.2522726 | entailment, limitations | audit: entailment, limitation |
| 197 | C09-R2 | url:jimgray.azurewebsites.net/papers/thetransactionconcept.pdf | locator, limitations | audit: locator, limitation |
| 198 | C09-R2 | doi:10.14778/2947618.2947619 | entailment, limitations | audit: entailment, limitation |
| 200 | C09-R2 | doi:10.1145/568513.568515 | entailment, limitations | audit: entailment, limitation |
| 201 | C09-R2 | doi:10.1145/3635636.3656195 | finding, entailment, directness, limitations | audit: finding, entailment, directness, limitation |
| 202 | C09-R2 | arxiv:2611.29225 | entailment, limitations | audit: entailment, limitation |
| 203 | C09-R3 | doi:10.14778/2947618.2947619 | limitations | audit: limitation |
| 204 | C09-R3 | doi:10.14778/3115404.3115417 | limitations | audit: limitation |
| 205 | C09-R3 | doi:10.1145/568513.568515 | finding, entailment, limitations | audit: finding, entailment, limitation |
| 206 | C09-R3 | doi:10.1145/3635636.3656195 | entailment, directness, limitations | audit: entailment, directness, limitation |
| 207 | C09-R4 | doi:10.3233/DS-210053 | entailment, limitations | audit: entailment, limitation |
| 209 | C09-R4 | url:usenix.org/legacy/event/atc11/tech/final_files/GuoEngler.pdf | entailment, limitations | audit: entailment, limitation |
| 212 | C09-R4 | doi:10.17615/fhkk-dv90 | entailment, limitations | audit: entailment, limitation |

## Not applied
- none

## Reason wording for the lead
- C09: None rest on inaccurate or non-supporting links. Weakest: C09-R2 music support. SHARP (201) restores only per-pattern code within an unpersisted session, without tempo or co-active pattern state, and MOODS (200) describes replay as a design whose base can be changed by Flush. Read so, the 'one persisted-replay design and two in-session demonstrations' wording holds, but SHARP should be indirect.
- C09-R3: C09-R3: both music links (205 MOODS, 206 SHARP) support only narrowly. MOODS's 'untouched' base can be changed by Flush, and SHARP has per-pattern buffer branches with no promotion. Music-domain direct support for R3 is effectively one design (MOODS); SHARP is indirect.
- C09: Headline: stored state is not reproducible computation [confirmed]: Every source supports addressability of stored states (Gray, Decibel, MOODS replay, IteraSong undo); none restores the computation, and SHARP explicitly lacks tempo, timing and co-active-pattern state.
- C09-R1: R1: distinguish tested process kill and simulated write failures from power-cut durability; storage literature justifies negative controls, not robustness of this implementation [confirmed]: Haerder and Gray are designs assuming stable storage; OptFS's 100/100 holds in a simulator that honours flushes, and without flushes 73/100 were inconsistent.
- C09-R2: R2: a stored score can be restored independently of re-executing the plan; do not assert recoverability of unavailable provider outputs [confirmed]: The sources support restoring stored or replayed state only; none covers external or provider outputs, and MOODS replay assumes deterministic commands.
- C09-R3: R3: isolation until promotion is weaker than conflict-free merge; provide conflict outcomes [confirmed]: Decibel and OrpheusDB resolve merge conflicts by precedence and leave policy unexplored; MOODS filtering silently drops conflicting commands; no source measures musical conflicts.
- C09-R4: R4: data-only transfer is not dependency or environment reproduction; MIDI/MusicXML do not carry history; specify what 'self-contained' excludes [partly confirmed]: CDE (code plus environment, author-run) and RO-Crate (external references allowed, container expiry) back the caution, and Ryan excludes ZIP. The MIDI/MusicXML history point is not tested by any of these sources.
