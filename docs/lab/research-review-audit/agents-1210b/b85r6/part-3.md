# b85r6 part 3: the nine B-type bundles of 13.R5, sourced (item 3)

Doc-only research agent, 2026-12-10 (EST). Draft for the research lead. Input: 13.R5 §2 (C:/GIT/MidiGenesis-tmp/r6/r5.md
lines 59-73), b70 parts 2-3 (@9af7b329b), b74 (@2e48955f5), b81 (@375d33afd), rulings-2026-12-10 (@531a64398),
manuscript.md (@5c60d73b0). Labels: **V** verified in the cited file:line or commit; **R** research ruling (§n of
rulings-2026-12-10); **I** inference; **U** unverified or not yet existing. Outcome-blind: no RC1 or post-RC1 result
value, rank or interval is stated; entries are named by process status and class only; §55 not read. Nothing built,
run, sent or committed; no holdout path touched.

**Split (I).** R5 §2 lists seven bundles (r5.md:65-71). The nine here split R5's "pipeline" into pipeline (1) and
reproduction (7), and R5's "constraint and measurement validity" into constraints (3) and construct validity (4).
"Requirements" names ids from the b70 part 3 crosswalk (b70:597-622) and b70 §3 id map (b70:626-662); anything
without an id is **PROPOSED**. Every reuse class quoted is b70's (provisional unless marked final); none is a result.

## 1. Deterministic symbolic pipeline (MGL, compile/merge, SMF, replay)
| Field | Content |
|---|---|
| Established | V: MGL has 126 constructs (101 change notes, 9 validate only, 16 record only); per-cell seeded substreams; decompiler drops same-pitch overlaps with a counted warning (manuscript.md:286-295). V: X1/X4/X5 are script-recomputed counts, same-machine only (manuscript.md:1363-1366). |
| Sources | E01, E07, E26, E58 all B (prov.), all queued at the b49 snapshot (b70:342, 348, 357, 378; classes b70:396, 402, 411, 432). |
| V vs U | V: design facts and class rows above. U: any E01/E07/E26/E58 run record; U: "edits to other cells leave a cell's stream unchanged" (manuscript.md:291-292 says untested). |
| Paper use | I: system-description section with a byte-repeatable vs canonical-note-equal table (R5 r5.md:65). |
| Missing | Independent parser; documented loss list; exact build/data/seed identities per claim; the four queued entries run; cross-host legs (bundle 7). |
| Stays internal | Operator logs, run folders, bin-root paths; any per-entry value until T6. |
| Requirements | MG-1012 (byte-equal release manifest), MG-1044 (attempt lineage), MG-1037..1041 (export contract), MG-861 (independent reader). PROPOSED: one declared repeatability contract per artifact (bytes vs canonical notes). PROPOSED: PB-18 bundle split route for E26 (b70:411). |

## 2. Typed musical tool containment and correctness
| Field | Content |
|---|---|
| Established | V: 20 role profiles; at most 16 tools per role, at most 20 strict tools per request; read/analyse/propose only; no shell, network, file or code tools (manuscript.md:327-328; kMaxRoleTools=16 role_tools.h:26, kMaxStrictTools=20 toolloop.h:20, maxIterations=8 toolloop.h:52, spot-checked at 3190b5597 in b74:33-36). V: "tools" in RC1 means offered, not used (b70:603 T07). |
| Sources | E34, E35, E36 B (prov., by_construction, queued; b70:361-363, 415-417); E14 B (prov., mock only; b70:408); E42 B (prov., ran; b70:366, 420); E60, E65 B (prov.; b70:434, 437). |
| V vs U | V: caps, classes, process status. U: every per-tool census on a study build; U: MG-1135 stdio/adapter parity (R5 r5.md:131, not established). |
| Paper use | I: a bounded "absence of capability on the tested surface" claim, with schemas and negative tests. |
| Missing | Per-tool census with schema/handler digests; negative tests; coverage stated against the tested surface only. V limit to carry: locks bind roles, not callers, so a shell-capable agent can unlock (manuscript.md:337-340). Mock calls are not provider evidence. |
| Stays internal | Mock scripts and constructed corpora beyond published fixtures; any E34-E36 value until T6. |
| Requirements | MG-361/MG-611 (pass, role sets), MG-1133 (fixed subset per arm), MG-1101 (final no-tool turn). PROPOSED (fold MG-1134): per-window tool-call log (b70:603). FS-D (metrics_catalog off) unallocated (b70:603, 661). MG-1135 named in R4/R5; allocation and scope U. |

