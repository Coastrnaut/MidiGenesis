# 400 USD study: where the withheld briefs come from, with near-zero human hours

Date: 2026-12-09 (EST). Author: research lead. Status: options paper for the owner, through the PM. It registers
nothing, allocates no MG id, spends nothing and downloads nothing. No run output, RC1 figure or study outcome was
read. out/, the holdout, its backup and MidiGenesis-out were not opened or searched. No sealed file is edited here.

Why this exists. The owner rejected the hand-written brief design (volunteer authors plus a custodian, about 50-70
author hours and about 10 custodian hours). Owner, relayed verbatim by the PM: "this is ridculous find a different
experiment or something that doent reuire 70 hours of volunteer work". The owner also answered, relayed verbatim:
O02 "One request, as S (Recommended)"; O11 "Equal thirds, adjustable (Recommended)"; O10 "Custodian, with conditions
(Recommended)", held until this design exists.

Sources read: [rev14-new-study-protocol-draft.md](rev14-new-study-protocol-draft.md) (REV-14) sections 2-9, 13, 14,
16, 17; [study400-funding-triggers.md](study400-funding-triggers.md) (sealed rule, aa9786350) and amendments
[001](study400-funding-triggers-amendment-001.md), [002](study400-funding-triggers-amendment-002.md),
[003](study400-funding-triggers-amendment-003.md), [004](study400-funding-triggers-amendment-004.md);
[r14-brief-authoring.md](r14-brief-authoring.md) (the kit); [r14-audit-rules.md](r14-audit-rules.md) rev 2026-12-09b;
[r14-corpus-licences.md](r14-corpus-licences.md); [r14-corpus-procedure.md](r14-corpus-procedure.md);
[../paper/candidate-studies.md](../paper/candidate-studies.md); [h2-h3-power-check.md](h2-h3-power-check.md);
[study400-owner-packet-1.md](study400-owner-packet-1.md).

