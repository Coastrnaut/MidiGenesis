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
| doi:10.1038/s42005-022-00995-z Nelias 2022 | link | Crossref + OpenAlex W4302362833; match | yes (248a479c...) | Abstract, pp. 3-5, Methods | direct (MIDI recordings manipulated; symbolic transcriptions) | merged (revision 3, scout-theory), pending re-review | Finding corrected: 37 expert raters analysed, OR 7.48; groove effects smaller; both-delayed version no different |
| doi:10.1038/s41598-019-55981-3 Datseris 2019 | contrary | Crossref + OpenAlex W2997488645; match | yes (21648f17...) | Abstract; Results pp. 4-5 | direct (MIDI piano files) | merged as contrary (revision 3, scout-theory), pending re-review | Empty entailment/limitations filled from text |
| doi:10.3389/fpsyg.2016.01487 Senn 2016 | contrary | Crossref + OpenAlex W2528520169; match | yes (905733c1..., both identical copies) | Abstract; Sec 3, Fig. 3; Sec 4 | indirect (audio bass/drum recordings; scout-theory said direct) | merged once as contrary (revision 3, scout-contra; merge_note names scout-theory and both cache files), pending re-review | 'equally high', not 'better': wording kept exact |

## Round-3 review (review-round3-C16.json) applied

- Nelias et al. 2022 limits added: quantized-original baseline on an optimised swing-ratio grid; the downbeat-delayed
  version also moves the rhythm-section offbeats (a relation between parts); same group as Datseris. `lead_fix` set.
- Datseris et al. 2019 contrary entry: swing OR 1.65 (CI 1.03-2.65), naturalness OR 0.98; one research line with
  Nelias. Senn et al. 2016: the humanization remark is labelled the curator's inference; scaling range stated.
- Oore et al. relabelled direct (lead decision 1, `lead_fix` "directness per C16 rule (round-3 review)").
- argument_note revised (no "pending"; Nelias needs the rhythm-section offbeats moved and moved groove much less).
- Round-3 counts for C16-R3: 4 counted (Gillick, Cancino-Chacón, Oore, Nelias), 4 direct. Contrary (accurate, not
  counted): Cancino-Chacón generalisation remark, Datseris 2019, Senn 2016.

## Red team RP-153 (redteam-C16.json) answered

- Verdict concede accepted: C16-R3 `revised_text` conceded (standard measurable parameters; velocity has no standard
  loudness mapping; performed or random microtiming rated no better than quantized); logged; status narrowed.
- Verified merges (contrary, `merged_from` "redteam-RP-153", revision 3, awaiting re-review):
  - Cancino-Chacón et al. 2018 Sec 4.1.3: Crossref match; docs/pdf/cancino2018.pdf sha256 9eae0baf...; read.
  - Pop Music Transformer Sec 4 finer grid: docs/pdf/2002.00212.pdf sha256 fc12c621...; read.
- Davies et al. 2013 and Frühauf et al. 2013: paywalled, not read; screening rows record them as not merged.
- Directness: Cancino-Chacón link relabelled indirect (review); Nelias kept direct with the outcome type stated.
- must_answer: X3 measures MIDI velocity numbers in 8-bar previews; no renderer or soundfont; perceived dynamics are
  not measured.
- Counts: C16-R3 4 counted, 3 direct (was 4 direct); contrary 3 + 2 merged pending re-review.

## Review round 4 (review-round4-C16.json, 2026-12-03)

- Oore et al. relabelled indirect for R3 (design rationale; review round 4 and lead decision 2026-12-03), superseding
  the round-3 'direct per C16 rule' relabel. Cancino-Chacon stays indirect (review); its finding is narrowed to the
  probabilistic models reviewed (Sec 3.1.2.1 re-read in cancino2018.txt). Directness notes added; counting fields kept.
  Counts: R3 4 counted, 2 direct (Gillick, Nelias).
- Verdict response 'Partly accepted' (control and perception conceded; encoding reason kept, narrowed); status stays
  narrowed.
- must_answer response and argument_note: X3 energy 'does not control' mean velocity (rho >= 0.8 in 0 of 6); energy is
  not a velocity parameter (deviations.md item 2: no strategy parameter named velocity); song.cpp at the pin applies
  velocity x (0.75 + 0.35 x energy) at song level after the engine runs, which X3's isolated 8-bar previews bypass;
  velocity is set per note or by PATCH VELOCITY in MGL (src/mgl/parser.cpp patch ops).
- source_url added to the Oore and Cancino-Chacon links and to both R3 merges; answer_type codes on every R3 item.

## Review round 7 (review-round7-C16.json, 2026-12-03)

- **T034.** The two R3 red-team contrary entries (Cancino-Chacon velocity proxy, Pop Music Transformer fine grid) now read 'reviewed (review rounds 4-5)'. Counts unchanged: R3 4/2.