## 3. Musical constraints and actual-note adherence
| Field | Content |
|---|---|
| Established | V: validator checks syntax, names and ranges; parameters are reals; an engine precondition can fail after validation (manuscript.md:289-292). V: metadata can be copied while notes differ (declared D minor, raised third realised; b70:609 T13, process fact). V: key verdict passes C major on empty input; defaults read as values (b70:608 T12). |
| Sources | E05 validator B (prov.), E47 critique recall B (prov.), E51 theory checker B (prov.), E04 detector B (prov.) (b70:346, 370, 374, 345; 400, 424, 428, 399). R §19: E04 source c not_estimable (corpus absent). |
| V vs U | V: code/process facts. U: all four entries' runs; U: whether E47's two pre-exposed pairs (b70:370) matter. |
| Paper use | I: methods section on hard-constraint checking from realised notes with planted false-pass controls. |
| Missing | Independent expected values; hard vs advisory split (R5 r5.md:93: borrowed tones are not universal failures); E04 corpus source; E51 agreed reference limits; fresh pairs for E47. |
| Stays internal | Detector outputs on registered songs until T6. |
| Requirements | MG-1054, MG-1105 (undefined not defaults), MG-1056, MG-1108, MG-1049 (b70:608-609). PROPOSED: PB-44 E04 corpus source (b70:399); agreed theory-checker limits for E51 (b70:428, unallocated). |

## 4. Construct validity of metrics used as guards
| Field | Content |
|---|---|
| Established | V: 110-metric registry, 39 in `analyze`; hand-weighted composite; analyzer reads only the first lead track (manuscript.md:349-356). V: two different composites (C_F vs C_W); E41 relation wrong before its run; trivial constructed fixtures score high (b70:611 T15, constructed fixtures, not RC1 songs). |
| Sources | E09, E41, E64 B (prov.); E10, E59 C (prov., "F risk" rated before the run; b70:351, 379); E43 D (final, not run; b70:421). E44: frozen not_run, analysis_error (R §69, rulings:1253-1259); separate analysis-only line, deviation item 49 (6e5f2c4da). |
| V vs U | V: above. **Open (U):** b70 still lists E44 as B (prov.) (b70:422); R5 asks for frozen E44 = D final plus a separate line (r5.md:41). Research must reconcile; this note does not reclass. |
| Paper use | I: b70 §7 item 2 (b70:540-544): possible later paper, conditional; until then a limitations section. |
| Missing | Entries complete; independent recomputation (NOPORT covers one metric); predeclared relation directions; composite redesign; no listener validation, so no quality claim. |
| Stays internal | All metric values on registered songs until T6; E44-r2-analysis output. |
| Requirements | MG-1102, MG-1103 (R §23), MG-1104..1107 (b70:633), MG-1058 (named in R5 r5.md:95; scope U). PROPOSED: composite redesign before reuse (E59, b70:433); independent recomputation beyond one metric. |

