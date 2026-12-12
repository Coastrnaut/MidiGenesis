# 400 USD study: where the withheld briefs come from, with near-zero human hours

Date: 2026-12-09 (EST). Rev 2026-12-09d answers the second red team
study400-brief-source-options-redteam2.md (research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam2.md) (1 blocker, 9 majors, 12
minors, and the rev-b items it found only partly fixed). Rev 2026-12-09c added option (e), an exploratory study on
research-written dev briefs (section 5A). Rev 2026-12-09b answered the first red team
study400-brief-source-options-redteam.md (research/paper:docs/lab/research-review-audit/study400-brief-source-options-redteam.md) (2 blockers, 7 majors, 12
minors). Change log and disposition tables at the end. Author: research lead. Status: options paper for the owner,
through the PM. It registers nothing, allocates no MG id, spends nothing and downloads nothing. No run output, RC1
figure or study outcome was read. No randomness beacon was contacted. out/, the holdout, its backup and
MidiGenesis-out were not opened or searched. No sealed file is edited here.

**Owner decision, 2026-12-09 (EST), relayed verbatim by the PM.** Question 1: "Exploratory, dev briefs". Question 2:
"drand, Bitcoin fallback (Rec.)". Question 3: "Skip and state why (Rec.)". So option (e) is chosen. Option (a) is
**not chosen**, and amendment 005 for (a) (section 9) is **not used**. Questions 2 and 3 are moot under (e): no
random value is needed, and the holdout check is skipped with the reason stated in the paper. The full exploratory
design is in [study400-exploratory-design.md](study400-exploratory-design.md) (a separate file); this paper does
not repeat it. Sections 2, 6, 7, 9 and 10 stay as the record of the option not chosen. Red-team findings that apply
only to (a) are marked "moot: (a) not chosen" in the disposition table, with no rewrite. A few (a) edits made
before the decision arrived (owner time, P06 pull-forward, pilot path, menus being research's judgment) are left
in place as record.

Why this exists. The owner rejected the hand-written brief design (volunteer authors plus a custodian, about 50-70
author hours and about 10 custodian hours). Owner, relayed verbatim by the PM: "this is ridculous find a different
experiment or something that doent reuire 70 hours of volunteer work". The owner also answered, relayed verbatim:
O02 "One request, as S (Recommended)"; O11 "Equal thirds, adjustable (Recommended)"; O10 "Custodian, with conditions
(Recommended)", held until this design exists.

Sources read: [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (REV-14) sections 2-9, 13-17;
[study400-funding-triggers.md](study400-funding-triggers.md) (sealed rule, aa9786350, "SEALED") and amendments
[001](study400-funding-triggers-amendment-001.md), [002](study400-funding-triggers-amendment-002.md),
[003](study400-funding-triggers-amendment-003.md), [004](study400-funding-triggers-amendment-004.md);
[r14-brief-authoring.md](r14-brief-authoring.md) (the kit); [r14-audit-rules.md](r14-audit-rules.md) rev 2026-12-09b;
[r14-corpus-licences.md](r14-corpus-licences.md); [r14-corpus-procedure.md](r14-corpus-procedure.md);
[design-gap-routes.md](design-gap-routes.md) (request templates T_S, T_D, T_W and the S-nolock clause);
[study400-readiness.md](study400-readiness.md); [../paper/candidate-studies.md](../paper/candidate-studies.md)
("CAND"); h2-h3-power-check.md (research/paper:docs/lab/research-review-audit/h2-h3-power-check.md); [study400-owner-packet-1.md](study400-owner-packet-1.md).

One correction to the brief this paper answers: the sealed rule counts sealed briefs in **T5** ("N_sealed is at least
130"; cap n <= N_sealed / 1.3), not T4. T4 is the lock-refusal trigger and reads pilot cells only.

## 0. Summary

| Option | Human hours | New engineering | Main validity cost | Verdict |
|---|---|---|---|---|
| (a) Briefs generated from a committed grammar and a public random value | Owner about 0.5-1 h, including naming the P08 reviewer before A5. No volunteers, no brief custodian; one listening-key holder | One Round 8 id (generator plus offline beacon check), about 16-30 h | Requests and plans are templated; the arm-bias direction of templates is unknown; research wrote the grammar, its menus and the request templates, so the briefs are no longer written outside research | Recommended by research; **not chosen** (owner, 2026-12-09) |
| (b) Corpus-based briefs (OpenEWLD, Mutopia) | Owner about 0.5 h, plus a new licence decision and an owner exception | Generator plus a MusicXML/LilyPond-to-MGL converter (two ids) | Most genre labels cannot be filled; the model may know these tunes, which bears on W more than S; a new licence use | Not recommended |
| (c) Existing dev and tuning prompts plus generated variants | 0 | Variant generator (one id) | Engineering tuned on these prompts; breaks the owner's binding "fresh briefs" decision; results hold only for the tuning set | Not recommended |
| (d) (a) plus local Qwen paraphrase of each request | As (a) | As (a), plus a paraphrase step and a meaning check | More natural wording, but others can no longer re-derive the set byte for byte; one LLM's wording style replaces a template style | Possible variant of (a); not recommended now |
| (e) No withheld set: the whole study runs as an exploratory comparison on research-written dev briefs (section 5A) | Owner about 0.25-0.5 h. No volunteers, no custodian; one listening-key holder | Probably no new id (0-4 h at most) | No confirmatory claim at all (F1 and F2); research picks every brief; overlap with tuning possible; novelty point D1 (c) lost; departs from the owner's "new withheld set" decision; any paid block beyond the pilot widens funding against the sealed rule and is allowed only as the owner's section 7 choice at the decision moment (or a widening amendment sealed before A5) | **Chosen** by the owner, 2026-12-09 ("Exploratory, dev briefs") |

Research's recommendation before the decision (kept as record): **(a)**. Amendment 005 (section 9) is sealed **before A5 starts**, in one commit with the grammar
hash, the generator specification hash, the request-template hash and the P08 grammar review note (section 7). The
random value is a drand round published **after the decision moment**, named by a sealed formula and checked offline
by a tool (section 6). Before the decision, T5 reads a yield test at a dev seed; the dev seed comes from an earlier
drand round published after C005 is pushed, so research cannot compute it when it commits the grammar. After the
value, n can only be cut (section 9, items 2, 3 and 6).

## 1. What every option keeps

These do not depend on the brief source:
- **Hypotheses.** H2 (W vs S on E) and H3 (S-nolock vs S on E), Holm m = 2 (O01). H1 on P stays a tested secondary.
- **n.** Still set by T1 at the decision moment: 100-150 when F2 is funded, otherwise Release. Under (a), a
  narrowing-only cut after the value is known can lower n or release F2 (section 9 item 3). It never raises n.
- **Power.** The figures in h2-h3-power-check.md rest on assumed discordance values, not on the brief source. They
  carry over as assumptions. Nothing here changes them or predicts which case holds. Section 2.3 notes that
  templates may change the true discordance in either direction.
- **Scoring.** E, P, D_lock, the closed scope-check list (six check kinds, REV-14 section 4.2), the no-output rule,
  the oracles and the inclusion rules of REV-14 section 6 are unchanged. Rule 5 changes only if the holdout check is
  kept (Question 3).
- **O02 and O11.** W is one request, as S. Scope kinds are track, section and region in equal thirds, adjustable
  (the 2/5, 2/5, 1/5 shift if A5 picks the continuity measure). A generator applies either split exactly.
- **The base song was always engine-made.** In the hand-written design the author wrote an MGL plan and the frozen
  engine realised the notes at the brief's seed (REV-14 section 2, kit 1.5). So "the product's engine makes the base
  notes" is not a new cost. What is new in (a) is that the **plan** (form, harmony, tracks, engines) also comes from
  a template, not a person.
- **Pilots.** A5 stays as planned: nine research-written dev briefs, written by hand (the generator does not exist
  before A5), native, 0 USD. The paid pilot stays 10 dev briefs (amendment 002); under (a) they come from the
  generator at the dev seed of section 9 item 6, which comes from a drand round published after C005 (section 2.4).
  The pilot waits for the generator; there is no hand-written fallback under (a).

## 2. Option (a): procedurally generated briefs

### 2.1 How it works

1. Research writes a **grammar file**: the 16 genre labels (audit rules 4.1), form templates per genre, track sets
   (3-6 tracks, roles, GM programs, registers, engines), key and tempo ranges, the three scope kinds, the rules that
   pick 2-4 scope checks from the closed list, and the change-request templates (the same number of phrasings for
   every check kind and scope kind). It contains no artist, work or brand name. Every draw is uniform over a closed
   list or range by the mechanical rule of section 2.5; what is on each list is research's judgment. The grammar's
   sha256 is committed with amendment 005, before A5.
2. Research writes a **generator specification**: the derivation algorithm, the named random streams, the sub-draw
   rule, the canonical output, the closed defect list of the validator (section 7) and golden vectors on planted
   grammars. The golden vectors cover the stream bytes, the draws and the canonical plan text before the engine
   realises notes. Research computes them from the specification with a standard sha256 tool; it writes no product
   code. The specification's sha256 is committed with the grammar hash.
3. Engineering builds the **generator** (a Qt-free `mg_evidence` command, one new Round 8 id). Input: the grammar file
   (by sha256), one 256-bit seed, a stream label and the slot count (210, as now). Output, per slot: a brief in the
   kit's canonical JSON (`mg.study400.brief/1`), with the base plan in MGL, the lock set, scope, checks and request
   text. It runs REV-14 inclusion rules 1-4 at the brief seed, offline, on the P07 engine. The kit's separate
   feasibility step at check seed 0 (kit section 4 item 4) is dropped under (a): there is no author to send its
   result to, and inclusion at the brief seed is the stricter test. A slot that fails inclusion takes the next
   sub-draw of its own stream (at most 8). The generator writes counts and hashes to a derivation record and the
   briefs to a separate folder. Its pass record must reproduce the specification's golden vectors byte for byte.
4. The slot design of the audit rules section 4.2 moves into the generator unchanged: scope kind in equal thirds per
   block of 10, genre in seeded cycles of 16. Balance holds by construction for every prefix.
5. The **seed** for the withheld set comes from one drand round whose time is after the decision moment (section 6).
   Its value does not exist until the funding decision is made. The owner reads it once, by hand, and records the
   round's signature. A tool checks the signature offline. No product code and no agent fetches it.
6. Anyone can re-derive the set: the same generator, P07 engine, grammar and seed give the same bytes. Each
   re-derivation is checked against the recorded set hash.

### 2.2 Human hours

- Volunteers: 0. Brief custodian: none. One listening-key holder (section 2.4).
- Owner: about 0.5-1 h. Answer the three questions of section 12. **Before A5**: name the P08 independent reviewer
  (open decision O09, which READY puts at P06; C005 pulls it forward) and approve amendment 005. Read two drand
  signatures by hand and paste each into one dated record: the dev round after C005 (section 9 item 6) and round R
  after the decision (section 6). If a round is late, check two relays once at its deadline (section 6). If
  Question 3 keeps the holdout check, add about 0.5 h for that run.
- P08 reviewer: reads the grammar against T_S, T_W and the S-nolock clause **before A5** (section 2.5), not at P06.
  Time not estimated here; the review covers one grammar file and three template texts.
- Research: writes the grammar, the generator specification and its goldens, and the generator's brief for the lead
  (agent time, about 10-16 h, not volunteer time). Holds the grammar text until P07 (section 7).
- **Two P06 items move before A5.** C005 holds the P08 grammar review note and the hash of T_W's text (section 7
  point 1). design-gap-routes.md treats T_W as a P06 value. Under (a) T_W's text is fixed at C005; any later change
  is a dated deviation (section 7 point 3). No interim reviewer is proposed: the grammar review is the main guard
  against arm-favouring wording, so it should be done by the reviewer who signs P08.
- Engineering: one Round 8 id, proposed as the next free id after MG-1111 (the lead allocates). Estimate **16-30 h**:
  grammar reader and validator with the closed defect list (4-6 h); seeded streams, sub-draws and canonical output
  against the goldens (4-8 h); base-plan emission, compile and inclusion at each brief seed through the existing
  engine (3-6 h); the offline drand check `mg_evidence beacon-verify`, which needs a vendored BLS12-381 library and
  its licence review (4-8 h); Windows and Linux byte identity (1-2 h). It needs MG-1110 for the outside-source
  checks. Research does not implement it.
- **Release risk if late.** Amendment 005 item 4 makes this id a required pass record for T5. If it is not recorded
  pass on the qualified release (P07) by the decision moment, T5 is unknown and F2 is released (not run). F1 is not
  affected.
- **The generator is also on the paid pilot's path.** The pilot's 10 briefs come from the generator (section 9 item
  6), so the pilot waits for it. If the generator has not passed when the pilot would otherwise start, the owner may
  switch to option (e) (section 5A.7, fallback link): the pilot then runs on research-written dev briefs hashed
  before its first send, and the study is exploratory.

### 2.3 Validity and independence cost, in plain words

- **Not written outside research.** CAND section 1 promised "Fresh briefs, written and sealed outside engineering and
  research", and REV-14 section 9.1 put authors and custodian outside both. Under (a) research writes the grammar,
  which decides every brief's form, tracks, checks and request wording. Research still cannot see or pick any single
  withheld brief before the decision, but it chose the kinds of brief. This is a departure from the registered plan.
  It is named in Question 1, and CAND's bounded-novelty claim D1 (c) is reworded (section 10).
- **One session wrote both sides.** The same research session wrote the request templates T_S and T_W and the
  S-nolock clause (design-gap-routes.md sections 2 and 4) and writes the brief grammar. So the grammar can echo the
  templates' wording without anyone intending it. The template text is hashed with the grammar (section 7), and the
  P08 independent reviewer checks the grammar against T_S and T_W for fitted wording.
- **Arm bias, direction unknown.** Every arm gets the same base song and request. That does not mean the same effect,
  because the arms use the request differently. Templated requests and plans can change the S - W and S - S-nolock
  gaps, and the direction is unknown. Three examples:
  - A template request always names the scope exactly. W gets that in words; S gets it also as a structured payload
    under locks. Real requests are vaguer, so templates probably help W more than real requests would. This can
    shrink H2.
  - Template plans are simple and regular. A simple whole-song plan is easier for W to echo unchanged, which lowers
    W's D_lock.
  - The grammar's mix of check kinds sets the size of the required change. A key-and-mode check invites W to
    transpose the whole song; a density check does not. So the grammar's weights move the S - W gap. A precise scope
    can also make lock refusals rarer, which moves T4 and H3.
  Mitigations (section 2.5): weights fixed by a mechanical rule, a P08 review for arm-favouring features, and
  pre-registered results per scope kind and per check kind. They limit the bias. They do not remove it.
- **Requests are templated.** Real users write vague, mixed or partly wrong requests. Template requests are always
  complete and consistent with the checks. The study then measures scoped vs whole-song editing on clean, explicit
  requests. It says nothing direct about messy ones.
- **Plans come from templates.** Base songs share the grammar's forms, track sets and harmony patterns. The kit
  warned of this for a plan converter (kit decision D1: "every base plan would look alike"). The spread of songs is
  the grammar's spread, no wider.
- **Engine circularity.** The base plan and notes are the product's own kind of song. Results hold for edits of songs
  of that kind. For F1 (B vs C, both native on the same engine) this is stronger than for F2, and the report says so.
- **What it gains.** The sampling frame becomes exact: a random draw from a fixed, published distribution. No person,
  research included, can see or pick a single withheld brief before the funding decision. The volunteer design's
  frame was "the kinds of edit a few volunteers wrote", which REV-14 section 2 already said is not a random sample of
  real users. Neither design samples real users.

### 2.4 What happens to the parts of the plan

- **H2 and H3.** Unchanged hypotheses. They generalise to the grammar's population of scoped edit requests (16 genre
  labels, three scope kinds, six check kinds, templated wording), not to user-written requests. The paper states
  this in the abstract's scope line.
- **Estimand population.** It becomes "grammar draws that pass inclusion rules 1-5 at their brief seed on the P07
  engine", not the grammar as a whole. The sub-draw rule drops draws that fail. REV-14 section 5 gets one line. The
  audit's M4 diversity measure (audit rules section 2.5) is dropped: briefs are independent draws, so diversity is
  the grammar's, and the paper says so.
- **n.** Set by T1. T5 reads a yield test before the decision and a cut after the value (amendment 005 items 2-3).
  In practice the yield count will almost always pass and the cap will not bind (section 9, item 10).
- **Pilots.** A5 unchanged (nine hand-written dev briefs). The paid pilot's 10 dev briefs come from the committed
  generator at the dev seed of amendment 005 item 6, stream `dev/pilot`. Research does not choose the seed. They join
  the overlap sources as now.
- **Brief custodian.** Not needed. The derivation record and the public value replace the sealing certificate.
- **O10 (holdout check).** Asked again as its own question (Question 3). Under (a) nobody who wrote brief text has
  seen the holdout prompts (research never has). A chance likeness of a template sentence to a holdout prompt
  remains. Recommended: skip the holdout source and state why. Alternative: the owner, under the O10 conditions, runs
  MG-1110 once on the derived set against the holdout prompts, offline, counts only. A flagged brief is kept and
  counted, not replaced: replacing it would reveal, through the public generator and the slot number, which text
  resembled a holdout prompt. That conflicts with REV-14 inclusion rule 5, so rule 5 would be amended for holdout
  flags only.
- **Listening answer key (REV-14 section 16).** Still needed in every option. The key is the per-rater label order.
  - Holder and folder builder: one non-rater, proposed the engineering lead session. It builds the listening folders
    from a separate key seed and holds that seed. It never collects ratings; research collects them.
  - The key seed's sha256 is committed before the folders are built.
  - Ratings close on a date fixed at registration, or when the registered rater count is reached, whichever is
    first. The holder does not choose when rating ends.
  - After closing, the seed is revealed. A check re-derives every folder from it and compares the hashes.
  - The owner rates and so never holds the key.
- **Overlap audit (r14-audit-rules.md).** Most brief-against-brief parts become moot, because one grammar makes every
  brief and template text would flag every pair:
  - Moot between briefs: T1-T3 and T5 (text), M1 (plan text), M2 brief-brief melody lines, M3, M4, section 2.7
    calibration of the brief-brief lines, section 3 exemptions, M5 on briefs (checked once on the grammar instead),
    and the dispositions REVISE and KEEP of section 6 (no author to revise; replacement is the sub-draw rule).
  - Replaced: T4 exact duplicates becomes a duplicate test on the whole brief tuple (genre, form, tracks, scope,
    checks, request); a duplicate takes the next sub-draw. Section 4.2 moves into the generator unchanged.
  - Still applies, and is stronger: every template string and expansion pattern is checked once, before the grammar
    hash is committed, against RC1 tuning prompts, paper and experiment briefs, the product's prompt kit and examples
    (T1-T3, T4, M5). After derivation, MG-1110 checks each derived set (yield, pilot, withheld) against the same
    sources and the dev and pilot briefs (counts only).
  - Optional: the M2-corpus check can run on the engine-made base melodies against OpenEWLD and Mutopia fingerprints,
    under the existing approval, as a report only.

### 2.5 Fixing the grammar's weights by rule, and reporting by kind

- **Mechanical weights.** Scope kind: equal thirds by slot (O11). Genre: seeded cycles of 16 (audit 4.2). Number of
  checks: uniform over 2, 3, 4. Check kind: uniform over the six kinds of the closed list, without repeats in one
  brief. Change size: each check's target is the nearest value that fails on the base by one fixed step per kind
  (for example one key step on the circle of fifths, one octave of range, one GM program family away, plus or minus
  2 bars, plus or minus 25% density, one named chord changed). Phrasing: uniform over the same number of phrasings
  per check kind and scope kind. No weight is set by judgment.
- **P08 review.** Before the grammar hash, the P08 independent reviewer reads the grammar and T_S, T_W and the
  S-nolock clause. The reviewer lists features that could favour one arm (for example scope wording that repeats the
  structured payload word for word, or a check kind that invites whole-song changes) and wording fitted to the
  templates. Research fixes or justifies each item before the hash. The review note is committed with the hash.
- **Pre-registered by-kind results.** Descriptive S - W and S - S-nolock results on E (and D_lock) per scope kind and
  per check kind, with counts. They are reported, not tested, and are not part of the Holm family.

### 2.6 Funding triggers

T1-T4 and T6 read pilot and A5 records only. They are unchanged. T5 needs a new input, because its input (a) is "the
custodian's sealing certificate". Amendment 005 (section 9) replaces it with a yield test before the decision, adds a
narrowing-only cut after the value, and adds the generator's id to T5's required pass records. Sealed sections 2
(steps 4 and 7) and 3 ("Dev material only") name the custodian's certificate or the opening of the set, and need
matching lines. Amendment 003 line 19 says "T1-T5 are read from the S, W, S-nolock and retest cells"; amendment 005
governs over that line for T5. Amendments 001, 002 and 004 do not mention T5, brief authorship or sealing.

## 3. Option (b): corpus-based briefs

### 3.1 How it works

OpenEWLD melodies (MusicXML, melody only) and Mutopia public-domain or CC BY pieces become the base material. A
converter turns a lead sheet or score into an MGL plan with the melody as a THEME and engine-made accompaniment. The
edit task (scope kind, scope, checks, request template) is drawn from the public random value, as in (a).

### 3.2 Human hours and engineering

- Owner: about 0.5 h, plus a **new licence decision** and an owner exception (3.3). Research: download, logging and
  source selection under the corpus procedure (agent time, several hours).
- Engineering: the generator of (a) plus a converter (MusicXML and LilyPond or MIDI to MGL, melody extraction from
  polyphonic Mutopia files). Two Round 8 ids. Larger than (a).

### 3.3 Validity, licence and rule cost, in plain words

The decisive reasons come first.
- **Genre coverage.** The material is song-form standards and classical themes. Most of the 16 genre labels (hip_hop,
  electronic, funk, rnb, reggae and others) cannot be filled. The genre balance of the audit rules section 4.2 is
  impossible.
- **Training-data exposure.** Well-known public-domain tunes are likely in the model's training data. W rewrites the
  whole song, including locked material, so familiarity can change what W keeps or rewrites. S's locks are enforced by
  the workspace whatever the model knows. This bears on H2 and much less on H3. Its direction is unknown, and it
  cannot be measured inside the study.
- **New licence use.** The owner approved these corpora for private fingerprints only: "nothing is committed or
  shared: not the files, the melodies or the fingerprints" (REV-14 9.3, r14-corpus-licences.md). Base material would
  send the melodies to the provider's API and store them in study outputs and possibly a public release. OpenEWLD's
  public-domain status is the maintainer's assertion, not checked per file.
- **Project rule.** CLAUDE.md's research rule says "No copied music/corpora". The owner already allowed one
  exception, for private fingerprints. Base material would need a second, wider owner exception, as the fingerprint
  use did.
- **Conversion.** Lead sheets and scores do not map cleanly to the product's plan format (chord symbols, repeats,
  pickup bars, polyphony). Conversion choices become part of the stimulus, and converter errors become brief defects.
