# B60: discussion section draft, "What we learned and what comes next" (outcome-free frame)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Nothing was built, run, sent or committed. No
existing file was edited. No sealed-set path was opened, listed or searched.

**Outcome-blind.** This draft states no RC1 registered-entry outcome, estimate, interval, p, rank or count taken from a
result. Where a result is needed it holds a `[slot: …]` placeholder. Post-RC1 exploratory lines that research has
already ruled (T1 re-report, rulings §36 ruling 3; T2, §55 and §56) are named by ruling number only. Their values are
not restated. E32's corrected-build re-analysis value (§29) and E52's cluster count (§38) stay in their rulings.

## 0. Sources and placement

Read:
- `docs/lab/paper/manuscript.md` (current working tree): Sections 6-10, for numbering and style.
- `rulings-2026-12-10.md` §21, §25, §29, §36 (head), §38, §42 (as cited), §46, §49, §56.
- agents-1210b: b38 (E31 paper impact), b40 (A-D reuse and lesson crosswalk L01-L53), b42 (owner decisions, head),
  b44 (patch queue rows Q66 and K5), b46 (limitations draft), b47 (400 USD preregistration draft, as it stands),
  b51 (results skeleton, head), b54 (red team of b47). b58 was not read; if it exists, its dispositions override the
  b54 lines quoted in 11.4.

Proposed placement: a new `## 11. What we learned and what comes next`, after Section 10 and before the
reproducibility statement. It does not repeat the limitations: it points to Section 8.3 (b46 items 1-30) by item
number. It does not repeat Section 9; 11.5 adds only the forward-looking items.

Three things for the lead before use:
1. **Design mismatch.** Manuscript Section 10.3 still describes the earlier 400 USD design (F1/F2, scoped
   regeneration, CS-1/CS-2/CS-11). b47 drafts a different main question (read-only song tools, arms P, P+, T), which is
   b42 decision 1, still open. 11.4 below is written conditionally on that decision and carries a slot for it. It and
   Section 10.3 must be aligned in one pass (b44 Q66).
2. **C18 scope (b44 K5, open).** 11.2 uses the scoped wording K5 suggests: C18's coherence contrast (C18-R2) and its
   shared-bible comparison were not evaluated in RC1; E32 bears on the duplicate guard (C18-R4) only. If research rules
   K5 differently, change the two sentences marked K5.
3. **b47 status.** b47 is a draft with open owner markers and an unanswered red team (b54: 2 blockers, 10 majors,
   13 minors). 11.4 describes design intent only and names the open findings. Nothing in it should be read as the
   frozen protocol.

---

## 1. Draft text

## 11. What we learned and what comes next

This section sets RC1 against what it was built to show. It names what RC1 could not show and why, what running it
taught us about the process, and how the planned 400 USD study is built to avoid those gaps. Its findings are about
design and process. None of them is evidence about the music, and none depends on an RC1 result.

### 11.1 What RC1 was built to show

RC1 ran the registered Round 6 entries on one frozen build. It registered 42 offline entries, 17 of them with a
registered primary contrast, and two paid lines (RP-031 and the paid supplement). The owner ruled before the runs
ended that every RC1 result is exploratory (Section 6.1). RC1 was meant to give first estimates for the claims in
Section 7.2, and to test whether the registered pipeline could carry an entry from frozen build to recorded result
without hand repair.

**[slot: one sentence on the second aim, from SLOT C: how many registered entries reached a recorded result, how many
ended not run or not estimable, and how many needed a disclosed deviation; denominators from the run list.]**

**[slot: one sentence on the first aim, from SLOTS E-G: which claims received an exploratory estimate, named by claim
id only; no direction, no grade.]**

### 11.2 What RC1 could not show

Three registered entries could not give the reading they were registered for. Each failed in a different way, and each
way calls for a different response.

**The album claim (C18).** E31 was the only registered route to C18's coherence contrast (C18-R2). On the frozen build
its primary had no source: the command it needed did not exist, and its primary was declared not estimable before the
run. Two of its arms realise the same songs on that build, so the registered shared-bible comparison could not be
produced at all. A fault in the entry's own script, on record before the freeze but not carried into the entry text,
left one more secondary without a source (Section 8.3, items 6, 15 and 26). C18's coherence contrast and its
shared-bible comparison were therefore not evaluated in RC1. [K5] E32 bears on the duplicate guard (C18-R4) only. This
is a readiness failure: the entry was registered against a build that could not run it. Not evaluated is not refuted;
RC1 says nothing for or against C18-R2.
<!-- source: rulings §42, §46, §49; b38 §0-§1; b40 E31 row (class C), L39-L41; b44 K5 -->

**An under-clustered entry (E52).** E52's registered validity guard refused its method, because the data had fewer
clusters than the method's validated minimum. The guard worked as designed. A re-analysis would need a method the
registry did not validate for these data, so it would be a new analysis, not the registered one; none is made inside
RC1, and no estimate is reported. This is a design failure: nothing checked the method's minimum against the planned
data before the entry was sealed. **[slot: E52 status and cluster count, from the result file, as ruled in §38.]**
<!-- source: rulings §38; b40 E52 row (class C), L29; b46 item 14 -->

