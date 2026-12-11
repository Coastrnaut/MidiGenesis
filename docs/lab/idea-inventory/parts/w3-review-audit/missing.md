# Missing and partly done ideas: part w3-review-audit

Pin f91f77541 (byte-identical to 456df5f31 for docs/lab/research-review-audit). Status evidence is in ideas.tsv. Funding and spend proposals are excluded by the receipts addendum.

## 400 USD study

- R-IDEA-8011 (missing): Continuity oracle for scoped edits: pitch-class overlap with the context (PCO), seam jump (SJ) and a copy-guard flag, each paired with requested-edit success and reported as a proxy, with golden cases. no MG id names PCO, seam jump or a continuity oracle for edits (searched mg.txt for continuity, seam: only MG-756/759/921 seam metrics between sections and MG-1062 motif continuity); held until A5
- R-IDEA-8013 (missing): Arm-D planner route: the scoped request plus a declared context payload (mg.region.context/1) given byte-identical to the native arm, replying with an MGL transaction. no MG id names the D planner (mg.txt searched for planner, arm D, region.context); master plan names "optional D planner" with no row (design-gap-routes.md:45-47)
- R-IDEA-8014 (partly done): Confirm at specify that each brief's base song is an MGL plan compiled at the brief seed and stored with its sha256; fix the reply kind per arm at P06. base_sha256 field in tests/evidence/kit/records/refusal/attempts.jsonl:1; confirmation at P06 not recorded (P06 is after X06)
- R-IDEA-8037 (missing): Correct MG-1109's dependencies to MG-1043, MG-1044, MG-1078, MG-1079, MG-1080 and MG-1081 (drop MG-1059). .autonomy/ledger.json at 456df5f31 lists MG-1109 depends on MG-1044 only
- R-IDEA-8038 (partly done): Add a fidelity field for the context given to each arm (a context-payload hash: empty for B, declared for C). context_sha256 field in the kit attempt records (tests/evidence/kit/records/refusal/attempts.jsonl:1); no product route sends a declared context yet
- R-IDEA-8046 (partly done): Check the five public corpora for the brief copy check, approve OpenEWLD and Mutopia with conditions, and fetch and fingerprint them (hashes only, untracked folder, stop rule on licence doubt). owner approved OpenEWLD and Mutopia (r14-corpus-licences.md:89-91); fingerprint command exists (tools/evidence/audit/audit_commands.cpp:1); no record of the fetch in RP ledger (RP-190 pending)

## Candidate studies

- R-IDEA-8091 (missing): Candidate study CS-3: plan-first (MGL plus engines) against an LLM writing notes directly, with a direct-notes arm and validator. not chosen for the 400 USD study (rev14-candidate-studies.md:210-238); no MG or RP id for a direct-notes arm (searched mg.txt for direct notes)
- R-IDEA-8092 (missing): Candidate study CS-4: how much of a song comes from the plan, the seed and the engine (variance decomposition). no MG or RP id (searched mg.txt, rp.txt for seed vs engine contribution)
- R-IDEA-8093 (missing): Candidate study CS-5: located repair against best-of-N resampling at an equal budget (the E29 follow-up). E29 (MG-787) is the registered offline entry; no equal-budget best-of-N id (searched mg.txt for best-of-N, resampl)
- R-IDEA-8094 (missing): Candidate study CS-6: tool grounding (no tools vs supplied facts vs interactive tools) with a fault-planting harness out of the agent's reach. no MG or RP id (searched mg.txt, rp.txt for tool grounding, fault-planting); T1/T2 (RP-210) are exploratory only
- R-IDEA-8095 (missing): Candidate study CS-7: role decomposition against one generalist agent at a matched budget, with per-role accounting. no MG or RP id (searched mg.txt, rp.txt for single agent, matched budget)
- R-IDEA-8096 (partly done): Candidate study CS-9: MIDI interoperability and round trip through named DAW tools. MG-1088..MG-1091 pending (DAW report schema, pack placement, scripted DAW edit and reimport compare, qualification)
- R-IDEA-8097 (partly done): Candidate study CS-10: workspace integrity under injected faults. MG-1092 pending (fault map and reliability tests)

## Citation hygiene

- R-IDEA-8056 (partly done): Back up 22 archive files to the private MG-doc copy, record the 11 missing link hashes and rerun build_sources.py, and resolve the empty neto2026.pdf. listed open in rev01-archive-reconciliation.md:97-100; manuscript says the empty backup file is to be replaced by the owner (manuscript.md:1722)
- R-IDEA-8058 (missing): Make the link-counting tool enforce the "independent review" rule it is described with (any review file counts today, latest wins). rev-tonight-redteam.md:49-52 (integrate.py does not check independence); no MG or RP id found (searched rp.txt, mg.txt for review independence)

## Evidence links

- R-IDEA-8065 (missing): Give the links that have no review a link review under their current reasons (RoCo, AGDebugger and the later additions), the only route to counting them. docs/lab/paper/validation-report.md:8 still reports 10 links without any review; no RP id names it (searched rp.txt)

## Licences