One correction to the brief this paper answers: the sealed rule counts sealed briefs in **T5** ("N_sealed is at least
130"; cap n <= N_sealed / 1.3), not T4. T4 is the lock-refusal trigger and reads pilot cells only.

## 0. Summary

| Option | Human hours | New engineering | Main validity cost | Verdict |
|---|---|---|---|---|
| (a) Procedurally generated briefs from a committed generator and a public random value | Owner about 0.5 h. No volunteers, no custodian | One Round 8 tooling id (generator) | Requests are templated, not written by users; plans come from templates; the template space is known to whoever writes it | **Recommended** |
| (b) Corpus-based briefs (OpenEWLD, Mutopia) | Owner about 0.5 h, plus a new licence decision | Generator plus a MusicXML/LilyPond-to-MGL converter (two ids) | Breaks the project rule against copied music; genre skew; the model may know these tunes, which bears on W more than S; licence approval covers fingerprints only | Not recommended |
| (c) Existing dev and tuning prompts plus generated variants | 0 | Variant generator (one id) | Engineering tuned on these prompts; breaks the owner's binding "fresh briefs" decision; results hold only for the tuning set | Not recommended |
| (d) (a) plus local Qwen paraphrase of each request | As (a) | As (a), plus a paraphrase step and a meaning check | More natural wording, but the brief set can no longer be re-derived byte for byte by others; an LLM wording style replaces a template style | Possible variant of (a); not recommended now |

Recommendation: **(a)**, with the random value read once by the owner from a drand round named in advance
(section 6), the generator and grammar committed by hash before the freeze point of section 7, and amendment 005
(section 9) sealed **before A5 starts**.

## 1. What every option keeps

These do not depend on the brief source:
- **Hypotheses.** H2 (W vs S on E) and H3 (S-nolock vs S on E), Holm m = 2 (O01). H1 on P stays a tested secondary.
- **n.** Still set by T1 at the decision moment: 100-150 when F2 is funded, otherwise Release. T5's cap still applies.
- **Power.** The figures in h2-h3-power-check.md rest on assumed discordance values, not on the brief source. They
  carry over as assumptions. Nothing here changes them or predicts which case holds.
- **Scoring.** E, P, D_lock, the closed scope-check list, the no-output rule, the oracles and the inclusion rules of
  REV-14 section 6 (rules 1-4) are unchanged.
- **O02 and O11.** W is one request, as S. Scope kinds are track, section and region in equal thirds, adjustable
  (the 2/5, 2/5, 1/5 shift if A5 picks the continuity measure). A generator applies either split exactly.
- **The base song was always engine-made.** In the hand-written design the author wrote an MGL plan and the frozen
  engine realised the notes at the brief's seed (REV-14 section 2, kit 1.5). So "the product's engine makes the base
  notes" is not a new cost. What is new in (a) is that the **plan** (form, harmony, tracks, engines) also comes from
  a template, not a person.
- **Pilots.** A5 stays as planned: nine research-written dev briefs, native, 0 USD. The paid pilot stays 10 dev briefs
  (amendment 002).

## 2. Option (a): procedurally generated briefs

### 2.1 How it works

1. Research writes a **grammar file**: the 16 genre labels (audit rules 4.1), form templates per genre, track sets
   (3-6 tracks, roles, GM programs, registers, engines), key and tempo ranges, the three scope kinds, the rules that
   pick 2-4 scope checks from the closed list with parameters that fail on the base by construction, and the
   change-request templates (several phrasings per check kind and per scope kind). It contains no artist, work or
   brand name.
2. Engineering builds a **generator** (a Qt-free `mg_evidence` command, one new Round 8 id). Input: the grammar file
   (by sha256), one 256-bit seed and the slot count (210, as now). Output, per slot: a brief in the kit's canonical
   JSON (`mg.study400.brief/1`), with the base plan in MGL, the lock set, scope, checks and request text. It runs the
   kit's pre-seal feasibility step and REV-14 inclusion rules 1-4 at the brief seed, offline, on the frozen engine. A
   slot that fails takes the next sub-draw of its own seed stream (at most 8). It writes counts and hashes to a
   derivation record and the briefs to a separate folder.
3. The slot design of the audit rules section 4.2 moves into the generator unchanged: scope kind in equal thirds per
   block of 10, genre in seeded cycles of 16. Balance holds by construction for every prefix.
4. The **seed** is one public random value from a source named in advance by round or height and time (section 6).
   Its value does not exist until after the freeze point and after registration. A person (the owner) reads it once,
   by hand, and records it with its signature or proof. No product code and no agent fetches it.
5. Anyone can re-derive the set: the same generator source, grammar and seed give the same bytes. Each re-derivation
   is checked against the committed set hash.

### 2.2 Human hours

- Volunteers: 0. Custodian for briefs: none.
- Owner: about 0.5 h. Approve the design, read the random value once and paste it with its proof into one dated
  record. Optionally run the holdout check (2.5).
- Research: writes the grammar (agent time, about 6-10 h, not volunteer time) and the generator's brief for the lead.
- Engineering: one Round 8 id, proposed as the next free id after MG-1111 (the lead allocates). Estimated 4-6 h:
  grammar reader, seeded derivation with the protocol's specified generator, sub-draw rule, canonical output, a
  grammar validator that prints counts only, goldens on planted grammars, and byte-identical output on Windows and
  Linux. It needs MG-1110 for the outside-source checks (2.5). Research does not implement it.

### 2.3 Validity and independence cost, in plain words

- **Requests are templated.** Real users write vague, mixed or partly wrong requests. Template requests are always
  complete and consistent with the checks. The study then measures scoped vs whole-song editing on clean, explicit
  requests. It says nothing direct about messy ones.
- **Plans come from templates.** Base songs share the grammar's forms, track sets and harmony patterns. The kit
  warned of this for a plan converter (kit decision D1: "every base plan would look alike"). The spread of songs is
  the grammar's spread, no wider.
- **Engine circularity.** The base plan and notes are the product's own kind of song. Results hold for edits of songs
  of that kind. Every arm gets the same base song, so this is shared by the arms, not given to one of them. For F1
  (B vs C, both native on the same engine) it is stronger than for F2, and the report says so.
- **The template space is known to its author.** Research writes the grammar and also proposes Round 8 product
  changes. Whoever knows the grammar could, on purpose or not, fit prompts or the editing path to it. Section 7 limits
  this by timing and by keeping the grammar private until the frozen build exists. It cannot be removed.
- **What it gains.** The sampling frame becomes exact: a random draw from a fixed, published distribution. No person,
  research included, can see or choose a brief before registration. The volunteer design's frame was "the kinds of
  edit a few volunteers wrote", which REV-14 section 2 already said is not a random sample of real users. Neither
  design samples real users.

### 2.4 What happens to the parts of the plan

- **H2 and H3.** Unchanged hypotheses. They generalise to the grammar's population of scoped edit requests (16 genre
  labels, three scope kinds, five check kinds, templated wording), not to user-written requests. The paper states
  this in the abstract's scope line.