**A code fault in a registered method (E32).** E32's frozen run stopped when its analysis wrote a non-finite threshold
that the output writer refuses. The threshold itself was a registered candidate value, so the registered analysis was
well defined; only the written form failed. The analysis step alone was re-run on the frozen run's hash-checked
records with a corrected writer, under an owner-approved deviation (item 46), and is reported beside the frozen record,
never as a frozen-build result. A later exploratory rerun after a Round 8 fix to the album route is planned under
fixed conditions. E32 part 2 was declared not run before the freeze (item 29). This is an implementation failure, and
it was the only one of the three that a corrected build could repair without changing the analysis.
**[slot: E32 in its lines, from SLOT E and SLOT H as ruled in §29: frozen status; corrected-build re-analysis result;
exploratory rerun status ("not run" if it has not run).]**
<!-- source: rulings §25, §29 (including its correction note); deviations items 29, 46; b40 E32 rows -->

**Arms that did not run.** The questions that would most test the system's design (plan against direct notes, roles
against one agent at matched budget, tool-grounded diagnosis, a matched model comparison) were not part of RC1 apart
from the paid supplement's arm C against arm D (Section 10.1). Two entries kept sealed (E43, E63; OD-R8-1) did not run
by design. **[slot: from SLOT H, every other entry or part that did not run, with its reason.]**

### 11.3 What the process taught

We kept a list of 53 process lessons from the RC1 and post-RC1 lines and traced each one to a requirement (an
engineering id, a named design row, a standing rule, or none). The lessons fall into six groups. They are facts about
how the runs were prepared and carried out. They say nothing about what the runs found.
<!-- source: b40 §6 (L01-L53), §6.6 counts -->

1. **Readiness must run every arm on the exact build.** One registered primary lacked its command on the frozen
   build, one registered arm pair was equal by construction, and one script fault was on record before the freeze but
   reached no readiness list. No readiness step ran every arm end to end or checked that registered arms differ.
   <!-- b40 L39, L40, L41; rulings §49 -->
2. **Check each method's limits before sealing, and test labels against the primary source.** One entry's method
   needed more clusters than its data could give (E52). One output writer refused a non-finite value (E32). The
   statistics library computed Newcombe's method 8 under the label "method 10", and the oracle meant to check it
   repeated the same formula, so neither could catch it. No registered entry used that function; the one affected
   post-RC1 interval (T1) was re-reported under rulings §36, ruling 3.
   <!-- b40 L26, L28, L29; rulings §36, §38 "§36 update" -->
3. **Route and spend safety need tests, not trust.** A dry-run option still sent requests, a mock option built the
   real adapter, exit 0 did not mean the song was whole, and one plan-token limit was tied to another so raising one
   moved both.
   <!-- b40 L01, L02, L10, L11-L13 -->
4. **Drivers are part of the protocol.** Pinned drivers were replaced after two protocols froze. A key-switch matcher
   missed one form of credit refusal, and the driver then went on row by row. An empty spend read ended a driver as if
   the study were over. A process check matched another slot's binary. Repeated attempts overwrote one folder. A batch
   was reported "complete" without its planned row range, and the line was then closed at the launched range rather
   than extended after its result was seen (rulings §56).
   <!-- b40 L16, L17, L22-L25; rulings §31, §56 -->
5. **Outcome-blindness needs plumbing.** The operator log printed result fields beside process fields. Some corpus
   censuses were known before analysis. Several counting and field rules were settled during the runs, before the
   values they govern were read (Section 8.3, item 18).
   <!-- b40 L15, L33, L43, L47; b46 item 18 -->
6. **Bundled changes and run order confound.** One post-RC1 line changed several settings at once and cannot isolate
   a cause. In one paid block, effort levels ran in sequence, so drift is confounded with effort. Album briefs built
   from shared songs are not independent units.
   <!-- b40 L35, L36, L38 -->

Of the 53 lessons, **[slot: count with an allocated engineering id at the time of writing; b40 gave 12]** have an
engineering id and **[slot: count still with no requirement; b40 flagged 9]** still have no requirement of any kind.
A lesson counts as addressed only when a named check exists and has passed, not when a rule is written.

### 11.4 How the 400 USD study is built to answer what RC1 could not

**[slot: owner decision on the study's main question and arms (b42 decision 1), with date and EST time. The text
below assumes the recommended option: read-only song tools against feedback-only, three arms. If the owner chooses
otherwise, this subsection is rewritten from the chosen design.]**

The study is planned, not run. Its protocol is a draft and is not frozen. It does not answer RC1's open questions
directly: it does not test the album claim, plan against direct notes, roles, or model differences (Section 10.3). What
it takes from RC1 is design. Each gap or lesson above maps to a rule in the draft:

