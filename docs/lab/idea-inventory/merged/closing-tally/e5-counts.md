# E5 trace, engineering and Codex half: counts (engineering review lane, 2026-12-12)

Static work. No ledger edits and no ids allocated: every CAP and R8 id is a DRAFT for the owner (steer.md 11.7.128). Inputs: review/discovery aa178cc2f closing-tally (eng-crosswalk-keyed, eng-research-keyed, eng-joint-capabilities, eng-e3-destinations, rule8-ids at 596f96d92), main a83bbcbd9 ledger (no PG allocations on main yet), research/paper ba06b4e05 (c-features-A..F; e5-trace.tsv with the 680 "passed: needs a rule-8 id" units), Codex samples reader-receipts/codex-closing-capability-sample-001.tsv and codex-rule8-sample-010.tsv.

## Files

| file | content |
|---|---|
| e5-trace-eng.tsv | one row per engineering/Codex unit of class a, b:id, b:new and c (3591). Named -eng so research's e5-trace.tsv here is not overwritten |
| artifact-aliases.tsv | every raw artifact string (with its old family) mapped to a product artifact, with the reason |
| capability-regroup.tsv | every joint b:new unit: old group, new group, where it lands (CAP, R8, PG/DRAFT, pending MG or covered), reason |
| c-allocation-draft.tsv / .md | DRAFT backlog entries: CAP capability features and R8 rule-8 entries, AC rows with planted failure and test name; research C features deduplicated |
| e5-c-destinations.tsv | the 58 class-c units with their destination (e3 method) |

## Regrouping (second pass, product artifacts)

One capability = one actor + one product artifact + one action family, in one risk class, filled up to 8 AC rows. Product artifacts are those a musician or operator sees (artifact-aliases.tsv: the raw strings map to 45 product artifacts; the 6 action families are present, measure, guard, persist, create, interact). Splits only for: more than 8 AC rows; the privacy/provider/consent/spend class; different actors; a Codex sample challenge (MGL diff, expression and migration; unlabeled versus declared hook, literal versus transformed recall; first-song flow; DAW checklist; evidence integrity checks; bench reruns to experiment recovery; voice leading and interval metrics apart from key details).

| | engineering | research | joint | new-work | R8 |
|---|---|---|---|---|---|
| old (eng-merge-counts.md, rule8-ids.md) | 355 | 223 | 491 | 337 | 177 (forecast) |
| first pass (aa178cc2f, raw artifacts) | 1,184 | 770 | 1,869 | 1,256 | 1,032 |
| **second pass (this)** | **538** | **385** | **742** | **562** | **778** |

New-work = groups of the asks that rule8-ids.tsv puts in total (a), no existing MG (engineering-side 312, research-side 377).

### Why new-work stays above 250-350

The floor at 8 AC rows is 1,680 / 8 = 210. Codex's range implies about 5-7 rows per feature; here the average is 3.0. Unsplit groups by size: 1:220, 2:86, 3:54, 4:40, 5:26, 6:19, 7:14, 8:8. The extra groups come from three real splits, not from artifact names:

- **actor**: system, operator, musician and researcher asks on the same artifact are separate features (rule).
- **action family**: six families; a single "show" ask and a single "refuse" ask on one artifact stay apart.
- **risk class**: provider/spend/consent asks leave their product artifact.

| product artifact | new asks | features | actors | families | privacy-class features |
|---|---|---|---|---|---|
| experiment runner (mg_evidence) | 149 | 41 | 4 | 6 | 12 |
| song workspace | 133 | 31 | 4 | 6 | 7 |
| MGL plan and diagnostics | 125 | 29 | 4 | 6 | 3 |
| evaluation: metric catalog and calibration | 100 | 28 | 4 | 6 | 1 |
| studio window | 107 | 26 | 4 | 6 | 5 |
| piano roll | 111 | 21 | 3 | 6 | 2 |
| lab tool (studio lab) | 78 | 21 | 4 | 6 | 1 |
| studio song CLI | 61 | 21 | 4 | 6 | 1 |
| exported MIDI or package | 73 | 20 | 4 | 6 | 1 |
| role orchestration | 48 | 19 | 4 | 6 | 4 |
| performance bench | 29 | 18 | 4 | 6 | 4 |
| user documentation | 36 | 17 | 4 | 6 | 1 |
| proposal review | 37 | 15 | 3 | 6 | 3 |
| audio render and preview | 50 | 15 | 3 | 6 | 1 |
| album | 35 | 14 | 4 | 6 | 0 |