- **n.** Set by T1. With 210 slots and the sub-draw rule, the T5 cap (N_sealed / 1.3) is designed not to bind below
  150. If many slots fail all 8 sub-draws, the cap binds as sealed.
- **Pilot.** A5 unchanged. The paid pilot's 10 dev briefs may be made by research with the committed generator at a
  named dev seed (published, never the study seed), so the pilot looks like the main set. Amendment 005 item 6 says
  this counts as research-written. The dev briefs join the overlap sources as now.
- **Custodian.** Not needed for writing, holding or sealing briefs. The derivation record and the public value replace
  the sealing certificate. Two small roles remain: the optional holdout check (below) and the listening key.
- **O10.** The owner's answer "Custodian, with conditions (Recommended)" was for a person who holds human-written
  briefs. Under (a) nobody who wrote any brief text has seen the holdout prompts (research never has), so the copying
  risk the check guarded against is gone. A chance likeness of a template sentence to a holdout prompt remains. Two
  ways to treat it:
  - **Recommended: O10 becomes moot.** Skip the holdout source and state why: the briefs were written by a generator
    whose author never saw the holdout. Overlap with RC1 tuning prompts and the product kit, which the product was
    tuned on, is still checked (2.5).
  - Or keep it: the owner, under the O10 conditions, runs MG-1110 once on the derived set against the holdout prompts,
    offline, counts only. A flagged brief is **kept and counted**, not replaced: replacing it would reveal, through the
    public generator and the slot number, which text resembled a holdout prompt (the RT-M9 concern).
- **Listening answer key (REV-14 section 16).** Still needed in every option. The key is the per-rater label order.
  Make it from a separate seed whose sha256 is committed before the listening folders are built; the seed is revealed
  after the last rating. Whoever holds it does not rate. If the owner rates, the owner does not hold it.
- **Overlap audit (r14-audit-rules.md).** Most brief-against-brief parts become moot, because one grammar makes every
  brief and template text would flag every pair:
  - Moot between briefs: T1-T3 and T5 (text), M1 (plan text), M2 brief-brief melody lines, M3, M4, section 2.7
    calibration of the brief-brief lines, section 3 exemptions, M5 on briefs (checked once on the grammar instead),
    and the dispositions REVISE and KEEP of section 6 (no author to revise; replacement is the sub-draw rule).
  - Replaced: T4 exact duplicates becomes a duplicate test on the whole brief tuple (genre, form, tracks, scope,
    checks, request); a duplicate takes the next sub-draw. Section 4.2 (slot-seeded genre and scope balance) moves
    into the generator unchanged.
  - Still applies, and is stronger: every template string and every expansion pattern is checked once, before the
    grammar hash is committed, against RC1 tuning prompts, paper and experiment briefs, the product's prompt kit and
    examples (T1-T3, T4, M5). After derivation, MG-1110 checks the derived set against the same sources and the dev
    and pilot briefs (counts only).
  - Optional: the M2-corpus check can run on the engine-made base melodies against OpenEWLD and Mutopia fingerprints,
    under the existing approval, as a report only.

### 2.5 Funding triggers