| RC1 gap or lesson | How the draft responds |
|---|---|
| Arms equal by construction; a primary with no source (11.2, C18) | Before the pilot, every arm runs end to end on the exact study build through the outcome checker, and a hash test shows the arms' requests differ only where the design says; a missing field blocks the pilot. |
| A method's minimum not checked against n (11.2, E52) | Each interval method's minimum is checked against the smallest fundable n before sealing. |
| A method mislabelled (11.3, item 2) | The paired binary interval is Newcombe's method 10, checked against published rows before use, with method 8 beside it; the analysis waits until the fixed function passes those rows. |
| Research-written material (Section 8.3, item 3) | Briefs are drawn from a published grid of structured values by a recorded random draw; no free text is written. A separate custodian holds the sealed briefs; the analyst sees none until the main block ends. |
| Bundled changes (11.3, item 6) | Three arms split the bundle: plan only, plan with validator feedback, and plan with read-only tools and an on-demand check, at the same turn cap. |
| Drivers replaced after freeze (11.3, item 4) | Every driver and script is pinned by hash; a change needs a dated deviation entry. |
| Outcome-informed extension (rulings §56) | No interim analysis; n is fixed once, by sign-free pilot triggers, before the main set opens. |
| Result fields in the operator log (11.3, item 5) | The operator log prints process fields only, with a test that greps for result field names. |
| Non-independent units (11.3, item 6) | One brief is the unit; windows, repairs and files are nested in it. |
| Provider stops and key switches (Section 8.3, item 23) | A frozen classifier separates provider-side from model-side stops; a provider-side stop is rerun once as the same cell, with an attempt-1 analysis beside it. |

An independent red team of the draft found open problems that must be settled before the freeze. The two blockers
are that a single per-song spending cap would stop mostly the costliest arm and count those stops as failures, and
that the primary outcome mixes first-attempt acceptance with what happens to later windows after a failed one. The
majors include result categories that the planned n can rarely reach, unequal check opportunities between the two main
arms, timeouts that model behaviour can cause being treated as provider faults, a preregistration held only in a
private repository, and undefined "process fields" that could leak outcomes to the operator. **[slot: disposition of
each red-team finding at freeze (fixed, changed, or kept as a stated limit), with counts: 2 blockers, 10 majors, 13
minors.]**
<!-- source: b54 §2-§3 (B1, B2, M1, M5, M7, M9, M10); b47 §10.2, §10.3 -->

Even if it runs as planned, the study answers a narrow question: one model, one route, one four-track template, low
effort, a validity outcome with tool-blind guards, and research-designed briefs drawn from a grid. It measures whether
output is accepted, not whether it is good. **[slot: funding decision (released, or funded with n and number of arms),
with date and EST time.]** **[slot: freeze date and protocol sha256, and where the hash is publicly timestamped, if
anywhere.]**

### 11.5 What this section does not claim

Section 9 lists the claims not made. This section adds:

1. That an entry RC1 could not evaluate (E31's C18-R2 contrast, E52, E32 part 2, E43, E63) is evidence for or against
   its claim. Not evaluated is not refuted.
2. That the E32 re-analysis or any later rerun is a frozen-build result, or confirmatory.
3. That the process lessons in 11.3 say anything about the music, the models or the system's abilities. They are
   about how the study was prepared and run.
4. That a lesson is fixed because a rule is written for it. It is fixed when its check has passed on the build that
   uses it.
5. That the post-RC1 lines (T1, T1b, T2, RR, O and the plan-limit line) are evidence for the paper's claims. They
   were designed or changed after earlier results were known, are exploratory, and serve as design input only (Section
   8.3, item 30; rulings §36 ruling 3, §55, §56).
6. That the 400 USD study will find any difference, or that its design answers the questions in Section 10.1. Its
   design is a plan until it is frozen; its results, if any, will hold for its own briefs, model, route and template.
7. That RC1 data inform the study's expected answer. RC1 may inform cost and mechanics only (Section 10.3, "What RC1
   may inform").

---

## 2. Slot count

| Subsection | Slots |
|---|---:|
| 11.1 | 2 |
| 11.2 | 3 (E52, E32, SLOT H remainder) |
| 11.3 | 2 (lesson counts) |
| 11.4 | 4 (decision 1, red-team dispositions, funding, freeze hash) |
| 11.5 | 0 |
| **Total** | **11** |

All 11 fill after T6 or after the owner's decisions; none needs a value from a result that is not already in a slot of
Sections 6-8. The two lesson-count slots (11.3) can be filled now by the lead from the current id allocation; they are
slots only because allocation is still moving.

## 3. Checks before use

- 11.1 says "17 of them with a registered primary contrast", following manuscript SLOT E ("The 17 entries registered
  as primaries"; m = 17). Confirm against `multiplicity_registry.json` that the 17 are counted over the 42 offline
  entries only.
- 11.2 relies on b46 item numbers (6, 14, 15, 26, 3, 18, 23, 30). If the limitations are renumbered on merge, update
  the cross-references.
- 11.3 group 4 cites the T2 range lesson from §56 as a process fact only; it states no T2 value. Keep it that way.
- 11.4 describes b47 as drafted. If b58 revises the arms, the cap or the primary, update the mapping table and the
  red-team paragraph from b58, not from b54.
- The paper text names agents' files nowhere; sources are in HTML comments only, as in b46.