## 5. Fault handling and experimental execution
| Field | Content |
|---|---|
| Established | V: guards that refused before send: RR-1 whole-bench W 405.225980 vs room 280.628522, rc 3, nothing sent (b70:606; R §52); M5a refused at dry run (b70:474). V: silent offline fallback after a truncated role answer, rc 0 (role.cpp:422, specialist_util.cpp:161-163; b81:22-47; R §70). V: `fullsong --dry-run` ignored and sends (b70:600 T04). V: two pre-stage-1 holds untraceable (R §24). |
| Sources | E08 B (prov., ran; b70:349, 403); E15 B (prov., 3 failed attempts; b70:355, 409); E49 B (prov., quiet window); E13 B (prov.); R-1 B (prov.; b70:448); T2 rows rerun as same cells after zero-token refusal (R §31, §32). |
| V vs U | V: process facts above. U: E15 attempt 4, E49, E13 runs; U: the full truncated-fallback count per line (R §70.3, at T6). |
| Paper use | I: execution-governance methods section (b70:533-539 candidate 1); mechanisms, not a security claim. |
| Missing | Raw-to-summary lineage; attempt accounting; egress/no-send/recovery receipts; code/version proof per guard. |
| Stays internal | Key identities, operator logs, rulings that hold results (§29, §36 item 3, §55). |
| Requirements | MG-1078, MG-1079, MG-1092, MG-1101, MG-1127, MG-1128, MG-1133, MG-1134; MG-1141 (truncation, no silent fallback; b81 §2) and its Q11 qualification item (b81:283-284). PROPOSED: PB-36 per-request reservation journal (fold MG-1079b; b70:606); NE6'/PB-37 driver (b70:607); accepted_at split and post-exhaustion rule (fold MG-1134; b70:601). |

## 6. Resource feasibility and cost
| Field | Content |
|---|---|
| Established | V: M0-M4 136 attempts, B (final) (b70:473); 32 of 136 stopped at exactly 8192 plan tokens, one stop logged under two codes (b70:597); `--max-tokens` also sets the cumulative limit (budget.cpp:174, :407-408, via b70:597). V: evidence-lane spend equals wire logs, difference 0.000000 (R §20.2; b70:455); share-minus-ring 12.573516 with ~4.20 zero-token refusals and ~6.40 unreconciled (R §62; b70:605). |
| Sources | M0-M4, M6a/M6b B (prov.), O and O-min C (prov., bundled settings; b70:469-470); R5 per-route cost ranges are lead-reported (r5.md:135, R-labelled there; U here). |
| V vs U | V: counts and reconciliation facts. U: any F16 full-song cost; U: the 6.40 USD residue's cause. |
| Paper use | I: workflow/feasibility table: all-attempt vs conditional cost, booked vs billed, cap policy. No causal optimisation claim from O. |
| Missing | Complete eligible denominators incl. failures; pricing date and model id; booked vs billed per send; residue reconciled or stated with its effect. |
| Stays internal | Per-key balances; account details. |
| Requirements | MG-1128 (plan limit, observability), MG-1079, MG-1081 (named R5 r5.md:89; scope U), MG-1127 (`--song-cap-usd`). PROPOSED: integer micro-USD and cache/budget-token fields (fold MG-1128; b70:605); PB-36 (as bundle 5). |

## 7. Reproduction
| Field | Content |
|---|---|
| Established | V: RC1 build not byte-reproducible (rebuild gave different bytes for 7 of 8 tool binaries); frozen bin-root manifest cddd8b152, 46 files, is the only exact identity (manuscript.md:1370-1371). V: order W (same host), WSL Track A (deviation 38, not independent), macOS A-ind (deviation 39); none has run (manuscript.md:1372-1384). V: E32 line 2 byte-identical on finite fixtures, the only "Rep P" row (b70:471; R §28). |
| Sources | b70:329-331 (Rep U for every offline entry); manuscript.md:1354-1388. |
| V vs U | U: every leg. U: X8 recompute until a hash-verified restore (deviation 23; manuscript.md:1359-1362). |
| Paper use | I: honest reproducibility statement with per-leg labels; not a reproduction claim. |
| Missing | Leg receipts with exact binary/OS/toolchain and frozen tolerances; patched vs unpatched labels. |
| Stays internal | Run outputs outside version control; private out repo. |
| Requirements | MG-1012, MG-954/MG-907 (pass), MG-1094 (platform matrix), Track B / EBR-007. PROPOSED: leg labels {same-host recompute, independent-host same-commit, patched, not_run} plus ucrtbase version in `mg_evidence reproduce` (b70:621 T25). |

