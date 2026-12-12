# E5 trace, engineering and Codex half: counts (engineering review lane, 2026-12-12)

Static work. No ledger edits and no ids allocated: every CAP and R8 id below is a DRAFT for the owner (steer.md 11.7.128). Inputs: review/discovery 86870ab9e closing-tally (eng-crosswalk-keyed, eng-research-keyed, eng-joint-capabilities, eng-e3-destinations, rule8-ids at 596f96d92 as the engineering rule-8 base), main a83bbcbd9 ledger (no PG allocations on main yet), research/paper aa678e604 (c-features-A..F, e5-trace.tsv with the 680 "passed: needs a rule-8 id" units), Codex sample reader-receipts/codex-closing-capability-sample-001.tsv.

## Files

| file | content |
|---|---|
| e5-trace-eng.tsv | one row per engineering/Codex unit of class a, b:id, b:new and c (3,591). Named -eng so research's e5-trace.tsv (synced here from research/paper) is not overwritten |
| capability-regroup.tsv | every joint b:new unit: old group, new group under the Codex rule, where the ask lands (CAP, R8, PG/DRAFT or pending MG), reason |
| c-allocation-draft.tsv / .md | DRAFT backlog entries: CAP capability features and R8 rule-8 entries, AC rows with planted failure and test name; research C features deduplicated (table in .md) |
| e5-c-destinations.tsv | the 58 class-c units with their destination (e3 method) |

## Regrouping (Codex 11.7.127 item 4)

Rule: one capability = one action family on one artifact for one actor, in one risk class. Artifact = the ask's own artifact (its identity word inside the old product family; generic words such as report, screen, output, cli are not identities), not the 57 keyword families. Action family = the canonical verb's family (present, measure, guard, persist, create, interact; verbs outside those stay their own family). Provider, resend, spend, consent, egress, cloud, network, budget and API actions move to the privacy/provider/consent/spend class (22 asks). The 8-row ceiling still splits. No grouping by shared words alone.

| | engineering | research | joint | new-work |
|---|---|---|---|---|
| old (eng-merge-counts.md) | 355 | 223 | 491 | 337 |
| **new (this rule)** | **1184** | **770** | **1869** | **1256** |

- New-work = groups of the 1,681 asks that rule8-ids.tsv puts in total (a) (no existing MG); engineering-side 558, research-side 736. Groups made only of new asks inside the all-asks grouping: 1044.
- Of the joint groups, 187 are privacy/provider/consent/spend.
- Why the count rises: the keyed asks name 1,449 distinct artifacts for 2,821 asks. Under the strict rule most groups hold 1-2 AC rows. An artifact alias pass (same screen or file under two names) would lower it; that is a semantic step, not done here.
- 104 of 3,481 unit rows keep their old grouping exactly; the rest change by artifact, by action family or by risk class (reasons per row).
- Scope: oa.py console encoding (R-IDEA-7831:res1) is research tooling and goes to the research ledger (RP-254), not a capability.

### Codex sample 001: every challenge, where it lands now