T1-T4 and T6 read pilot and A5 records only. They are unchanged. T5 needs a new input, because its input (a) is "the
custodian's sealing certificate". Amendment 005 (section 9) replaces it with the derivation record, keeps the 130
threshold and the cap, and adds the generator's id to T5's required pass records. Sealed sections 2 (steps 4 and 7) and
3 ("Dev material only") name the custodian's certificate or the opening of the set, and need matching lines.
Amendments 001-004 need no change: none of them mentions brief authorship, sealing or T5.

## 3. Option (b): corpus-based briefs

### 3.1 How it works

OpenEWLD melodies (MusicXML, melody only) and Mutopia public-domain or CC BY pieces become the base material. A
converter turns a lead sheet or score into an MGL plan with the melody as a THEME and engine-made accompaniment. The
edit task (scope kind, scope, checks, request template) is drawn from the public random value, as in (a).

### 3.2 Human hours and engineering

- Owner: about 0.5 h, plus a **new licence decision** (3.3). Research: download, logging and source selection under the
  corpus procedure (agent time, several hours).
- Engineering: the generator of (a) plus a converter (MusicXML and LilyPond or MIDI to MGL, melody extraction from
  polyphonic Mutopia files). Two Round 8 ids. Larger than (a).

### 3.3 Validity, licence and rule cost, in plain words

- **Project rule.** CLAUDE.md says "No copied music/corpora" and "no copied songs". Briefs built on existing pieces
  copy music by design. This needs an owner exception to a project rule, not just a study choice.
- **Licence scope.** The owner approved these corpora for private fingerprints only: "nothing is committed or shared:
  not the files, the melodies or the fingerprints" (REV-14 9.3, r14-corpus-licences.md). Base material would send the
  melodies to the provider's API and store them in study outputs and possibly a public release. That is a new use.
  OpenEWLD's public-domain status is the maintainer's assertion, not checked per file.
- **Genre skew.** The material is song-form standards and classical themes. Most of the 16 genre labels (hip_hop,
  electronic, funk, rnb, reggae and others) cannot be filled. The genre balance of the audit rules section 4.2 is
  impossible.
- **Training-data exposure.** Well-known public-domain tunes are likely in the model's training data. W rewrites the
  whole song, including locked material, so familiarity can change what W keeps or rewrites. S's locks are enforced by
  the workspace whatever the model knows. This bears on H2 and much less on H3. Its direction is unknown, and it
  cannot be measured inside the study.
- **Conversion.** Lead sheets and scores do not map cleanly to the product's plan format (chord symbols, repeats,
  pickup bars, polyphony). Conversion choices become part of the stimulus, and converter errors become brief defects.
- **Still partly engine-made.** Accompaniment and arrangement come from the engine, so (b) keeps most of (a)'s
  circularity and adds the above.

### 3.4 What happens to the parts of the plan

- H2 and H3 generalise to edits of arranged public-domain melodies in a few genres. n is set by T1; the corpus size
  is not limiting. Pilot as (a). Custodian and O10 as (a).
- Overlap audit: the corpus check inverts (the briefs are corpus items), so M2-corpus is moot; brief-brief melody
  measures become a duplicate test on source item ids. The rest as (a).
- Funding triggers: as (a), amendment 005 with "derivation record" also naming the corpus manifest hash.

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
- **Gain.** Less uniform wording. Request surface varies more.
- **Costs, in plain words.** Local model output is not reliably the same across machines and versions, so outsiders
  can check the stored paraphrases by hash but cannot regenerate them. A paraphrase can change meaning in ways the
  token check misses. The wording style becomes one LLM's style, which is not users' style either. Someone must run
  Qwen on the real seed after the value is public, a step with more room for error. It adds an engineering step and a
  pinned model file hash.
- **Verdict.** Possible later variant. Not recommended for this study: re-derivation by anyone is (a)'s main strength.

## 6. The random value: who reads it, and which source

Reading a public beacon is an outbound network call. So: **the product never reads it; no agent reads it.** The owner
reads it once, by hand, after its publication time, and records in one dated, verbatim record: the source, the round
number or block height named in advance, the value, and its signature or proof. The source, the round or height and
its expected time are named in the registered protocol and in amendment 005 before the value exists.

