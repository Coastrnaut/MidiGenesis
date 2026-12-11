# Q9 rule and case files v3: change list (ruling §126, b169 C1, N1, N3)

Doc-only research text (b170), 2026-12-10 (EST), outcome-blind: no run output, cells file, rulings file or
MidiGenesis-out content was read (the ruling text below was given in the brief). Nothing was built, run, sent, spent
or committed, and no existing file was edited. v2 files (`q9-rule-v2.md`, `q9-cases-v2.md`) stay as they are. Source:
`agents-1210b/b169-v6.8-readiness.md` §4 (condition C1, nits N1-N4) and the research lead's ruling §126:
"R never changes after its hash. A collision that the 9d screen finds after the hash is resolved only by restricting
the tool, or else by leaving Q9-2 without a PASS, in which case the automatic fallback applies. Changing R, and
re-hashing it, is not allowed."

## Changes in `q9-rule-v3.md` (against `q9-rule-v2.md`)

| Id | Place | Old text (v2) | New text (v3) |
|---|---|---|---|
| C1 (ruling §126) | §9, after "Q9R accepts the bound in writing." | "A collision is resolved before H2 by changing R's synthetic construction or restricting the tool, recording the loss of treatment scope; never by suppressing a genuine injected reference, never by re-parameterising after the pilot, never by dropping GEN-only failures. A collision not resolved before H2 leaves Q9-2 without a PASS, so §12 applies." | "R never changes after its hash (§2). A collision that the screen finds is resolved only by restricting the tool before H2 (its declared domain is narrowed, the screen is rerun on the restricted domain and the loss of treatment scope is recorded), or else by leaving Q9-2 without a PASS, in which case the automatic fallback of §12 applies. Changing R, and re-hashing it, is not allowed; this includes moving a row of R that provenance test (c) of §2 flags at the screen: such a row stays in R and in the hashed list, and the flag is a collision resolved as above. A collision is never resolved by suppressing a genuine injected reference, by re-parameterising after the pilot or by dropping GEN-only failures. A collision not resolved before H2 leaves Q9-2 without a PASS, so §12 applies." |
| N1 | §5, periodic clause | "not periodic, where periodic means some p >= 1 with event i equal to event i+p (P and IOI_in) for every i in the run and the span q(s+p) - q(s) <= 16 grid steps (one 4/4 bar);" | "not periodic, where periodic means some p with 1 <= p <= L - 1 (L = the run's length in events, s its first event) such that event i equals event i+p for every i with both i and i+p in the run, comparing P for every such i and IOI_in for i > s only (IOI_in of the run's first event depends on an event outside the run and is not compared, as at offset 0 in §4), and the span q(s+p) - q(s) <= 16 grid steps (one 4/4 bar);" |
| N3 | §13.4 | "so the maximal near runs are [1..8], [9..16], ..., [57..64], each of length 8 with one mismatch, covering 64/64 >= 50%." | "so the maximal near runs are [1..8], [9..16], ..., [57..64] (8 runs) and [8..15], [16..23], ..., [56..63] (7 runs, each starting at offset 0 on a changed event), each of length 8 with one mismatch, covering 64/64 >= 50%." |
| - | title, header | "# Q9 rule v2: ..."; header names `q9-cases-v2.md` and "does not apply under v2 (§12)" | "# Q9 rule v3: ..."; one added sentence naming v3's source and this file; header names `q9-cases-v3.md` and "does not apply under v2 or v3 (§12)" |
| - | §2 (2 places), §10 (3 places) | `q9-cases-v2.md` | `q9-cases-v3.md` |

Everything else is byte-identical to v2 (checked by diff). The §2 provenance test (c) text is unchanged; the C1 text
in §9 says how a flag found at the screen is handled, so no rule moves a row out of R after the hash. **N1 reading**:
the v2 text did not bound p (p >= the run length makes the clause empty or reach outside the run) or say whether the
first event's IOI_in is compared. v3 bounds p to 1..L-1 and does not compare the first event's IOI_in, matching §5's
"evaluated on the song's events of the run" and the offset-0 rule of §4. This reading treats more runs as periodic than
the other (comparing it); both give the same verdict on every concrete case (see Recheck). **N3** in §13.4 is a
completeness fix only (the brief kept other rule text identical; the half list in §13.4 was the same defect b169 N3
named, so it is corrected with the case row; dropping this one line keeps every verdict).

## Changes in `q9-cases-v3.md` (against `q9-cases-v2.md`)

N3 requires a new case file: the v2 builder check says the only maximal runs of length >= 8 are "the ones the row
names and their one-event near extensions", and the 7 runs [8..15], ..., [56..63] of C21 are neither, so a C21 fixture
could not pass its builder check under v2's wording.

| Id | Place | Old text (v2) | New text (v3) |
|---|---|---|---|
| N3 | row Q9-C21, 9c cell | "0 (near runs [1..8], [9..16], ..., [57..64] of length 8 with one mismatch each cover 64/64; ruled outcome, rule §13.4)" | "0 (near runs [1..8], [9..16], ..., [57..64] and [8..15], [16..23], ..., [56..63], 15 runs of length 8 with one mismatch each, cover 64/64; no exact run >= 8; ruled outcome, rule §13.4)" |
| - | title, header | "v2"; "(section numbers below refer to it; ...)" against `q9-rule-v2.md`; "PASS (q9-rule-v2 §10)" | "v3"; an added sentence: v3 = v2 aligned to `q9-rule-v3.md`, C21 row lists all its length-8 near runs, no expected value changed; the b170 recheck noted; "PASS (q9-rule-v3 §10)" |

