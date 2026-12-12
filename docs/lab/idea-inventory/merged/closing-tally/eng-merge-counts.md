# Engineering closing tally: synonym pass, merge and capability grouping (2026-12-11)

Engineering review lane, static work only (steer.md 11.7.105, 11.7.113, 11.7.114: owner decision "C: per capability").
Inputs: review/discovery 042831b8e (eng-crosswalk-dedup.tsv with wave 028, 5,136 units) and the four
eng-bnew-keys files. Research inputs are read from research/paper 5fe066edf (research-current.tsv, bnew-keys-0..5.tsv,
research-features-v2.tsv, pg-overlap.tsv; unchanged since 1e07cafae). Rules: README.md in this folder.

## Files

| file | content |
|---|---|
| eng-crosswalk-keyed.tsv | every dedup row plus `merged_key`; the key fields filled for all 2,438 b:new units (`-` on other classes) |
| eng-research-keyed.tsv | research's 1,280 b:new units with `near_mg` and `merged_key` under the same rules |
| eng-synonyms.tsv | every mapping applied (verb, artifact alias, view/panel/window suffix, action variant, cross-label, cross-side), per side, with units affected and reason |
| eng-capabilities.tsv | engineering capability features under option C |
| eng-research-capabilities.tsv | research capability features under the same rules |
| eng-joint-capabilities.tsv | joint capability features after the cross-side merge |

- **Shard overlap:** `codex-wave-010:158` is in both eng-bnew-keys-c1 (last row) and c2 (first row); the overlap is c1/c2, not
  c2/c3. The c2 copy is kept (actor `system`, artifact `package comparison report`, acceptance names the Qt Test dll);
  the c1 copy had the vaguer acceptance "packaging comparison fails".
- **New since the keyed shards:** `codex-wave-028:62/child` (protected-track diff, drafts-010) came with wave 028. It was
  already keyed in the dedup file and is counted as an amendment to pending MG-1057, as drafts-010 proposes.

## Method

1. **Synonym pass (across labels).** Each action's first verb goes to one canonical verb: record (persist, store, log, write);
   keep (retain, preserve); refuse (reject, block, deny, decline, forbid, prevent, fail); show (display, surface, present,
   expose, print, give, state, report, list, name, publish, return, output); mark (flag, tag, label, highlight, annotate);
   check (verify, validate, test, confirm, audit, assert); detect (recognise, identify, find, spot, catch); separate
   (distinguish, split, "keep ... apart"); measure (count, compute, estimate); and a few more. Object words are singularised
   and articles dropped. Artifacts are lower-cased, hyphen and underscore variants become spaces (file names keep theirs),
   `* view/panel/pane/window` becomes `* screen`, and 23 named aliases (20 applied) join the same artifact under two names (for example
   `adherence report` = `cli adherence output`, `originality report` = `originality_screen.json`,
   `cli seam table output` = `cli lab seam table output`).
2. **Merge (README rule 8).** Units merge only when the canonical action and artifact are equal (labels may differ) **and**
   the preconditions match (both `-`, or at least half their words shared) **and** the acceptance shares at least half its words.
   An equal key with different preconditions or acceptance stays a separate ask with `#2`, `#3`. A second pass merges
   different actions on the same artifact only when the actions share at least 60% of their words and preconditions and acceptance
   match. Each such pass is listed as `action-variant` in eng-synonyms.tsv.
3. **Evidence-only.** 29 engineering b:new units are newly marked `not_a_feature=yes`: study designs, listening and
   protocol procedures, bibliography and history leads, and reruns that cite a result. The 5 owner-decision units were
   already marked. Research's own 208 `yes` markings are kept unchanged.
4. **Amendment or new.** For engineering, an ask is an amendment when any member's crosswalk `candidates_checked` gives a
   nearest MG the verdict `partial` or `covered`. Research units carry no per-MG verdict, so a research ask counts as an
   amendment only when its research-current row names an MG.
5. **Capability (option C).** Capability = class x actor x artifact family. There are 57 families of product nouns, such as
   piano roll screen, scope preview, take history, export_report.json and cli adherence output (fam rules: artifact
   keyword, first match). The label is not used, because it is navigation only.
   - **Class:** privacy, provider, consent and spend asks (label provider-privacy or budget-cost, or a send preview, consent,
     connection, egress, provider call or spend artifact) form their own class and never share a feature with product asks.
   - **AC rows:** each distinct ask is one AC row.
   - **Split:** a capability with more than 8 rows is split into equal parts of at most 8, ordered by verb so each part keeps
     one action family. `split_reason` records this.
   - **Unit ids:** every row lists all its merged keys and unit_ids for Codex's sample.

## Counts

| | engineering | research | joint |
|---|---|---|---|
| b:new units before | 2,438 | 1,280 | 3,718 |
| evidence-only (`not_a_feature=yes`) | 34 (29 new + 5 owner decisions) | 208 (research's) | 242 |
| feature units | 2,404 | 1,072 | 3,476 |
| distinct asks after merge (b:new after) | **1,932** | **895** | **2,821** |
| asks formed by merging two or more units | 178 (650 units) | 134 (311 units) | 312 (967 units) |
| equal key kept apart (`#2`+) | 39 | 8 | 47 |
| cross-label merges / cross-side merges | 0 / - | 1 / - | 1 / 6 |
| asks that amend an existing MG (partial or covered) | **1,036** | 33 (MG named) | 1,069 |
| asks new | **896** | 862 (not traced to MGs) | 1,752 |
| asks touching an allocated group (DRAFT/PG, research same or part-of) | 55 | 50 | 105 |
| asks new and outside allocated groups | 883 (137 with a nearest MG named but no partial verdict) | 819 | 1,697 |
| capabilities before the 8-row split | 187 | 179 | 236 |
| **capability features (option C, at most 8 AC rows)** | **355** | **223** | **491** |
| of which privacy/provider/consent/spend | 37 | 35 | 60 |
| features from split capabilities | 234 | 70 | 347 |
| capability features for new asks only (no amendment, no allocated group) | 199 | 211 | 337 |

## Reading the numbers

- **The 8-row ceiling sets a floor.** 2,821 joint asks at no more than 8 AC rows each need at least 353 features, so all
  joint asks cannot fit Codex's 250-350 range. That range assumed about 1,000 net requirements, but there are 2,821 distinct
  asks.
- **New work only:** once amendments to existing MGs and allocated-group overlap are removed (11.7.113, 11.7.114), the
  new-work queue is 337 joint capability features, inside the range. The 1,069 amendment asks go to their nearest MGs as AC
  additions or new ids under cycle-time rule 8. Nearest MGs are listed per capability.
- **Research comparison:** research's own C grouping (11.7.118, research/paper 5fe066edf) merges its units into 812 net
  behaviours and 240 features. This pass finds 895 asks and 223 features with stricter word-overlap merging and a different
  family split. The two results agree at feature level within about 7%.
- **Cross-side merges are few (6).** The two sides word their actions and artifacts differently. A capability family
  shares both sides in 273 of the 491 joint rows, so most overlap is at capability level, not ask level. Codex's sample should
  test for asks that merge too little within those shared rows.
- **Limits of this pass:**
  - The merge test is word overlap, not a reading of each pair, so some synonymous asks under different wording survive as
    separate asks.
  - The 3-hour limit is not estimated per feature; only the 8-row ceiling is applied.
  - Test names per AC row are assigned at specify time; each row's acceptance is its oracle.
  - When one constituent case fails, the actual feature gate result is kept (a process rule, not counted here).