| Source | Unpredictable before the named time? | Verifiable by anyone later? | How easy to bias? | Network |
|---|---|---|---|---|
| **drand quicknet round** (League of Entropy; one round every 3 s) | Yes. The value is a threshold signature that no single operator can compute alone | Yes. Each round carries a signature that anyone checks against the network's published public key | Very hard: a threshold of independent operators would have to collude. The value is unique per round, so nobody can pick among several | Owner reads one web page, once |
| NIST Randomness Beacon 2.0 pulse | Yes to outsiders | Yes, by NIST's signature and pulse chain | One operator (NIST) could in principle know or set it | As drand |
| **Bitcoin block hash at a named height** (offline alternative: needs no beacon service; readable from many independent sources or any node) | Yes. The height's time is uncertain by hours, so name the height, not the time | Yes. Any copy of the chain shows it | Costly: a miner could drop a found block and lose its reward, far more than this study is worth to anyone. Small reorg risk: use the hash at the named height as seen 6 blocks later | Owner reads it from any explorer, once |
| Daily close of named public indices on a named future date | Yes, in the last digits | Partly. Data sources differ and closes can be revised; one exact source must be named | Hard to move on purpose, but the value has little randomness (a few digits per index); combine several and hash them | Owner reads it from the named source |
| Dice (REV-14 section 8 allows it) | Only if rolled honestly | Only by witnesses | Easiest: re-rolls cannot be seen | None |

Grinding (trying many values until a set looks good) is blocked in every source by the order of events: the
generator, grammar and round are committed before the value exists, and the derivation is deterministic.

**Recommendation:** drand quicknet, one named round, read by the owner. Named fallback: if that round cannot be
verified within 7 days, the Bitcoin block hash at a named height. The seed is sha256 of the recorded value with a fixed
label. The same value also gives REV-14 section 8's master seed, on separate streams (`briefs/...` and `order/...`).

## 7. Risk that Round 8 product work is tuned to the generator

The risk: once the grammar is known, a Round 8 change to prompts, the request builder or the editing path could fit
its templates, on purpose or not. Briefs drawn later from the same grammar would then favour the fitted arm. A
volunteer set has the same risk only through the public template and check list.

**Freeze points (proposed):**
1. The grammar file and the generator source are committed **by sha256 only** before the next merge, into
   round8/integ or main, of any Round 8 feature that changes the prompt kit, the scoped request builder (MG-1109), the
   S, W or S-nolock request text, the MGL plan path, or the lock and editing path. Features merged before that hash
   cannot have been fitted to a grammar that did not exist; the paper lists them with their merge dates.
2. The grammar stays private (research only, outside the repo, hash committed) until the study's frozen build exists
   (P07, the qualified release). Engineering builds and tests the generator on planted grammars only. Research may
   check the real grammar with the generator's validator, which prints counts only.
3. After P07 the grammar is committed in full, before the random value's publication time. From then on anyone can
   re-derive the set.
4. After the grammar hash, research does not propose a change to the areas in point 1 that is not already in the
   Round 8 plan. If it must, the change is listed as a dated deviation with the reason.

**Trade-off with reproducibility.** Keeping the grammar private until P07 costs no reproducibility, because the set is
derived only after P07 and the full grammar is public before the value exists. The real cost is testing: engineering
cannot run the real grammar, so a grammar-specific fault may show only at derivation. The validator and planted
grammars reduce this. A fault found before the value exists is fixed by a dated deviation; after it, the set is kept
and the fault reported.

**Limit that remains.** Research writes the grammar and also steers Round 8 proposals. Hashing and privacy stop
engineering from seeing it, not research from knowing it. The paper states this.

**If the freeze points cannot be met** (for example a prompt-path feature merges before the hash, or the grammar is
shown to engineering), the paper states, in its limitations: "The brief generator's grammar was known to
[engineering / research] from [date]. Round 8 features [ids], merged after that date, changed [prompts / the request
builder / the editing path] and could have been fitted to the grammar's distribution. The study cannot rule this out."

## 8. Recommendation

