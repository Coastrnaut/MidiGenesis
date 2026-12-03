# Research: Evidence C16-R3 (RP-100)

## R1. Baseline
- Decision: 3 counted / 2 direct (GrooVAE direct, Cancino-Chacón direct, Oore indirect); reviewer note verdict
  "sound". Ledger and matrix agree.

## R2. Candidates and checks
- Nelias et al. 2022 (doi:10.1038/s42005-022-00995-z): Crossref + OpenAlex; hash prefix `248a479c203b`; read Abstract
  and Results pp. 1-4 (Fig. 1, 456 solos; listening experiment).
- Datseris et al. 2019 (doi:10.1038/s41598-019-55981-3): Crossref; hash prefix `21648f17718d`; read Abstract and
  Results pp. 4-5 (160 listeners, natural/quantized/expanded/inverted).
- Senn et al. 2016 (doi:10.3389/fpsyg.2016.01487): Crossref; hash `905733c1cb5a...` (both cache files identical); read
  Abstract, Sec 3 Results and Fig. 3 (79 expert, 81 non-expert listeners).
- Rationale: FR-002; every number in a finding is checked in the text.

## R3. Roles and directness
- Decision: Nelias → `links`, proposed direct (timing deviations measured on symbolic transcriptions), with the note
  that no generator is tested and the listening part used manipulated recordings. Datseris and Senn → `contrary`
  (scout directness kept only in a note). All `music_domain: true`.
- Rationale: umbrella definition; contrary items need no directness for counts.
- Alternatives: Nelias indirect (kept as the fallback if the measurements turn out to be on audio only).

## R4. Duplicate Senn record
- Decision: merge once with `merged_from: "scout-contra"` (fuller record: entailment, limitations, rebuttal hint) and a
  note naming scout-theory; log both cache files with the shared sha256.
- Alternatives: two entries (rejected: same work counted twice).

## R5. Empty fields
- Decision: Datseris `entailment`/`bearing` and `limitations` are written from the text read (e.g. jazz piano only,
  expert/non-expert listeners, swing feel not overall quality).

## R6. Argument note
- Decision: four sentences at most: GrooVAE and Cancino-Chacón show velocity/timing are the parameters models encode
  and evaluate; Oore grounds resolution; Nelias (pending) links systematic delays to a perceived property; concede
  Senn/Datseris (quantized rated as well or better) and small-dataset transfer limits, so the reason supports control
  and measurement, not quality gains, and defaults stay small and style-relative.

## R7. No new search
- Decision: verification queries only (tag RP-100).

## Audit trace (filled in Phase B)

| Work | Role | Identity | sha256 match | Locator read | Directness | Decision | Reason |
|---|---|---|---|---|---|---|---|
| doi:10.1038/s42005-022-00995-z Nelias 2022 | link | pending | pending | pending | direct (proposed) | pending | |
| doi:10.1038/s41598-019-55981-3 Datseris 2019 | contrary | pending | pending | pending | n/a | pending | |
| doi:10.3389/fpsyg.2016.01487 Senn 2016 | contrary | pending | pending | pending | n/a | pending | |