- **Still partly engine-made.** Accompaniment and arrangement come from the engine, so (b) keeps most of (a)'s
  circularity and adds the above.

### 3.4 What happens to the parts of the plan

- H2 and H3 generalise to edits of arranged public-domain melodies in a few genres. n is set by T1; the corpus size
  is not limiting. Pilot, custodian, O10 and the random value as (a).
- Overlap audit: the corpus check inverts (the briefs are corpus items), so M2-corpus is moot; brief-brief melody
  measures become a duplicate test on source item ids. The rest as (a).
- Funding triggers: as (a), with amendment 005's records also naming the corpus manifest hash.

## 4. Option (c): existing dev and tuning prompts plus generated variants

- **How.** Start from the RC1 tuning prompts, the paper and experiment briefs, the A5 and pilot dev briefs and the
  product's examples, and make variants until 210 slots are filled.
- **Human hours.** About 0. Engineering: a variant generator (one id).
- **Validity cost, in plain words.** Engineering tuned the product on these prompts. A study on them, or on near
  copies, measures the product where it was fitted. The owner's binding decision of 2026-12-09 asks for "Fresh briefs
  and a new withheld set" (REV-14 header). This option breaks it. The overlap audit exists to flag exactly these
  sources, so every brief would fail it. The pilot briefs would overlap the main set.
