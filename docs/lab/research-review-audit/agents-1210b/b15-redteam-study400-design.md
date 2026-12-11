# B15: blind red team of the B2 design "do MCP tools improve full MIDI songs?"

Date: 2026-12-10 (EST). Author: research agent B15, acting as a hostile peer reviewer. Doc-only. Nothing was built,
run, sent or sealed. No RC1 outcome or adherence value was read or used. Existing files are not edited.

Target: `docs/lab/research-review-audit/agents-1210b/b2-study400-tools-design.md` (B2).
Context read: `tests/tools/real_validation.cpp` on `origin/chore/reserve-share-midi-quality` (`cmdFullSong`,
`WindowContextProvider`, `windowTools`); `specs/375-mg-375-full-song-workflow/spec.md`;
`agents-1210/a8-study400-plan.md`; `study400-funding-triggers.md` (headings and section 9).

Line numbers below refer to `real_validation.cpp` on that branch. B2 cites older numbers (1967-2090); the code has moved
by about 40 lines.

Totals: **4 blockers, 13 majors, 8 minors.**

## 1. Construct validity of the primary

### F1 (blocker). The T arm is handed the primary's own judge.

Targets B2 section 3, items 2 and 5: "every window task was accepted (none failed or quarantined after its repairs)" and
"every registered guard is inside its band (for example: no empty track, pitch and density bands, in-key share)".

The T-arm tool `window_check_draft` (lines 1903-1930) "runs the same validation the workflow applies to the final
answer (schema, track, tick range, pitch, velocity, duration, scope)". It calls `orch::ingestRoleResultJson`, the
ingestion check that decides whether a window is accepted. It also measures a metric family (pitch, rhythm, harmony,
melody, groove) on the song with and without the draft. So item 2 is checked by the T arm's own tool before it
answers. Item 5 is very likely checked as well, because the guard examples (pitch band, density, in-key share) fall in
those families.

Why it matters: a reviewer will say the study measures "does an LLM pass a validator more often when it can call that
validator first?". The answer is close to yes by design. That is a known result for code generation with execution
feedback (for example the self-debugging line of work). It does not show that tools improve songs. The primary is
circular for item 2 and possibly for item 5.

Fix (pick one, state it before the pilot):
- (a) Split the guards from what the tools can see. Freeze the guard list only from metrics that no T-arm tool
  computes or reports. Publish the mapping of each tool to each metric id it touches and a check that the overlap is 0.
- (b) Keep item 2, but add a control arm P+ that gets the same validator feedback without tools: after each draft the
  harness runs `ingestRoleResultJson` and returns its issue list as a plain follow-up turn, the same number of times
  T may call the tool. Then T vs P+ isolates "agentic tool access" from "validator feedback".
- (c) Rename the claim to "offering a draft validator raises the share of whole songs" and drop "improve songs".

### F2 (blocker). "Tools" is a bundle of four treatments.

Targets B2 section 2: "the only route that switches tools on and off on a full song with everything else equal".

Everything else is not equal. Turning tools on changes at least four things at once:
1. a validator (F1);
2. read access to the current song: `score_summary` and the score readers show other tracks' notes, key, ranges.
   The P arm sees only the system text from `systemFor` (lines 1690-1712), which gives the window bounds but no notes of
   the other tracks;
3. more turns and more total output per window. MG-375's mock made 168 calls (plan_only) versus 336 (tool_use) per
   song. `max_tokens` is per request, so T gets roughly twice the generation budget per window;
4. a different instruction (F6).

Why it matters: a positive result cannot be attributed to "tools". A reviewer will say it may be "more compute" or
"seeing the rest of the song". Both are cheap to give the P arm without any tool.

Fix: name the estimand honestly as "the tool_use variant as shipped versus plan_only" and drop the causal wording; or
add the P+ arm of F1(b) and, if money allows, a P-ctx arm with `score_summary` output inlined in the prompt. With a
fixed 400 USD, a three-arm design (P, P+, T) at smaller n is more publishable than a two-arm design at larger n,
because only it answers the mechanism question.