- R-IDEA-8102 (missing): Close the open licence items: record licences for 337 cited works, map 272 cached PDFs, add the FDL notice or a synthetic-stub note for the Qt doc stubs, record the W3C licence of xml.xsd, record the Anthropic terms version per key and review LM Studio terms. listed open in rev15-artifact-manifest.md:148-172; no RP or MG id (searched rp.txt, mg.txt for licence)
- R-IDEA-8104 (partly done): Scan fixtures and recorded data for secrets, local absolute paths and user names before a paper package, then clean paths or leave files out. scan done, no secret found (rev15-fixture-scan.md:196-198); path clean-up and xml.xsd licence line listed open (:186-195); MG-1031 pending (boundary secret scanner)

## Listening

- R-IDEA-8021 (partly done): Owner-only blind listening in one 60-minute session: F vs O first, then a garbage screen, fixed order and answer key outside the folder. listening packet tool ledgered MG-1140 pending; MG-1045 pending (blind listening kit); the owner session itself has no id
- R-IDEA-8100 (missing): Exploratory volunteer and owner blind keep/edit listening sub-study. owner questions O07 open (rev14-new-study-protocol-draft.md:828); no RP id (searched rp.txt for listening sub-study)

## Metric validity

- R-IDEA-8028 (partly done): Doc-versus-code disagreements found by the port (median of even counts, stepwise 0/0, energy-arc fit at zero variance, C_W scoring 0 when nothing is known, key verdict reading the legacy key, drums by role only, last chord in stored order, C_W weights with no source document), each with an acceptance case. recorded as MG-1106 acceptance cases; only the C_W SMF case has its own id (MG-1105 pending); no separate ids for D1-D3 or D5-D8 in mg.txt or backlog.md
- R-IDEA-8079 (partly done): 0 USD construct-check cards for the metrics the RC1 primaries depend on (realised key, chord-tone ratio, the two composites, accent alignment, leap recovery, gap fill and others), each with planted fixtures, expected values and an independent check. cards exist as research design; MG-1106 pending (composite member port), MG-1058 pending (accent_alignment fix), MG-1104 pending (planted gaming case); no id covers the full card set (searched mg.txt for construct check)
- R-IDEA-8081 (missing): Per-metric table of values before and after SMF round trip with role inference fixed, to show which metrics compare across import paths. no MG or RP id (searched mg.txt and rp.txt for round trip, format loss); MG-734 covers MGL format round trip only
- R-IDEA-8082 (partly done): Review the declared invariance relation table against the formulas (accent_alignment velocity tolerance, key-relative invariance, undeclared sub-beat and reorder cells). MG-1058 pending (accent_alignment fix and declaration); the full table review has no id
- R-IDEA-8084 (partly done): Test metrics marked resistant under a strong optimiser, not only weak random mutation. MG-1104 pending (planted gaming case for C_F/C_W); no stronger-optimiser study id (searched mg.txt, rp.txt for gaming, optimiser)
- R-IDEA-8085 (missing): Report per-metric reliability from seed variance and test-retest data across briefs. no MG or RP id (searched mg.txt and rp.txt for reliability, test-retest of metrics)

## Oracles

- R-IDEA-8047 (partly done): Settle the key-profile values of the theory oracle: read Krumhansl 1990 and Temperley's tables at the primary source, pin the three secondary libraries to commit SHAs, and unify the cited section number. values matched three libraries digit by digit (r8-key-profile-sources.md:56-160); primary-source read and SHA pins open; MG-1049 pending

## Paper records

- R-IDEA-8062 (missing): When the X8 re-measurement on the regenerated X38 corpus is committed, report its repair-turn split beside the original as a new sample; if the raw record is ever restored, check it against the committed hashes and re-verify the affected rows. no RP or MG id names an X8 re-measurement on X38 (searched rp.txt, mg.txt for X38, X8)

## Paper wording

- R-IDEA-8023 (partly done): Carry the narrowed C05 and C20 wording into the argument nodes and the manuscript. manuscript edits logged in research-review-audit/c05-c20-manuscript-edits.md; argument-nodes/C05.md and C20.md update not confirmed

## RC1 reporting

- R-IDEA-8051 (missing): Change the labels in technical report section 7.2 to match the fill sheets (not made: file was being edited by another agent). no later log records the 7.2 change (searched research-review-audit for "7.2" label fixes); RP-192 pending

## RC1 runs

- R-IDEA-8054 (missing): Offline realisation-variance row: engine seeds 6-10 as a separate sensitivity row at 0 USD. no RP or MG id names it (searched rp.txt, mg.txt for realisation variance, seeds 6-10)

## Reproduction

- R-IDEA-8089 (missing): Byte-reproducible build: two clean builds of one commit from two folders on one host give identical binaries (today 7 of 8 differ despite /Brepro). rev13-reproduction-plan.md:354 says no MG id yet; mg.txt and backlog.md searched for reproducible build and Brepro: none (MG-1012 is a release-folder manifest only)

## Songwriter guide

- R-IDEA-8030 (missing): Add a short "how to make the best MIDI files" section to the songwriter guide, each recommendation tied to the lane evidence. no RP or MG id names it (searched rp.txt and mg.txt for songwriter); depends on lane O closeout