- **Generalisation limit.** Results hold for the tuning prompts and small changes of them. They do not support a
  claim about new requests. The paper would have to call F2 an in-sample check, not a test of fresh briefs.
- **Effect on the plan.** H2 and H3 unchanged in form but in-sample. Funding: amendment 005 as for (a), plus a
  deviation against the "fresh briefs" decision.

## 5. Option (d): (a) plus local Qwen paraphrase

- **How.** After derivation, local Qwen (loopback LM Studio, 0 USD) rewrites each templated request in looser words. A
  check confirms that every scope-check target (track names, bar numbers, key name, instrument, range, density) is
  still named; a failed paraphrase keeps the template text.
- **Gain.** Less uniform wording. Request surface varies more. It would also soften the arm bias of exact scope
  wording (section 2.3), in a direction that is also unknown.
- **Costs, in plain words.** Local model output is not reliably the same across machines and versions, so outsiders
  can check the stored paraphrases by hash but cannot regenerate them. A paraphrase can change meaning in ways the
  token check misses. The wording style becomes one LLM's style, which is not users' style either. Someone must run
  Qwen on the real seed after the value is public, a step with more room for error. It adds an engineering step and a
  pinned model file hash.
- **Verdict.** Possible later variant. Not recommended for this study: re-derivation by anyone is (a)'s main strength.

## 5A. Option (e): no withheld set; an exploratory study on research-written dev briefs (rev 2026-12-09c)

### 5A.1 How it works

1. The withheld-set confirmatory design is dropped. There is no sealed set, no custodian, no generator and no
   public random value.
2. Research writes the main-block briefs by hand (agent time), with the kit (r14-brief-authoring.md): the same
   canonical JSON, the same 16 genre labels, scope kinds in equal thirds (O11), 2-4 checks from the closed list, W as
   one request (O02). They are dev briefs in the sense of the sealed rule: research-written and seen by research.
3. Each brief is checked once against REV-14 inclusion rules 1-4 offline (the same script the custodian would have
   run) and against the outside sources with MG-1110 (RC1 tuning prompts, paper and experiment briefs, the product's
   prompt kit and examples). A flagged or failing brief is revised or replaced before the list is frozen.
4. **Brief list frozen by hash, before A5.** Research commits the sha256 of the brief list, the list order and the
   T_S, T_W and S-nolock template text in one commit, before A5 starts, so no A5 brief-level record can shape the
   list. If the list is not ready by then, it is frozen before the paid pilot's first send, and the paper states
   that research had seen A5's records when it finished the list. The list text is held in MG-doc (as section 7
   point 4) until P07, with a second copy outside any repository worktree (m12), so engineering cannot fit Round 8
   work to it.
5. The A5 briefs (nine, hand-written) and the 10 paid-pilot briefs stay separate from the main list. No brief is in
   two of them.
6. Arm order and the replicate subset (REV-14 section 8) use a seed fixed by rule: sha256("mg.study400.order/1" ||
   brief-list sha256). No beacon is needed. **Limit (m6):** research writes the list and can compute this seed and
   the list order before freezing, so it could reorder or reword to steer the order and which briefs are kept. This
   is stated in the paper as a limit of an exploratory design; it is not closed by a public value.