## 8. Study methodology
| Field | Content |
|---|---|
| Established | V: method 8 computed under the method-10 label in repo code and the Round 8 oracle; corrected and re-reported (b70:612 T16; R §36, §40). V: E52 stopped by its registered method guard (R §38; b70:429). V: E31 B = C by construction, material deviation, D (final) (b70:413; R §46, §49). V: deviation items are append-only commits (d76a827a2, e0e9ac10b, 6e5f2c4da). |
| Sources | b70:533-546; R §25, §28, §36, §38, §40, §41. |
| V vs U | **Open (U):** E32 line 2 is C (final) in b70:471, but R §68.4 accepts "reuse class B, provisional" for E32 part 2 (rulings:1250). R5 asks which line/axis §68.4 names (r5.md:36). Not resolved here. |
| Paper use | I: short methods note (not a paper; b70:545-546): correction with goldens, outcome-blind amendment chronology. |
| Missing | Primary-source goldens incl. one row where 8 and 10 differ; protocol/amendment chronology at stable commits; cite stable artifacts, not working notes. |
| Stays internal | Rulings holding results (§29, §36 item 3, §55); disclosed glimpse details. |
| Requirements | MG-1129, MG-1048 (PD-01), MG-1083j/k, MG-903/721, MG-1047 (named R5 r5.md:96; scope U). PROPOSED: `tost_paired` exact HL (PB-39; b70:435); general method-minimum-n check (L29; b70:429; partly in MG-1129 acceptance, b70:612). |

## 9. MIDI/DAW delivery and listening boundary
| Field | Content |
|---|---|
| Established | V: SMF export drops chord map, motifs, planned energy/tension; roles guessed from program; same-pitch overlaps rewritten without a count; no export opened in a DAW (manuscript.md:366-373). V: `governance.daw_reaper_reports` passes with no evidence (daw_reports.cpp:529-535; r6-280.cmake:24-26); `daw_ableton_reports` same shape (:772-777) (b81:48-60; R §70). |
| Sources | E07 B (prov.) SMF export census; T23, T24 rows (b70:619-620); R §67 (listening packet: new Round 8 id on MG-1045; R5 r5.md:14 relays the §67 correction to the MG-294/284 render path at 531a64398). |
| V vs U | U: any DAW round trip; U: listening packet (MG-1140 paused, r5.md:14). |
| Paper use | I: delivery section with an explicit loss list and "export_not_host" labelling; owner listening only as descriptive QA. |
| Missing | Automated isolated REAPER import/edit/export/reimport compared by the independent reader; host version; no tested-Live claim. |
| Stays internal | Owner listening comments, song files (private out repo; commit only hashes). |
| Requirements | MG-1037..1041, MG-1130 (`round_trip_ok` split), MG-861 (pass), MG-865 (pass), MG-1088..1091 under round8 amendment 001, MG-1142 (not_run on missing evidence; b81 §3), MG-1140 (listening packet). PROPOSED: export loss list (fold MG-1040/1041; b70:619). PROPOSED: same not_run fix for `daw_ableton_reports` (b81:275-280, not in MG-1142 unless widened). |

## Cross-bundle notes
- I: No bundle claims musical quality; every reuse is DEF's B use (b70:297). Provisional classes move only at T6 on
  process facts (b70:319-322).
- Two class conflicts are open and must be settled by research, not by this note: E44 (bundle 4) and E32 line 2 (bundle 8).
- MG ids whose scope this note did not verify against round8-plan.md: MG-1058, MG-1047, MG-1081, MG-1135 (U).