No expected value (9a, 9b, 9c, Q9 primary, Q9 fallback) changed in any row; totals stay primary 25/27, fallback 46/6.

## sha256 (LF bytes, 0 CR)

```
q9-rule-v3.md   473dfbe7a8e62ef252178e310012cee71a9fe051f857a3b504c3ad64f4c559e1
q9-cases-v3.md  c0aea65edc92352080a52e90148402dfce2847aa35ed958142d98dbe1cb3d1fe
```
The lock-block field is the sha256 of the git blob at the H1 commit; these equal it if the files are committed
unchanged.

## Design v6.8 pre-lock hash

The design file was not edited. Recomputed over `b105/part-1-design-v6.8.md` bytes [0, "## Appendix Z (not hashed)"):
129,251 bytes, 0 CR, sha256 **e90605ec1874ba5e8b2b344a91c6a41b5c778d69f9ac13c7c8009cefe8448830**, equal to the stated
pre-lock H1 hash. The rule-file hashes are lock-block fields filled at H1, so new rule bytes do not change e90605ec.

**Path dependency (decision for the lead, not made here)**: the hashed design text names the v2 file names in §6
(L108), §8 (L148-150), §23 (L678), §23a (L814-815), §24 (L878-879) and §25 Endpoint (L891), and the lock fields hold
the blob sha256 of "each §6 file". So v3 takes effect at H1 only in one of two ways: (a) a design revision naming
`q9-rule-v3.md` and `q9-cases-v3.md` in those lines, which gives a new pre-lock hash (e90605ec no longer holds), or
(b) the v3 bytes committed at the v2 paths before H1 (an edit of the v2 files; their headers would then say v3 under a
v2 name, and the v3 headers' cross-references to `q9-cases-v3.md` would need the v2 name). e90605ec is unaffected only
under (b). The §25 Endpoint checks b164-C2 ("§9 runs the screen on the final binary before H2") and b164-C3 (C21 9c = 0)
hold for the v3 text.

## Note for the H1 commit (b169 N4, design not edited)

§25 Guards b145-A2 (L890) says "diff of the last pre-lock draft commit vs the H1 blob above Appendix Z = the lock-block
⟨LOCK⟩ values only", while §23a (L738-739) says "The only difference between the last pre-lock commit and the H1 blob
above Appendix Z is the values filled into the lock-block fields below." L890 lies inside the hashed bytes, so the H1
commit cannot reword it (it may change only lock-block values). The H1 record should read L890's "draft commit" as
§23a's "last pre-lock commit" and "the lock-block ⟨LOCK⟩ values" as "the values filled into the lock-block fields";
the check is the same. Any rewording waits for a later design revision.

b169 N2 (periodic runs brought back past the filter by one near-extension event) is a calibration and R-construction
note, not a rule change; it is unchanged here.

## Recheck (b170, independent 9c engine)

`python -I`, stdlib only, written from q9-rule-v3 §3-§6 without the writer's or b169's scripts: integer quantisation,
onset-group events, maximal exact and near runs per diagonal (offset-0 rule, at most one mismatch in any 12-event
window, maximal both ways), the §5 filter as v3 states it, k_e 16, k_n 24, length-8 coverage union, short-track and
drum rules. Own fixtures: RA (64 events, IOIs 1-4, >= 7 pitch classes, every 8-window filtered in, RA 30-33 = RA 9-12
and no other 4-event repeat, no 8-run with its retrograde), RC (24 chords of 3-4 notes), RD and whole pattern R tracks.

- **Q9-C21**: 9c = 0 (PASS). Maximal near runs of length >= 8: exactly the 15 runs [1..8], [8..15], [9..16], ...,
  [56..63], [57..64]; no exact run >= 8; near max 8; coverage 64/64.
- **43 song cases with concrete fixtures** (C01-C11, C13-C27, C29-C35, C43-C52): **43/43 PASS** on each of 40
  independent fixture seeds (1720/1720), under both readings of the periodic clause (first IOI_in not compared, as v3;
  and compared). Stated values also hold on every seed: C14 exact 64, C15 exact 20, C16 near 64 with no exact run,
  C26 coverage 49, C27 50, C29 exact 15 / near <= 17 / coverage <= 17, C35 runs [1..14], [10..24], [15..25] coverage 25,
  C44 coverage 12, C48 exact 15 / near 17 / coverage 17, C50 near 23 / coverage 23, C51 near 24, C52 coverage 128.
- One fixture condition is required for C52 (by analysis; my 40 seeds pass with or without it): the IOIs of RA 2-8
  plus the repetition gap must sum to more than 16 grid steps, else the 9-event runs that cross a repetition boundary
  are periodic at p = 8 and C52's coverage drops to 0. This is a builder-check item, not a rule change; v2's p >= 1
  includes p = 8, so v2 had the same exposure.
- Not concrete here (unchanged by v3): 9a/9b rows C12, C28, C36-C42 and list rows L01-L14.