Reaching about 300 would need coarser action families (for example read: present+measure; check: guard; change: create+interact+persist), which this pass measured at about 470, or merging the system actor into the operator; both conflict with sampled challenges (salvage versus show, rebase versus dedup) and with the actor rule, so they are left to the owner.

### Codex sample 001: every challenge, where it lands now

| sample row | old group | verdict | new groups | lands in |
|---|---|---|---|---|
| eng-joint-capabilities.tsv:152 | mgl diagnostics: compare/express/group/keep/lint (part 2 of 5) | split | 6 | CAP-0103, CAP-0107, CAP-0110, MG-806, R8-046, R8-047, R8-052 |
| eng-joint-capabilities.tsv:301 | performance report: measure/profile/record/rerun/restrict (part 2 of 3) | split; cross-capability | 4 | CAP-0296, CAP-0313, CAP-0315, MG-1009, MG-1096 |
| eng-joint-capabilities.tsv:84 | candidate chooser: salvage/separate/show (part 5 of 7) | split | 4 | CAP-0135, CAP-0136, CAP-0137, R8-072, R8-075, R8-121 |
| eng-joint-capabilities.tsv:128 | harmony analysis report: show (part 4 of 5) | split | 3 | MG-1049, MG-808, R8-095, R8-099, R8-105 |
| eng-joint-capabilities.tsv:272 | experiment record: rerun/rescore/resume (part 7 of 11) | split; risk | 2 | CAP-0039, CAP-0296, CAP-0297, MG-813 |
| eng-joint-capabilities.tsv:279 | export_report.json: compare | narrow | 1 | PG-05 |
| eng-joint-capabilities.tsv:437 | mg_ledger output: add/cite | split | 2 | CAP-0517, CAP-0520 |
| eng-joint-capabilities.tsv:311 | render output: refuse/render/show/warn | split | 3 | CAP-0266, CAP-0267, R8-186, R8-187 |
| eng-joint-capabilities.tsv:31 | send preview: measure | scope mismatch | 1 | CAP-0042 |
| eng-joint-capabilities.tsv:481 | rhythm report: separate/show/tolerate/type (part 3 of 3) | split | 5 | CAP-0412, CAP-0415, CAP-0479, CAP-0480, CAP-0481, R8-264 |
| eng-joint-capabilities.tsv:470 | revision diff screen: check/compare/keep/measure (part 1 of 2) | split | 4 | CAP-0471, CAP-0546, MG-1104, R8-238, R8-290 |
| eng-joint-capabilities.tsv:88 | cli command output: re/search/show (part 2 of 3) | split | 3 | CAP-0235, DRAFT-02a, MG-1054, MG-787, MG-799, R8-160, R8-162 |
| eng-joint-capabilities.tsv:258 | adherence report: add/check | partial | 2 | CAP-0268, CAP-0269 |
| eng-joint-capabilities.tsv:366 | revision diff screen: show | scope mismatch | 1 | MG-775 |
| eng-joint-capabilities.tsv:375 | candidate chooser: re/rebase/refuse/restore/search/show/skip/unify (part 2 of 2) | split | 6 | CAP-0436, CAP-0438, CAP-0439, CAP-0510, CAP-0512, R8-239, R8-241 |
| eng-joint-capabilities.tsv:236 | start screen: keep/match/measure/reopen/show (part 2 of 2) | split | 4 | CAP-0243, CAP-0250, MG-1068, MG-1077, R8-171, R8-176 |
| eng-joint-capabilities.tsv:385 | experiment record: mark/measure/pin/port/recompute/record (part 3 of 7) | split | 4 | CAP-0487, CAP-0492, CAP-0493, CAP-0494, CAP-0496, MG-1059 |
| eng-joint-capabilities.tsv:8 | export screen: realise | narrow | 1 | CAP-0008 |
| eng-joint-capabilities.tsv:443 | motif report: measure/require/separate (part 2 of 3) | split | 5 | CAP-0461, CAP-0463, CAP-0465, MG-792, R8-255, R8-257 |
| eng-joint-capabilities.tsv:191 | proposal screen: keep/load/mark/navigate/preview/quantize (part 3 of 6) | split | 5 | CAP-0120, CAP-0121, CAP-0207, CAP-0209, MG-1141, R8-138, R8-139 |
| eng-joint-capabilities.tsv:97 | daw roundtrip report: resolve/show/warn (part 2 of 2) | split | 4 | CAP-0100, CAP-0101, MG-1039, MG-1089, MG-774, R8-043 |
| eng-joint-capabilities.tsv:212 | revision history: keep/land/meet/move/preview/promote (part 3 of 6) | split | 3 | CAP-0228, DRAFT-PROTECTED-TRACK-DIFF, R8-150, R8-152, R8-165 |
| eng-joint-capabilities.tsv:23 | adherence report: price | narrow | 1 | CAP-0033 |
| eng-joint-capabilities.tsv:298 | oa.py: fix | scope classification | 1 | RP-254 |
| c-features-A.tsv:2 | CA-001 extends PG-27: onset-alignment coordination metric | fixture condition | 1 | CAP-0466 |
| c-features-A.tsv:38,39,40,41,42 | CA-012 Metric confidence and uncertainty reporting | conflicting predicates | 4 | CAP-0472, CAP-0473, CAP-0474, CAP-0475 |
| c-features-A.tsv:4 | CA-003 extends PG-24: per-track chord_tone_ratio | narrow | 1 | CAP-0457 |
| c-features-A.tsv:8 | CA-007 extends PG-19: event-run copy-overlap screen | fixture scope | 1 | CAP-0522 |
| c-features-B.tsv:32,33,34,35,36,37,38 | CB-006 Provider call records, fallback and outage handling | split; risk | 7 | CAP-0037, CAP-0039, CAP-0046, CAP-0081, CAP-0290, CAP-0291, CAP-0371 |
| c-features-B.tsv:134,135,136 | CB-023 Lab promotion review records | split decisions | 3 | CAP-0305, CAP-0306, CAP-0319 |
| c-features-B.tsv:137,138,139,140,141 | CB-024 Reproduction and determinism arms | split; risk | 5 | CAP-0291, CAP-0292, CAP-0370, CAP-0378, CAP-0382 |
| c-features-B.tsv:73,74,75,76,77,78 | CB-012 Analysis step time bounds under load | split | 6 | CAP-0280, CAP-0281, CAP-0284, CAP-0287, CAP-0297, CAP-0494 |
| c-features-C.tsv:6,7,8,9 | CC-005 MGL plan header fields: style, genre, declared constraints and compact form | split; risk | 3 | CAP-0105, CAP-0108, CAP-0408 |
| c-features-C.tsv:45,46,47,48,49 | CC-013 Expression, automation and humanised timing | split | 5 | CAP-0142, CAP-0180, CAP-0477, CAP-0525, CAP-0535 |
| c-features-C.tsv:39,40,41,42,43,44 | CC-012 Section transitions: devices, window length and on/off switch | shared family; separate AC | 6 | CAP-0115, CAP-0185, CAP-0412, CAP-0418, CAP-0419, CAP-0545 |
| c-features-C.tsv:27,28,29,30 | CC-009 MGL voicing, follow and section overrides realised in notes | fixture weakness | 4 | CAP-0106, CAP-0193, CAP-0411, CAP-0453 |
| c-features-D.tsv:93,94 | CD-044 Independent checkers of engine output | fixture weakness | 2 | CAP-0530, CAP-0554 |
| c-features-D.tsv:2,3 | CD-001 Export songs as format-0 and production MIDI | fixture weakness | 2 | CAP-0172, CAP-0173 |
| c-features-D.tsv:83,84,85,86 | CD-040 Hash manifests for study files and corpora | split | 4 | CAP-0286, CAP-0372, CAP-0434, CAP-0487 |
| c-features-D.tsv:56,57 | CD-028 Screen melodies for near-copies and memorised themes | mismatched planted failure | 1 | CAP-0522 |
| c-features-E.tsv:108,109 | CE-029 Album and autonomous loop screens | split | 2 | CAP-0113, CAP-0218 |
| c-features-E.tsv:37,38,39,40,41,42 | CE-008 CLI-GUI parity for export, render and song creation | split; risk | 6 | CAP-0266, CAP-0293, CAP-0299, CAP-0342, CAP-0492, CAP-0542 |
| c-features-E.tsv:117 | CE-037 extends PG-47: RNG streams stable under track renames | fixture missing | 0 | no units (CE-037 has no unit ids in c-features-E) |
| c-features-E.tsv:47,48,49,50 | CE-010 CLI option and error handling | split | 4 | CAP-0232, CAP-0235, CAP-0269, CAP-0333 |
| c-features-F.tsv:158 | CF-051 Versioned documentation library (parked until next release candidate) | fixture weakness | 1 | CAP-0340 |
| c-features-F.tsv:97,98 | CF-034 Build job limits and shared compiler cache | split | 3 | CAP-0270, CAP-0272, CAP-0279 |
| c-features-F.tsv:94,95 | CF-032 Extension isolation and manifests on macOS and Linux | risk; fixture weakness | 2 | CAP-0278, CAP-0447 |
| c-features-F.tsv:28,29,30,31 | CF-006 Preflight token estimate and reservation guards | keep spend boundary; split outputs | 4 | CAP-0026, CAP-0088, CAP-0089, R8-036 |