**(a), procedurally generated briefs**, with the drand round read by the owner (section 6), the freeze points of
section 7, and O10 treated as moot (holdout source skipped, reason stated).

Reasons:
1. It needs no volunteers and no custodian: about half an owner hour.
2. No person, research included, can see or choose a brief before registration. That is a stronger seal than one
   person holding an archive, and anyone can check it by re-deriving the set.
3. It keeps the owner's binding decisions: fresh briefs, one shared brief set for F1 and F2, equal thirds (O11), W as
   one request (O02). It breaks no project rule, unlike (b), and keeps "fresh", unlike (c).
4. Its main cost, templated wording and plans, narrows what H2 and H3 generalise to but does not favour one arm: every
   arm gets the same base song and request. The paper states the narrower scope plainly.
5. The sealed funding rule needs one amendment of one trigger's input. Thresholds, the cap and the decision table stay.

Timing condition: amendment 005 must be sealed **before A5 starts**. The sealed rule (section 9) lets a change after
A5 starts only narrow funding. Amendment 005 replaces an input that would otherwise probably make T5 unknown, so it can
widen funding in practice. After A5 has started it could not be adopted.

## 9. Draft: amendment 005 to the sealed funding-trigger rule

File to create when the owner approves: `study400-funding-triggers-amendment-005.md`. Draft text:

> # Amendment 005 to the sealed funding-trigger rule (study400-funding-triggers.md)
>
> Date: [date] (EST). Sealed before A5 and before any study call, with no outcome seen. Owner approval, relayed
> verbatim by the PM session: "[owner's words]". The sealed rule (aa9786350), amendment 001 (35c4038c3), amendment 002
> (cee7b2dd0), amendment 003 (d85fcbb1f) and amendment 004 are not edited. Where this text and an earlier text differ,
> this text governs. Amendments 001-004 need no change.
>
> Reason. The withheld briefs are no longer written by volunteers and held by a custodian. They are derived by a
> committed generator from a public random value (study400-brief-source-options.md, option (a)). The sealed T5 reads
> "the custodian's sealing certificate", which will not exist.
>
> 1. **Derivation record (replaces the custodian's sealing certificate everywhere in the sealed rule).** One dated
>    record that holds: (i) the sha256 of the generator source and of the grammar file, each committed before the
>    freeze point of item 4; (ii) the random source and the round number (or block height) named in advance, and its
>    expected publication time; (iii) the value and its signature or proof, as the owner read it, relayed verbatim
>    with the time; (iv) the slot count (210) and the derived set's sha256; (v) N_sealed, the number of derived briefs
>    that pass REV-14 inclusion rules 1-4 and the outside-source overlap check, as the generator reports it; (vi) a
>    second derivation, by a person or machine other than the first, that gives the same set sha256.
> 2. **T5, input (a).** Read "the derivation record: N_sealed and the derived set's sha256" in place of "the
>    custodian's sealing certificate: count of sealed, certified included briefs N_sealed and the sealed-set hash".
>    The threshold (N_sealed at least 130) and the cap on n (the largest multiple of 10 at or below N_sealed / 1.3) are
>    unchanged.
> 3. **T5, input (b).** Add the generator's Round 8 id [MG-NNNN, as the lead allocates] to the ids that must be
>    recorded pass on the qualified release, beside MG-1078, MG-1079 and the paid-route id.
> 4. **Freeze point.** The generator source and the grammar file are committed by sha256 before the next merge, into
>    round8/integ or main, of any Round 8 feature that changes the prompt kit, the scoped request builder, the S, W or
>    S-nolock request text, the MGL plan path or the lock and editing path. The grammar text is committed in full after
>    the qualified release (P07) and before the value's publication time. The named round's publication time is after
>    the registration commit and after P07.
> 5. **T5, unknown.** T5 is unknown (not met) if: the derivation record is missing; any sha256 in it does not match the
>    committed files; the value has no recorded signature or proof; the commit of item 1 (i) is later than the freeze
>    point of item 4; the value was published before the registration commit; or the second derivation of item 1 (vi)
>    differs.
> 6. **Dev briefs.** In sealed section 2 step 4, "research-written dev briefs" includes briefs research makes with the
>    committed generator at a named dev seed that is published and is never the study's value.
> 7. **Opening the set.** In sealed section 2 step 7 and REV-14 section 14 step 9, "the withheld set is opened" means
>    that a person first reads brief text or a base song from the derived set. Until the decision moment the
>    derivation is run headless and reports counts and hashes only. A person who reads brief text earlier is a dated
>    deviation, reported with the decision.
> 8. **Section 3, dev material only.** The derivation record is an allowed input, like the custodian's certificate it
>    replaces. It gives counts and hashes only.
> 9. **Effect.** No threshold, formula, decision-table step, allowed or forbidden input, or the decision moment is
>    changed. T1-T4 and T6 are unchanged. This amendment changes only where T5's brief count comes from, and adds one
>    required pass record. It is sealed before A5 starts, as sealed section 9 requires for any change that can widen
>    funding.

## 10. Other files that change if (a) is approved (not edited here)

- REV-14: sections 2 (unit: plan from the grammar), 6 (inclusion by the generator), 8 (one beacon value for brief and
  order seeds), 9 (rewritten: generator, derivation, freeze points, overlap against outside sources), 16 (listening key
  holder and seed), 17 (O03 moot; O10 as section 2.4).
- r14-brief-authoring.md: the author template becomes the generator's output schema; sections 4-6 (who may see what,
  sealing, pace) are replaced by the derivation record. Kit decision D1 is settled the other way (template plans), with
  its stated cost.