| sample row | old group | verdict | new groups | lands in |
|---|---|---|---|---|
| eng-joint-capabilities.tsv:152 | mgl diagnostics: compare/express/group/keep/lint (part 2 of 5) | split | 7 | CAP-0322, CAP-0327, CAP-0330, MG-806, R8-204, R8-206, R8-209 |
| eng-joint-capabilities.tsv:301 | performance report: measure/profile/record/rerun/restrict (part 2 of 3) | split; cross-capability | 5 | CAP-0652, CAP-0654, CAP-0658, MG-1009, MG-1096 |
| eng-joint-capabilities.tsv:84 | candidate chooser: salvage/separate/show (part 5 of 7) | split | 7 | CAP-0173, CAP-0180, CAP-0185, R8-083, R8-087, R8-090, R8-091, R8-092 |
| eng-joint-capabilities.tsv:128 | harmony analysis report: show (part 4 of 5) | split | 6 | MG-1049, MG-808, R8-159, R8-160, R8-162, R8-163, R8-169 |
| eng-joint-capabilities.tsv:272 | experiment record: rerun/rescore/resume (part 7 of 11) | split; risk | 6 | CAP-0050, CAP-0550, CAP-0553, CAP-0572, CAP-0583, MG-813 |
| eng-joint-capabilities.tsv:279 | export_report.json: compare | narrow | 1 | PG-05 |
| eng-joint-capabilities.tsv:437 | mg_ledger output: add/cite | split | 2 | CAP-1067, CAP-1068 |
| eng-joint-capabilities.tsv:311 | render output: refuse/render/show/warn | split | 3 | CAP-0684, CAP-0685, R8-404, R8-405 |
| eng-joint-capabilities.tsv:31 | send preview: measure | scope mismatch | 1 | CAP-0064 |
| eng-joint-capabilities.tsv:481 | rhythm report: separate/show/tolerate/type (part 3 of 3) | split | 6 | CAP-1202, CAP-1204, CAP-1208, CAP-1211, CAP-1213, CAP-1214, R8-542 |
| eng-joint-capabilities.tsv:470 | revision diff screen: check/compare/keep/measure (part 1 of 2) | split | 4 | CAP-1180, CAP-1183, MG-1104, R8-535, R8-536 |
| eng-joint-capabilities.tsv:88 | cli command output: re/search/show (part 2 of 3) | split | 3 | CAP-0190, DRAFT-02a, MG-1054, MG-787, MG-799, R8-098, R8-099 |
| eng-joint-capabilities.tsv:258 | adherence report: add/check | partial | 2 | CAP-0530, CAP-0531 |
| eng-joint-capabilities.tsv:366 | revision diff screen: show | scope mismatch | 1 | MG-775 |
| eng-joint-capabilities.tsv:375 | candidate chooser: re/rebase/refuse/restore/search/show/skip/unify (part 2 of 2) | split | 8 | CAP-0835, CAP-0836, CAP-0838, CAP-0841, CAP-0842, CAP-0843, R8-447, R8-449 |
| eng-joint-capabilities.tsv:236 | start screen: keep/match/measure/reopen/show (part 2 of 2) | split | 4 | CAP-0494, CAP-0496, MG-1068, MG-1077, R8-334 |
| eng-joint-capabilities.tsv:385 | experiment record: mark/measure/pin/port/recompute/record (part 3 of 7) | split | 7 | CAP-0861, CAP-0863, CAP-0868, CAP-0874, CAP-0882, CAP-0888, MG-1059 |
| eng-joint-capabilities.tsv:8 | export screen: realise | narrow | 1 | CAP-0015 |
| eng-joint-capabilities.tsv:443 | motif report: measure/require/separate (part 2 of 3) | split | 6 | CAP-1092, CAP-1093, CAP-1095, MG-792, R8-516, R8-517, R8-519 |
| eng-joint-capabilities.tsv:191 | proposal screen: keep/load/mark/navigate/preview/quantize (part 3 of 6) | split | 6 | CAP-0398, CAP-0400, CAP-0403, CAP-0406, MG-1141, R8-259, R8-260 |
| eng-joint-capabilities.tsv:97 | daw roundtrip report: resolve/show/warn (part 2 of 2) | split | 5 | CAP-0200, CAP-0201, MG-1039, MG-1089, MG-774, R8-111 |
| eng-joint-capabilities.tsv:212 | revision history: keep/land/meet/move/preview/promote (part 3 of 6) | split | 5 | CAP-0429, CAP-0432, DRAFT-PROTECTED-TRACK-DIFF, R8-287, R8-288, R8-292 |
| eng-joint-capabilities.tsv:23 | adherence report: price | narrow | 1 | CAP-0044 |
| eng-joint-capabilities.tsv:298 | oa.py: fix | scope classification | 1 | RP-254 |
| c-features-A.tsv:2 | CA-001 extends PG-27: onset-alignment coordination metric | fixture condition | 1 | CAP-1022 |
| c-features-A.tsv:38,39,40,41,42 | CA-012 Metric confidence and uncertainty reporting | conflicting predicates | 4 | CAP-1036, CAP-1040, CAP-1041, CAP-1042 |
| c-features-A.tsv:4 | CA-003 extends PG-24: per-track chord_tone_ratio | narrow | 1 | CAP-0965 |
| c-features-A.tsv:8 | CA-007 extends PG-19: event-run copy-overlap screen | fixture scope | 1 | CAP-1111 |
| c-features-B.tsv:32,33,34,35,36,37,38 | CB-006 Provider call records, fallback and outage handling | split; risk | 7 | CAP-0050, CAP-0052, CAP-0061, CAP-0119, CAP-0547, CAP-0582, CAP-0746 |
| c-features-B.tsv:134,135,136 | CB-023 Lab promotion review records | split decisions | 3 | CAP-0616, CAP-0617, CAP-0671 |
| c-features-B.tsv:137,138,139,140,141 | CB-024 Reproduction and determinism arms | split; risk | 5 | CAP-0557, CAP-0689, CAP-0769, CAP-0770, CAP-0813 |
| c-features-B.tsv:73,74,75,76,77,78 | CB-012 Analysis step time bounds under load | split | 6 | CAP-0570, CAP-0572, CAP-0626, CAP-0627, CAP-0628, CAP-0888 |
| c-features-C.tsv:6,7,8,9 | CC-005 MGL plan header fields: style, genre, declared constraints and compact form | split; risk | 5 | CAP-0265, CAP-0370, CAP-0828, CAP-0921, CAP-1086 |
| c-features-C.tsv:45,46,47,48,49 | CC-013 Expression, automation and humanised timing | split | 5 | CAP-0248, CAP-0258, CAP-0922, CAP-1146, CAP-1207 |
| c-features-C.tsv:39,40,41,42,43,44 | CC-012 Section transitions: devices, window length and on/off switch | shared family; separate AC | 6 | CAP-0290, CAP-0483, CAP-1131, CAP-1188, CAP-1236, CAP-1237 |
| c-features-C.tsv:27,28,29,30 | CC-009 MGL voicing, follow and section overrides realised in notes | fixture weakness | 3 | CAP-0321, CAP-0964, CAP-1075 |
| c-features-D.tsv:93,94 | CD-044 Independent checkers of engine output | fixture weakness | 2 | CAP-0959, CAP-1104 |
| c-features-D.tsv:2,3 | CD-001 Export songs as format-0 and production MIDI | fixture weakness | 2 | CAP-0218, CAP-0233 |
| c-features-D.tsv:83,84,85,86 | CD-040 Hash manifests for study files and corpora | split | 4 | CAP-0568, CAP-0743, CAP-0865, CAP-0898 |
| c-features-D.tsv:56,57 | CD-028 Screen melodies for near-copies and memorised themes | mismatched planted failure | 2 | CAP-1111, CAP-1113 |
| c-features-E.tsv:108,109 | CE-029 Album and autonomous loop screens | split | 2 | CAP-0162, CAP-0455 |
| c-features-E.tsv:37,38,39,40,41,42 | CE-008 CLI-GUI parity for export, render and song creation | split; risk | 6 | CAP-0587, CAP-0684, CAP-0690, CAP-0726, CAP-1177, CAP-1196 |
| c-features-E.tsv:117 | CE-037 extends PG-47: RNG streams stable under track renames | fixture missing | 0 | no units (CE-037 has no unit ids in c-features-E) |
| c-features-E.tsv:47,48,49,50 | CE-010 CLI option and error handling | split | 4 | CAP-0189, CAP-0511, CAP-0531, CAP-0537 |
| c-features-F.tsv:158 | CF-051 Versioned documentation library (parked until next release candidate) | fixture weakness | 1 | CAP-0670 |
| c-features-F.tsv:97,98 | CF-034 Build job limits and shared compiler cache | split | 3 | CAP-0545, CAP-0632, CAP-0683 |
| c-features-F.tsv:94,95 | CF-032 Extension isolation and manifests on macOS and Linux | risk; fixture weakness | 2 | CAP-0710, CAP-1251 |
| c-features-F.tsv:28,29,30,31 | CF-006 Preflight token estimate and reservation guards | keep spend boundary; split outputs | 4 | CAP-0033, CAP-0134, CAP-0135, R8-050 |