Narrow, partial and scope-mismatch rows carry the sharpened acceptance and planted failure in their AC rows (realise with zero provider contacts; zero dry-run sends; operator payload report, not the send-preview screen; tempo takes effect and dry/real parity). export_report.json compare lands in PG-05 and the researcher false-refusal row in pending MG-775, where the same notes apply. Research C-feature fixture challenges are research's to sharpen; their units are regrouped here by the same rule.

## E5 trace counts (e5-trace-eng.tsv, 3591 units)

| trace | units | distinct targets |
|---|---|---|
| traced to an existing MG | 1494 | 552 |
| traced to PG-allocated (PG and DRAFT groups; none allocated on main yet) | 327 | 84 |
| rule-8 draft (R8) | 827 | 300 |
| C-draft (CAP) | 889 | 359 |
| research RP | 54 | 14 |
| untraced | 0 | - |
| remaining c | 0 | - |

By class: a(i only) -> existing-MG 205; a(i+ii) -> existing-MG 678; b:id -> PG-allocated 37; b:id -> existing-MG 169; b:id -> rule8-new 6; b:new -> C-draft 861; b:new -> PG-allocated 290; b:new -> existing-MG 437; b:new -> research-RP 29; b:new -> rule8-new 821; c -> C-draft 28; c -> existing-MG 5; c -> research-RP 25.

record/r units that map to main features: 0. The 1,545 engineering/Codex r units name RP ids (1,378) or are r-pending (167); they are research's half and are in research's e5-trace.tsv.

## Missing ids (need allocation, owner approval pending)

| draft | ids | notes |
|---|---|---|
| CAP | **581** | 562 new-work groups + 18 c-residual groups (RS-001..RS-024) + 1 research C feature outside the joint asks (CC-007). Source eng 179, research 226, joint 176 |
| R8 | **778** | engineering-only 281, research-only 476, shared 21 |