### F3 (blocker). The all-windows conjunction makes the primary a floor or ceiling by construction.

Targets B2 section 3 item 2 and section 10 risk 2.

The song has about 140 window tasks. Item 2 needs every one accepted. If windows failed independently with rate q, the
whole-song pass share is about (1 - q)^140: q = 0.5% gives about 0.50, q = 1% about 0.24, q = 2% about 0.06, q = 3%
about 0.01. A small change in per-window reliability swings the binary between floor and ceiling. With 2 repairs, q is
likely either near 0 (ceiling) or not (floor). The binary also throws away almost all information: a song with 1
failed window and a song with 60 count the same.

Why it matters: the primary's power depends on a quantity (q per arm) the design never estimates; T4' (pooled share in
[0.10, 0.90]) on 10 pilot pairs per arm is too noisy to tell (a 95% interval on a share from 20 songs is about +/- 0.2).

Fix: make the primary the per-song share of windows accepted on first send or after repairs (a count out of 140), with a
paired analysis per brief (paired difference, HL with exact interval, which B2 already plans as a secondary). Keep the
whole-song binary as the key secondary. Or shrink the form first (NR3 ladder) so the conjunction is over 20-40 windows,
and say so before the pilot.

### F4 (blocker). The route cannot take a brief; NE3 as written does not fix it.

Targets B2 section 1 ("It composes one fixed song") and NE3 ("a ComposeRequest from a brief file, as compose does").

The fixed song is not only in `orch::offlineReference()`. `WindowContextProvider::systemFor` (line 1700) hardcodes the
text "an original five-minute, seven-track progressive trance study in D minor at 128 BPM". The tool texts also call the
reference "the song you are writing against". NE3 must change the system text, the window plan, the section labels and
the tool descriptions, and must prove the defaults stay byte-identical. Even then a "brief" can only vary parameters
of one template (tempo, key, form, title). 150 such briefs are 150 parameter draws, not 150 songs of different kinds.

Why it matters: "fresh briefs" is the study's claim to generality. A reviewer will call it one task with jitter.

Fix: NE3's acceptance test must list every place the reference text appears and show it is driven by the brief. The
brief set must be a pre-declared grid (genre family, track count, meter, form length) with a stated sampling rule, and
the paper must say which axes varied. If NE3 cannot vary track count or genre text, say the result covers one template.

### F5 (major). The headline names "MCP tools", but the tools are harness tools.

Targets the B2 title and the owner steer quoted there.

The code comment above `windowTools` (around line 1722) says the registry's `score.*` and `evaluate.*` tools "cannot
read a workflow draft branch, so the score readers below are harness tools with the same meaning". Only
`metrics_catalog` calls the registry. With `--rich-tools yes` the `evaluate_*` tools are added. So the plain tool set is
mostly not MCP tools.

Fix: title "do read-only song tools and a draft check improve full songs on one route?". If "MCP" must stay, choose
`--rich-tools yes` and show which offered tools go through `mcp::ToolRegistry`; or run tools over the real MCP server.

### F6 (major). The check-draft wording is not matched; it tells T about the judge.

Targets B2 section 2 ("a matched 'check your draft' instruction") and risk 4.

T's text (lines 2081-2083) says `window_check_draft` "runs the same validation as the final answer". P's text says
"check your draft against the rules above". T is told it has the grader; P is told to self-check. This is a second
channel for F1.

Fix: quote both texts in the protocol and make them differ only in the tool names; drop "the same validation as the
final answer". Or run without `--check-draft` (also fine, the tool descriptions remain).

### F7 (major). Guard bands are chosen by people who know which metrics the tools expose.

Targets B2 section 3 item 5 ("The guard list and bands are frozen in the protocol before the pilot") and NR2.

Freezing before the pilot is not enough. The authors know the tool families. Choosing pitch and density bands rewards T.

Fix: freeze guards from a source fixed earlier (for example an existing registered guard list) or by someone who has not
seen the tool list; publish the tool-to-metric overlap (F1(a)).