- r14-audit-rules.md: as section 2.4. A new short rules version for the grammar check and the duplicate test.
- study400-owner-packet-1.md: O03 withdrawn; O10 answered as moot or kept as in 2.4.
- Round 8 plan (engineering): one new id for the generator; MG-1110 scope narrows to outside sources and duplicates.

## 11. Ready-to-send owner questions

**Question 1 (brief source; needed before A5 starts).** The 400 USD study needs about 210 test briefs that nobody on
the project can see or pick in advance. Instead of volunteers, how should they be made?
- **A generator makes them from a public random number (Recommended).** Research writes a template grammar (genres,
  song forms, the three kinds of part, the checks and the request wording). Engineering builds a small generator (one
  Round 8 id). The grammar is fixed by hash before Round 8 changes to prompts or editing are merged, and kept private
  until the study's build is frozen. The random number appears only after registration, so nobody can see or choose a
  brief in advance, and anyone can re-create the set later. No volunteers and no custodian; about half an hour of your
  time. Cost to validity: the requests and song plans are templated, so results hold for clear, template-like edit
  requests, not for how real users word them. The holdout-prompt check (O10) is no longer needed, and the paper says
  why. A sealed amendment (005) changes where the funding rule's brief count comes from; it must be sealed before the
  free practice run A5 starts.
- **Public-domain songs as base material (OpenEWLD, Mutopia).** Needs an exception to the project rule against copied
  music and a new licence approval (current approval is for private fingerprints only). Only a few genres; the model
  may know these tunes, which can affect the whole-song arm. Not recommended.
- **Existing tuning prompts and variants.** No new work, but the product was tuned on them, so it breaks your "fresh
  briefs" decision and the results would hold only for those prompts. Not recommended.

**Question 2 (random number; needed before registration).** The briefs are drawn from one public random number named
in advance. Reading it is a web lookup, so the app and the AI agents never fetch it; you read it once, by hand, after
it is published, and paste it with its proof into one record. Which source?
- **A named drand round, with a named Bitcoin block hash as the fallback (Recommended).** drand is a public randomness
  service run by many independent groups; each value carries a signature anyone can check, and no single group can
  predict or steer it. If the round cannot be checked within 7 days, the hash of a named future Bitcoin block is used:
  also public and checkable by anyone, and very costly to steer.
- **A named Bitcoin block hash only.** No beacon service needed; checkable from many sources; its exact time is
  uncertain by hours.
- **The closing values of named public stock indices on a named date.** Easy to understand, but data sources can
  differ or revise a close, and each value holds little randomness, so several must be combined.