Narrow, partial and scope-mismatch rows: the AC rows of CAP-0015 (realise with zero provider contacts), CAP-0044 (zero dry-run sends), CAP-0064 (operator payload report, not the send-preview screen) and CAP-0530/0531 (tempo takes effect; dry/real parity) carry the sharpened acceptance and planted failure. export_report.json compare lands in PG-05 and the researcher false-refusal row in pending MG-775 (amendment), where the same notes apply. Research C-feature fixture challenges (CA/CB/CC/CD/CE/CF rows) are research's to sharpen; their units are regrouped here by the same rule.

## E5 trace counts (e5-trace-eng.tsv, 3,591 units)

| trace | units | distinct targets |
|---|---|---|
| traced to an existing MG | 1494 | 552 MG ids |
| traced to PG-allocated (PG 56, DRAFT 271; none allocated on main yet, so PG-nn / DRAFT ids) | 327 | 84 groups |
| rule-8 draft (R8) | 827 | 533 R8 ids |
| C-draft (CAP) | 889 | 582 CAP ids |
| research RP | 54 | 14 RP ids |
| untraced | 0 | - |
| remaining c | 0 | - |

- Existing-MG splits as: a 883 (to the MG it covers), b:id on pending items 169, b:new amendments to pending items 437 (rule8-ids total d, including pending-a AM rows), c 5.
- research RP: 29 evidence-only b:new (RP from research's e5-trace where linked, else by reason) and 25 c rows. The 5 owner-decision evidence-only units are in PG-01/PG-02.
- record/r units that map to main features: 0. The 1,545 engineering/Codex r units name RP ids (1,378) or are r-pending (167); they are research's half and are in research's e5-trace.tsv.

## Missing ids (need allocation, owner approval pending)

| draft | ids | notes |
|---|---|---|
| CAP (option C capability features) | **1275** | 1256 new-work groups + 18 c residual groups (RS-001..RS-024) + 1 research C feature with units outside the joint asks (CC-007). Source: eng 538, research 699, joint 38 |
| R8 (rule 8, additions to passed MGs) | **1032** | engineering-only 530, research-only 493, shared 9 |

R8 detail: 766 keyed asks from rule8-ids.tsv total (b) (761 joint b:new asks plus 5 lead-added: SB-22, SB-24, GUI-1..3) grouped by the same capability rule, plus the unkeyed rows grouped by passed MG and action family: 6 engineering b:id rows, research's 680 b:id units (283 MGs) and the lead's run-all ask (R8-1005, extends MG-950 `mg_evidence run-all`: refuse a live dependency closure when the entry declares no new CLI run and a dependency has no committed result; planted E39-style entry with an uncommitted dependency must start no sub-run). rule8-ids.md forecast 177 ids at family level; the one-artifact rule gives more. If the owner lets a rule-8 addition ride inside a new CAP of the same capability, the R8 count falls.