7. **Size and inclusion on the P07 engine (M9).** Inclusion checked before the freeze runs on a pre-P07 engine, and
   Round 8 changes the engine. So inclusion rules 1-4 are **re-run at each brief's seed on the P07 engine**, offline,
   before the first main-block call. Failures are dropped in list order, never replaced (a replacement written after
   P07 would be picked with the P07 engine's output in view). A margin of 1.15 is kept: research writes at least 173
   briefs that pass inclusion before the freeze (150 x 1.15), about 175-195 written. The block uses the first n
   included briefs in list order. If fewer than n remain, n is capped at the largest multiple of 10 at or below the
   included count; below 60 the paid block is not run (section 5A.5).

### 5A.2 Human hours and engineering hours

- Volunteers: 0. Brief custodian: none. One listening-key holder, as in (a) (REV-14 section 16 still needs one).
- Owner: about 0.25-0.5 h. Answer Question 1 with (e) (done 2026-12-09), and, if a paid block is wanted, give the
  section 7 choice with a USD figure **in the decision record at the decision moment** (section 5A.5). No beacon to
  read. Holdout check skipped (Question 3).
- Research: writes about 175-195 briefs with the kit, runs inclusion and MG-1110, fixes flags, freezes the list,
  and re-runs inclusion on the P07 engine. Agent time, **about 15-65 h, untested**. The low end assumes about 5
  minutes of agent drafting per brief from the kit's templates; the high end uses the kit's 15-20 minutes per brief
  for a person (r14-brief-authoring.md), plus inclusion and MG-1110 fixes. No per-brief agent time has been
  measured. Not volunteer time. It can start now, in parallel with Round 8.
- Engineering: **probably no new Round 8 id.** No generator, no `beacon-verify`, no BLS12-381 library and no licence
  review. The ids every option needs stay (MG-1078, MG-1079, MG-1109, MG-1110, and the inclusion script that was
  planned for the custodian). At most a small brief-list loader for the paid route, if MG-1109 does not already take
  a list of canonical briefs: about 0-4 h, inside an existing id's scope.
- No Release risk from a late generator: nothing new must pass on P07 for (e).

### 5A.3 What (e) gives up, in plain words

- **No confirmatory H2 or H3.** No Holm family is confirmatory: not the F2 primary family (H2, H3), not the F2
  secondary family, not F1's primary (B vs C) or secondary (D vs C). F1 shares the brief set, so it loses its
  confirmatory status too. Every p value is exploratory.
- **Labelled exploratory, like RC1.** The paper would then hold two exploratory studies and no confirmatory one. The
  owner's plan of 2026-12-09 named the 400 USD study as the step after the exploratory RC1, for a peer-reviewed
  result. Under (e) it can still be submitted, but only as a pre-specified exploratory comparison.
- **Research picks every brief.** In (a) research chose the kinds of brief, and chance chose each brief. In (e)
  research writes and keeps each brief. That gives more room for unintended choices. Research knows the product,
  the RC1 tuning prompts and the request templates. Briefs may lean toward what the product does well, and the
  direction of any arm bias is unknown, as in (a) section 2.3.
- **Overlap with tuning is possible.** MG-1110 catches text and melody likeness to the tuning sources. It cannot
  catch a brief that is new in words but close in kind to what engineering tuned on.
- **The novelty claim is weaker.** CAND D1 (c), "fresh briefs sealed outside engineering, under a registered
  protocol", is lost. SeraEdit's tasks are author-written development tasks; this study's would be the same kind.
  So the fresh-brief gap that D1 names stays open. D1 (a), the lock ablation at an identical request template, and
  D1 (b), the oracle-counted preservation endpoint, remain, but only as exploratory evidence.
- **Owner decision departed from.** REV-14's binding decision "Fresh briefs and a new withheld set" is broken in its
  second half. The briefs are new, but none is withheld. This needs the owner's own words.
- **Population.** Results hold for this list of research-written briefs that pass inclusion. No wider population is
  claimed.

### 5A.4 What (e) keeps

- **Arms.** S, W and S-nolock in F2; B, C and D in F1. Same pairing, model, effort, route, repair limit and seeds.
- **Endpoints and scoring.** E (primary in the analysis plan), P, D_lock, the closed scope-check list, the no-output
  rule, the oracles and inclusion rules 1-4. Rule 5 reads MG-1110 flags against outside sources only.
- **The analysis plan.** REV-14 section 11 runs as written, with the same tests and the same Holm structure, so the
  numbers can be compared with a later confirmatory study. The report calls it "pre-specified exploratory".
- **Pilots.** A5 unchanged (nine hand-written dev briefs, native, 0 USD). The paid pilot unchanged: 10
  research-written dev briefs, option (f) order, the D step guard, within the **28 USD cap** of amendment 001. That
  approval names dev briefs and is not tied to a withheld set, so it stands as written.
- **T1-T4 and T6** are still computed from the pilot and A5 exactly as sealed, and recorded.
- **Listening sub-study** (already exploratory), the deviation log and Tracks A and B.

### 5A.5 Funding triggers under (e)

**What the sealed rule gives.** T5 input (a) is "the custodian's sealing certificate". Under (e) it never exists. So
T5 is unknown, and unknown counts as not met (sealed section 3). Step 1 of the decision table then gives **Release**:
F2 and D are "not run", and the 80 USD reserve is not committed. This is the sealed rule working as written. No
amendment is needed to reach it. It does not depend on T1-T4 or T6.

**What Release means for the money.** Release means none of the held money is committed: "all held money is
released" (SEALED:28). No part of the 400 USD beyond the pilot cap already approved may be spent under (e) except by
one of the two routes below. Research and the PM never treat sealed or held money as available.

**A paid block widens funding.** Without a new owner choice the rule gives Release and no paid block. Any paid
exploratory block funds more than the table gives. That is a widening, whatever it is called. It departs from these
sealed sentences:
- SEALED:28: under Release "all held money is released". The block spends it.
- SEALED:29: "D never runs under outcome 3." The block may run D.
- SEALED:81: T1's threshold, n_fit at least 100. The block uses T1e, n_fit at least 60 (below).
- SEALED:161: D's floor of 100. D in the block uses 60 (T1e-D, below).
- SEALED:178: "never funds D without F2". For this sentence the exploratory S and W block counts as F2: D runs only
  if that block runs.
- SEALED:208: "The owner may not fund more arms or a larger n than the table gives."
- SEALED:166-167 (section 5, "Final n"): n is capped by the included briefs of the frozen list re-checked on P07
  (section 5A.1 item 7), not by T5's brief cap.

**The two lawful routes, and only these.**
1. **Route (i), before A5:** a widening amendment (005-e2) sealed before A5 starts, approved by the owner, holding
   Draft 2 as standing text and listing every sealed sentence above. The figure is set before any pilot record
   exists.
2. **Route (ii), at the decision moment (recommended):** the owner's section 7 "other choice", written in the one
   decision record after T1-T6 are recorded. It quotes SEALED:208 ("may not fund more arms or a larger n than the
   table gives"), states that it funds more than the table gives, lists the departures above, and is labelled a
   dated deviation; every result it funds is exploratory.

No spending decision may be given between A5 start and the decision moment. A figure given then is neither a sealed
amendment nor a section 7 choice, and sealed section 9 forbids a widening after A5 has started.

**Why route (ii) is recommended.** It uses the sealed process as written: one decision moment, one record, one owner
choice. It needs no amendment and no pre-A5 deadline. Its cost: the owner sees T1-T4 (cost, validity, noise, lock
refusals) before choosing the figure, so the pilot records can shape it. That is acceptable only because every
result is exploratory, and the paper says so. Route (i) avoids that, but needs a widening amendment sealed before A5.

**The 60 floor is a widening.** Lowering T1's floor from 100 to 60 funds cost cases (n_fit 60-90) that the sealed T1
releases. The reason is sound: no power target applies to an exploratory block. It is admissible only by route (i)
or route (ii), stated as a widening.

**The pilot may be wasted (m5).** Under route (ii) the pilot runs before any figure exists. If the owner gives no
figure at the decision moment, the 28 USD pilot was spent for a Release fixed in advance. Its T1-T4 values are still
recorded and inform a later confirmatory design.

Budget activation at P08 (O17) is still needed before any paid call, as now.

**Draft 1: amendment 005-e (record note). File to create only if wanted:**
`study400-funding-triggers-amendment-005e.md`. Not created here. It changes no rule and funds nothing. It records in
advance what the sealed rule gives. It may be made at any time because it changes nothing.

> # Amendment 005-e to the sealed funding-trigger rule (study400-funding-triggers.md)
>
> Date: [date] (EST). Made with no outcome seen. Owner decision, relayed verbatim by the PM session: "Exploratory,
> dev briefs" (2026-12-09). The sealed rule (aa9786350) and amendments 001 (35c4038c3), 002 (cee7b2dd0), 003
> (d85fcbb1f) and 004 (1bda1bbfc) are not edited.
>
> 1. No withheld brief set will be made, sealed or certified. T5 input (a) will not exist. T5 is therefore unknown,
>    and the decision table gives Release at step 1. F2 and D are "not run" as confirmatory families. The 80 USD
>    reserve is not committed under this rule.
> 2. The paid pilot runs as amendments 001-004 order, on 10 research-written dev briefs, within 28 USD. T1-T4 and T6
>    are computed and recorded as sealed. They are reported as cost and validity checks.
> 3. Effect. This note changes no threshold, formula, input rule or step of the decision table, and funds nothing.
>    Any paid block beyond the pilot widens funding and is allowed only by route (i) or (ii) of the options paper,
>    section 5A.5.

**Draft 2: the exploratory block.** Under route (ii) this is the text of the owner's choice in the decision record;
under route (i) it is the standing text of amendment 005-e2. Proposed default text:

> Exploratory block, owner decision of [date], relayed verbatim by the PM: "[owner's words]". [Route (ii): The
> owner's section 7 choice, in the decision record, after T1-T6 were recorded. Sealed section 7 says "The owner may
> not fund more arms or a larger n than the table gives." This choice funds more than the table gives (the table
> gives Release). It is a dated deviation.] Every result of this block is exploratory.
> - Cap: up to [X] USD from the 400 USD study, beyond the pilot. [X] is at most 400 minus the pilot's actual spend.
>   Proposed default: the same arithmetic as the sealed T1, so the room is 390 - 80 - P - R - K.
> - **T1e.** n_fit as in sealed T1, on S, W and S-nolock. Met if n_fit is at least 60.
> - The block runs only if T1e and T2 are met, and the frozen list has at least 60 briefs included on the P07 engine.
>   Arms by sealed section 5: S-nolock only if T3 and T4 are met. D only if T6 is met, D's pilot failure share is at
>   most 0.20, and n_fit with D's cost added is at least 60 (T1e-D).
> - n is T1e's n_fit on the funded arms, capped by the largest multiple of 10 at or below the included count of the
>   frozen list on the P07 engine.
> - Briefs: the main list at sha256 [hash], committed [commit], in list order.
> - Departures from the sealed rule: SEALED:28, 29, 81, 161, 166-167, 178 (the block counts as F2 for D) and 208.
>   This widens funding.
> - The 80 USD reserve may be used only for replicates and in-flight stops, as before. It never raises n.

The owner may instead give a smaller figure, or none. With none, F2 and D are "not run", F1 runs alone on the dev
list (0 USD), and the paid money stays unspent.

**Deviation log rows (text for the lead).** Under route (ii): one row for 005-e if it is made ("record note; no rule
changed; Release for F2 and D; no withheld set"), and one for the owner's choice ("section 7 other choice; **widens
funding**; departs from SEALED:28, 29, 81, 161, 166-167, 178, 208; exploratory; cap [X] USD; made at the decision
moment after T1-T6 were recorded"). Under route (i): one row for 005-e2 ("widening amendment sealed before A5;
departs from the same sentences"). Each names the owner's verbatim words and the time.

### 5A.6 Cost and time against option (a)

| | (a) generated briefs (not chosen) | (e) exploratory on dev briefs (chosen) |
|---|---|---|
| Owner time | About 0.5-1 h, incl. naming the P08 reviewer before A5 (+0.5 h if the holdout check is kept) | About 0.25-0.5 h; holdout check skipped |
| Volunteers, custodian | None | None |
| Research time (agent) | About 10-16 h: grammar, specification, goldens | About 15-65 h, untested: write and check 175-195 briefs, re-check on P07 |
| New engineering | One Round 8 id, about 16-30 h, incl. a BLS12-381 library and its licence review | Probably none; at most 0-4 h inside an existing id |
| Sealed-rule change | Amendment 005: widens funding; valid only before A5 | 005-e record note changes nothing. A paid block widens funding (SEALED:28, 29, 81, 161, 166-167, 178, 208), by route (i) before A5 or route (ii) at the decision moment |
| Deadline | C005 sealed before A5; generator pass on P07 by the decision moment | List frozen before A5 (else before the pilot, with a stated limit); under route (ii), no pre-A5 money deadline; no spending decision between A5 start and the decision moment |
| Release risk | F2 released if the generator is late or fails | No generator risk; F2 is released by design; a paid block only by the owner's choice |
| Public random value | drand round after the decision, owner reads it once | None |
| Claim | Confirmatory H2/H3 (and F1), on grammar draws | Exploratory only, on one research-written list |
| Paid money | Up to 400 USD by rule under T1-T6 | 28 USD pilot (spent even if no figure is later given), then only the figure the owner names at the decision moment, possibly none |

(e) saves about 16-30 h of engineering and the beacon step. It does not save a widening: under (e) the widening moves
from an amendment to the owner's section 7 choice. It does not spend "the same money": (a) spends up to 400 USD by
rule; (e) spends the pilot plus an unknown figure, possibly zero. It pays with the confirmatory claim.

### 5A.7 When (e) is the better choice

- **If amendment 005 cannot be approved before A5.** After A5 has started, (a)'s widening amendment is not allowed.
  (e) by route (ii) still works, because it needs no change before A5: the widening is the owner's section 7 choice at
  the decision moment.
- **If Round 8 cannot fit the generator.** If the generator id is unlikely to pass on P07 by the decision moment,
  (a) ends in Release anyway. (e) can still give data for the money, if the owner names a figure at the decision
  moment.
- **If the owner values a fast, simple study over a claim.** h2-h3-power-check.md gives single-test power at n = 100
  (two-sided 0.025) under assumed discordance cases, not data: H2 about 0.25 (central), 0.55 (low) and 0.83 (high),
  and about 0.04 if S is refusal-heavy; H3 about 0.20 (central), 0.02 (low) and 0.73 (high). At n = 150: H2 0.39
  (central) to 0.96 (high); H3 0.29 (central) to 0.89 (high). The true values are unknown. If the owner mainly wants
  effect sizes and intervals to plan a later confirmatory study, (e) gives those at lower engineering cost.
- **If the paper does not need novelty point D1 (c).** If the owner is content to cite this study as exploratory
  design evidence beside RC1, the loss is small.

(a) stays the better choice when the owner wants the 400 USD study to make a claim that RC1 cannot: a registered,
confirmatory test on briefs nobody could pick. A registered null with its interval on fresh withheld briefs is still
a publishable result. (e) cannot give it.

**Fallback link.** (a) degrades into (e). If (a) is chosen and T5 fails (generator late, or a T5 unknown condition),
the rule gives Release. The owner can then still fund an exploratory block by Draft 2, by route (ii) at the decision
moment, on dev briefs (generator-made at the dev seed if the generator exists, else research-written).

### 5A.8 Other files that change if (e) is approved (not edited here)

- REV-14: header (the "new withheld set" decision departed from, with the owner's words); sections 2 and 5 (frame
  and population: the frozen dev list); 6 (inclusion before freezing; rule 5 against outside sources only); 8 (order
  seed from the list hash); 9 (replaced by the frozen list, MG-1110 check and MG-doc custody); 11 (every family
  pre-specified exploratory); 14 steps 8-9 (Release, then the owner's exploratory decision); 15 (list hash in place
  of the sealed-set hash).
- CAND section 1 ("Fresh briefs, written and sealed outside engineering and research") and section 9 D1 (c):
  withdrawn; D1 stated as exploratory evidence for (a) and (b) only.
- study400-readiness.md: custodian, sealing and beacon rows closed as not needed; one row for the list freeze.
- study400-owner-packet-1.md: O03 withdrawn; O10 answered by Question 3 ("Skip and state why").
- The full exploratory design (brief list, inclusion re-check on P07, routes for the paid block, analysis labels)
  is written in [study400-exploratory-design.md](study400-exploratory-design.md). This paper does not repeat it.

## 6. The random value: which round, who reads it, who checks it

Reading a public beacon is an outbound network call. So: **the product never reads it; no agent reads it.** The owner
reads it once, by hand, after its time. A tool then checks it offline.

| Source | Unpredictable before the named time? | Verifiable by anyone later? | How easy to bias? | Network |
|---|---|---|---|---|
| **drand quicknet round** (League of Entropy; one round every 3 s) | Yes. The value is a threshold signature that no single operator can compute alone | Yes. Each round's signature is checked against the network's published public key | Very hard: a threshold of independent operators would have to collude. Quicknet is unchained: each round's value is fixed by its number, so a late round still has the same value | Owner reads one web page, once |
| NIST Randomness Beacon 2.0 pulse | Yes to outsiders | Yes, by NIST's signature and pulse chain | One operator (NIST) could in principle know or set it | As drand |
| **Bitcoin block hash** (fallback) | Yes. Block times are uncertain by hours, so name the block by a rule, not a time | Yes. Any copy of the chain shows it | Costly: a miner could drop a found block and lose its reward, far more than this study is worth. Small reorg risk: take the hash as seen 6 blocks later | Owner reads it from any explorer, once |
| Daily close of named public indices on a named future date | Yes, in the last digits | Partly. Sources differ and closes can be revised | Little randomness per index; must combine several | Owner reads it from the named source |
| Dice (REV-14 section 8 allows it) | Only if rolled honestly | Only by witnesses | Easiest: re-rolls cannot be seen | None |

**Recommendation: drand quicknet, one round, named by a sealed formula.**
- **Pinned in amendment 005.** The quicknet chain hash and group public key, copied by hand from the drand
  documentation by the person who seals 005 and matched against the `/info` page of both relays below. Research
  expects the chain hash `52db9ba70e0cc0f6eaf7803dd07447a1f5477735fd3f661792ba94600c84e971`, genesis time 1692803367
  (Unix seconds) and period 3 s. Research did not contact any relay, so these must be checked at sealing.
- **Which round.** T is 17:00:00 UTC (12:00 EST) on the second calendar day after the date of the decision record.
  R is the first quicknet round at or after T: R = ceil((T - 1692803367) / 3) + 1. The decision record names R, T and
  the P07 SHA. It is pushed to origin before T. So R's value is unknown to everyone when the decision is made and when
  the engine build is fixed.
- **Who reads it.** The owner, by hand, after T, from either relay (`https://api.drand.sh` or
  `https://drand.cloudflare.com`, path `/<chain hash>/public/R`). The owner pastes the round number and signature into
  one dated record, relayed verbatim with the time.
- **Who checks it.** `mg_evidence beacon-verify` checks the signature offline, against the pinned key, with no
  network. The randomness is sha256 of the signature. An invalid signature is a copying error. It is corrected from
  the same public round. It is never a reason to fall back.
- **Fallback, only for an outage.** Only if round R has no value at T + 24 h on both named relays. The owner records
  both relay answers with the time before anyone derives a set. Then the seed comes from the first Bitcoin block whose
  header time is at or after T + 96 h (three days after the fallback deadline), with its hash taken as seen 6 blocks
  later. This block is mined after the drand deadline, so nobody knows both values when the fallback is invoked. A
  combined seed (sha256 of both values, both required) was considered and rejected: a long drand outage would then
  stall the study with no way out.
- **Seed.** seed = sha256("mg.study400.seed/1" || randomness). Streams: `briefs/withheld` for the set, `order/...` for
  REV-14 section 8's arm order and replicate subset.
- **Grinding.** The grammar, generator specification and template text are hashed before A5; the engine build (P07)
  and round R are fixed in the decision record before T; the fallback is defined by an outage, not a choice; and the
  derivation is deterministic. So there is one value and one set. Two residual points: a Bitcoin miner sets its own
  header time within about 2 hours, which gives that miner, not the project, a small choice at a high cost; and the
  owner could refuse to read the value at all, which stops the study but does not give a second draw.

## 7. Freeze points and the risk that Round 8 work is tuned to the grammar

The risk: once the grammar is known, a Round 8 change to prompts, the request builder or the editing path could fit
its templates, on purpose or not. Briefs drawn from that grammar would then favour the fitted arm.

**Freeze points (one fixed event, not a merge judgment).**
1. **Commit C005, before A5.** One commit holds: amendment 005; the sha256 of the grammar file; the sha256 of the
   generator specification (algorithm, streams, sub-draw rule, canonical output, defect list, golden vectors); the
   sha256 of the T_S, T_W and S-nolock template text as research has written it; the P08 grammar review note. Before
   this commit, every template string has passed the outside-source overlap check (section 2.4).
2. **Closed defect list.** After C005 the grammar may change only to fix a defect that the generator's validator
   reports from this closed list, and only before any A5 or pilot cell has run, with the diff and the new hash
   published in a dated commit:
   - D1: a symbol is used but not defined, or a file does not parse;
   - D2: a check rule cannot produce a target that fails on the base, by its own change-size rule;
   - D3: a slot class (genre, scope kind) has no production that can pass inclusion rules 1-4 on planted test seeds;
   - D4: a weight differs from the mechanical rule of section 2.5;
   - D5: a template string holds an artist, work or brand name, or carries a hard flag from the outside-source check.
   Any other change after C005 makes T5 unknown. The validator will probably not exist before A5. If so, no fix is
   possible in practice: the grammar ships as hashed, and a defect lowers the yield (handled by the sub-draws and the
   cut) and is reported.
3. **Template text.** After C005, T_S, T_W and the S-nolock text change only by a dated deviation, and the paper
   states the change as a limitation.
4. **Grammar text private until P07.** Research holds the grammar text in the owner's private repository MG-doc
   (folder `study400-grammar/`, pushed the same day as C005; GitHub keeps the backup), and the research lead is its
   holder. Engineering builds and tests the generator on planted grammars only. After P07 the grammar is committed in
   full to research/paper. It is public well before round R.
5. **Generator source.** Hashed at P07. Its pass record must reproduce the specification's golden vectors byte for
   byte.
6. **No new research proposals in the fitted areas.** After C005, research does not propose a change to the prompt
   kit, the scoped request builder (MG-1109), the S, W or S-nolock request text, the MGL plan path, or the lock and
   editing path that is not already in the Round 8 plan. If it must, the change is listed as a dated deviation with
   the reason.

**Disclosure rule (not a funding input).** The paper lists every Round 8 feature merged into round8/integ or main
after C005 that changed any area of point 6, with its merge date. This list never makes a trigger unknown.

**Limit that remains.** The template space existed in research's design before any hash: research wrote T_S, T_W,
the S-nolock clause, the closed check list, the scope kinds, the genre labels and the slot design. Hashing and
privacy stop engineering from seeing the grammar and stop later changes. They do not stop research from knowing it.
MG-1109's templates are already in the Round 8 plan, so point 6 does not cover them. The paper states: "The same
research session wrote the request templates and the brief grammar."

**If the freeze points are broken** (for example the grammar is shown to engineering before P07, or a template text
changes after C005), the paper states, in its limitations: "The brief generator's grammar was known to [engineering
/ research] from [date]. Round 8 features [ids], merged after that date, changed [prompts / the request builder / the
editing path] and could have been fitted to the grammar's distribution. The study cannot rule this out."

**Trade-off with reproducibility.** Keeping the grammar private until P07 costs no reproducibility: the withheld set
is derived only after round R, and the full grammar is public long before. The real cost is testing: engineering
cannot run the real grammar, so a grammar-specific fault may show only at the yield test. The planted-grammar goldens
reduce this.

## 8. Recommendation (record; not chosen)

Research's recommendation before the owner's decision of 2026-12-09. The owner chose (e) instead ("Exploratory, dev
briefs"). Kept as the record of what was offered.

**(a), procedurally generated briefs**, with C005 before A5 (section 7), a drand round after the decision moment
checked offline (section 6), amendment 005 (section 9), and the holdout check decided separately (Question 3).

Reasons:
1. It needs no volunteers and no brief custodian: about half an owner hour.
2. Nobody, research included, can see or pick a single withheld brief before the funding decision, and anyone can
   check the set by re-deriving it. Research still chose the kinds of brief, before A5 and by hash (section 7).
3. It keeps the owner's binding decisions: fresh briefs, one shared brief set for F1 and F2, equal thirds (O11), W as
   one request (O02). It needs no exception to the corpus rule, unlike (b), and keeps "fresh", unlike (c).
4. Its costs are stated plainly: templated wording and plans narrow what H2 and H3 generalise to; they may also move
   the S - W and S - S-nolock gaps in a direction we cannot know; and the briefs are no longer written outside
   research. Section 2.5 limits the bias and reports it by kind.
5. The sealed funding rule needs one amendment. It widens funding against the sealed text and must be approved
   before A5 (section 9, item 10).

Timing condition: amendment 005 must be sealed **before A5 starts**. Sealed section 9 allows a change after A5 has
started only if it narrows funding. Amendment 005 widens funding (without it T5 is unknown and F2 is released), so
after A5 has started it could not be adopted. A5 has not started (readiness R06, "Blocked by the A5 run").

Option (e) (section 5A) was the named fallback, not the recommendation. It saves about 16-30 h of engineering and
the beacon step, but a paid block under it still widens funding (by the owner's section 7 choice), and it gives up every confirmatory claim, F1 included. That is the purpose the owner set for the
400 USD study after the exploratory RC1. (e) becomes the better choice if amendment 005 cannot be approved before A5,
if the generator cannot pass on P07 in time, or if the owner prefers effect sizes now to a claim (section 5A.7).

## 9. Draft: amendment 005 to the sealed funding-trigger rule (full text) - NOT USED

**Not used: (a) not chosen (owner, 2026-12-09).** The draft is kept as record. Red-team findings on it are marked
moot, with no rewrite. The amendment 004 SHA is 1bda1bbfc.

File to create when the owner approves: `study400-funding-triggers-amendment-005.md`, committed as C005 together
with the hashes of section 7 point 1. Draft text:

> # Amendment 005 to the sealed funding-trigger rule (study400-funding-triggers.md)
>
> Date: [date] (EST). Sealed before A5 and before any study call, with no outcome seen. Owner approval, relayed
> verbatim by the PM session: "[owner's words]". The sealed rule (aa9786350), amendment 001 (35c4038c3), amendment 002
> (cee7b2dd0), amendment 003 (d85fcbb1f) and amendment 004 (1bda1bbfc) are not edited. Where this text and an earlier text
> differ, this text governs. In particular it governs over amendment 003's line "T1-T5 are read from the S, W,
> S-nolock and retest cells" for T5.
>
> Reason. The withheld briefs are no longer written by volunteers and held by a custodian. They are derived by a
> committed generator from a public random value (study400-brief-source-options.md rev 2026-12-09b, option (a)).
> The sealed T5 reads "the custodian's sealing certificate", which will not exist.
>
> 1. **Commitments in this commit.** This commit holds the sha256 of: the grammar file [hash]; the generator
>    specification [hash]; the T_S, T_W and S-nolock template text [hash]; the P08 grammar review note [hash]. It
>    pins the drand quicknet chain hash [hash] and group public key [hex], each matched by hand against two relays
>    (`https://api.drand.sh`, `https://drand.cloudflare.com`) at sealing.
> 2. **T5, input (a), before the decision (yield test).** Replace "the custodian's sealing certificate: count of
>    sealed, certified included briefs N_sealed and the sealed-set hash" with "the yield record: the generator, at
>    the dev seed of item 6 on stream `dev/yield`, derives 210 slots on the qualified release (P07). N_yield is the
>    number that pass REV-14 inclusion rules 1-5. The record holds N_yield, the derived set's sha256 and the P07
>    SHA." Met if N_yield is at least 130. The cap at the decision moment is the largest multiple of 10 at or below
>    N_yield / 1.3.
> 3. **After the value (narrowing-only cut).** After round R (item 5) is read, the generator derives the withheld set
>    on stream `briefs/withheld` on the same P07 SHA. N_w is the number of included briefs. Final n becomes the
>    smaller of the decision's n and the largest multiple of 10 at or below N_w / 1.3. If that is below 100, F2 and D
>    are released and reported "not run (brief yield)". This step reads one count of the withheld set and no outcome.
>    It can only lower n or release F2. It is fixed now, so it involves no judgment.
> 4. **T5, input (b).** Add the generator's Round 8 id [MG-NNNN, as the lead allocates] to the ids that must be
>    recorded pass on the qualified release, beside MG-1078, MG-1079 and the paid-route id. That pass record must
>    show the specification's golden vectors byte for byte and include `mg_evidence beacon-verify`.
> 5. **The random value.** T is 17:00:00 UTC on the second calendar day after the decision record's date. R is the
>    first quicknet round at or after T: R = ceil((T - 1692803367) / 3) + 1. The decision record names R, T and the
>    P07 SHA, and is pushed to origin before T. The owner reads round R's signature by hand after T and records it
>    verbatim with the time. `mg_evidence beacon-verify` checks it offline against the pinned key. An invalid
>    signature is corrected from the same round. Fallback only if round R has no value at T + 24 h on both relays of
>    item 1, recorded by the owner before any derivation: then the first Bitcoin block whose header time is at or
>    after T + 96 h, its hash as seen 6 blocks later. seed = sha256("mg.study400.seed/1" || randomness).
> 6. **Dev seed and dev briefs.** dev seed = sha256("mg.study400.dev/1" || grammar sha256 of item 1). Streams:
>    `dev/pilot` (the 10 paid-pilot briefs) and `dev/yield` (item 2). In sealed section 2 step 4, "research-written
>    dev briefs" includes briefs the committed generator makes at this dev seed. The A5 briefs stay hand-written by
>    research.
> 7. **Opening the set.** In sealed section 2 step 7 and REV-14 section 14 step 9, "the withheld set is opened" means
>    that round R's value is read. Round R comes after the decision moment, so the set does not exist before it.
> 8. **Section 3, dev material only.** The yield record is an allowed input. It gives counts and hashes of a dev-seed
>    derivation only. The count N_w of item 3 is read after the decision moment, only for the cut.
> 9. **T5 unknown.** T5 is unknown (not met) if: the yield record is missing; any sha256 in item 1 or in the yield
>    record does not match the committed files; the grammar changed after this commit other than by a fix from the
>    closed defect list (D1-D5, options paper section 7) made before any A5 or pilot cell ran, with diff and new hash
>    published; the yield record or the generator's pass record names a SHA other than the qualified release; or
>    the decision record does not name R, T and the P07 SHA. After the decision, the cut of item 3 is void, and F2 is
>    released, if: round R was published before the decision record was pushed; the signature fails
>    `beacon-verify`; the fallback was used without the recorded outage; the full grammar was not committed before
>    T; the withheld set was derived on a SHA other than the P07 SHA in the decision record; or a second derivation
>    by a person or machine other than the first gives a different set sha256.
> 10. **Effect.** This amendment is a dated deviation under sealed section 9. It widens funding against the sealed
>     text, which would give Release with no custodian. It is valid only if the owner approves it before A5 starts.
>     Its brief-count test (T5 (a)) will in practice almost always pass, and its cap will almost never bind: with 8
>     sub-draws per slot N_yield should be near 210, and 210 / 1.3 = 161 is above the 150 ceiling. Items 6, 7 and 8
>     change three definitions (research-written dev brief, opening the set, allowed input). Items 3, 4 and 9 add
>     narrowing routes: a cut or release after the value, one more required pass record, and new unknown conditions.
>     Item 3 departs from the letter of sealed section 2 step 7 ("only then is the withheld brief set opened"),
>     section 3 ("None reads the withheld set") and section 7 ("Final n ... is recorded before the withheld set is
>     opened"; "The decision is not revisited"): a count of the withheld set is read after the decision, and it can
>     lower n. It keeps sealed section 1: the outcome follows by arithmetic, and nobody chooses by judgment. No
>     threshold of T1-T4 or T6, no formula of T1, no step of the decision table, no forbidden input and the single
>     decision moment are changed.

**Check against the sealed rule (M1).** The yield test is computed before the decision from dev material only, so
sections 3 and 7 hold for the decision itself. The cut is arithmetic fixed in advance, so section 1 holds. It can only
narrow, so section 9 would allow it even after A5. It does break the letter of three sealed sentences (item 10). This
cannot be avoided while the round comes after the decision: the real count does not exist before it. The amendment
says so instead of redefining the words.

## 10. Deviation log row (text for the lead)

For the study's deviation log (REV-14 section 15) and the PM tracker, one row when C005 lands:

| Date (EST) | Rule changed | Sections | Change | Widens or narrows | Approval | A5 started? | Commit |
|---|---|---|---|---|---|---|---|
| [date] | Sealed funding-trigger rule (aa9786350) via amendment 005 | SEALED 2 (steps 4, 7), 3, 4 (T5), 7, 9; A003 line 19 | T5 (a) reads a dev-seed yield test, not a custodian certificate; a narrowing-only cut of n after the withheld value; generator id added to T5 (b); three definitions changed (dev brief, opening, allowed input); new unknown conditions | Widens (Release without it); adds narrowing routes | Owner, verbatim via PM: "[words]", [time] | No (readiness R06 open) | [C005 SHA] |

## 11. Other files that change if (a) is approved (not edited here)

- REV-14: sections 2 (unit: plan from the grammar), 5 (population: grammar draws that pass inclusion on the P07
  engine), 6 (inclusion by the generator; rule 5 for holdout flags only if Question 3 keeps the check), 8 (seed from
  round R after the decision, streams), 9 (rewritten: generator, C005, freeze points, defect list, overlap against
  outside sources), 11 (pre-registered by-kind descriptive results), 14 (order of events), 16 (listening key holder,
  folder builder, closing rule, re-derivation check), 17 (O03 moot; O10 as Question 3).
- CAND section 1: replace "Fresh briefs, written and sealed outside engineering and research" with "Fresh briefs,
  drawn after the funding decision from a committed generator and a public random value; the generator's grammar
  was written by research and hashed before the pilot".
- CAND section 9, D1 (c): replace "fresh briefs sealed outside engineering, under a registered protocol" with
  "briefs drawn after registration from a committed generator and a public random value; the generator's grammar
  was written by research". Add that SeraEdit's author-written tasks and this study's research-written grammar share
  the weakness of author-chosen task kinds, while differing in that no single brief is chosen.
- r14-brief-authoring.md: the author template becomes the generator's output schema; sections 4-6 (who may see what,
  sealing, pace) are replaced by the derivation records; the pre-seal feasibility step is dropped. Kit decision D1 is
  settled the other way (template plans), with its stated cost.
- r14-audit-rules.md: as section 2.4. A new short rules version for the grammar check and the duplicate test.
- study400-owner-packet-1.md: O03 withdrawn; O10 answered by Question 3.
- Round 8 plan (engineering): one new id for the generator and `beacon-verify` (16-30 h); MG-1110 scope narrows to
  outside sources and duplicates.

## 12. Ready-to-send owner questions

Three questions. Each stands alone. **All three were answered by the owner on 2026-12-09 (EST), relayed verbatim
by the PM:** Question 1 "Exploratory, dev briefs"; Question 2 "drand, Bitcoin fallback (Rec.)" (moot under (e));
Question 3 "Skip and state why (Rec.)". The text below is the final form of the questions as sent, with the (e)
costs completed after the second red team (M7).

**Question 1. How should the study's test cases be made, now that volunteers are out?**
The 400 USD study needs about 210 test cases ("briefs": a short song plus a written edit request). The goal is that
nobody on the project can see or pick them before the money is committed. The last choice below does not meet it.
- **A program makes them from fixed rules and a public random number (Recommended).**
  - How: research writes the rules (genres, song shapes, kinds of edit, and how requests are worded). The rules, the
    program's design and the request wording are locked before A5 by a fingerprint (a sha256 hash: a short code
    computed from a file, so any later change shows). Engineering builds the program. The random number is published
    only after the funding decision, so nobody can see a test case before the money is committed. Anyone can rebuild
    the set later and check it.
  - Your time: about 30 minutes. No volunteers and no brief custodian. One person still holds the listening-test
    answer key (proposed: the engineering lead session, which does not rate).
  - Cost 1: research decides what kinds of request are tested, though not which ones. The cases are no longer
    written outside research and engineering, as the plan promised, and the paper's novelty claim is reworded.
  - Cost 2: requests are clear and template-like. That may make whole-song editing look better or worse than it
    would with real users; we cannot tell which. Results hold only for this kind of request. We report results by
    kind of request to show where it matters.
  - Cost 3: engineering needs one new Round 8 feature, about 16-30 hours, including an offline checker for the random
    number. If it is not finished and passing on the study build by the funding decision, the paid part is not run
    and its money is released.
  - Cost 4: the sealed funding rule needs a written change (amendment 005) before A5. It loosens the rule: without it,
    the paid part would be cancelled for lack of a custodian. Its count test will nearly always pass. If fewer usable
    cases come out than expected, the number of cases can only be cut, never raised.
- **Public-domain songs as the base (OpenEWLD, Mutopia).** Most of the 16 genres cannot be filled. The AI model may
  know these tunes, which can help or hurt the whole-song arm. It needs a new licence approval (the current one is
  for private fingerprints only) and a second exception to the rule against copied music. Two engineering features.
  Not recommended.
- **The old tuning prompts and variants of them.** No new work. But the product was tuned on them, so it breaks your
  "fresh briefs" decision, and results would hold only for those prompts. Not recommended.
- **No hidden test set: run the study as exploratory on cases research writes (fallback).**
  - How: research writes about 175-195 new test cases by hand (agent time) and locks the list by a fingerprint before
    A5. No program, no random number, no custodian. Same arms, same measures, same free practice run A5, same paid
    pilot within the 28 USD cap. Before the main block, each case is re-checked on the final study build; cases that
    fail are dropped, not replaced.
  - Your time: about 15-30 minutes. Engineering: probably no new feature (saves the 16-30 hours above). Research
    time: about 15-65 hours of agent time, not yet measured.
  - Cost 1: no result can be claimed as a confirmed finding. The whole study, the free comparison included, is
    labelled exploratory, like RC1. The paper would have no confirmatory study.
  - Cost 2: research writes, orders and keeps every case, and knows what the product was tuned on. So it does not
    meet the goal above: research sees and picks every case. Cases may lean toward what the product does well, in a
    direction we cannot know. A check against the tuning prompts catches close copies, not close kinds.
  - Cost 3: it drops the "new withheld set" part of your binding decision, and the paper loses one of its three
    novelty points.
  - Cost 4: one person still holds the listening-test answer key (proposed: the engineering lead session).
  - Money: under the sealed rule, with no hidden set, the paid part is released (not run). Spending beyond the 28 USD
    pilot loosens the sealed rule. You can allow it in only two ways: (i) a written change sealed before A5, or (ii)
    your choice in the funding decision record at the decision moment, after you have seen the pilot's cost and
    validity results (recommended). Not in between. The 28 USD pilot is spent first, even if you later name no
    figure. The minimum study size for a paid block drops from 100 to 60 cases, which is also a loosening.
  - Better than the first choice only if the written change for the program cannot be approved before A5, if the
    program cannot be finished in time, or if you prefer quick effect estimates to a claim.

**Question 2. Which public random number should pick the test cases?**
The number must be public, unpredictable and checkable. Reading it is a web lookup, so the app and the AI agents
never fetch it. You read it once by hand and paste it into one record; a small offline tool then checks it. If you
choose the exploratory fallback in Question 1, this question falls away: no random number is needed.
- **drand, with a Bitcoin block as an outage fallback (Recommended).** drand is a free public randomness service run
  by many independent groups; no single group can predict or steer a value. Each value comes with a signature (a code
  anyone can check with a free tool against drand's published key). The round is fixed by a formula: noon EST on the
  second day after the funding decision. Only if drand publishes nothing for a day, the hash of the first Bitcoin
  block mined three days later is used instead. Nobody can choose between the two.
- **A Bitcoin block only.** No randomness service needed; checkable from many sources. Block times vary by hours, so
  the block is fixed by a rule, and it takes a few extra days.
- **Closing values of named stock indices on a named date.** Easy to understand. But data sources can differ or revise
  a close, and each value holds little randomness, so several must be combined.

**Question 3. Should the test cases be checked against the private holdout prompts?**
You earlier chose "Custodian, with conditions" for this check. That answer assumed volunteers who might have seen
those prompts. Under the program design, nobody who wrote any request wording has seen them (research never has).
- **Skip the check and say why in the paper (Recommended).** No extra time. The cases are still checked against the
  tuning prompts and the product's own examples. Risk: a chance likeness of a template sentence to a holdout prompt
  would go unseen.
- **Keep the check.** You run it once on the finished set, offline, and see counts only (about 30 minutes). A flagged
  case is kept and counted, not replaced: replacing it would reveal which wording resembled a holdout prompt. This
  needs a small change to the study's inclusion rule 5, for holdout flags only.
- **Under the exploratory choice:** research wrote every case and has never seen the holdout prompts, so the same
  reasoning holds. If kept, you would run the check once on the frozen list before the paid pilot; a flagged case is
  kept and counted, as above.

## Change log

- **Rev 2026-12-09d** (this revision). Records the owner's decision of 2026-12-09: (e) chosen ("Exploratory, dev
  briefs"); Questions 2 and 3 answered and moot under (e); (a) not chosen; amendment 005 not used; the full design
  points to study400-exploratory-design.md. Answers the second red team: B1 and M1 (two lawful routes for (e)'s
  money, route (ii) at the decision moment recommended, no spending decision between A5 start and the decision
  moment, departures SEALED:28, 29, 81, 161, 166-167, 178, 208 listed, the 60 floor stated as a widening, T1e and
  T1e-D defined); M7 ((e) costs completed in Question 1, a Question 3 line for (e)); M8 (outcome prediction replaced
  by the power ranges of h2-h3-power-check.md, "precise" dropped); M9 (inclusion re-run on P07, 1.15 margin, no
  replacement); minors m1, m4, m5, m6, m7, m12. Findings on (a) only are marked moot. Some (a) edits made before the
  decision arrived (2.1 item 1, 2.2 owner and reviewer time and P06 pull-forward, generator on the pilot path, section
  1 pilots, section 0 row and recommendation paragraph) are left as record; they are not a full fix of M3-M6.
- **Rev 2026-12-09c** (this revision). Adds option (e), section 5A: the withheld-set confirmatory design is dropped
  and the study runs as a pre-specified exploratory comparison on a frozen list of research-written dev briefs.
  States its human and engineering hours (owner about 0.25-0.5 h; research agent time about 10-20 h; probably no new
  engineering id), what it gives up (every confirmatory family, F1 included; research picks every brief; possible
  overlap with tuning; D1 (c) lost; the "new withheld set" decision departed from) and what it keeps (arms,
  endpoints, analysis plan, A5, the paid pilot and its 28 USD cap). Funding: with no custodian certificate T5 is
  unknown and the sealed rule gives Release; paid money beyond the pilot needs a new owner decision with a USD figure
  under sealed section 7, labelled exploratory. Drafts of a narrowing amendment 005-e and of that owner decision are
  given; no sealed file is edited. Cost table against (a); when (e) is better; fallback link from (a) to (e). Added
  to section 0, section 8 and as a fallback answer to Question 1; Question 2 notes it falls away under (e). (a)
  stays recommended. Option (e) has not been red-teamed.
- **Rev 2026-12-09b** (69a70833e). Answers every finding of the red team (2 blockers, 7 majors, 12 minors); see
  the disposition table. Main changes: C005 commit before A5 with grammar, generator-specification and template-text
  hashes (B1, B2, M3); closed defect list and no other grammar change (B2); round R after the decision moment, a
  dev-seed yield test for T5 (a) and a narrowing-only cut (M1); arm bias stated as unknown, "does not favour one arm"
  withdrawn, mechanical weights, P08 review and by-kind results (M2); departure from "outside engineering and
  research" named and D1 (c) reworded (M4); pinned drand chain and key, offline `beacon-verify`, outage-only
  fallback, P07 SHA in the decision record (M5); amendment item 10 rewritten and a deviation row added (M6); three
  plain owner questions with all costs, O10 separate (M7); minors m1-m12. Also corrected: the closed check list has
  six kinds, not five. Amendment 005 redrafted in full (section 9); the old "fixed by a dated deviation" sentence and
  the merge-based freeze point removed.
- **Rev 2026-12-09** (5580794ce). First version: options (a)-(d), recommendation (a), amendment 005 draft, two owner
  questions.

## Disposition of the red-team findings

| Finding | Fix | Section |
|---|---|---|
| B1 freeze point unworkable | Freeze tied to commit C005 before A5: grammar hash and generator specification hash (algorithm, streams, goldens); generator source hashed at P07 and checked against the goldens; merge list kept only as a disclosure rule | 2.1, 7, 9 items 1, 4, 9 |
| B2 grammar changeable after A5 | Grammar hashed in C005; only fixes from the closed defect list D1-D5, only before any A5 or pilot cell; any other change makes T5 unknown; open "dated deviation" sentence removed | 7 point 2, 9 item 9 |
| M1 set public before the decision | Round R after the decision moment, by a sealed formula; T5 (a) becomes a yield test at a rule-fixed dev seed; narrowing-only cut after the value; check against the sealed rule stated, including the three sealed sentences it departs from | 6, 9 items 2, 3, 7, 10 and "Check against the sealed rule" |
| M2 arm bias claim wrong | "does not favour one arm" withdrawn; direction stated as unknown with examples; mechanical weights and change sizes; P08 review; pre-registered per-scope-kind and per-check-kind results | 0, 2.3, 2.5, 8 |
| M3 research wrote templates and grammar | T_S, T_W and S-nolock text hashed in C005; "same research session" stated; P08 checks grammar against T_S and T_W; "cannot have been fitted" sentence deleted | 2.3, 2.5, 7 |
| M4 outside-research rule dropped silently | Departure named in 2.3 and Question 1; CAND section 1 and D1 (c) rewording | 2.3, 11, 12 Q1 |
| M5 second draw via fallback and engine | Chain hash and key pinned; offline `mg_evidence beacon-verify` under the generator id; invalid signature corrected, never a fallback; fallback only if unpublished at T + 24 h on two named relays; Bitcoin block at T + 96 h, after the drand deadline; P07 SHA in the decision record before T | 2.2, 6, 9 items 1, 4, 5, 9 |
| M6 Effect understated | Item 10 rewritten: widens funding, T5 count inert, three definitions changed, narrowing routes added, sealed sentences departed from; deviation row text | 9 item 10, 10 |
| M7 Question 1 unfair | Questions rewritten in plain words with every cost; O10 its own question; three questions, recommended first, jargon glossed | 12 |
| m1 A003 mentions T5 | Amendment 005 governs over A003 line 19 for T5 | 2.6, 9 header |
| m2 Question 2 too late | Questions 1 and 2 needed before A5 | 12 |
| m3 dev seed chosen by research | dev seed = sha256 of a fixed label and the grammar hash; streams `dev/pilot` and `dev/yield`; A5 stays hand-written | 2.4, 9 item 6 |
| m4 listening key holder | Named holder and folder builder (engineering lead session, non-rater); fixed closing rule; holder never collects ratings; re-derivation check; "no brief custodian; one listening-key holder" | 2.2, 2.4, 12 Q1 |
| m5 corpus rejection overstated | Decisive reasons first; "needs a second owner exception, as the fingerprint use did" | 3.3, 12 Q1 |
| m6 O10 reversed inside Question 1 | Asked as Question 3; if kept, rule 5 amended for holdout flags only | 2.4, 11, 12 Q3 |
| m7 estimand population | Population stated as grammar draws passing inclusion on the P07 engine; M4 diversity drop stated | 2.4, 11 |
| m8 feasibility seed mismatch | Only inclusion at the brief seed; the kit's seed-0 feasibility step dropped, with the reason | 2.1 item 3, 11 |
| m9 item 5 misses order checks | Order checks added: round after the pushed decision record, full grammar before T, P07 SHA match | 9 item 9 |
| m10 grammar custody | Private repo MG-doc, folder `study400-grammar/`, research lead holds it, pushed the day of C005 | 7 point 4 |
| m11 engineering estimate | 16-30 h range with its parts and dependencies; Release risk if late, in 2.2 and Question 1 | 2.2, 12 Q1 |
| m12 plain language | Glosses for hash, signature, brief, amendment; says who checks the signature (the offline tool) | 12 |

## Disposition of the second red-team findings (rev 2026-12-09d)

Owner decision 2026-12-09: (e) chosen. "Moot: (a) not chosen" means the finding applies only to option (a), its
amendment 005, its grammar or its drand step; it is not rewritten.

| Finding | Disposition | Section |
|---|---|---|
| B1 (e)'s spending decision inadmissible in the window recommended | Fixed. Two lawful routes only: (i) widening amendment 005-e2 sealed before A5, listing every departed sentence; (ii) the owner's section 7 choice in the decision record at the decision moment, quoting SEALED:208, after T1-T6 are recorded. Route (ii) recommended: it keeps the sealed process and needs no pre-A5 deadline. No spending decision between A5 start and the decision moment. "Nothing breaks if A5 has started", "allowed any time" for the block, "none hard" and "only narrows ... any time" removed. The owner sees T1-T4 before choosing under (ii); stated | 0, 5A.2, 5A.5, 5A.6, 5A.7, 12 Q1 |
| M1 the (e) package widens; departures not listed | Fixed. 005-e is a record note that changes nothing. The paid block is stated as a widening. Departures listed: SEALED:28, 29, 81, 161, 166-167, 178 (block counts as F2 for D), 208. Floor of 60 stated as a widening, admissible only by route (i) or (ii). D's floor also 60 (T1e-D) | 5A.5 Drafts 1 and 2, deviation rows, 5A.6, 12 Q1 |
| M2 amendment 005 item 10 misses sections 5 and 6 | Moot: (a) not chosen | 9 (not used) |
| M3 drand values unmarked | Moot: (a) not chosen. Under (e) no random value is used | 6, 9 (not used) |
| M4 C005 pulls P08 reviewer and T_W before A5 | Moot: (a) not chosen. (Stated in 2.2 before the decision arrived) | 2.2 |
| M5 "no weight is set by judgment" | Moot: (a) not chosen. (2.1 item 1 reworded before the decision arrived; 2.5 not rewritten) | 2.1 |
| M6 dev seed grindable | Moot: (a) not chosen. (Section 0 and 1 name a dev drand round, written before the decision arrived; section 9 item 6 not rewritten) | 0, 1 |
| M7 owner questions omit costs | Fixed for (e): research time, re-check on P07, when the figure may be given, floor 100 to 60, 28 USD pilot spent even with no figure, listening-key holder, (e) fails the "nobody can pick" goal; Question 3 line for (e). (a) costs: moot | 12 Q1, Q3 |
| M8 sentences that predict outcomes | Fixed for (e): 5A.7 prediction replaced by the power ranges of h2-h3-power-check.md at n = 100 and 150, low, central, high and refusal-heavy cases, "true values unknown"; "precise interval" dropped. Yield sentences (2.4, 9 item 10, Q1 (a) Cost 4) moot: (a) not chosen | 5A.7 |
| M9 (e) checks inclusion on a non-study engine | Fixed. Inclusion re-run on the P07 engine before the first main-block call; failures dropped in list order, never replaced (a replacement would be picked with P07 output in view); 1.15 margin, at least 173 included briefs before the freeze; n capped by the included count; below 60 no paid block | 5A.1 item 7, 5A.5 Draft 2 |
| m1 Draft 2 ambiguous on T1 | Fixed: T1e (n_fit at least 60) and T1e-D defined and used throughout | 5A.5 Draft 2 |
| m2 signature correction vs void rule | Moot: (a) not chosen | 9 |
| m3 stale wording (CAND, rev cite) | Moot: (a) not chosen (both in (a) text) | 9, 11 |
| m4 amendment 004 SHA blank | Fixed: 1bda1bbfc (checked with git log) in 005-e; noted in section 9 header | 5A.5, 9 |
| m5 (e) spends the pilot before the figure | Fixed: stated that under route (ii) the 28 USD pilot may be wasted if no figure is given; its T1-T4 still inform a later design | 5A.5, 5A.6, 12 Q1 |
| m6 (e) list order and order seed choosable | Fixed in part: list frozen before A5 (else before the pilot with a stated limit); order grinding stated as a limit, not closed by a public value | 5A.1 items 4, 6 |
| m7 5A.6 overstates | Fixed: "same paid money" and "saves the widening amendment" removed; the widening moves to the section 7 choice | 5A.6 |
| m8 generator on the pilot's path | Moot: (a) not chosen. (Stated in 2.2 before the decision arrived: pilot waits; switch to (e) if late) | 2.2 |
| m9 round-rule ambiguities | Moot: (a) not chosen | 6, 9 |
| m10 cut money and second-derivation timing | Moot: (a) not chosen | 9 |
| m11 arm-bias examples lean to W | Moot: (a) not chosen | 2.3 |
| m12 estimates and custody | Fixed for (e): research time 15-65 h with its basis and "untested"; list held in MG-doc plus a second copy outside any repository worktree. Grammar custody: moot | 5A.1 item 4, 5A.2 |
| Rev-b partial items mapped by RT2 section 1 (M1, M2, M3, M5, M6, M7, m3, m10 of RT1) | M7 of RT1 fixed for (e) as M7 above. The rest bear only on (a): moot | - |