## 2. Confounds between arms

### F8 (major). Token budget and turns are not matched (see F2 item 3).

Targets B2 section 2: "Both variants share the request text, repairs (default 2), critique rounds and token limits".

Per-request limits are shared; per-window totals are not. T can also check a draft many times inside one window before
its first answer, so its effective repairs exceed P's 2. "Repairs 2 in both arms" is misleading.

Fix: report per-window total output tokens and validator calls per arm as a primary-adjacent covariate. Cap T's tool
turns per window at a stated number and give P+ (F1(b)) the same number of feedback turns.

### F9 (major). Intention to treat charges T for provider exposure.

Targets section 3 item 1 ("no provider error, no uncertain request") and section 4 ("A loop-limit or repair failure
counts against the arm where it happens").

T makes about twice the calls, so a fixed per-call rate of transport errors, timeouts or `uncertain` requests stops more
T songs. That is infrastructure, not musical effect. The sensitivity analysis excludes such pairs, but the primary keeps
them, so a "tools lowered it" reading could be a network artifact.

Fix: classify each song stop as provider-side or model-side before unblinding by a frozen rule from the wire log.
Make the primary model-side failures only, with the ITT version as a co-reported sensitivity, or keep ITT but forbid
a "tools lowered" reading when the difference is explained by provider-side stops.

### F10 (major). Equal cap set to T's worst case is not neutral, and it is not really a cap.

Targets section 2 "Same budget" and risk 3.

W is a worst case: every request at full `max_tokens` with growing input. It will almost never bind, so "cap asymmetry is
part of the estimand" is empty. Meanwhile T really spends more. The study compares unequal spend and calls it equal.

Fix: either (a) a realistic equal cap (for example the P arm's pilot p90 cost), accepting T stops as part of the
estimand, or (b) state that spend is unequal and report "acceptable songs per USD" per arm as a key secondary.

### F11 (major). Effort, temperature and critique defaults are route defaults, not design choices.

Targets section 2 ("the same pinned model id and effort (O06)", "critique rounds ... recommended 0").

`cmdFullSong` defaults to effort "low" for Claude (line 2061), `critique` 1 (line 2090), `max-tokens` 3000 and sets no
temperature. Tools may help at low effort and not at higher effort. "Recommended 0" leaves the critique choice open.

Fix: freeze every flag value in the command list (R24), including `--critique 0` explicitly, `--effort`, and say the
provider's default sampling temperature applies. Name effort as a limit of the claim.

### F12 (minor). Back-to-back order shares the prompt cache.

Targets section 2 "Order": "Within a pair the arms run back to back".

Both arms share the long system prefix. The second arm in a pair may hit the provider's prompt cache. That changes cost
and latency, not content, but cost is a reported secondary. Alternation balances it only on average.

Fix: record cache read tokens per song and report cost with and without cache credit.

### F13 (minor). Window dependence.

Later windows are written against earlier windows. In T the model reads them; in P it does not. One early failure can
cascade. Report failures by stage and window order so a reader can see if the arms differ only in early cascades.

## 3. Power, interval and reading rule

### F14 (major). No smallest effect of interest and no way to claim "no benefit".

Targets section 4 reading rule: "otherwise 'no clear difference'".

With half-widths of about 0.05-0.11 (section 5), a true difference of 0.05 is not detectable. B2 never states what
difference would matter. A null result then says nothing, and a reviewer will call the study underpowered for any
plausible effect.

Fix: state the smallest difference of interest (for example 0.10 in acceptable share) before the pilot, and add an
equivalence reading: "no meaningful difference" if the whole interval lies inside (-delta, +delta). Size n so that the
expected half-width is at most delta under a stated discordance.

### F15 (major). The noise and ceiling triggers measure the wrong quantity.

Targets T3' ("arm-P retest discordance ... at most 0.25") and T4' ("pooled acceptable share ... in [0.10, 0.90]").

Precision depends on the discordant share d. T3' measures retest noise only in P; T may be noisier (more turns, more
branching). T4' uses a pooled share, which can sit at 0.5 with d near 0 or near 1. On 10 pairs both are very noisy.

Fix: trigger on the pooled discordant count between arms on the pilot pairs (non-directional; it shows no sign), plus a
retest of both arms on a few briefs. State the d range that would make the study not worth funding.

### F16 (minor). Newcombe method naming is still ambiguous.

Targets section 4: "Newcombe 1998 method 10 ... Wilson score limits without continuity correction, combined with the
continuity-corrected phi".

a8 N1 already flags that "method 10, no continuity correction" can be read two ways and that methods 8 and 10 differ on
published rows. B2's wording mixes "without" and "corrected" in one phrase. A reviewer will ask which.

Fix: name the formula in full, cite the published golden row where 8 and 10 differ (a8 S3 row 1: (20, 12, 2, 16)),
and state the oracle output for it. Or pick method 10 and call it "Newcombe's recommended paired score method 10"
without paraphrase.

### F17 (minor). The exploratory reading rule is a hidden test.

Targets section 4: "No p value and no alpha" with a rule "only if the lower 95% limit is above 0".

That rule is a two-sided test at 0.05. Calling it exploratory does not change how readers will read "tools raised the
acceptable share". The owner's wish was to "prove" tools help; an exploratory study cannot prove it.

Fix: if exploratory, report the interval only and phrase it as an estimate ("the difference was X, 95% CI ..."), with no
directional verdict words in the abstract. If the owner wants proof, choose confirmatory (Q1) and register on an outside
registry before the pilot (see section 6).

## 4. Multiplicity and secondaries

### F18 (minor). Many secondaries each with an interval invite selective reporting.

Targets section 4: "Secondary, descriptive, each with its own interval: ... each guard value".

With 5+ guards, repair turns, calls, tokens and costs, some interval will exclude 0 by chance.

Fix: name at most two key secondaries (window acceptance share; acceptable songs per USD), report the rest as
descriptive tables with no intervals, or with simultaneous intervals. State that the abstract cites only the primary and
the two key secondaries.

### F19 (minor). The HL secondary on a share per song is coarse.

First-attempt window acceptance is a share out of about 140 per song; many ties and zero differences are likely at the
ceiling. The exact Wilcoxon-inverted interval needs a stated zero-handling rule (a8 E18 leaves Pratt's handling open).

Fix: state zero handling and the fallback when fewer than a set number of non-zero differences exist.

## 5. Briefs, leakage, generalisation and cost

### F20 (major). Brief authors know the hypothesis.

Targets section 6: "A new set of full-song briefs written by research".

Research knows which arm should win and what the tools check. Brief wording could favour structures the tools help
with.

Fix: generate briefs from a frozen grid and a recorded RNG (as the seeds are), or have them written by someone who
has not read the design, with the grid published.

### F21 (major). One model, one route, one template, low effort.

Targets risk 6: "The result covers the pinned model and fullsong only".

The design admits it; the title and the owner question do not. Add: one template (F4), low effort (F11), one tool set.

Fix: put all four limits in the title or first sentence of the abstract. If money allows, a 0 USD replication of the
same pairs on local Qwen (NE7 already qualifies it) gives a second model at no API cost; label it a separate
exploratory study.

### F22 (major). Cost planning contradicts itself.

Targets section 5 table (0.70-1.50 USD per song) versus section 1 ("At 0.70-1.50 USD per song that is under 1 cent
per call, which is unlikely") and risk 1.

The table that sizes n uses prices B2 itself calls unlikely. The real n is then unknown until the pilot, and the pilot
itself is 28 full songs (20 T-or-P plus 8 retests) whose cost is not bounded by anything in the table. If a T song
costs several times the top row, the pilot alone takes a large share of 400 USD and n falls below 80 (T1' fails).

Fix: run the pilot form decision first on local Qwen (0 USD) to get real call and token counts per variant, price them
at the pinned model's published rates, and put that table in the protocol. Choose the form from the ladder before any
paid send. Cap the pilot at a stated USD amount (as the sealed note's section 8 did) and say what happens if it binds.

### F23 (minor). Pilot songs and the T3' retest are not on the withheld set, but their briefs share the author.

Dev briefs and main briefs share author and style. Leakage of tuning is limited, but if the form, guards or flags are
changed after the pilot, the pilot is a tuning set.

Fix: list which settings may change after the pilot (form only, by the ladder) and which may not.

### F24 (major). Listening part A conditions on both songs passing.

Targets section 7 "Listening ... Part A: 20 P vs T pairs where both songs are acceptable".

Selecting on both acceptable is selection on an outcome. If T rescues weak briefs, the selected pairs differ in kind
between arms. One owner listener, 20 pairs, is also too small to support any reading.

Fix: keep it, but label it "conditional on both passing", report how many pairs qualified per brief stratum, and never
cite it in the abstract.

### F25 (minor). The no-participant rule limits any listener primary.

Not a flaw in B2, which keeps listening optional, but a reviewer will ask why a music study has no listener outcome.
The project rule is no human-participant study. The paper must say so and say what that rules out.

## 6. What the exploratory vs confirmatory label changes

- Exploratory (current): intervals only, no verdict words, no power claim, no "prove". Funding triggers can be looser.
  The paper is a feasibility and effect-size estimate. Most venues will accept it as a workshop or short paper.
- Confirmatory: needs one primary hypothesis with direction and delta, alpha, power at a stated d, registration on an
  outside registry (for example OSF) before the pilot's main block, analysis code frozen by hash, and the guard list
  frozen by someone blind to the tools. F1, F2 and F3 must be fixed first or the confirmed claim will be circular.
- Either way, the B2 reading rule (section 4) already acts as a test; choose one label and write the abstract to match.

## 7. Three changes that most raise publishability

1. **Break the circularity (F1, F6, F7).** Guards drawn only from metrics no tool reports, a published zero-overlap
   check, and neutral check-draft wording.
2. **Add the P+ control (F2, F8).** Plan-only with the same validator feedback as plain follow-up turns and the same turn
   cap. Then T vs P+ is the tool effect and P+ vs P is the feedback effect. Three arms at n of about 60-80 briefs each is
   worth more than two arms at 130-150.
3. **Replace the 140-window conjunction primary (F3, F14).** Primary: per-song share of windows accepted, paired by brief,
   with a stated smallest difference of interest and an equivalence reading; whole-song acceptability as the key
   secondary.

## 8. Alternative primary outcomes and their cost

| Option | What it measures | Strengths | Weaknesses | Cost |
|---|---|---|---|---|
| A. Window acceptance share per song (F3) | reliability, finer grained | more power from the same songs; no new spend | still validity, still circular if validator offered | 0 USD extra; oracle change in NE5 |
| B. Brief-adherence score from features no tool computes | does the song follow the brief (section lengths, requested register, density curve, instrument roles) | objective, tool-blind if the feature list is frozen first and checked for overlap | needs NE3 briefs that ask for checkable features; validity of each feature must be argued | 0 USD API; about 1-2 engineering features plus goldens |
| C. Structural fidelity to the planned form | sections, bars, cadences at section ends, repeated material where the plan repeats | objective, musical rather than syntactic | the fullsong route fixes the form, so fidelity is near ceiling unless the model plans the form | 0 USD API; needs the route to let the model plan sections |
| D. Blinded pairwise preference, pre-set listener panel | perceived quality | answers "improve songs" directly | conflicts with the standing no-participant rule; needs an owner decision, ethics wording, a fixed panel, randomised excerpts and an answer key outside the folder | outside the 400 USD API budget; for example 5 listeners x 40 pairs x about 1.5 min = about 5 listener hours plus setup |
| E. LLM judge preference | judged quality | cheap, scalable | same model family as the generator; known judge biases; reviewers discount it | small API share; must be a separate cap |

Recommended: A as primary with B as the key secondary, both tool-blind by a published overlap check. D only if the
owner changes the participant rule; then it should be the primary of a separate, later study.
