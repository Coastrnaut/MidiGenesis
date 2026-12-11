# Audit packet 40x40 (blinded)

Each block holds a source passage (verbatim; file, line range and text, at most about 40 lines; `>` marks the cited lines, unmarked lines are up to 3 lines of context; lines longer than 1200 characters are cut) and the scope and acceptance text of one candidate ledger item. Question for each block: does the candidate item cover what the passage asks for?

Finding ids, mapping verdicts and reader identity are withheld; the answer key is kept separately. Ledger text is from main at 69bdf1c16 (MG items) and docs/lab/paper/ledger.json (RP items).

## A01

### Source passage

`docs/lab/paper/archive/review-wave1/agents.json` lines 8-31

```
     8    "C06",
     9    "C11",
    10    "C12"
    11>  ],
    12>  "summary": "The six claims are heavily narrowed literature arguments, and the manuscript itself declines to claim that plans beat notes, that roles or tools help, or that models differ. Most objections a reviewer in this field would raise (budget-matched multi-agent comparisons, self-correction without external feedback, tool overreliance, verifier false positives, serving-stack confounds) are already conceded. What remains: (1) C01 and the closest-work comparison ignore the general LLM-writes-formal-artefact, deterministic-executor pattern (PAL, Logic-LM, LLM-Modulo), which is the right novelty reference class and missing peer-reviewed support for C01-R3; (2) C01-R2 omits constrained decoding as a design alternative exactly where the local model fails acceptance; (3) C04-R1 keeps a role-partition benefit that matched-budget work contradicts, and ignores reviewer gatekeeping; (4) C06 treats 'deterministic' as 'sound' although the paper's own audit shows unsound deterministic checks; (5) C11 is untested design rationale and should leave the claim set, and the product does not pin a model snapshot that the provider offers; (6) C12's 'bounded by construction' holds for request counts
    13>  "strengths": [
    14>   "Candid scoping: Sections 6, 8 and 9 refuse exactly the claims an agents reviewer would otherwise attack (plans versus direct notes, roles, tools, model comparison, quality).",
    15>   "The multi-agent claim (C04) already reflects the budget-matched literature (Tran and Kiela; Kim et al.; CooperBench; AECP) and frames specialized agents as a hypothesis against a single agent following the same partition.",
    16>   "Self-correction and verifier claims (C05, C06) distinguish external checks from LLM self-review and name resampling as the baseline, consistent with Huang et al., Stechly et al. and Kamoi et al.",
    17>   "C12-R3's no-automatic-resend rule is argued from RPC and output-commit theory and checked against the shipped code paths, including the exceptions (rate-limit retries, key-file failover).",
    18>   "X8 tests what a deterministic substrate does with real recorded model output without provider spending, and reports acceptance failures as intention-to-treat."
    19>  ],
    20>  "recommendation": "major",
    21>  "grade_proposals": {
    22>   "C01": "C: comparative evidence is preprints with mechanisms not isolated and the claim is largely conceded to design rationale; adding PAL and Logic-LM (agents-01) adds peer-reviewed indirect support but does not lift it to B.",
    23>   "C04": "D now (agents-03 unanswered: C04-R1 keeps an unmatched role-partition benefit); C after narrowing R1, since the claim is then a hypothesis resting on conceded, mostly preprint, non-music evidence.",
    24>   "C05": "C: narrowed to fact grounding, explicit-rule validation and coarse trace classification; the musical endpoint is untested and conceded.",
    25>   "C06": "D now (agents-04: soundness is asserted for MidiGenesis checks that the paper's own audit shows are not all sound); C once the soundness claim is restricted to validation and lock checks.",
    26>   "C11": "D: no study and no experiment evaluates the claimed benefit of the layer; recommend dropping it from the claim set (agents-05).",
    27>   "C12": "D now (agents-06: 'by construction' overstates a heuristic money and input bound); C after narrowing to request counts and per-call output limits with the estimate stated."
    28>  },
    29   "questions": [
    30    "Of the 44 Qwen cells without an accepted plan, how many failed on syntax (preventable by grammar-constrained sampling) and how many on semantic validation? Was constrained decoding considered for the LM Studio path?",
    31    "Which MidiGenesis checks do you claim are sound, for which property, and on what evidence? Does the shipped reviser accept or reject candidates using any metric that X6 or the earlier metric study found misassigned or gameable?",
```

`docs/lab/paper/archive/review-wave1/agents.json` lines 34-49

```
    34    "Why does the connect step choose the newest Opus rather than a pinned dated snapshot, given that the provider offers pinned snapshots?",
    35    "For the blocked roles arm, which resources will be matched (thinking tokens, total tokens, cost, latency, samples, tool calls), and will the single-agent baseline be sampled (self-consistency) rather than greedy?",
    36    "Were the plan prompt, repair hints or tool descriptions developed on the same 30 prompts that X8 evaluates?"
    37>  ],
    38>  "objections": [
    39>   {
    40>    "id": "agents-01",
    41>    "target": "C01",
    42>    "severity": "major",
    43>    "kind": "framing",
    44>    "text": "The architecture C01 argues for (an LLM writes a typed formal artefact, a deterministic symbolic executor realises it, executor diagnostics go back for repair) is an established pattern in LLM reasoning and agents work: PAL (program plus interpreter, ICML 2023), Logic-LM (formalisation plus solver plus solver-error self-refinement, Findings of EMNLP 2023) and the LLM-Modulo position (ICML 2024). Neither C01's evidence, Section 2, Appendix D nor the novelty matrix cites this line; the closest-work comparison is restricted to music systems, so the 'narrow remaining difference' in Contribution 4 is judged against too narrow a reference class. The same line supplies peer-reviewed support the claim lacks: Logic-LM measures C01-R3's premise (the prose-to-formal translation is the bottleneck: GPT-4 executable formulations 79.9% on FOLIO and 32.6% on AR-LSAT against near 100% on synthetic text) and shows that repairing against the executor raises executability while accuracy stagnates, which is X8's 'compile ok is not realised' in another domain.",
    45>    "basis": [
    46>     "doi:10.48550/arxiv.2211.10435",
    47>     "doi:10.48550/arxiv.2305.12295",
    48>     "doi:10.48550/arxiv.2402.01817"
    49>    ],
```

### Candidate ledger item

**RP-179**

- Scope: Peer-review panel pass over all 20 claims: six discipline reviewers (MIR, LLM agents, HCI/co-creativity, evaluation statistics and reproducibility, software systems, ethics/law/creative practice) read the outline and manuscript as venue referees, run metered OpenAlex searches and forward-citation chasing for newer, contrary and supporting work, read the full text, and write objections with evidence; independent verifiers check every new link; the lead answers each objection (defend with evidence, narrow, concede) and records a per-claim strength register
- Acceptance: specs/rp-179-peer-review-panel: docs/lab/paper/archive/review-wave1/ with six reviewer reports (summary, strengths, objections with severity and evidence, questions, recommendation), oa-calls.jsonl metering every OpenAlex call within the pass cap, candidate links added to evidence/literature/CXX.json only with an independent evidence/literature/review-round15-*.json verdict, claim-strength.md grading every claim before and after with the strongest objection and its answer, counterarguments regenerated by integrate.py, a manuscript section answering the reviewer objections, 0 unticked checklist items

## A02

### Source passage

`docs/lab/engineering/research/register/sources/S645.json` lines 1-24

```
     1> {
     2>   "id": "S645",
     3>   "category": "api-spec",
     4>   "title": "PRAGMA journal_size_limit and PRAGMA wal_checkpoint (SQLite pragma statements)",
     5>   "authors": "SQLite Consortium / D. Richard Hipp (sqlite.org)",
     6>   "year": "living page",
     7>   "venue": "sqlite.org",
     8>   "doi": "none",
     9>   "url": "https://www.sqlite.org/pragma.html#pragma_journal_size_limit",
    10>   "access_date": "2026-11-30",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only page fetch on 2026-11-30 (MG-344 research)",
    13>   "claim": "journal_size_limit caps the size of a leftover journal or write-ahead log file after a commit or log reset (default: no limit); wal_checkpoint(mode) runs a fold with PASSIVE/FULL/RESTART/TRUNCATE semantics and returns one row (busy flag, frames in the log, frames folded); wal_autocheckpoint sets the engine's automatic passive fold threshold (default 1000 pages).",
    14>   "locator": "PRAGMA journal_size_limit; PRAGMA wal_checkpoint; PRAGMA wal_autocheckpoint",
    15>   "limitations": "Living page; the limit applies per connection and only to the named database; values must be read back to know they took effect.",
    16>   "provenance_license": "SQLite documentation (public domain) paraphrased; nothing copied or committed.",
    17>   "design_hypothesis": "Setting and reading back a 64 MiB journal size limit at every writable open bounds the file kept after a reset without changing durability settings.",
    18>   "alternatives": "Leaving the default unlimited size (rejected: a reset leaves a large file behind); a zero limit (rejected: needless file truncation on every reset).",
    19>   "test": "tests/workspace_qt/test_workspace_journal.cpp readOnlyAndPragma",
    20>   "decision": "MG-344: journal_size_limit = 67108864 read back at writable opens (ws.store.pragma otherwise); folds use the pragma form outside transactions.",
    21>   "informs": [
    22>     "MG-344"
    23>   ]
    24> }
```

### Candidate ledger item

**MG-335** Workspace health

- Scope: Expose integrity, last commit, disk-space and read-only state with actionable error
- Acceptance: Corrupt or full-disk fixtures refuse writes without modifying valid history

## A03

### Source passage

`docs/lab/engineering/research/register/sources/S563.json` lines 1-25

```
     1> {
     2>   "id": "S563",
     3>   "category": "daw-practice",
     4>   "title": "Fender Studio Pro Manual: The Grid (Quantize Panel, Rhythmic Values, Swing, Quantize Note Starts/Ends)",
     5>   "authors": "Fender Musical Instruments Corporation",
     6>   "year": "2025 (online manual, current)",
     7>   "venue": "Fender Studio Pro reference manual (official)",
     8>   "doi": "none",
     9>   "url": "https://fenderstudiopromanual.fender.com/en/Content/Editing_Topics/The_Grid.htm",
    10>   "access_date": "2026-11-30",
    11>   "verification_level": "official page",
    12>   "verified_via": "Read-only fetch of the manual page on 2026-11-30 (MG-417).",
    13>   "locator": "The Grid; Quantize Panel; Rhythmic Values; Quantize Note Starts; Quantize Note Ends; Quantize Range",
    14>   "claim": "In bar timebase the grid follows the quantize value, from whole notes to 64th notes, with straight, triplet (3 in the space of 2), quintuplet (5 in the space of 4) and septuplet (7 in the space of 8) groupings; quantize strength for note starts defaults to 100 percent (fully onto the grid) and lower values move notes partway; a separate end strength lengthens or shortens notes; a range limits which notes are quantized.",
    15>   "method": "Vendor product documentation (behaviour description).",
    16>   "limitations": "One commercial DAW's documented behaviour; swing and range are not adopted in this feature; no UI copied.",
    17>   "provenance_license": "Cited and paraphrased only; no text, artwork or UI assets copied.",
    18>   "design_hypothesis": "General tuplet grids (n in the space of m) and separate start/end quantize with a strength percentage cover common editing needs; exact integer positions require computing each tuplet position from its index rather than by repeated addition.",
    19>   "alternatives": "Triplets only; float-based positions; strength fixed at 100 percent.",
    20>   "test": "core.pianoroll_snap (5:4 and 7:8 tuplets, 7:4 with non-integer steps, strength rounding, start/end options).",
    21>   "decision": "Grid divisions accept any tuplet n:m with 1..15 and dotted values; quantize options are starts, ends and strength 1..100 percent (rounded toward the grid).",
    22>   "informs": [
    23>     "MG-417"
    24>   ]
    25> }
```

### Candidate ledger item

**MG-417** Grid and snap

- Scope: Beat/bar/tuplet subdivisions, variable meter, snap override and quantize preview
- Acceptance: Exact tick positions; no snapping drift

## A04

### Source passage

`docs/lab/paper/evidence/literature/candidates/scout-music/C03-R3.json` lines 12-18

```
    12    "version": "published",
    13    "access": "full_text",
    14    "locator": "Sec 4 (rule-based properties), PDF p.3; Sec 6.1-6.8 and results table, PDF p.4-5",
    15>   "finding": "Rule-based melody generation gave coherent but conservative, rarely novel melodies; genetic-algorithm mutation alone gave poor or quirky results; a deliberate combination balanced coherence and novelty.",
    16    "entailment": "A systematic comparison of two algorithm families on one task shows characteristic, different tendencies of each, and that combining them complements those tendencies.",
    17    "context": "16-note diatonic melodies in a caricatured classical style generated with jMusic; assessed by aesthetic judgement of experienced musicians.",
    18    "limitations": "Judgement largely qualitative, no statistics; author accepted manuscript from the QUT repository read.",
```

`docs/lab/paper/evidence/literature/candidates/scout-music/C03-R3.json` lines 38-44

```
    38    "version": "published",
    39    "access": "full_text",
    40    "locator": "Sec 3 intro, PDF p.7; Sec 4.3.2 and Table 3, PDF p.21",
    41>   "finding": "Under one listening protocol, excerpts from a recombinancy system (EMI) were rated significantly more stylistically successful than excerpts from constrained Markov systems and not different from Chopin; in the Markov systems repetition arises only by chance unless form is inherited.",
    42    "entailment": "Different generation families (recombinancy vs constrained Markov) give measurably different stylistic outcomes on the same target style, consistent with differing inductive biases.",
    43    "context": "Chopin mazurka style imitation; 16 concertgoers and 16 experts.",
    44    "limitations": "EMI excerpts were chosen by its author (selection bias acknowledged); one composer's style.",
```

`docs/lab/paper/evidence/literature/candidates/scout-music/C03-R3.json` lines 64-70

```
    64    "version": "preprint",
    65    "access": "full_text",
    66    "locator": "Results, PDF p.3-6",
    67>   "finding": "Trained on the same 20 jazz blues choruses, an RNN gave lower pitch-class entropy (clearer tonality) than a Markov model for every seed melody, while the Markov model sometimes had steadier note-onset patterns; the authors attribute this to the models' different memory structure.",
    68    "entailment": "Weak but direct illustration that model families trained on identical data differ systematically in tonal vs rhythmic behaviour.",
    69    "context": "Monophonic jazz improvisation, 20 MIDI files, two objective metrics.",
    70    "limitations": "Very small data, no listening test, unreviewed preprint; use only as a fallback.",
```

### Candidate ledger item

**MG-256** Generator UX

- Scope: Expose new strategies, parameter controls, search, preview, role filtering and pinned seeds in GUI and CLI.
- Acceptance: Native Qt interaction and headless tests for selection and export.

## A05

### Source passage

`docs/lab/research-review-audit/rc1-supplement-block-checks.md` lines 110-117

```
   110  
   111  | Id | Applies to | Check | Pass condition |
   112  |---|---|---|---|
   113> | E1 | R-2, R-4 | Effort dry run | Before the block's first paid call, a `bench --dry-run yes` (R-2) or `aisong --dry-run yes` (R-4) on the frozen binary accepted `--effort low` and `--effort high`, sent nothing and moved spend by 0. Never `fullsong --dry-run`. |
   114> | E2 | R-2 (A-high), R-4 (C-low, C-high) | 6-brief re-size | After the first 6 cells (A-high) or briefs (C-low, C-high), the lead logged m6 = the largest charged cost among them, and n = min(30, floor(allocation / (2 x m6))), never below 6. The log time is before the first dispatch of cell or brief 7. The rest of the sub-block ran to n, in order from P007. A-low has no re-size. |
   115  | S1 | R-3, R-4, R-6 | Per-brief room | Before every brief, with nothing in flight, the lead logged room = CAPS - spent - reserved, the threshold and the decision. Threshold = 2 x the largest charged brief cost so far in that block (failed briefs included), or 5.00 before the first medium or low brief and 10.00 before the first high brief. In R-4 a per-effort maximum or the larger block-wide maximum both pass; a lower threshold fails. The first brief with room below the threshold stops the block, and the rest are "not started (room)". |
   116  | S2 | R-3, R-4, R-6 | Truncated answers | Role results with ok=false or stop_reason max_tokens are counted per brief in the log as a number only (fcb838c67). They are not a stop and do not change the cell. Their cost counts. |
   117  | S3 | R-3, R-4, R-6 | One process per brief | Briefs ran one process at a time, each with its own `--out`, `--checkpoint` and `--work`. No two aisong processes overlap in time. |
```

### Candidate ledger item

**MG-1078** F39-A Authorization record and real dry-run

- Scope: `mg.auth/1` authorization record, real dry-run (fixes cmdFullSong ignoring dry-run, real_validation :1967), unknown keys refused, consent; transport spy. Handle F39-A; group G18 (Wave 4). Start: X06. Files: tests/tools/real_validation.*, src/ai/consent_policy.cpp, src/qt/consent.cpp, src/qt/transport_counters.cpp. Shared files: S15, S21 (MG-896). Draft predecessors: X06, MG-1024, MG-1043 (staged interface)
- Acceptance: R8F39-AC01, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

## A06

### Source passage

`docs/lab/engineering/rounds/round3/ux/wireframes/history-1920x1080.svg` lines 55-78

```
    55  <text x="1544" y="144" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Untitled song</text>
    56  <rect x="1538" y="152" width="364" height="18" rx="2" fill="#EFEFEF" stroke="#EFEFEF" stroke-width="1"/>
    57  <text x="1544" y="166" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Night study</text>
    58> <rect x="8" y="100" width="1504" height="904" rx="2" fill="#FFFFFF" stroke="#6B6B6B" stroke-width="1"/>
    59> <text x="18" y="120" font-family="Segoe UI, sans-serif" font-size="12" font-weight="600" fill="#1F1F1F" text-anchor="start">Revisions and branches</text>
    60> <rect x="18" y="130" width="1484" height="18" rx="2" fill="#EFEFEF" stroke="#EFEFEF" stroke-width="1"/>
    61> <text x="24" y="144" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Revision 42 · Accepted proposal: chorus bass</text>
    62> <rect x="18" y="152" width="1484" height="18" rx="2" fill="#EFEFEF" stroke="#EFEFEF" stroke-width="1"/>
    63> <text x="24" y="166" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Revision 41 · Edit: bar 17 notes</text>
    64> <rect x="18" y="174" width="1484" height="18" rx="2" fill="#EFEFEF" stroke="#EFEFEF" stroke-width="1"/>
    65> <text x="24" y="188" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Version 'Verse rewrite' · Revision 35</text>
    66> <rect x="18" y="196" width="1484" height="18" rx="2" fill="#EFEFEF" stroke="#EFEFEF" stroke-width="1"/>
    67> <text x="24" y="210" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Draft branch 'Full arrangement' · 6 revisions</text>
    68> <rect x="8" y="1012" width="498" height="32" rx="2" fill="#EFEFEF" stroke="#6B6B6B" stroke-width="1"/>
    69> <text x="16" y="1033" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Compare</text>
    70> <rect x="510" y="1012" width="498" height="32" rx="2" fill="#FFFFFF" stroke="#6B6B6B" stroke-width="1"/>
    71> <text x="518" y="1033" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Restore as new revision</text>
    72> <rect x="1012" y="1012" width="498" height="32" rx="2" fill="#FFFFFF" stroke="#6B6B6B" stroke-width="1"/>
    73> <text x="1020" y="1033" font-family="Segoe UI, sans-serif" font-size="12" font-weight="normal" fill="#1F1F1F" text-anchor="start">Name version</text>
    74> <rect x="0" y="1052" width="1920" height="28" rx="0" fill="#EFEFEF" stroke="#6B6B6B" stroke-width="1"/>
    75> <text x="10" y="1071" font-family="Segoe UI, sans-serif" font-size="12" font-weight="600" fill="#1F1F1F" text-anchor="start" id="conceptual-label">Conceptual wireframe — not built UI · History workspace · 1920x1080 · MG-311</text>
    76  <g class="callout" data-n="1" data-target="graph">
    77  <circle cx="22" cy="102" r="11" fill="#1F1F1F" stroke="#FFFFFF" stroke-width="2"/>
    78  <text x="22" y="106" font-family="Segoe UI, sans-serif" font-size="12" font-weight="700" fill="#FFFFFF" text-anchor="middle">1</text>
```

`docs/lab/engineering/rounds/round3/ux/wireframes/history-1920x1080.svg` lines 77-92

```
    77  <circle cx="22" cy="102" r="11" fill="#1F1F1F" stroke="#FFFFFF" stroke-width="2"/>
    78  <text x="22" y="106" font-family="Segoe UI, sans-serif" font-size="12" font-weight="700" fill="#FFFFFF" text-anchor="middle">1</text>
    79  </g>
    80> <g class="callout" data-n="2" data-target="restore">
    81> <circle cx="22" cy="1014" r="11" fill="#1F1F1F" stroke="#FFFFFF" stroke-width="2"/>
    82> <text x="22" y="1018" font-family="Segoe UI, sans-serif" font-size="12" font-weight="700" fill="#FFFFFF" text-anchor="middle">2</text>
    83> </g>
    84> <g class="callout" data-n="3" data-target="restore">
    85> <circle cx="22" cy="1014" r="11" fill="#1F1F1F" stroke="#FFFFFF" stroke-width="2"/>
    86> <text x="22" y="1018" font-family="Segoe UI, sans-serif" font-size="12" font-weight="700" fill="#FFFFFF" text-anchor="middle">3</text>
    87> </g>
    88> <g class="callout" data-n="4" data-target="library">
    89> <circle cx="1542" cy="102" r="11" fill="#1F1F1F" stroke="#FFFFFF" stroke-width="2"/>
    90  <text x="1542" y="106" font-family="Segoe UI, sans-serif" font-size="12" font-weight="700" fill="#FFFFFF" text-anchor="middle">4</text>
    91  </g>
    92  <g class="callout" data-n="5" data-target="hdr-save">
```

### Candidate ledger item

**MG-386** Revision restore

- Scope: Create a new revision from chosen historical state, preserve all intervening work
- Acceptance: Exact restored content hash, history still accessible

## A07

### Source passage

`docs/lab/paper/sources.json` lines 23610-23616

```
 23610     "work_key": "doi:10.1371/journal.pone.0316963",
 23611     "bibkey": "Neto2025an",
 23612     "authors": "Pedro Neto; Martin Hartmann; Geoff Luck; Petri Toiviainen",
 23613>    "title": "An album is a story: Feature arcs in sequences of tracks",
 23614     "year": 2025,
 23615     "venue": "PLOS One 20(7): e0316963",
 23616     "venue_type": "journal",
```

`docs/lab/paper/sources.json` lines 34819-34825

```
 34819    },
 34820    {
 34821     "work_key": "ismir:2013-210",
 34822>    "bibkey": "Kell2013empirical",
 34823     "authors": "Thor Kell; George Tzanetakis",
 34824     "title": "Empirical Analysis of Track Selection and Ordering in Electronic Dance Music Using Audio Feature Extraction",
 34825     "year": 2013,
```

`docs/lab/paper/sources.json` lines 34912-34918

```
 34912     "compared_system": false
 34913    },
 34914    {
 34915>    "work_key": "ismir:2017-bittner",
 34916     "bibkey": "Bittner2017automatic",
 34917     "authors": "Rachel M. Bittner; Minwei Gu; Gandalf Hernandez; Eric J. Humphrey; Tristan Jehan; Hunter McCurry; Nicola Montecchio",
 34918     "title": "Automatic Playlist Sequencing and Transitions",
```

`docs/lab/paper/sources.json` lines 34915-34921

```
 34915     "work_key": "ismir:2017-bittner",
 34916     "bibkey": "Bittner2017automatic",
 34917     "authors": "Rachel M. Bittner; Minwei Gu; Gandalf Hernandez; Eric J. Humphrey; Tristan Jehan; Hunter McCurry; Nicola Montecchio",
 34918>    "title": "Automatic Playlist Sequencing and Transitions",
 34919     "year": 2017,
 34920     "venue": "Proc. 18th ISMIR Conference, Suzhou, pp. 442-448",
 34921     "venue_type": "conference",
```

`docs/lab/paper/sources.json` lines 13534-13540

```
 13534     "work_key": "arxiv:2610.33434",
 13535     "bibkey": null,
 13536     "authors": "Wei-Han Hsu; Li-Jie Lin; Po-Hsuan Lai; Po-Hsiang Huang; Jeng-Yue Liu; Li Su; Yi-Hsuan Yang",
 13537>    "title": "DJustify: Reason-and-Verify DJ Planning for Pop Transitions and Story-Driven Sets (Hsu et al., 2026)",
 13538     "year": 2026,
 13539     "venue": "arXiv preprint (v1, 24 Oct 2026)",
 13540     "venue_type": "preprint",
```

### Candidate ledger item

**MG-765** Album sequencing with relation objectives and exact permutation baseline

- Scope: A sequencer that orders tracks by the relation plan and seam bands under a chosen R6-056 order profile (or none), and reports the chosen order's objective percentile among all n! orders (exact enumeration for n <= 8, seeded sampling of 100,000 orders above) together with multi-feature arc curves (energy, tempo, density, register) across the order; exposed as `midigenesis_ws studio album sequence --json`
- Acceptance: On constructed albums with a known best order the sequencer finds it; the exact null for 6 tracks enumerates 720 orders and the percentile is reproducible; with profile `none` only seam and relation objectives act; `ctest --preset windows-msvc-release -R "^(core\.r6_album_sequence|core\.r6_album_sequence_exact_null|cli\.r6_album_sequence)"` passes

## A08

### Source passage

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.4.md` lines 353-360

```
   353  Newcombe method 8; exact conditional McNemar (McNemar 1947; Fagerland et al. 2013) **[v6.3: CT]**; provider-side stops
   354  (song and block level) as administrative missing with bounds **[v6: M4]** (beside the primary); instrument-excluded **[v6: M3]**; ceiling truncation at 0.75C/0.5C (exact only if
   355  prefix-equivalence mocks pass); extension; missing-pair bounds; clustering **[v6: M9]** per §23a (OWED); no ITT rows.
   356> ## 19. Listening appendix
   357> Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
   358  ## 20. Engineering prerequisites
   359  - §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
   360    with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.5.md` lines 469-476

```
   469  prefix-equivalence mocks pass); extension; missing-pair bounds; **no clustering row** (owner: clustering = no, 2026-12-10
   470  17:50 EST, b136 **[v6: M9; v6.5: OL]**; pairs independent, no family defined); 429 stops as administrative missing with
   471  bounds **[v6.5: b140-F11]**; no ITT rows.
   472> ## 19. Listening appendix
   473> Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
   474  ## 20. Engineering prerequisites
   475  - §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
   476    with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.6.md` lines 502-509

```
   502  prefix-equivalence mocks pass); extension; missing-pair bounds; **no clustering row** (owner: clustering = no, 2026-12-10
   503  17:50 EST, b136 **[v6: M9; v6.5: OL]**; pairs independent, no family defined); 429 stops as administrative missing with
   504  bounds **[v6.5: b140-F11]**; no ITT rows.
   505> ## 19. Listening appendix
   506> Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
   507  ## 20. Engineering prerequisites
   508  - §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
   509    with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.7.md` lines 512-519

```
   512  prefix-equivalence mocks pass); extension; missing-pair bounds; **no clustering row** (owner: clustering = no, 2026-12-10
   513  17:50 EST, b136 **[v6: M9; v6.5: OL]**; pairs independent, no family defined); 429 stops as administrative missing with
   514  bounds **[v6.5: b140-F11]**; no ITT rows.
   515> ## 19. Listening appendix
   516> Optional, owner-only, after the primary; separately authorised; <= 60 min; randomized, key outside; no participant study.
   517  ## 20. Engineering prerequisites
   518  - §9/§13: MG-1079 journal (per-song ceiling, reserve before request, single authority, replay-identical); B_ue counter
   519    with F_r **[v6.1: RT-1]**, kappa over every class **[v6.1: RT-2]**, block invariant, usage-field and billed checks
```

### Candidate ledger item

**RP-190**

- Scope: 400 USD study design v6.5 to an H1-lockable text
- Acceptance: Dispositions file `A/b105/part-1-v6.5-dispositions.md` (f8ed5578f) lists every b140 F-id and b141 gap with a section; independent arithmetic re-run matches (n_G ≥ 100 at the stated U edge, g_max); each steer §8 value (≥ 2 of 8; 2..14 of 16; 16U ≤ 40,000,000; 20%; 10 points; 0.10/0.90) appears in v6.5 with the same value and condition, ticked by ST in a value-by-value table; L2, L3, L6 appear verbatim from b136 (18:19 EST), 0 blank owner cells; the 6 findings-backlog entries that block the study pilot (audit RP-195 / b73 §4) are placed, each with a commit; H1 byte range rule (§23a) passes a dry hash; ST PASS

## A09

### Source passage

`docs/lab/engineering/rounds/round6/operator/operator-contract.md` lines 38-77

```
    38    docs/lab/engineering/rounds/round6/results/ are committed by the engineering lead after replay and pipeline
    39    comparison.
    40  
    41> ## 3. Record every call through the client
    42> 
    43> - Reach the studio from scripts through scripts/experiments/studio.py, or from the command line through
    44>   `python -I scripts/experiments/studio.py op`. Every call made that way is appended to the hash-chained transcript
    45>   out/r6-operator/<session>/transcript.jsonl.
    46> - Calling a binary directly is allowed but is not recorded, and a result that depends on it does not count as
    47>   operator evidence.
    48> 
    49> ## 4. Scaffold and freeze before the first run
    50> 
    51> 1. Scaffold with op.py new-experiment (skill `r6-new-experiment`). It writes docs/lab/experiments/<name>/ with
    52>    prereg.md, run.py, fixtures.json and results/.
    53> 2. Fill all 23 fields of the entry form of docs/lab/round6/experiments-r6.md in prereg.md. The cost class is offline.
    54> 3. Freeze with op.py freeze before the first run. Read the lint findings it records in prereg.lock.json.
    55> 4. Never edit a frozen entry. A change is a new entry with a new name.
    56> 
    57> ## 5. Show the plan, then run
    58> 
    59> 1. Show the dry-run plan with op.py plan (skill `r6-plan-experiment`): the command list of
    60>    scripts/experiments/run_experiment.py in dry-run mode, with the expected exit codes per step.
    61> 2. Run with op.py run only after the plan has been shown (skill `r6-run-experiment`).
    62> 
    63> ## 6. Verify, replay and report
    64> 
    65> 1. Verify the transcript chain with op.py verify --chain.
    66> 2. Replay it agent-free with op.py replay (R6-185, skill `r6-replay-verify`). Studio script steps are also checked
    67>    line by line with `studio replay`.
    68> 3. Report the hashes and outcomes exactly as the runner wrote them (op.py report). Do not round, re-label or
    69>    summarise a negative outcome as a positive one.
    70> 
    71> A result can be cited only when all four hold: the transcript chain verifies, the entry was frozen before the run, the
    72> agent-free replay is identical, and the result equals the agent-free pipeline result. The pipeline stays the source of
    73> record.
    74> 
    75> ## 7. Stop rule
    76> 
    77> - Stop and report on any exit code outside the plan's expected set, any `step_unexpected_exit`, `chain_broken` or
```

### Candidate ledger item

**MG-199** Tool fuzz and quotas

- Scope: Bound request size, event counts, candidate count, concurrency, time and outputs.
- Acceptance: Adversarial JSON and timeout fixtures.

## A10

### Source passage

`docs/lab/paper/evidence/literature/C01.json` lines 2797-2803

```
  2797       "source_url": "https://arxiv.org/pdf/2408.04667",
  2798       "cache_file": "arxiv-2408.04667.pdf",
  2799       "source_url_note": "2026-12-03 RP-118 round 5: source_url recorded for provenance; docs/pdf/arxiv-2408.04667.pdf sha256 recomputed and equal to cache_sha256 (version as cached)",
  2800>      "published_check": "openalex verified 2026-12-04: W7138462561 (published version; separate record from the arXiv work W4402385990), title, year 2025 and DOI 10.18653/v1/2025.eval4nlp-1.12 agree with the published PDF (docs/lab/pdf/eval4nlp-2025.eval4nlp-1.12.pdf, OA cc-by, 14 pages = proc. pp. 135-148, sha256 d94638d0e14f1e936cb3c980427221a588628c53d5f8075b81206b2e9b56adc5); up to 15%, 10 runs, up to 70%, five models, eight tasks, temperature 0 / top-p 1 / fixed seed and the deterministic local Llama3-8b run re-read in it, all same as arXiv v5; locators remapped to the published numbering (PDF page N = proc. p. 134+N); cache_file/cache_sha256 stay the arXiv v5 copy first read. OpenAlex metadata names the 11th author 'Ziping Wu', the PDF 'Zhe Wu' (minor metadata mismatch)."
  2801      },
  2802      {
  2803       "work_key": "doi:10.1145/3697010",
```

`docs/lab/paper/evidence/literature/C01.json` lines 2838-2850

```
  2838       "url": "https://arxiv.org/abs/2506.09501",
  2839       "version": "published",
  2840       "access": "full_text",
  2841>      "locator": "Abstract and Sec 1 (PDF pp.1-2); Sec 3.2 and Table 3 (PDF p.6); Sec 3.3 (PDF pp.7-8); Sec 5 Conclusion (PDF p.10) (arXiv v2 PDF)",
  2842>      "finding": "With the same prompt, seed and greedy (temperature 0) decoding, changing only GPU type, GPU count or batch size changed outputs; in BF16 one reasoning model showed up to about 9% standard deviation in accuracy on AIME 2024 across 12 runtime settings, traced to non-associative floating-point arithmetic. FP32 inference gave near-zero variance.",
  2843>      "entailment": "Shows the mechanism behind run-to-run variation at temperature 0 and fixed seed: the LLM stage is not reliably repeatable across serving configurations, so repeatability can come from a stage downstream of the LLM, from storing the plan, or from controlled FP32 serving.",
  2844>      "context": "Open-weight LLMs (DeepSeek-R1-Distill, Qwen2.5, Llama-3.1, Qwen3-32B) on math and code benchmarks, vLLM and HF Transformers, A100/L40S GPUs.",
  2845>      "limitations": "Text reasoning and code, not music; self-hosted open models rather than hosted APIs; variance is largest for long reasoning chains and may be smaller for short structured outputs. Indirect per the round-2 review: text reasoning and code, not music.",
  2846>      "directness": "indirect",
  2847>      "counterevidence": "Same work: FP32 (or the proposed LayerCast) makes greedy inference near-deterministic, so for a locally served model the variation is controllable rather than inherent; this does not apply to hosted APIs whose serving stack the user cannot fix.",
  2848       "cache_sha256": "39822f2798f17bbb1845b3d8e2f0356640771a219be76ac67d5c7b8ed46b2edb",
  2849       "source_url": "https://arxiv.org/pdf/2506.09501",
  2850       "revision": 3,
```

`docs/lab/paper/evidence/literature/C01.json` lines 2864-2876

```
  2864       "url": "https://www.ijcai.org/proceedings/2026/614",
  2865       "version": "published",
  2866       "access": "full_text",
  2867>      "locator": "Sec 4.3 \"Stability of Realization under Fixed Reasoning\", Insight 5 (PDF p.7); Table 4 and Fig. 3 (PDF p.6); Sec 4.1 setup (PDF p.4)",
  2868>      "finding": "Regenerating a symbolic (ABC) composition 11 times from an identical intent and identical reasoning trace gave substantially different artifacts: structural ideas such as a three-voice texture were realized consistently, while two stylistic ideas appeared in only 9% and 18% of runs. Across 15 LLMs only about 17-50% of the ideas a model articulated in its own reasoning were realized in the music (Table 4).",
  2869>      "entailment": "Shows, in LLM symbolic music generation, that outputs vary across runs in practice even with the reasoning trace (the plan) held fixed: 11 regenerations realised two stylistic ideas in only 1 and 2 of 11 runs. Sampling settings are not stated, so it does not show variation at temperature 0 or a fixed seed. It bears on the stage a seeded compiler replaces (plan to notes); Table 4 measures plan-to-artifact fidelity, not run-to-run variation, and is not used for R3.",
  2870>      "context": "GPT-4o and 14 other LLMs writing ABC notation for melody-to-accompaniment, melody continuation and text-to-music tasks (POP909 phrases, MidiCaps prompts, 150 samples per task); 10 expert raters per sample.",
  2871>      "limitations": "The repeated-run analysis is one worked example (11 runs) measured at the level of idea realisation, not note-level identity; the paper states no sampling settings (temperature, top-p, seed) and does not name the model used for the example; open models ran locally via Ollama and API models via standard APIs; no deterministic compiler is tested.",
  2872>      "directness": "direct",
  2873>      "counterevidence": "Structurally grounded ideas were stable across runs, so variability concentrates in expressive/stylistic content.",
  2874       "cache_sha256": "d103542fda99d2e06c67423161dff61822b86bbd34529a9b24eae5763f28e00f",
  2875       "cache_file": "ijcai2026-music-atelier.pdf",
  2876       "source_url": "https://www.ijcai.org/proceedings/2026/0614.pdf",
```

`docs/lab/paper/evidence/literature/C01.json` lines 2969-2975

```
  2969       "music_domain": false
  2970      }
  2971     ],
  2972>    "note": "No literature tests variance isolation in plan-and-compile music systems; support is limited to evidence that hosted LLMs vary across runs. Revision 2: reviewer judged R3 not to bear on constraint adherence; it is kept only as a reproducibility property and the claim text says so; recommend moving R3 to a reproducibility claim.",
  2973>    "argument_note": "Atil et al. and Ouyang et al. show that hosted LLMs vary across runs at temperature 0 and fixed seed on text and code tasks, Yuan et al. trace such variation to floating-point non-associativity across serving configurations, and Music Atelier shows variation in symbolic music even with the reasoning held fixed: 11 regenerations from an identical intent and reasoning trace realised two stylistic ideas in only 9% and 18% of runs. Jointly they entail that the LLM stage cannot be relied on for repeatable musical output, so repeatable musical output cannot rest on the LLM stage; a seeded deterministic compiler is one route to repeatable realisation of a stored plan (storing the plan artefact, or FP32 greedy local serving per Yuan et al., are others); that the MidiGenesis compiler provides it is a design property of this system tested in X1, not a literature finding. The strongest counterevidence is Yuan et al.'s own result that FP32 serving makes greedy local inference near-deterministic, so for local models the variation is controllable rather than inherent. Also conceded: the music evidence is one worked example measured at idea level with sampling settings not st
  2974>    "former_id": "C01-R3",
  2975>    "target_claim": "C20 (proposal; C20 files not edited)",
```

### Candidate ledger item

**MG-1066** F17-a Eight-bar source to song

- Scope: 8-bar source to song (one composer: role runner + harmony step extracted from song.cpp keeping F18's branch), role dropout, transitions, baseline arm. Handle F17-a; group G15 (Wave 3). Start: PRE. Files: include/.../arrange/song_from_source.h, src/arrange/song_from_source.cpp, check test. Shared files: S13b. Draft predecessors: MG-1063, MG-1054, MG-1068, MG-1044. Later-id ordering (kept out of the Dependency line): MG-1068
- Acceptance: R8F17-AC01, AC03, AC04, AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## A11

### Source passage

`docs/lab/mg621-sentence/results.json` lines 197-232

```
   197     "runs": 12,
   198     "errors": 0
   199    },
   200>   "variant C-sec (exact)": {
   201>    "strong_ct": 0.8576723028366436,
   202>    "melody.motif_recurrence": 0.8741341821691925,
   203>    "melody.stepwise_ratio": 0.5702583530938726,
   204>    "melody.interval_entropy": 0.7243502543095875,
   205>    "design_recurrence": 0.7616553714433896,
   206>    "longest_repeat_bars": 8.01,
   207>    "bar_copy_share": 0.6818576388888888,
   208>    "strong_ct_min_song": 0.742929292929293,
   209>    "motif_rec_min_run": 0.8272251308900523,
   210>    "longest_repeat_bars_max": 8.12,
   211>    "longest_consecutive_bar_copies_max": 2,
   212>    "runs": 12,
   213>    "errors": 0
   214>   },
   215>   "variant C-sec (diatonic)": {
   216>    "strong_ct": 0.9380859578757811,
   217>    "melody.motif_recurrence": 0.8688840837725538,
   218>    "melody.stepwise_ratio": 0.5763624278179812,
   219>    "melody.interval_entropy": 0.7239060457352732,
   220>    "design_recurrence": 0.660160693177707,
   221>    "longest_repeat_bars": 8.0375,
   222>    "bar_copy_share": 0.66015625,
   223>    "strong_ct_min_song": 0.8651515151515151,
   224>    "motif_rec_min_run": 0.8075949367088607,
   225>    "longest_repeat_bars_max": 8.33,
   226>    "longest_consecutive_bar_copies_max": 0,
   227>    "runs": 12,
   228>    "errors": 0
   229>   },
   230    "variant D (exact)": {
   231     "strong_ct": 0.7409546643447521,
   232     "melody.motif_recurrence": 0.978532613029846,
```

`docs/lab/mg621-sentence/results.json` lines 407-410

```
   407     "runs": 12,
   408     "errors": 0
   409    },
   410>   "variant C-sec (hybrid)": {
```

### Candidate ledger item

**MG-621** Chord-aware melody engines

- Scope: Add an optional strong-beat snap to the nearest chord tone for the motif and phrase engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise motion seen in pilot P1a (research EP-22)
- Acceptance: With snap, the five chord-blind lead engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7, while default output is unchanged; phrase_bars 3 in 3/4 compiles; each fix has a regression test; fractional integer parameters are refused with a message

## A12

### Source passage

`docs/lab/round6/prompts.md` lines 8869-8875

```
  8869  
  8870  <a id="r6-141"></a>
  8871  
  8872> ## R6-141 - Deterministic brief paraphrase templates
  8873  
  8874  - **Brief**: theme T24 (Metamorphic and property-based robustness); Round 6 metamorphic robustness; kind build; cost offline; paper reasons C01-R1, C01-R3.
  8875  - **Rules**: preamble (sha256 `a1dc4c7c722cbee86a181e2360113b7e786b02b2fa098f0ed910ed68c9aacb78`); GUI accessibility n/a; recorded LLM data no.
```

### Candidate ledger item

**MG-713** Deterministic brief paraphrase templates

- Scope: Generate paraphrases of the 24 R6-004 briefs with deterministic templates (no LLM) whose classes are taken from a published paraphrase typology, not enumerated ad hoc: the quasi-paraphrase classes of Bhagat and Hovy 2013 (Computational Linguistics 39(3), doi:10.1162/coli_a_00166). Only meaning-preserving classes that cannot change an explicit target are used (narrowed by lead decision D4 to strictly meaning-preserving classes), each template tagged with its class: synonym substitution (genre, mood and section words; key spellings "F sharp minor", "F#m"; metre "3/4", "three-four"), function-word variation and filler insertion, change of voice, verb/noun conversion, clause and constraint reorder, and numeral spelling ("120 bpm", "tempo 120", "one hundred twenty"); classes that can drop, change or blur a target, or need inference to recover it (repetition/ellipsis, unit conversion such as bars vs minutes, antonym, general/specific, approximate numbers, metaphor, external knowledge such as "waltz time") are excluded and listed with the reason in the README. Each paraphrase keeps the brief's JSON sidecar targets and records the templates and classes applied. Freeze before the parser is read: the template tables are written from the typology and the R6-004 sidecar fields only (the feature brief excludes src/ai/ and every parser source), and the set's sha256 manifest is committed by this feature, which precedes R6-142, the first feature that runs the parser; E42 freezes that hash
- Acceptance: 10 paraphrases per brief (240), byte-identical on regeneration; every paraphrase's sidecar targets equal the original's; no paraphrase drops or adds an explicit constraint (checked by a template-level audit); every template carries exactly one Bhagat-Hovy class tag from the frozen class list and the README lists every excluded class with its reason (governance.r6_paraphrase_typology); the manifest hash is committed before any feature that invokes the parser merges; `ctest --preset windows-msvc-release -R "^(governance\.r6_paraphrase_set|governance\.r6_paraphrase_targets|governance\.r6_paraphrase_typology)"` passes

## A13

### Source passage

`docs/lab/engineering/research/register/sources/S567.json` lines 1-25

```
     1> {
     2>   "id": "S567",
     3>   "category": "hci",
     4>   "title": "Windows Desktop Design Guidelines: List Views (Usage patterns; Multiple-selection lists)",
     5>   "authors": "Microsoft",
     6>   "year": "2025 (page updated 2025-03-11; Windows 7 era guidance)",
     7>   "venue": "Microsoft Learn, Win32 UX guide",
     8>   "doi": "none",
     9>   "url": "https://learn.microsoft.com/en-us/windows/win32/uxguide/ctrl-list-views",
    10>   "access_date": "2026-11-30",
    11>   "verification_level": "official page",
    12>   "verified_via": "Read-only fetch of the guideline page on 2026-11-30 (MG-419).",
    13>   "locator": "Usage patterns (extended selection mode); Guidelines: Multiple-selection lists",
    14>   "claim": "Extended selection lets users extend a selection by dragging, with Shift+click for contiguous ranges and Ctrl+click for non-adjacent items; the guide recommends displaying the number of selected items (or a more meaningful selection metric), which both gives feedback and shows that multiple selection is supported; it also warns that a standard multiple selection is easy to clear by accident.",
    15>   "method": "Platform design guidelines (expert guidance).",
    16>   "limitations": "Written for Windows 7 list controls and not updated since; guidance for lists applied by analogy to a piano roll; not usability evidence for music editors.",
    17>   "provenance_license": "Cited and paraphrased only.",
    18>   "design_hypothesis": "Following the Windows modifier convention (Shift extends, Ctrl toggles) and always showing the selection count (notes and tracks) makes multi-note selection predictable and visible.",
    19>   "alternatives": "Shift toggles (some DAWs); selection count only in a status bar on demand.",
    20>   "test": "core.pianoroll_selection (Shift extends, Ctrl toggles, selection summary text); test_layered_roll_selection (visible count updates for mouse and keyboard paths).",
    21>   "decision": "Shift extends (adds the rectangle or range), Ctrl toggles; the roll always shows 'N notes selected in M tracks' (accessible description and status), and clearing requires an explicit Escape or click on empty space.",
    22>   "informs": [
    23>     "MG-419"
    24>   ]
    25> }
```

### Candidate ledger item

**MG-419** Selection tools

- Scope: Lasso, range, shift/control selection, note IDs and clear selection
- Acceptance: Keyboard and mouse equivalence; visible selection count

## A14

### Source passage

`docs/lab/design/orchestration/critique-iteration.md` lines 7-41

```
     7  `iterateCritique(snapshot, options, cancel)` works on a private copy of the snapshot's project. It never changes the
     8  shared composition state.
     9  
    10> The initial candidate is measured with the MG-216 critic. Each round then runs these steps:
    11> 
    12> 1. **Revise**: MG-217 `proposeRevisions` runs on the candidate's findings. Round `r` uses seeds
    13>    `seed + 100000 x r`, so every round explores different variants.
    14> 2. **Patch**: the first revision candidate (best Pareto front) is applied to a copy of the candidate.
    15>    The revision candidates are deterministic seeded regenerations of the finding's bars with the track's planned
    16>    engine (generate and test, see [revision-specialist.md](revision-specialist.md#what-the-reviser-is-and-what-it-is-not)),
    17>    not located note edits; a round can only improve what a different seed of the same engine happens to produce.
    18> 3. **Measure**: the critic measures the copy again with the same options.
    19> 4. **Decide**: the round is **accepted** when both of these hold:
    20>    - the finding load (the sum of |deviation| over the critic's findings) drops by at least `margin`;
    21>    - the number of findings does not grow.
    22> 
    23>    An accepted copy becomes the new candidate. Otherwise the round is **rejected** and the candidate rolls back to the
    24>    previous one.
    25> 
    26> ### Stop reasons
    27> 
    28> The loop stops at the first of these. Exactly one stop reason is reported.
    29> 
    30> | Reason | Condition |
    31> |---|---|
    32> | `cancelled` | the cancel flag is set |
    33> | `time` | `maxMillis` is exceeded |
    34> | `no_findings` | the critic reports no finding |
    35> | `budget` | a provider is configured and its call or output-token budget is spent |
    36> | `max_rounds` | the round limit is reached |
    37> | `no_candidate` | the revision specialist returns no candidate (errors are quoted) |
    38> | `stagnation` | `patience` consecutive rounds were rejected |
    39  
    40  ### Defaults
    41  
```

`docs/lab/design/orchestration/critique-iteration.md` lines 51-55

```
    51  
    52  The critic and revision options follow MG-216 and MG-217. Any option out of range gives `orch.iter.bad_request`.
    53  
    54> ## Traceability and rollback
    55> 
```

### Candidate ledger item

**MG-272** Metric localization

- Scope: Return bar/track/phrase slices, supporting note IDs, confidence and diagnostic suggestions.
- Acceptance: Localized fixture identifies planted defect without global mutation.

## A15

### Source passage

`docs/lab/round6/tools/blocks/a2_autonomous_production.py` lines 157-189

```
   157    "Pure policy object `mg::orch::StopPolicy` plus `AnytimeRecord`; no clock reads except through the injected "
   158    "AutonomousMode clock for testability. " + QTFREE)
   159  
   160> F(93, "Decision log and promotion guard", "O", [R + "091", R + "025"], "T18", "build", "offline",
   161>   ["C20-R4", "C09-R3", "C07-R3"], [],
   162>   ["src/orchestration/autonomy_log.cpp", "include/midigenesis/orchestration/autonomy_log.h",
   163>    "docs/lab/engineering/rounds/round6/contracts/autonomy-decision-log.md", "tests/r6/autonomy/log/"],
   164>   "Every loop step writes one record (schema mg.auto.decision/1) to the workspace before its effect is shown: step "
   165>   "kind, iteration, input and output revision hashes, check results per field, located fault, action and its "
   166>   "arguments, candidates considered with selection reason, stop evaluation, provider label (offline, mock, replay) and "
   167>   "budget used; records are append-only, hash-chained and survive a kill (MG-340 journal style). The log never holds raw "
   168>   "transcripts or credentials. A guard proves the loop cannot promote: promotion is reachable only through the "
   169>   "person's explicit `promote` (R6-025), and any promote attempted by loop code returns `orch.auto.promotion_refused` "
   170>   "and is logged",
   171>   ["core.r6_auto_decision_log", "core.r6_auto_never_promotes", "core.r6_auto_log_chain"],
   172>   "Each scripted run yields one record per step in order with an intact hash chain; a replayed log reproduces the "
   173>   "draft revisions; a planted loop-side promote call is refused and logged; no record contains a planted secret",
   174>   ["tests/r6/autonomy/log/ ctest logs", "docs/lab/engineering/rounds/round6/contracts/autonomy-decision-log.md"],
   175>   "Behaviour: every autonomous decision is inspectable and replayable (C20-R4), and promotion stays a person's act "
   176>   "(C09-R3, C07-R3). Basis: Cemri et al. 2025, doi:10.48550/arXiv.2503.13657 (failures of multi-agent LLM systems "
   177>   "are diagnosed from execution traces, which requires complete step records).",
   178>   "A step without a record, a broken chain, a reproduced revision that differs, or any loop-initiated promotion.",
   179>   "R6-091 scripted runs; a planted secret string in a mock reply.",
   180>   [("Storage?", "Workspace event records (MG-340 journal style) in the project directory, excluded from nothing; "
   181>     "raw transcripts stay opt-in and outside the log."),
   182>    ("Size limit?", "Per record at most 64 KiB; large candidate data referenced by revision hash, not copied."),
   183>    ("Promotion by the CLI?", "Only `promote` with explicit session and rationale (R6-025); `studio auto run` has no "
   184>     "promote flag.")],
   185>   "`mg::orch::DecisionLog` writing through the workspace store; the guard is a capability check in AutonomyLoop "
   186>   "plus a static test that the loop translation unit does not reference AutonomousMode::promote. " + QTFREE)
   187  
   188  F(94, "Fault locator and failure taxonomy", "O", [R + "091", R + "018", R + "036", R + "099", R + "102"], "T18",
   189    "build", "offline",
```

### Candidate ledger item

**MG-762** Decision log and promotion guard

- Scope: Every loop step writes one record (schema mg.auto.decision/1) to the workspace before its effect is shown: step kind, iteration, input and output revision hashes, check results per field, located fault, action and its arguments, candidates considered with selection reason, stop evaluation, provider label (offline, mock, replay) and budget used; records are append-only, hash-chained and survive a kill (MG-340 journal style). The log never holds raw transcripts or credentials. A guard proves the loop cannot promote: promotion is reachable only through the person's explicit `promote` (R6-025), and any promote attempted by loop code returns `orch.auto.promotion_refused` and is logged
- Acceptance: Each scripted run yields one record per step in order with an intact hash chain; a replayed log reproduces the draft revisions; a planted loop-side promote call is refused and logged; no record contains a planted secret; `ctest --preset windows-msvc-release -R "^(core\.r6_auto_decision_log|core\.r6_auto_never_promotes|core\.r6_auto_log_chain)"` passes

## A16

### Source passage

`docs/lab/research-review-audit/steer13/s13-claude-opening.md` lines 28-43

```
    28  
    29  ## 2. MIDI lane: what we learned about making songs
    30  
    31> - Frozen batches M0-M4: 136 attempts, 99 committed, 32 stopped at the 8192 plan-token limit, 5 plan refusals (s2).
    32>   26 of the 32 limit failures fall on five briefs (funk, gospel, waltz, cinematic, dnb), so more seeds will not fix
    33>   them. A committed song costs about 0.70 USD; the dry-run worst case is about 67x the actual cost.
    34> - T1 (bench): tools beat direct by +0.317 in paired acceptance; RR replicates it on new seed labels. T1b (tools@6 vs
    35>   @12) line 1 done (11.49 USD). plan16k (16000-token plans on the frozen build) was refused at the old 47 USD bound
    36>   and now runs at a 75 USD bound for that line only (§27). T2 (role tokens × turns, reserve build) runs now.
    37> 
    38> **Proposals.** Fix the plan-token failure class in the product (raise or split the plan limit, and a validator loop
    39> on the plan step) through a gated Round 8 feature. Size per-song caps on measured cost with a bounded worst case,
    40> not on the 67x ceiling.
    41  **Questions.** Stop spending seeds on the five always-failing briefs? Is a medium-vs-high effort probe worth more
    42  than plan16k?
    43  **Concede.** Metrics are guards; no listening claim is made by research.
```

`docs/lab/research-review-audit/agents-1210b/b24-13r3-review-crib.md` lines 18-24

```
    18  | F5 | E32 is reported in three lines (frozen not_run; corrected-build re-analysis; planned rerun after MG-1111). | §25 (ii), §29 + correction | 13.R3 agrees. Check R19-02 keeps three rows. |
    19  | F6 | `fullsong --mock yes` reaches the **real** adapter. `--dry-run` is ignored and sends. Route takes no brief (fixed reference and a hard-coded system text). | b9 §1 (R1-R3), C2; b15 F4 | 13.R3 H1 says "verify the route writes a fresh song". Already known: it does not. |
    20  | F7 | MG-1127 = fullsong variants on the key ring (13.R2a); lead treats it as FS-A. FS-B (brief, form, tool-turn bound) and FS-C (records, resume) follow MG-1078/1079. | 13.R2a (91af73e51); b9 §4 | H1/H5 should name MG-1127, FS-B, FS-C, MG-1078/1079/1101, not new work. |
    21> | F8 | Plan-token fix = MG-1128 (also the T2 observability fields). | §34 O-c result; §35; b6 §8-9 | 13.R3 G3 "bounded plan limit" duplicates MG-1128. |
    22  | F9 | b9 W arithmetic: at the full 140-window form, arm T's worst case is hundreds of USD per song (8 tool turns). A smaller form and a tool-turn bound are needed together. | b9 §5; b14 §5.3 (form ladder) | 13.R3 §4 bounds ("16 total requests", "12 tool rounds per song") do not fit a 140-window route. Flag. |
    23  | F10 | Red team of the 400 USD v1 (b2): 4 blockers. F1 T arm holds the judge (window_check_draft). F2 "tools" is a bundle. F3 all-windows conjunction is a floor/ceiling. F4 no brief input. | b15 §1, §7 | 13.R3's primary is again a "binary conjunction". It gives both arms validator diagnostics (partly answers F1/F2). It does not answer F3. Ask for window-share primary or form shrink. |
    24  | F11 | "MCP tools" in fullsong are harness tools, not the MCP registry. | b15 F5; b9 | 13.R3 lists 23 registry tools. Fullsong does not expose them. Also: role tools are capped at **20** (CLAUDE.md Round 3 rule). 23 breaks that cap. |
```

### Candidate ledger item

**MG-1128** Plan stage output limit, bounded continuation and single stop code

- Scope: the aisong plan call gets its own output-token limit, separate from the role limits; one bounded continuation turn when the plan stops at the limit, with its worst-case cost reserved before the send and no resend of an uncertain request; one failure code per stop reason (today one max-token stop is logged as both provider.max_tokens and response.truncated); tests: mock A1-A4, live L1-L2 under a cap. Source: research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were single plan calls at exactly 8192 output tokens with no repair; steering 13.R2 G3. Observability (research request, rulings section 35, research/paper 336942f6a): from Round 8 aisong's result.json records the turns used and the outcome of every role loop (success included), the role on each `wire.results[]` send, a budget.tokens refusal counter, the granted max_tokens of every call, and `--plan-max-tokens`. Size M+; the observability part may be split into its own id at the specify step if the feature grows past about 3 h (cycle-time rule 7). Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: the aisong plan stage, its provider stop mapping and result writer, their tests. Shared files: none
- Acceptance: mock A1-A4: the plan limit is applied apart from the role limits; a plan stopped at the limit gets exactly one continuation turn whose worst-case cost is reserved before the send, a reserve shortfall refuses it before any send, and an uncertain continuation is never resent; each stop reason gives exactly one failure code; result.json carries the per-role-loop turns and outcome, the role of each wire.results[] send, the budget.tokens refusal count, each call's granted max_tokens and --plan-max-tokens; live L1-L2 run only under an owner-approved cap; the feature's spec names the tests for each

## A17

### Source passage

`docs/lab/paper/evidence-register.json` lines 16388-16427

```
 16388     "counted": true
 16389    },
 16390    {
 16391>    "claim": "C17",
 16392>    "reason": "C17-R1",
 16393>    "work_key": "doi:10.5281/zenodo.4245389",
 16394>    "locator": "Sec 5.4 (PDF p.5); Sec 6, Table 2 and Fig. 4 (PDF p.6)",
 16395>    "finding": "Generated jazz lead sheets had medium- and long-term structureness indicators well below real pieces (e.g., long-term SI 0.10-0.14 vs 0.35; short-term SI was closer, 0.18-0.27 vs 0.36, and the model may repeat short fragments); in the generated piece rated highest on structureness, all traces of repetition disappeared beyond about 10 seconds, while the human piece repeated across 20-30 seconds.",
 16396>    "entailment": "One Transformer-XL jazz model lacked long-range repetition within 32-bar lead sheets; that a coordinating mechanism is needed is the authors' inference, not something the study tests.",
 16397>    "context": "Transformer-XL jazz lead sheets (WJazzD).",
 16398>    "limitations": "Small dataset; one style; structureness computed on audio renderings via fitness scape plots. Pieces are 32 bars, so 'long-term' means beyond about 15 s within a short lead sheet; Model B already had phrase/structure events and still lacked long repeats; Fig. 4 is one hand-picked piece pair; 'significantly lower' carries no statistical test.",
 16399>    "directness_worker": "direct",
 16400>    "counterevidence": "none found",
 16401>    "access": "full_text",
 16402>    "cache_sha256": "81a86b0c0de4c56d58bb2ef4f77515fe3d248337c07a07160f5f868afee6ffe5",
 16403>    "source_url": null,
 16404>    "revision": null,
 16405>    "provenance_ok": true,
 16406>    "review": {
 16407>     "reviewer": "independent-review-round17-rev02",
 16408>     "identity": "ok (REV-01: exact (recorded hash = archive bytes), MG-doc archive, arxiv-2008.01307.pdf;ax-2008.01307.pdf)",
 16409>     "locator_checked": "yes: pp.5-7 (Secs 5.4-7, Table 2, Fig. 4)",
 16410>     "finding_accurate": "yes",
 16411>     "verdict": "supports",
 16412>     "directness": "direct",
 16413>     "notes": "REV-02 verdict: accurate / supports-narrowly (entailment narrowed); the verdict applies to the wording in lit/C17.json as of this round. Table 2 SI values match (long 0.10-0.14 vs 0.35; short 0.18-0.27 vs 0.36). Fig. 4 text: 'almost no signs of repetition longer than 10 seconds' (p.6). Supports that one Transformer-XL lacked long-range repetition; that a coordinating mechanism is needed is the paper's inference, not a test."
 16414>    },
 16415>    "counted": true
 16416>   },
 16417>   {
 16418>    "claim": "C17",
 16419>    "reason": "C17-R1",
 16420>    "work_key": "doi:10.1109/tmm.2022.3161851",
 16421>    "locator": "Fig. 1 (PDF p.1); Sec VII-B, Table II (PDF pp.7-8)",
 16422>    "finding": "In prompt-based generation the melody drifts away from the opening theme as the piece proceeds (melody inconsistency 0.33 vs 0.09 in originals), and even the theme-conditioned model could not learn when to bring the theme back across song sections.",
 16423>    "entailment": "With 512-token training sequences, even a theme-conditioned model did not learn when the theme returns across sections (theme gap 9.48 vs 12.24 bars in originals, within the originals' spread), a shortfall of short-context training that fits R1's local-modelling point.",
 16424>    "context": "Pop piano (POP909).",
 16425>    "limitations": "Trained models; 512-token training sequences limit long-range learning, as the authors note. Fig. 1 is one song excerpt; theme gap 9.48 +/- 3.59 vs originals 12.24 +/- 11.32 lies inside the originals' SD (Table II); listening test used 12 of 29 songs, raters from the authors' circles; 'originals' are token re-renders.",
 16426>    "directness_worker": "direct",
 16427>    "counterevidence": "Same work (Table III): the 1024-token variant brought theme gap and consistency much closer to the originals, so the shortfall is largely a training-window effect, not a limit of theme conditioning.",
```

### Candidate ledger item

**MG-783** E02 plan ablation suite: brief-level adherence and off-target effects

- Scope: Run E02 through the studio CLI (R6-061: `studio reproduce` R6-009, `studio adherence` R6-007, `studio analyze`): full plan vs flat (primary), THEME stripped and REGISTER off (FOLLOW HARMONY is in 0 of 183 recorded plans and the engine-dependency ablation would need an engine change, so neither is run), on three input strata that are never pooled: the R6-004 songs and briefs (primary; their briefs state section count and order; LLM-written, by a Claude Code agent session), the accepted Claude-written MG-286 plans and the accepted Qwen plans (scored against the frozen R6-220 attribute sidecar of their tuning prompts, which state no sections). Primary: brief-level form adherence of the realised song (segment count and order against the brief's section targets, on a notes-only segmentation of the realised notes by the frozen stdlib script scripts/experiments/e02/analysis.py, which ignores the plan's SECTION statements and tags), full minus flat; the flat plan's declared section count is by_construction; realised key (KeyEvidence::NotesOnly) is an off-target equivalence secondary (TOST, margin 0.05); tempo and metre are by_construction checks; other off-target effects (fields the element does not control) by equivalence test; the element-specific drop is a by_construction manipulation check reported as a check. This folds in the former E16 (recorded-plan perturbation); the plan files are read through the R6-220 loader with mgl_sha256 verified
- Acceptance: Registered analysis ran; result recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"` passes; done when the registered analysis of E02 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## A18

### Source passage

`docs/lab/engineering/rounds/round3/research/usability-heuristics.md` lines 32-49

```
    32  
    33  ## Method
    34  
    35> One evaluator (this agent) inspected the source of the reviewed revision de63700 (src/gui unchanged at the commit
    36> that adds this note) against H1-H10 (S313, read with S314) and C1-C8 (S315). Inspection mode: reading the Qt Widgets
    37> code paths that build menus, docks, dialogs and editors and reasoning about their behaviour, including Qt default
    38> behaviour where stated. No interactive session was run and no screenshot was taken. Every finding cites the file and
    39> line that causes it and quotes identifiers that the checker verifies exist in those files. Reproduction steps are
    40> derived from the code paths and are written so the owner can follow them in the running studio.
    41> 
    42> Severity follows the NN/g scale (S316): 1 cosmetic, 2 minor, 3 major, 4 catastrophe; frequency, impact and persistence
    43> are stated per finding. NN/g recommends 3-5 independent evaluators (S317) and averaging about three raters (S316); with
    44> one evaluator the ratings are less reliable and the owner may re-rate them. Contrast figures in F15 are computed from
    45> the palette values in the code with the WCAG relative-luminance formula, assuming Qt blends the note colour with the
    46> background in gamma-encoded sRGB; they are calculations, not measurements of a screen.
    47  
    48  ## Heuristic coverage
    49  
```

`docs/lab/engineering/rounds/round3/research/usability-heuristics.md` lines 47-68

```
    47  
    48  ## Heuristic coverage
    49  
    50> | ID | Heuristic | Findings | Assessment |
    51> |---|---|---|---|
    52> | H1 | Visibility of system status | F02, F03, F04, F13, F14, F15, F17 | Save state, edit refusals, active track and drag progress are weakly or not visible. |
    53> | H2 | Match between system and real world | F12 | Provider settings live in a dock named after models; otherwise musical terms are used. |
    54> | H3 | User control and freedom | F01, F06, F07, F09, F10 | Undo/redo exist, but recovery decline, closed docks and whole-song replacement limit control. |
    55> | H4 | Consistency and standards | F06, F07, F12 | AI entry points differ in approval semantics; preferences saved but not reapplied. |
    56> | H5 | Error prevention | F01, F10 | Destructive defaults without explanation (recovery decline, New). |
    57> | H6 | Recognition rather than recall | F04, F09 | Active track and hidden docks must be remembered. |
    58> | H7 | Flexibility and efficiency of use | F05 | Expert shortcuts exist for menus, but note creation/selection has no keyboard path. |
    59> | H8 | Aesthetic and minimalist design | F08 | Fourteen docks compete in two tab groups. |
    60> | H9 | Recognize, diagnose and recover from errors | F01, F02, F03, F16 | Some refusals are silent; engine messages are shown unchanged and transiently. |
    61> | H10 | Help and documentation | F11 | Help menu offers only About. |
    62> | C1 | Promote learning by doing | F01 | Safe trial is undermined when recovery can be discarded with one answer. |
    63> | C2 | Help users adopt more efficient methods | F11 | No in-app shortcut reference or hints. |
    64> | C3 | Provide flexible and fluid pathways | none | Wizard, docks and menus already offer several independent paths; no rigid linear flow found in scope. |
    65> | C4 | Help users track actions and thought processes | F01 | Interrupted work depends on a journal that one dialog answer deletes; no visible history. |
    66> | C5 | Coordinate transitions among tools and workspaces | F07 | Four AI surfaces with different apply rules. |
    67> | C6 | Reduce clutter without reducing capability | F08 | Capabilities are all exposed at once instead of staged. |
    68> | C7 | Ease transitions between primary and secondary information | F04 | Context tracks cannot be seen while editing one track. |
```

### Candidate ledger item

**MG-345** Graceful shutdown

- Scope: Flush committed edits, persist draft and mark active tasks interrupted before close
- Acceptance: Close during generation, save failure and cancellation tests; never erase recovery on unrelated close

## A19

### Source passage

`docs/lab/engineering/research/source-register.md` lines 1818-1857

```
  1818  
  1819  - Claim (Abstract): A needfinding study found novices overwhelmed by the amount of generated music and frustrated by its non-determinism; a summative study of an interface with steering tools (restricting generation to chosen voices, example-based and semantic sliders, and multiple alternatives) reported higher trust, control, comprehension, sense of collaboration, self-efficacy and ownership.
  1820  - Method: Needfinding study followed by a summative user study comparing the steering interface with a baseline (details beyond the abstract unverified).
  1821> - Sample: Summative study N=21 (abstract); needfinding sample unverified
  1822> - Limitations / opposing findings: Abstract-level verification only: study conditions, needfinding sample and stated limitations unverified; novices only; one chorale-style model.
  1823> - Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
  1824> - Decision (design hypothesis): Offer scoped generation (lock or select tracks, voices and bars), a small bounded set of alternatives side by side, and semantic adjustment controls rather than a single regenerate button.
  1825> - Alternatives: Unbounded regenerate loop without scoping (reported as overwhelming).
  1826> - Test: MG-457 test: candidate generation respects a selected track/bar scope and returns a bounded, reproducible (seeded) set of alternatives.
  1827> - Informs: MG-307
  1828> 
  1829> **S328** Minhyang (Mia) Suh; Emily Youngblom; Michael Terry; Carrie J. Cai (2021). *AI as Social Glue: Uncovering the Roles of Deep Generative AI during Social Music Composition*. Proceedings of the 2021 CHI Conference on Human Factors in Computing Systems (CHI 2021), ACM. DOI 10.1145/3411764.3445219; <https://doi.org/10.1145/3411764.3445219>. Accessed 2026-11-30; verification: abstract (Crossref bibliographic record and the OpenAlex abstract for the DOI; the Google Research page returned 404.).
  1830> 
  1831> - Claim (Abstract): In pairs composing together, generative AI took on social roles: it helped establish common ground early, acted as a psychological safety net that encouraged creative risk-taking, helped groups progress past stalls and shifted collaborators' roles; the authors note AI could enrich, impede or alter social creativity.
  1832> - Method: Qualitative lab study of pairs composing a short musical phrase with and without AI.
  1833> - Sample: 30 participants in 15 pairs (abstract)
  1834> - Limitations / opposing findings: Abstract-level verification; pairs only, short phrase task, lab setting; participant backgrounds and stated limitations unverified.
  1835> - Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
  1836> - Decision (design hypothesis): Treat AI output as a cheap, discardable starting point: non-destructive draft branches, retained rejected candidates and approval before any change to accepted music.
  1837> - Alternatives: Direct application of AI output to the score (removes the safety-net quality).
  1838> - Test: MG-509/MG-369 tests: rejected candidates remain retrievable and autonomous output stays on a draft branch until promoted.
  1839> - Informs: MG-307
  1840> 
  1841> **S329** Emma Frid; Celso Gomes; Zeyu Jin (2020). *Music Creation by Example*. Proceedings of the 2020 CHI Conference on Human Factors in Computing Systems (CHI 2020), ACM. DOI 10.1145/3313831.3376514; <https://doi.org/10.1145/3313831.3376514>. Accessed 2026-11-30; verification: abstract (Crossref bibliographic record and the OpenAlex abstract for the DOI.).
  1842> 
  1843> - Claim (Abstract): An interface lets video creators supply an example song and then interactively regenerate and mix AI-generated background music; studies across the iterative design process indicated the by-example approach suited creators lacking audio-editing skills and yielded insights on designing and evaluating mixed-initiative creative interfaces.
  1844> - Method: Iterative design with user studies at several stages (study types per stage unverified).
  1845> - Sample: 104 video creators across the studies (abstract)
  1846> - Limitations / opposing findings: Abstract-level verification; target users are video creators needing background music, not composers; per-study breakdown unverified.
  1847> - Provenance / licence: Paper cited and paraphrased from its abstract; nothing copied.
  1848> - Decision (design hypothesis): Allow conditioning on the user's own reference material (their MIDI or a section of the current song) and partial, component-wise regeneration; never imitate named artists or copied songs.
  1849> - Alternatives: Text-only prompting (harder to express musical intent precisely).
  1850> - Test: MG-453 test: a region instruction can reference an existing section of the song as the example; MG-307 checker keeps the artist-imitation non-goal.
  1851> - Informs: MG-307
  1852> 
  1853> **S330** Michele Newman; Lidia J. Morris; Jin Ha Lee (2023). *Human-AI Music Creation: Understanding the Perceptions and Experiences of Music Creators for Ethical and Productive Collaboration*. Proceedings of the 24th International Society for Music Information Retrieval Conference (ISMIR 2023), pp. 80-88. DOI 10.5281/zenodo.10265227; <https://zenodo.org/records/10265227>. Accessed 2026-11-30; verification: abstract (Zenodo record (abstract and metadata) and the ISMIR 2023 programme page; the PDF could not be read as text.).
  1854> 
  1855> - Claim (Abstract): Music creators' reactions to AI music tools are polarized; from case studies analysed thematically the authors identify opportunities and challenges from creators' perspective and argue for a middle path of productive and ethical human-AI collaboration, drawing design implications.
  1856> - Method: Exploratory multiple case studies of music creators with thematic analysis (interview basis indicated by search snippets, unverified).
  1857> - Sample: Not stated in the verified abstract (snippets suggest six case studies; unverified)
```

### Candidate ledger item

**MG-1076** F23-3 Keyboard journeys, focus, small window and large font

- Scope: keyboard journeys, focus loss, small window, large font. Handle F23-3; group G17 (Wave 3). Start: PRE. Files: src/shell/responsive.*, inspector.cpp UI parts, tests/gui/. Shared files: S19. Draft predecessors: MG-1075
- Acceptance: R8F23-AC03, AC04 (round8-master-plan.md section 6); the feature's spec names the tests for each

## A20

### Source passage

`docs/lab/research-review-audit/steer13/s1-rc1-evidence.md` lines 58-71

```
    58  
    59  ## 3. Pre-analysis rulings (made before any adherence value exists)
    60  
    61> - **Arm C cell rule** (RUL §20.6). Arm C's cell is its plan realised offline at engine seeds 1-5 (ruling 15883d90a). A
    62>   cell is 0 under ITT only when no usable plan exists. A plan that exists but whose route failed later (R-3 P010: plan
    63>   `proposed`, HTTP 503 on call 10) is realised in the main analysis and counted 0 in a sensitivity row. By result.json
    64>   `plan.status`: 1 proposed, 17 refused (0 under ITT) (RUL §23). A provider refusal before any answer (R-1 P022 s2) is
    65>   operational missingness: excluded from the main analysis, 0 in a sensitivity row.
    66> - **Arm B is 0 under ITT.** No arm B cell has a plan: stage 2 30/30 ended `tool.loop_limit`; R-1 89/90 `tool.loop_limit`
    67>   plus P022 s2 (A1 §3.3).
    68> - **PP C vs B is not estimable** (0 eligible pairs) and no substitute comparison is made (RUL §20.7).
    69  
    70  ## 4. The share-vs-ring gap
    71  
```

`docs/lab/research-review-audit/steer13/s1-rc1-evidence.md` lines 107-116

```
   107  
   108  ## Open questions for ChatGPT
   109  
   110> 1. RC1 is exploratory and arm B failed by `tool.loop_limit` in every cell. Should the internal report present C vs B at
   111>    all, or only as a route-completion finding, given that B's ITT zero measures a route limit, not musical adherence?
   112> 2. Is reporting E32 three ways (frozen not_run, corrected-build re-analysis, exploratory rerun) clear to a reader, or
   113>    should the re-analysis appear only in the deviation register with the paper citing the frozen record alone?
   114  3. The gap shows the ring and the share use different charging rules for truncated answers. For the 400 USD study,
   115     should one rule be made authoritative before registration, and which one?
   116  4. Which descriptive process results (refusal rate by effort, truncation counts, cost per cell) are worth reporting
```

### Candidate ledger item

**MG-1101** F39-E Final turn without tools at the tool-loop limit

- Scope: final turn without tools at the tool-loop limit. Today `runToolLoop` (src/ai/toolloop.cpp:66 clamps maxIterations to 1..32; :190 returns `tool.loop_limit`) ends the cell with no final answer. New behaviour: when the limit is hit, send exactly one request with tools withheld. Its worst-case cost (max output tokens at the provider price) is reserved before the request. Its outcome is a valid answer or an invalid outcome with a reason, and it is journaled so a resume never sends it again (never a resend). Tests on a mock provider and transport spy: (1) the limit is hit; (2) exactly one tools-withheld request follows (the spy counts 1, the request has no tool list); (3a) a valid final answer is accepted; (3b) a tool call or malformed reply in the final turn gives an invalid outcome with no further request; (4) a reserve shortfall refuses the final turn before any send; (5) resume after a crash between the final send and its result records uncertain and does not resend. `studio_toolsafety_limits.cpp` scripts never_ends/repeat_call get the new expected sequence. Handle F39-E; group G18 (Wave 4). Start: X06; backlog only, never on the frozen build. Files: src/ai/toolloop.cpp, include/midigenesis/ai/toolloop.h (an option such as finalTurnWithoutTools, default on only for the post-X06 build), src/mcp/studio/studio_toolsafety_limits.cpp, src/cli/studio_toolsafety_inject.cpp (code mapping), toolloop journal hooks. Shared files: none (toolloop.cpp has no other Round 8 writer). Draft predecessors: MG-1079 (reserve), MG-1078 (transport spy)
- Acceptance: R8F39-AC02, AC03 (spec item from the RP-031 A+B research finding; appended id so no row is renumbered) (round8-master-plan.md section 6); the feature's spec names the tests for each

## A21

### Source passage

`docs/lab/engineering/rounds/round8/planning/F20-audition-alternatives-offline.md` lines 10-28

```
    10  recipe, F17 for the full song. Rule: audit and extend; no new alternative engine, no second preview engine.
    11  
    12  Acceptance references:
    13> - **R8F20-AC01** First offline song (human task where applicable): clean install, no key, no network; compose and
    14>   audition a short sketch; transport spy detects any call.
    15> - **R8F20-AC02** Diversity: several seeds/variants of one brief; canonical events compared; duplicates collapsed or
    16>   marked; metadata-only differences not counted.
    17> - **R8F20-AC03** Aligned audition (human task where applicable): two variants at the same selected bar; switch and
    18>   stop; common origin, no stuck note; cancel clears preview.
    19> - **R8F20-AC04** Reject all: shared with R8F14-AC04; own assertion: accepted song exact; crash during preview recovers.
    20> - **R8F20-AC05** AI refusal: unavailable provider or denied consent; explicit offline choice; reason shown, no silent
    21>   retry; mock proves zero transport.
    22> - **R8F20-AC06** Latency: same host, generation/render/preview timed apart; no duplicate/corrupt result for speed.
    23> 
    24> Exit (§6): offline no outbound, actual distinct playable alternatives, duplicate handling, no accepted-state mutation
    25> before accept, playback/cancel/recovery, first-song target measured, actual feedback or "not evaluated".
    26  
    27  ## 2. Current facts (file:line at e2e2415c6)
    28  
```

`docs/lab/engineering/rounds/round8/planning/F20-audition-alternatives-offline.md` lines 26-46

```
    26  
    27  ## 2. Current facts (file:line at e2e2415c6)
    28  
    29> - **Variant jobs.** `src/orchestration/variant_jobs.cpp` (609 lines): `VariantJobService::request` :389, `next` :483,
    30>   `finish` :538, `run` :593, `cancelRemaining` :475, `writeNotRun` :459. `nativeVariantGenerator` :330-356 copies the
    31>   base score, calls `edit::regenerateRegion` with only the seed changed, and stores a `patchBetween` note patch
    32>   (requests 0, tokens 0). **No duplicate or distinctness check** exists in variant_jobs.cpp or candidate_store.cpp
    33>   (no match for duplicate/identical). Two seeds that give the same notes become two candidates. This is the AC02 gap.
    34> - **Candidates and decisions.** `src/orchestration/candidate_store.cpp` (339 lines);
    35>   `src/gui/candidate_decisions_panel.cpp`: accept "exactly the previewed part" (:118-120), reject keeps the music and
    36>   can be withdrawn (:121-126, MG-509 disposition :198), selection change invalidates the preview (:170). Accept-only-
    37>   what-was-previewed already exists; AC04 must prove it at the service layer, not only the widget.
    38> - **A/B audition.** `src/export/ab_audition.cpp` (80 lines): `prepareAbPair` :25 aligns channel/program/mute/solo/
    39>   volume/pan to A and lists each alignment (:39-49); `planAbSwitch` :69 keeps the position and reports bar/beat (:75).
    40>   Controller and panel: `src/gui/ab_audition_controller.cpp` (205), `src/gui/ab_audition_panel.cpp`. Compare dock:
    41>   `src/gui/compare_dock.cpp` (160). Transport: `src/core/transport.cpp`, `include/midigenesis/qt/transport.h`,
    42>   `include/midigenesis/qt/transport_counters.h` (the counter a no-send spy can read).
    43> - **Start and quick start.** `src/composer/quickstart.cpp` (330): draft text/parse (:95, :106) carries a provider
    44>   reference (:100, :131); folder name and location checks (:137, :153). `src/gui/start_screen.cpp` (342).
    45>   Owner amendment 2026-12-01 (CLAUDE.md): AI is offered first; offline fallback always announced.
    46> - **Existing tests (keep, map):** core.variant_jobs, core.variant_ranking, core.ab_audition, core.candidate_store,
```

### Candidate ledger item

**MG-1072** F20-a Variant distinctness, reject-all and aligned switch plan

- Scope: distinctness hash and duplicate marking, reject-all with no mutation, aligned switch plan. Handle F20-a; group G16 (Wave 3). Start: PRE. Files: variant_jobs.cpp (except nativeVariantGenerator), candidate_store.cpp, ab_audition.*, variant_distinct_check.cpp, audition_align_check.cpp. Shared files: S14, S20b. Draft predecessors: MG-1059, MG-1068, MG-1010, MG-1071
- Acceptance: R8F20-AC02, AC04, AC03 (core) (round8-master-plan.md section 6); the feature's spec names the tests for each

## A22

### Source passage

`docs/lab/paper/sources.csv` lines 1-6

```
     1  work_key,bibkey,authors,title,year,venue,venue_type,doi,arxiv,openalex,landing_url,pdf_url,pdf_url_method,license,access,cache_root,cache_file,cache_sha256,sha_match,cache_status,round,compared_system,used_in
     2  aaai:aaai88-009,,Thomas Dean; Mark Boddy,An Analysis of Time-Dependent Planning,1988,Proceedings of AAAI-88,conference,,,,https://cdn.aaai.org/AAAI/1988/AAAI88-009.pdf,https://cdn.aaai.org/AAAI/1988/AAAI88-009.pdf,manual,,full_text,docs/lab/pdf,deanboddy1988.pdf,6559c7f4933aa178cb0de5d716c3fb3526c24b837997f31235a013aeaab56102,True,hash-verified,1,False,C12-R4:partial:indirect
     3> acl:2024.findings-acl.373,Yuan2024chatmusician,Ruibin Yuan; Hanfeng Lin; Yi Wang; Zeyue Tian; Shangda Wu; Tianhao Shen; Ge Zhang; Yuhang Wu; Cong Liu; Ziya Zhou; Liumeng Xue; Ziyang Ma; Qin Liu; Tianyu Zheng; Yizhi Li; Yinghao Ma; Yiming Liang; Xiaowei Chi; Ruibo Liu; Zili Wang; Chenghua Lin; Qifeng Liu; Tao Jiang; Wenhao Huang; Wenhu Chen; Jie Fu; Emmanouil Benetos; Gus Xia; Roger Dannenberg; Wei Xue; Shiyin Kang; Yike Guo,ChatMusician: Understanding and Generating Music Intrinsically with LLM,2024,"Findings of the Association for Computational Linguistics: ACL 2024, pages 6252-6271 (Bangkok, Thailand)",conference,10.18653/v1/2024.findings-acl.373,2402.16153,W4402670276,https://aclanthology.org/2024.findings-acl.373,https://aclanthology.org/2024.findings-acl.373.pdf,cache-match,cc-by,full_text,docs/lab/pdf,acl-2024.findings-acl.373.pdf,d843c60fabcc4aa72aef94e04fab948842b7944026f26063be2ad9638e6853a7,True,hash-verified,1,ChatMusician,C01-R2:counted:direct; C01-R2:contrary:; C02-R2:contrary:
     4  acl:2026.nlp4musa-1.5,,,"How Far Can Pretrained LLMs Go in Symbolic Music? Controlled Comparisons of Supervised and Preference-based Adaptation (Kumar, Karystinaios, Widmer, Schedl; NLP4MusA 2026, pp. 27-32)",,,other,,,,,,none,,abstract_only,,,,missing,not-cached,2,False,C13-R1:contrary:
     5  arxiv:1306.1461,Sturm2013the,Bob L. Sturm,"The GTZAN dataset: Its contents, its faults, their effects on evaluation, and its future use",2013,arXiv 1306.1461v2 (2013 preprint),preprint,10.48550/arXiv.1306.1461,1306.1461,W3102568015,https://arxiv.org/abs/1306.1461,https://arxiv.org/pdf/1306.1461,arxiv,,full_text,docs/lab/pdf,repro-sturm-gtzan-1306.1461.pdf,ce8c32d8a72e8be11cc3858629185716c3494817bfdd9a6e39d7e5f55edae244,True,hash-verified,2,False,C16-R4:contrary:indirect; C20-R3:counted:direct
     6  arxiv:1403.5607,Gelbart2014bayesian,Michael A. Gelbart; Jasper Snoek; Ryan P. Adams,Bayesian Optimization with Unknown Constraints,2014,arXiv preprint 1403.5607 v1 (identity from arXiv API; later conference version not resolved here),preprint,,1403.5607,W1701825639,https://arxiv.org/abs/1403.5607,https://arxiv.org/pdf/1403.5607v1,cache-match,,full_text,docs/lab/pdf,arxiv-1403.5607.pdf,081d31c2f676ec6f7c60213f3451cb4e3acbb684b07f2cadc0ddf2a1e05a3310,True,hash-verified,2,False,C14-R4:counted:direct
```

`docs/lab/paper/sources.csv` lines 59-65

```
    59  arxiv:2305.14325,,Yilun Du; Shuang Li; Antonio B. Torralba; Joshua B. Tenenbaum; Igor Mordatch,Improving Factuality and Reasoning in Language Models through Multiagent Debate,2024,International Conference on Machine Learning,conference,,2305.14325,W4378509427,https://arxiv.org/abs/2305.14325,https://arxiv.org/pdf/2305.14325v1,cache-match,,full_text,docs/lab/pdf,arxiv-2305.14325.pdf,b302ff15202dc3cda03f40ea1ac92b29e1519978540b345af92991f6d3e619b4,missing,name-only,1,False,C06-R3:contrary:
    60  arxiv:2305.15771,Valmeekam2023on,Karthik Valmeekam; Matthew Marquez; Sarath Sreedharan; Subbarao Kambhampati,On the Planning Abilities of Large Language Models - A Critical Investigation,2023,"Advances in Neural Information Processing Systems 36 (NeurIPS 2023), per OpenAlex W7133237860",conference,10.48550/arXiv.2305.15771,2305.15771,W7133237860,https://arxiv.org/abs/2305.15771,https://arxiv.org/pdf/2305.15771v2,cache-match,,full_text,docs/lab/pdf,arxiv-2305.15771.pdf,72f198a46489c9f5012c9be3032843613058e868d5f6b76631c942d6db11da28,True,hash-verified,1,False,C02-R4:counted:direct; C04-R2:contrary:indirect
    61  arxiv:2305.19234,,,Grammar Prompting for Domain-Specific Language Generation with Large Language Models,,arXiv preprint,preprint,,2305.19234,,https://arxiv.org/abs/2305.19234,https://arxiv.org/pdf/2305.19234,arxiv,,abstract_only,,,,missing,not-cached,2,False,C01-R2:contrary:
    62> arxiv:2306.00110,Lu2023musecoco,Peiling Lu; Xin Xu; Chenfei Kang; Botao Yu; Chengyi Xing; Xu Tan; Jiang Bian,MuseCoco: Generating Symbolic Music from Text,2023,arXiv preprint,preprint,,2306.00110,W4379251846,https://arxiv.org/abs/2306.00110,https://arxiv.org/pdf/2306.00110v1,cache-match,,full_text,docs/lab/pdf,arxiv-2306.00110.pdf,a203a761ab51f500d327131997390877d515ea85ca575b330c1d026c2392debe,True,hash-verified,1,MuseCoco,C01-R1:counted:direct; C01-R3:counted:indirect; C01-R4:counted:direct; C17-R4:contrary:direct
    63  arxiv:2306.09896,Olausson2024is,Theo X. Olausson; Jeevana Priya Inala; Chenglong Wang; Jianfeng Gao; Armando Solar-Lezama,Is Self-Repair a Silver Bullet for Code Generation?,2024,ICLR 2024 (per arXiv comment),conference,10.48550/arxiv.2306.09896,2306.09896,W4381252103,https://arxiv.org/abs/2306.09896,https://arxiv.org/pdf/2306.09896v5,cache-match,,full_text,docs/lab/pdf,arxiv-2306.09896.pdf,bbf89da95d94dd6ad9f1de2e05a48e0579d1b9f60042083c1949561485b71c7f,True,hash-verified,1,False,C04-R3:counted:direct; C05-R3:contrary:direct; C06-R3:contrary:
    64  arxiv:2306.10548,,Ruibin Yuan; Yinghao Ma; Yizhi Li; Ge Zhang; Xingran Chen; Hanzhi Yin; Le Zhuo; Yiqi Liu; Jiawen Huang; Zeyue Tian; Binyue Deng; Ningzhi Wang; Chenghua Lin; Emmanouil Benetos; Anton Ragni; Norbert Gyenge; Roger Dannenberg; Wenhu Chen; Gus Xia; Wei Xue; Si Liu; Shi Wang; Ruibo Liu; Yike Guo; Jie Fu,MARBLE: Music Audio Representation Benchmark for Universal Evaluation,2023,"NeurIPS 2023 Datasets and Benchmarks Track (arXiv 2306.10548, camera-ready version)",preprint,10.48550/arxiv.2306.10548,2306.10548,,https://arxiv.org/abs/2306.10548,https://arxiv.org/pdf/2306.10548v4,cache-match,,full_text,docs/lab/pdf,arxiv-2306.10548.pdf,b89593b94aa22b490568f865244ba794169f43eb90d3f6cf415458265a225072,True,hash-verified,2,False,C20-R2:partial:indirect
    65  arxiv:2307.03544,,Emmanouil Karystinaios; Gerhard Widmer,Roman Numeral Analysis with Graph Neural Networks: Onset-wise Predictions from Note-wise Features,2023,ISMIR 2023 (per arXiv comment); read as arXiv 2307.03544v2,conference,10.48550/arxiv.2307.03544,2307.03544,W4383860600,https://arxiv.org/abs/2307.03544,https://arxiv.org/pdf/2307.03544v2,arxiv,cc-by,full_text,docs/lab/pdf,arxiv-2307.03544.pdf,01f778c8d553ead645e3dac1cdb280b233683175dd8f5bcd2128c23dbebfc210,True,hash-verified,2,False,C03-R3:contrary:direct
```

`docs/lab/paper/sources.csv` lines 72-78

```
    72  arxiv:2310.08118,Valmeekam2023can,Karthik Valmeekam; Matthew Marquez; Subbarao Kambhampati,Can Large Language Models Really Improve by Self-critiquing Their Own Plans?,2023,arXiv,preprint,10.48550/arXiv.2310.08118,2310.08118,W4387635374,https://arxiv.org/pdf/2310.08118,https://arxiv.org/pdf/2310.08118,arxiv,,full_text,docs/lab/pdf,arxiv-2310.08118.pdf,56495b52c8bf00de04ac997026933636692eff32b9fe4b707e79528145d4d362,True,hash-verified,2,False,C02-R4:counted:direct; C06-R1:contrary:indirect; C06-R4:partial:direct
    73  arxiv:2310.08497,Fradet2023impact,Nathan Fradet; Nicolas Gutowski; Fabien Chhel; Jean-Pierre Briot,Impact of Time and Note Duration Tokenizations on Deep Learning Symbolic Music Modeling,2023,"Proceedings of the 24th International Society for Music Information Retrieval Conference (ISMIR 2023), Milan, pp. 89-97",conference,10.5281/zenodo.10265229,2310.08497,W4387635857,https://zenodo.org/record/10265229,https://arxiv.org/pdf/2310.08497,openalex-oa,cc-by,full_text,docs/lab/pdf,ismir2023-fradet.pdf,9ba1e23cb34a27e248b0324d71f8057f9d7ab44bab2e7cb50ad9726a354083be,True,hash-verified,1,False,C08-R2:counted:indirect; C16-R1:contrary:direct
    74  arxiv:2310.11324,,Melanie Sclar; Yejin Choi; Yulia Tsvetkov; Alane Suhr,Quantifying Language Models' Sensitivity to Spurious Features in Prompt Design or: How I learned to start worrying about prompt formatting,2024,International Conference on Learning Representations,conference,,2310.11324,W4387799916,https://arxiv.org/abs/2310.11324,https://arxiv.org/pdf/2310.11324v2,cache-match,,full_text,docs/lab/pdf,arxiv-2310.11324.pdf,997d46a1fdb83e3d09d0146f70e891bb1d8e8c49153404054bab61735db52aae,missing,name-only,1,False,C11-R1:contrary:
    75> arxiv:2310.11954,,"Dingyao Yu; Kaitao Song; Peiling Lu; He, Tianyu; Xu Tan; Wei Ye; Shikun Zhang; Bian, Jiang",MusicAgent: An AI Agent for Music Understanding and Generation with Large Language Models,2023,arXiv,preprint,10.18653/v1/2023.emnlp-demo.21,2310.11954,W4387800910,https://doi.org/10.18653/v1/2023.emnlp-demo.21,https://arxiv.org/pdf/2310.11954v2,cache-match,,full_text,docs/lab/pdf,arxiv-2310.11954.pdf,491f84ff605dd5918bd7be609ac314435d645b560727a8c1bfa2b9f2845b7edf,missing,name-only,1,MusicAgent,
    76  arxiv:2310.13032,Bradley2024qualitydiversity,Herbie Bradley; Andrew Dai; Hannah Teufel; Jenny Zhang; Koen Oostermeijer; Marco Bellagente; Jeff Clune; Kenneth Stanley; Gregory Schott; Joel Lehman,Quality-Diversity through AI Feedback,2024,ICLR 2024 (OpenAlex W4387891162); arXiv v4 read,conference,,2310.13032,W4387891162,https://arxiv.org/abs/2310.13032,https://arxiv.org/pdf/2310.13032v4,cache-match,,full_text,docs/lab/pdf,arxiv-2310.13032.pdf,c7f46dcdc00ebadc71f8a96c9a85bd325e2233693b05dc2d03cd6c629bd46fc8,True,hash-verified,2,False,C14-R3:counted:direct
    77  arxiv:2311.01616,Gui2024adapting,Azalea Gui; Hannes Gamper; Sebastian Braun; Dimitra Emmanouilidou,Adapting Frechet Audio Distance for Generative Music Evaluation,2024,IEEE International Conference on Acoustics Speech and Signal Processing,conference,10.1109/icassp48485.2024.10446663,2311.01616,W4392902957,https://arxiv.org/abs/2311.01616,https://arxiv.org/pdf/2311.01616,arxiv,,full_text,docs/lab/pdf,2311.01616.pdf,e1e1f6dc7bf03f648710390f877a00338cf16dfc46a6a663c8cf4aa2c4459e1a,True,hash-verified,2,False,C13-R1:contrary:direct; C13-R2:counted:indirect; C13-R4:counted:direct
    78  arxiv:2311.17371,,Andries Smit; Paul Duckworth; Nathan Grinsztajn; Thomas D. Barrett; Arnu Pretorius,Should we be going MAD? A Look at Multi-Agent Debate Strategies for LLMs,2024,International Conference on Machine Learning,conference,,2311.17371,W4389217455,https://arxiv.org/abs/2311.17371,https://arxiv.org/pdf/2311.17371v3,cache-match,,full_text,docs/lab/pdf,arxiv-2311.17371.pdf,cf31ec80f408df56d7e6010fb28fc04094638830d6d94ed9dd8f0965577c57f2,missing,name-only,1,False,C04-R3:contrary:
```

`docs/lab/paper/sources.csv` lines 84-90

```
    84  arxiv:2402.04229,,Geoffrey Cideron; Sertan Girgin; Mauro Verzetti; Damien Vincent; Matej Kastelic; Zalan Borsos; Brian McWilliams; Victor Ungureanu; Olivier Bachem; Olivier Pietquin; Matthieu Geist; Leonard Hussenot; Neil Zeghidour; Andrea Agostinelli,MusicRL: Aligning Music Generation to Human Preferences,2024,ICML 2024 (PMLR 235),conference,10.48550/arxiv.2402.04229,2402.04229,W4391632167,https://arxiv.org/abs/2402.04229,https://arxiv.org/pdf/2402.04229,arxiv,,full_text,docs/lab/pdf,2402.04229.pdf,cf418918748f13b8d242046d2b1ceade7a7b44cc8c698e270e585d32ad254703,True,hash-verified,2,False,C13-R3:contrary:direct
    85  arxiv:2402.07530,Antunes2024reproducibility,Antunes; Hill,"Reproducibility, Replicability and Repeatability: A survey of reproducible research with a focus on high performance computing",2024,Computer Science Review (per the PDF header); read as arXiv 2402.07530,preprint,,2402.07530,,https://arxiv.org/abs/2402.07530,https://arxiv.org/pdf/2402.07530,arxiv,,full_text,docs/lab/pdf,arxiv-2402.07530.pdf,8556d6ef318f223540f276bf73fd355e1f0c8f9cc6646acc33d65905bb8c10ae,True,hash-verified,2,False,C20-R1:counted:indirect
    86  arxiv:2402.08115,Stechly2025on,Kaya Stechly; Karthik Valmeekam; Subbarao Kambhampati,On the Self-Verification Limitations of Large Language Models on Reasoning and Planning Tasks,2025,"Proceedings of ICLR 2025 (published version verified 2026-12-04 via OpenAlex W4391833261; arXiv v2 read, locators are v2 pages)",conference,,2402.08115,W4391833261,https://proceedings.iclr.cc/paper_files/paper/2025/hash/f3c5e56274140e0420baa3916c529210-Abstract-Conference.html,https://arxiv.org/pdf/2402.08115v2,cache-match,,full_text,docs/lab/pdf,arxiv-2402.08115.pdf,90544a98c961a4c94414d58f8cd39be6f166974e14332abadbdf6a0b41b8e9c4,True,hash-verified,1,False,C02-R4:contrary:direct; C04-R3:counted:direct; C06-R1:contrary:; C06-R4:counted:direct
    87> arxiv:2402.17785,,"Liang, Xia; Du, Xingjian; Jiaju Lin; Zou, Pei; Wan, Yuan; Zhu, Bilei",ByteComposer: a Human-like Melody Composition Method based on Language Model Agent,2024,arXiv,preprint,,2402.17785,W4392342200,https://arxiv.org/abs/2402.17785,https://arxiv.org/pdf/2402.17785v2,cache-match,cc-by-nc-sa,full_text,docs/lab/pdf,arxiv-2402.17785.pdf,d8934a1987d0494d8bc1475879eed87d64528727b771283a942675251c11587b,missing,name-only,1,ByteComposer,
    88  arxiv:2402.18158,,S. Li; X. Ning; L. Wang; et al. (9 authors),Evaluating Quantized Large Language Models,2024,ICML 2024,conference,10.48550/arXiv.2402.18158,2402.18158,W4392340571,https://arxiv.org/abs/2402.18158,https://arxiv.org/pdf/2402.18158,arxiv,other-oa,full_text,docs/lab/pdf,arxiv-2402.18158.pdf,158aadce80d7165775216d1f7bfdfac9799c9dab23dcf413e731d9334cfeb6a0,True,hash-verified,2,False,C11-R3:contrary:indirect
    89  arxiv:2404.03602,,"Kamoi, Ryo; Das, Sarkar Snigdha Sarathi; Lou, Renze; Ahn, Jihyun Janice; Zhao, Yilun; Lu, Xiaoxin; Zhang, Nan; Zhang, Yusen; Zhang, Ranran Haoran; Vummanthala, Sujeeth Reddy; Dave, Salika; Qin, Shaobo; Cohan, Arman; Yin, Wenpeng; Zhang, Rui",Evaluating LLMs at Detecting Errors in LLM Responses,2024,COLM 2024,other,10.48550/arXiv.2404.03602,2404.03602,W4394007697,https://arxiv.org/abs/2404.03602,https://arxiv.org/pdf/2404.03602,arxiv,cc-by,full_text,docs/lab/pdf,arxiv-2404.03602.pdf,48e7d39d62e6ef951ac685286d8c9e2c2d5e93b4e20e6043750446bb862e85bf,True,hash-verified,2,False,C04-R3:contrary:direct
    90  arxiv:2404.06393,,Xingwei Qu; Yuelin Bai; Yinghao Ma; Ziya Zhou; Ka Man Lo; Jiaheng Liu; Ruibin Yuan; Lejun Min; Xueling Liu; Tianyu Zhang; Xinrun Du; Shuyue Guo; Yiming Liang; Yizhi Li; Shangda Wu; Junting Zhou; Tianyu Zheng; Ziyang Ma; Fengze Han; Wei Xue; Gus Xia; Emmanouil Benetos; Xiang Yue; Chenghua Lin; Xu Tan; Stephen W. Huang; Jie Fu; Ge Zhang,MuPT: A Generative Symbolic Music Pretrained Transformer,2025,International Conference on Learning Representations,conference,,2404.06393,W4394774588,https://arxiv.org/abs/2404.06393,https://arxiv.org/pdf/2404.06393v4,cache-match,other-oa,full_text,docs/lab/pdf,arxiv-2404.06393.pdf,e34a031bc5ce507336736f4f98de89b92939f5b532390f7a7828b9bfb6258952,missing,name-only,1,False,C01-R2:contrary:
```

`docs/lab/paper/sources.csv` lines 152-158

```
   152  arxiv:2507.02076,Alomrani2025reasoning,Mohammad Ali Alomrani; Yingxue Zhang; Derek Li; et al. (17 authors),Reasoning on a Budget: A Survey of Adaptive and Controllable Test-Time Compute in LLMs,2025,arXiv preprint (v1),preprint,10.48550/arXiv.2507.02076,2507.02076,W6891926766,https://arxiv.org/abs/2507.02076,https://arxiv.org/pdf/2507.02076,arxiv,,full_text,docs/lab/pdf,2507.02076.pdf,031a7af9a2244706f2a75642bcf5acf03d05a871a5f41a2eb5a5b9bc895e2eec,True,hash-verified,2,False,C12-R1:counted:direct
   153  arxiv:2508.17536,,"Choi, Hyeong Kyu; Zhu, Xiaojin; Li, Sharon",Debate or Vote: Which Yields Better Decisions in Multi-Agent Large Language Models?,2025,NeurIPS 2025,conference,10.48550/arXiv.2508.17536,2508.17536,W7196961442,https://arxiv.org/abs/2508.17536,https://arxiv.org/pdf/2508.17536,arxiv,,full_text,docs/lab/pdf,arxiv-2508.17536.pdf,746419f4aabe6fd0f305b4a3d8b9e2aa5924d40bd422b423d93b2803ecf07060,True,hash-verified,2,False,C04-R3:contrary:direct
   154  arxiv:2509.00051,Kader2025a,Faria Binte Kader; Santu Karmaker,A Survey on Evaluation Metrics for Music Generation,2025,arXiv preprint 2509.00051,preprint,10.48550/arXiv.2509.00051,2509.00051,W4416681998,https://arxiv.org/abs/2509.00051,https://arxiv.org/pdf/2509.00051v1,arxiv,cc-by,full_text,docs/lab/pdf,arxiv-2509.00051.pdf,d6925938d2b9b7147dbe0fb810adb61c58bb3515de99b150d0f04a5420b69852,True,hash-verified,1,False,C02-R1:contrary:indirect; C13-R1:counted:indirect; C16-R2:contrary:indirect
   155> arxiv:2509.00132,,Peiwen Xing; Aske Plaat; Bas van Stein,CoComposer: LLM Multi-agent Collaborative Music Composition,2025,arXiv,preprint,,2509.00132,W4416681942,https://arxiv.org/abs/2509.00132,https://arxiv.org/pdf/2509.00132v1,cache-match,cc-by,full_text,docs/lab/pdf,arxiv-2509.00132.pdf,e191fb0de777fbcb3d94c8e4b775813d67c77e887273b9132b1f5c88338bdd5a,True,hash-verified,1,CoComposer,C04-R1:contrary:
   156  arxiv:2509.03312,,Guibin Zhang; Junhao Wang; Junjie Chen; Wangchunshu Zhou; Kun Wang; Shuicheng Yan,AgenTracer: Who Is Inducing Failure in the LLM Agentic Systems?,2026,International Conference on Learning Representations,conference,10.48550/arxiv.2509.03312,2509.03312,W4416716969,https://arxiv.org/abs/2509.03312,https://arxiv.org/pdf/2509.03312,arxiv,,full_text,docs/lab/pdf,2509.03312.pdf,f4461ace11c5c9d33eee81cf3a8584ff7cbeba210933de1c2990500aee5d693e,True,hash-verified,2,False,C05-R4:contrary:direct
   157  arxiv:2509.05666,Mikaitis2026accuracy,Mikaitis; Giordano; Rizyal,Accuracy of Mathematical Functions in Julia,2026,ACM Transactions on Mathematical Software (doi:10.1145/3860891); read as arXiv v2,journal,10.1145/3860891,2509.05666,W4414763761,https://arxiv.org/abs/2509.05666,https://arxiv.org/pdf/2509.05666v2,arxiv,,full_text,docs/lab/pdf,arxiv-2509.05666.pdf,0582e0882d4577c941791a1e20ae927df4375a467e9effc5e5463e9fb56fc30a,True,hash-verified,2,False,C20-R1:counted:indirect
   158  arxiv:2509.11183,,Emmanouil Karystinaios,WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation,2025,arXiv,preprint,,2509.11183,W4415087895,https://arxiv.org/abs/2509.11183,https://arxiv.org/pdf/2509.11183v1,cache-match,cc-by,full_text,docs/lab/pdf,arxiv-2509.11183.pdf,44061f5c4c32489c69731020620b60a85c0caed17e28542775af550013b36949,missing,name-only,1,WeaveMuse,
```

`docs/lab/paper/sources.csv` lines 155-160

```
   155  arxiv:2509.00132,,Peiwen Xing; Aske Plaat; Bas van Stein,CoComposer: LLM Multi-agent Collaborative Music Composition,2025,arXiv,preprint,,2509.00132,W4416681942,https://arxiv.org/abs/2509.00132,https://arxiv.org/pdf/2509.00132v1,cache-match,cc-by,full_text,docs/lab/pdf,arxiv-2509.00132.pdf,e191fb0de777fbcb3d94c8e4b775813d67c77e887273b9132b1f5c88338bdd5a,True,hash-verified,1,CoComposer,C04-R1:contrary:
   156  arxiv:2509.03312,,Guibin Zhang; Junhao Wang; Junjie Chen; Wangchunshu Zhou; Kun Wang; Shuicheng Yan,AgenTracer: Who Is Inducing Failure in the LLM Agentic Systems?,2026,International Conference on Learning Representations,conference,10.48550/arxiv.2509.03312,2509.03312,W4416716969,https://arxiv.org/abs/2509.03312,https://arxiv.org/pdf/2509.03312,arxiv,,full_text,docs/lab/pdf,2509.03312.pdf,f4461ace11c5c9d33eee81cf3a8584ff7cbeba210933de1c2990500aee5d693e,True,hash-verified,2,False,C05-R4:contrary:direct
   157  arxiv:2509.05666,Mikaitis2026accuracy,Mikaitis; Giordano; Rizyal,Accuracy of Mathematical Functions in Julia,2026,ACM Transactions on Mathematical Software (doi:10.1145/3860891); read as arXiv v2,journal,10.1145/3860891,2509.05666,W4414763761,https://arxiv.org/abs/2509.05666,https://arxiv.org/pdf/2509.05666v2,arxiv,,full_text,docs/lab/pdf,arxiv-2509.05666.pdf,0582e0882d4577c941791a1e20ae927df4375a467e9effc5e5463e9fb56fc30a,True,hash-verified,2,False,C20-R1:counted:indirect
   158> arxiv:2509.11183,,Emmanouil Karystinaios,WeaveMuse: An Open Agentic System for Multimodal Music Understanding and Generation,2025,arXiv,preprint,,2509.11183,W4415087895,https://arxiv.org/abs/2509.11183,https://arxiv.org/pdf/2509.11183v1,cache-match,cc-by,full_text,docs/lab/pdf,arxiv-2509.11183.pdf,44061f5c4c32489c69731020620b60a85c0caed17e28542775af550013b36949,missing,name-only,1,WeaveMuse,
   159  arxiv:2509.13658,Ji2025ssimuse,Shulei Ji; Zihao Wang; Le Ma; Jiaxing Yu,SSIMuse: Assessing Data Replication in Symbolic Music via an Adapted Structural Similarity Index Measure,2025,arXiv preprint (v2),preprint,,2509.13658,W4416254766,https://arxiv.org/abs/2509.13658,https://arxiv.org/pdf/2509.13658v2,cache-match,,full_text,docs/lab/pdf,ax-2509.13658.pdf,228121e90d5a990a4bcbc2f7235f9a5487a9c9e718d7a6aa0bf14e214b05a6ac,True,hash-verified,1,False,C18-R4:counted:direct; C18-R4:contrary:
   160  arxiv:2509.16662,Choi2025on,Eunjin Choi; Hyerin Kim; Jiwoo Ryu; Juhan Nam; Dasaem Jeong,On the De-duplication of the Lakh MIDI Dataset,2025,"Proceedings of the 26th ISMIR Conference 2025, Daejeon, pp. 44-51 (Zenodo version 10.5281/zenodo.17811316, concept 10.5281/zenodo.17706328); arXiv 2509.16662v1 also cached",conference,10.5281/zenodo.17811316,2509.16662,W4415251942,https://doi.org/10.5281/zenodo.17811316,https://zenodo.org/records/17811316/files/000005.pdf,cache-match,cc-by,full_text,docs/lab/pdf,ismir2025-choi-zenodo-17811316.pdf,b7c4ae082ad1660c7ec212c58a1dca5dab7c764137476b9449135704696d9f5f,True,hash-verified,2,False,C18-R4:counted:direct
```

### Candidate ledger item

**RP-025**

- Scope: Novelty audit
- Acceptance: Compare closest work across architecture, controls, resource use and evidence; no first-ever assertions.

## A23

### Source passage

`docs/lab/paper/v2/rp031-report.md` lines 1-40

```
     1> # RP-031 and the paid evidence supplement: report (SKELETON, no results)
     2> 
     3> Status: skeleton written by research on 2026-12-09 while the paid runs were in progress. No run output was read to write
     4> it. Every table is empty. The only run fact stated is the stage 1 arm B fact in section 9, already reported in the command file.
     5> Results are filled in only after the last paid line and the offline steps have ended.
     6> 
     7> ## 1. Framing
     8> 
     9> - The owner ruled on 2026-12-09 that the RC1 freeze runs are **exploratory**. This covers RP-031 (stage 1) and the paid
    10>   supplement (stage 2).
    11> - The supplement registered a confirmatory Holm family of three comparisons (`paid-supplement-draft.md` §2). This report
    12>   applies that registered analysis exactly as registered. It reports the results as exploratory. They are not
    13>   confirmatory evidence, they move no claim grade, and they are outside the 17-primary family.
    14> - RP-031's own outcomes (protocol §5) are descriptive: no p values for them.
    15> - A null result means "not distinguishable at this n". It never means equivalence.
    16> - The paper cites this work as an exploratory pilot and supplement. It never substitutes for a missing recording.
    17> 
    18> ## 2. Registered texts and pins
    19> 
    20> | Item | Value |
    21> |---|---|
    22> | Protocol | `docs/lab/paper/v2/rp031-protocol.md`, sha256 `f84834c571e35f10b14fccb6f9ede7e549fdb60eb8f540718ebd0c3b01ddd80c` (HEAD blob; matches the registered prefix f84834c5) |
    23> | Supplement | `docs/lab/paper/v2/paid-supplement-draft.md`, sha256 `cbab5b650109fbd698444259269b3ab53cec83192a3435de0a36e3321a57138b` (HEAD blob; matches the registered prefix cbab5b65) |
    24> | Command file | `docs/lab/paper/v2/rp031-stage1-commands.md`, at the commits in section 8 |
    25> | Evidence build | freeze commit `3190b5597e03c27e7654af6060f7b9c455e4675c`, freeze record `3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed`, release-folder manifest `cddd8b152b4ed623070401a459b1293605e5d939` (`docs/lab/engineering/rounds/round6/bin-root-release-manifest.txt`, 46 files) |
    26> | Route binary (`RV`) | frozen `mg_qt_tests.exe real_validation` from the release folder of 3190b5597 (sha256 `379ee27670b00a1c5a4f3a5a7b975aa7100b87c2ead18271a77935de61eeb741`, 37836288 bytes, manifest cddd8b152) |
    27> | Offline binaries (`WS`, `MG`) | frozen `midigenesis_ws.exe` and `midigenesis.exe` from the same release folder; manifest cddd8b152: `midigenesis_ws.exe` sha256 `5d935f57bd2d9e8b8a1bfbce4ee79f7b82c4966816fbfd5c1d920af3d38bef77` (16901120 bytes), `midigenesis.exe` sha256 `a2de46d189793d76f30956715f367ff80ffa0b3a2d4d42bc72ba8d99e244b2f9` (6376960 bytes) |
    28> | Worktree (`W`) | `C:/GIT/MidiGenesis/.claude/worktrees/freeze-mg769`, detached at 3190b5597 |
    29> | Model | `claude-opus-5-5`, pinned (section 8, item R1) |
    30> | Effort, timeout | `--effort medium`, `--timeout 600` (deviation item 32) |
    31> | Briefs | P001-P030 of `docs/lab/engineering/protocol/prompts/tuning.json`; verdicts from `scripts/experiments/prompt_attributes.json` |
    32> | Units | stage 1: P001-P006; stage 2: n = 30 (the registered cap), P001-P030 |
    33> | Arm D | k = 10 plans per brief, recorded before any call |
    34> | Engine seeds | 5 per plan: seeds 1, 2, 3, 4 and 5 for every plan in every arm (pre-analysis ruling 15883d90a, before any adherence value) |
    35> | Holm family | m = 3: C vs A, C vs B, C vs D; one-sided, family alpha 0.05 |
    36> | Caps | stage 1: research share's spent at start plus 40.00; stage 2: `--cap 499.00` (500 share less the 1.00 margin, item 33) |
    37> | Hard stop | Sat 2026-12-12 23:59 EST |
    38> 
    39> Custody: raw outputs, wire logs, songs and run records live in the private MidiGenesis-out repository. This file keeps
    40> only run ids, paths and sha256 values. No prompt or answer text is committed here.
```

### Candidate ledger item

**RP-031**

- Scope: Provider experiments
- Acceptance: Only with separate owner cap and availability; otherwise analyze existing logs and mark blocked. | Added 2026-12-10 (rescope, stage 2 registered analysis and report; nothing above overwritten): rp031-report.md has no empty slot; every number traced to a released file + sha256; method-8 bytes hash unchanged; non-writer PASS

## A24

### Source passage

`docs/lab/paper/exp/x12_run.py` lines 34-61

```
    34      runs = open(os.path.join(out, "x2_runs.jsonl"), "w", encoding="utf-8")
    35      pairs = open(os.path.join(out, "x1_pairs.jsonl"), "w", encoding="utf-8")
    36      songs = Songs("paper-x12")
    37>     for b in briefs:
    38>         key_arg = f"{b['tonic']}:{b['mode']}"
    39>         for s in SEEDS:
    40>             arms = {
    41>                 "prose": ["--prompt", b["prose"], "--seed", str(s)],
    42>                 "structured": ["--preset", b["preset"], "--tempo", str(b["tempo"]), "--key", key_arg, "--seed", str(s)],
    43>             }
    44>             for arm, args in arms.items():
    45>                 base = os.path.join(out, "gen", f"{b['brief_id']}_{arm}_s{s}")
    46>                 os.makedirs(os.path.dirname(base), exist_ok=True)
    47>                 ok, mid, proj, rec = gen(exe, args, base, log)
    48>                 row = {"brief_id": b["brief_id"], "arm": arm, "seed": s, "ok": ok, "rc": rec["rc"],
    49>                        "stderr_tail": rec["stderr_tail"][-200:]}
    50>                 if ok:
    51>                     songs.keep(mid, arm, b["brief_id"], s, command=command_of(rec["argv"]), sources=[proj])
    52>                     sm = summary(load_project(proj))
    53>                     row.update(sm)
    54>                     row["mid_sha256"] = sha256(mid)
    55>                     row["sat_tempo"] = sm["tempo_bpm"] is not None and abs(sm["tempo_bpm"] - b["tempo"]) <= 1
    56>                     row["sat_key"] = sm["key_tonic_pc"] == PC[b["tonic"]] and sm["key_mode"] == b["mode"]
    57>                     row["sat_metre"] = sm["metre"] == b["metre"]
    58>                     row["sat_duration"] = abs(sm["duration_s"] - b["duration_s"]) <= 0.10 * b["duration_s"]
    59                  runs.write(json.dumps(row) + "\n")
    60                  runs.flush()
    61                  if arm == "prose":  # X1: an independent second process with identical input
```

`docs/lab/paper/exp/x12_run.py` lines 58-69

```
    58                      row["sat_duration"] = abs(sm["duration_s"] - b["duration_s"]) <= 0.10 * b["duration_s"]
    59                  runs.write(json.dumps(row) + "\n")
    60                  runs.flush()
    61>                 if arm == "prose":  # X1: an independent second process with identical input
    62>                     ok2, mid2, proj2, rec2 = gen(exe, args, base + "_rerun", log)
    63>                     if ok2:
    64>                         songs.keep(mid2, arm, b["brief_id"] + "_rerun", s, command=command_of(rec2["argv"]),
    65>                                    sources=[proj2])
    66>                     pr = {"kind": "generate", "input": f"{b['brief_id']}_prose", "seed": s, "ok": ok and ok2}
    67>                     if ok and ok2:
    68>                         pr["identical_bytes"] = sha256(mid) == sha256(mid2)
    69>                         pr["identical_events"] = canonical_events(load_project(proj)) == canonical_events(load_project(proj2))
```

### Candidate ledger item

**MG-441** Energy curve

- Scope: Show intended vs measured energy with editable plan targets
- Acceptance: Changes only target values unless generation explicitly requested

## A25

### Source passage

`docs/lab/paper/v2/reproduction-plan.md` lines 1-13

```
     1  # Round 6 reproduction plan (draft, research lead, 2026-12-06)
     2  
     3> > **Superseded 2026-12-09 (research).** The owner set a new reproduction order on 2026-12-09: "ok first reporduce on windows, then on linux, then on macos". The plan of record is now `docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13). The body below is kept unchanged as the earlier draft. Mapping of the old tracks:
     4> >
     5> > - Old Track A, independent second Windows host: its recompute leg (A1) is now step W, "same-host recomputation (Windows, same frozen binaries)": every reported RC1 number recomputed from the stored outputs with the frozen bin-root binaries (manifest `cddd8b152`), zero paid calls, exact equality. It is a repeatability check, never called independent (deviation item 40). The old Windows A2 and A3 legs are dropped. The independent-host role moves to the macOS step.
     6> > - Old Track B, Linux same commit: retired. Linux is now Track A, "same host, same commit, alternate OS and toolchain (Linux under WSL2)", legs A-L1 (dev fixtures), A-L2 (recompute from stored outputs) and A-L3 (offline re-execution of the RC1 offline entries), under the REV-13 section 4 tolerances. Not independent (deviation item 38, `8d24fd057`).
     7> > - Independent host: "A-ind (macOS arm64): independent host, cross-platform, same project team". It is the first independent-host leg, not an independent group. Unpatched `macos-appleclang-release` build, cross-architecture tolerances; a needed platform patch means "not reproduced (platform patch needed)" (deviation item 39, `cb74b0013`).
     8> > - Order: W, then Linux Track A, then macOS A-ind. This note does not change Track C. No step has run, and no outcome exists. Commands: `docs/lab/research-review-audit/trackA-commands.md` (in preparation).
     9> 
    10> This plan covers rebuilding the Round 6 evidence and re-running its experiments in a second environment. It is a plan only. Nothing here changes the MG-769 evidence build, the 42 frozen entries, the v2 grading rules or any result of record. The paper claims reproduction only after it has been observed, and only in the scope observed.
    11  
    12  Owner decision, 2026-12-06, in the research session. Asked to choose between freezing on Windows now and porting afterwards (A), or adding Linux support before the freeze (B), the owner answered "A is fine". The owner had said earlier that Linux support is wanted anyway. Steering references: 1C (no extra feature wave before the freeze), 9B (no build-input merges during the evidence window), and the reproduction line in docs/lab/agents/steering/2026-12-06.md.
    13  
```

`docs/lab/paper/v2/reproduction-plan.md` lines 16-27

```
    16  ## What is reproduced
    17  
    18  - **Source.** The MG-769 evidence-build commit, read from `docs/lab/engineering/rounds/round6/evidence-build.json` once that record exists.
    19> - **Recorded environment.** Compiler version and flags, Qt version, configurations, fixture manifest and CLI version fields, all as the record states them.
    20> - **Experiments.** The registered offline runs, through the same runner (`scripts/experiments/run_experiment.py`) with the same seeds.
    21>   - All 42 entries are offline. No provider call and no spend are needed.
    22>   - Entries that score the sealed holdout run only after the holdout has been unsealed under its custody rules (R6-235, and the MidiGenesis-out repository after its runs of record). Until then they are listed as "not reproduced (holdout custody)".
    23>   - The RP-031 paid pilot is exploratory and is not reproduced. Its stored outputs can be re-scored offline.
    24> - **Outputs compared.** Each run's `result.json`, `raw.json` (E39 sources), the manifest hashes and the stored song files.
    25  
    26  ## Track A: independent physical host, same OS family (the reproduction proper)
    27  
```

`docs/lab/paper/v2/reproduction-plan.md` lines 43-54

```
    43  
    44  Write `docs/lab/paper/v2/reproduction-rules.md` and commit it before the first reproduction build. It fixes:
    45  
    46> - **Notes.** Realised notes must be identical, compared by the canonical note hashes (`notes_sha256` / `identity_sha256`) per song, seed, arm and track. No tolerance.
    47> - **Files.** SMF byte identity is expected on Track A. On Track B it is reported but not required, since the writer may differ by platform, as long as the note hashes match.
    48> - **Metric values.** Exact on Track A. On Track B, an absolute tolerance per metric family, declared in the rules file with its reason (floating-point order across compilers) before any run. Integer counts and categorical outcomes must be exact.
    49> - **Outcomes.** Each entry's outcome category (support, null, contrary, not_estimable, not_run and the rest) and the sign of every primary estimate must match. A raw p may differ only within the declared tolerance.
    50> - **Mismatches.** Every mismatch is listed with the first differing event or value and a cause from a list fixed in the rules file. "Unexplained" is a valid cause, and the reproduction then fails for that entry. Tolerances, seeds and code are never changed after outputs have been seen.
    51> - **Run of record.** It is never overwritten. Reproduction outputs live in their own folder (Track A and Track B separately) in the private MidiGenesis-out repository, with hashes committed in this repository.
    52  
    53  ## Track C: equivalence of the simplified experiment code (before the freeze)
    54  
```

`docs/lab/paper/v2/reproduction-plan.md` lines 50-52

```
    50  - **Mismatches.** Every mismatch is listed with the first differing event or value and a cause from a list fixed in the rules file. "Unexplained" is a valid cause, and the reproduction then fails for that entry. Tolerances, seeds and code are never changed after outputs have been seen.
    51  - **Run of record.** It is never overwritten. Reproduction outputs live in their own folder (Track A and Track B separately) in the private MidiGenesis-out repository, with hashes committed in this repository.
    52  
```

### Candidate ledger item

**MG-917** `studio smf dump`, `studio smf diff` and `studio smf write`

- Scope: New `studio smf dump --input F.mid [--notes] [--maps]` (tracks, events, notes, tempo and metre maps, ppq) and `studio smf diff --a F --b G [--what events|notes|maps]` (identical, first difference, onset and pitch F1) over src/midi/smf.cpp, replacing smf.py read, notes, maps and first_difference and the e07 diff. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout Also (merged MG-917, room for the orchestration and harness groups): New `studio smf write --from notes.json --out F.mid [--like SONG]` replacing smf.write, the e59 private writer and validity.py vlq and smf_bytes. Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout
- Acceptance: dump and diff equal smf.py on the dev SMF fixtures (every event, every map); F1 equals e07 on planted edits; bytes equal smf.write, e59 write_smf and validity smf_bytes on their dev inputs (pinned hashes); tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_smf_dump|cli\.r7_smf|core\.r7_smf_write|cli\.r7_smf_write)$"` passes

## A26

### Source passage

`docs/lab/research-review-audit/lanes/quiet-window-readiness.md` lines 101-129

```
   101  
   102  chain.sh writes no line while it waits; it needs a log line or the lead's statement that it has ended (handoff H3).
   103  
   104> ## 4. Window table (filled at window time from the lead's reports)
   105> 
   106> | Lane | Driver | "paused" line or ENDED reference (lead-quoted) | Time (EST) | Verdict |
   107> |---|---|---|---|---|
   108> | Frozen ring | {driver} | {..} | {..} | open |
   109> | O | o-run(.pause).sh | ENDED 15:51:05 (as quoted by the P5 protocol); lead to confirm no process | {..} | open |
   110> | P1 | {p1 driver in use} | {..} | {..} | open |
   111> | P5 | p5-run.sh | {..} | {..} | open |
   112> | P2 | p2-run.sh | {..} | {..} | open |
   113> | RC1 supplement chains | chain*.sh | {..} | {..} | open |
   114> | RP-031 stage 2 | rp031-s2*.sh | {..} | {..} | open |
   115> | Offline entries | offline-run*.sh | {..} | {..} | open |
   116> | Helpers | lane-watchdog, idle-watch, out-autocommit | {stopped / harmless, lead} | {..} | open |
   117> | Window runner | runner of E06/E29/E41/E46/E49 | the one process allowed; not gated | - | - |
   118> 
   119> ## 5. Window record
   120> 
   121> | Field | Value |
   122> |---|---|
   123> | Markers created (lead) | {list of section 3 markers, time} |
   124> | Latest "paused"/ENDED line | {..} |
   125> | Window start (must be after the latest line) | {..} |
   126> | Window end | {..} |
   127> | Resume (markers removed by the lead) | {..} |
   128> | Builds, gates, token holds in the window (lead's process log) | {..} (acceptance 0) |
   129> | **Overall** | **not ready** (driver list not confirmed; 9 no-check drivers and 3 helpers to state; chain.sh silent; 0 of 9 lanes paused) |
```

### Candidate ledger item

**RP-206**

- Scope: Quiet-window readiness (CR-23)
- Acceptance: Checklist from the lead's lane-to-wrapper list with one "paused" log line per lane and driver; window start time recorded after the last; 0 builds/gates in the window

## A27

### Source passage

`docs/lab/paper/ledger.json` lines 279-297

```
   279      "validation-report.md, final-audit.md"
   280     ]
   281    },
   282>   {
   283>    "id": "RP-028",
   284>    "title": "Experiment inventory",
   285>    "acceptance": "Separate exploratory existing results from tests, approved logs, planned and blocked work.",
   286>    "status": "done",
   287>    "evidence": [
   288>     "docs/lab/paper/experiments.md",
   289>     "docs/lab/paper/baseline.md",
   290>     "post-done 2026-12-09: experiments.md rebuilt from the inventory draft (42/42 registration hashes match; X2/X4/X5 facts corrected; RC1 order, supplement and MIDI lane added) 88ef63c85, merge log research-review-audit/experiments-merge-log.md; start-condition line matched to the disclosure register d0266fbfe; inventory draft a20ebd4bc, discrepancies 99621d858"
   291>    ],
   292>    "blockers": []
   293>   },
   294>   {
   295     "id": "RP-029",
   296     "title": "Preregistration",
   297     "acceptance": "Freeze paper-specific endpoints, arms, independent units, sample plan and statistical analysis.",
```

### Candidate ledger item

**RP-028**

- Scope: Experiment inventory
- Acceptance: Separate exploratory existing results from tests, approved logs, planned and blocked work.

## A28

### Source passage

`docs/lab/paper/evidence/literature/C04.json` lines 2184-2190

```
  2184       "status": "removed (red team RP-141)"
  2185      }
  2186     ],
  2187>    "argument_note": "Stechly et al. (a sound external verifier helps while self-critique collapses) and Olausson et al. (a stronger model's feedback, written from failing unit-test output, beat self-repair) support checks grounded in an external signal, and CriticGPT and Self-critiquing add that critics trained for critique help human reviewers; EvalGen and RoCo are context and analogue only. Conceded: LLM critics, even strong different models, detect real LLM errors at low recall (ReaLMistake), judges favour their own outputs and self-refinement amplifies the bias (Panickssery et al.; Xu et al.), debate gains reduce to voting and rarely beat chain-of-thought (Zhang et al.; Choi et al.; Huang et al.; Smit et al.; Wang et al.), and verification is 23.5% of multi-agent failures (MAST), so the 'other agents' answers' arm and Du et al. are dropped, conservatively, since Zhang et al. also find that debate mixing two models beat the average of its two single-model versions for all four MAD methods tested and the stronger one in three of four (AgentVerse-Heter 74.0 vs 75.7). The kept arm has its own best counter-result and support: MAST's added objective-verification step raised ChatDev s
  2188     "redteam_response": {
  2189      "source": "lit/redteam-C04.json (RP-141)",
  2190      "verdict": "narrow",
```

`docs/lab/paper/evidence/literature/C04.json` lines 2321-2329

```
  2321     ]
  2322    },
  2323    {
  2324>    "id": "C04-R4",
  2325>    "text": "Because explicit scheduling reveals conflicts.",
  2326>    "revised_text": "Because declaring scopes and a schedule before concurrent work exposes and reduces spatial (same-file, same-line) conflicts: letting two coding agents communicate, which they used to declare files and line ranges, significantly reduced merge conflicts against a no-communication control for four of five models, and, observationally, a first-turn plan went with roughly half the conflicts (CooperBench, 600+ tasks), and one single-author preprint (NP-Bench, 9 hand-built scenarios with hand-seeded scopes) shows up-front scheduling beating reactive warnings under concurrent contention, largely by construction. Declared scopes do not reveal semantic conflicts (CodeCRDT; STALE in constructed tasks); in 52 Java program merges a textual merge tool reported no conflict in 5 merges that a verifier could not prove conflict-free, 3 of them real semantic conflicts (Sousa et al. 2018), so checks over declared dependencies are the alternative to refusing every stale proposal. Avoiding conflicts did not raise task success; evidence is from software development (including one retrospective merge-history analysis) and parallel LLM coding agents, not music.",
  2327     "status": "replaced",
  2328     "links": [
  2329      {
```

`docs/lab/paper/evidence/literature/C04.json` lines 2338-2350

```
  2338       "url": "https://arxiv.org/abs/2610.07261",
  2339       "version": "preprint",
  2340       "access": "full_text",
  2341>      "locator": "Sec 5 (three arms), Sec 6.1-6.2, Table 2, Table 3 and Fig. 2 (pp. 5-7); Sec 9 threats",
  2342>      "finding": "Up-front scheduling of parallel coding agents (disjoint scopes plus producer-before-consumer merge order) raised clean integration from 1/9 (no coordination) and 4/9 (reactive conflict warnings) to 9/9 scripted scenarios and cut merge conflicts from 13 and 12 to 0; with live agents on a breaking contract change, clean integration was 0 under both baselines and 1.0 (Opus, K=15), 1.0 (Codex, K=5) and 0.6 (Haiku, K=5) with the plan.",
  2343>      "entailment": "In hand-built scenarios, up-front schedules with hand-seeded scopes avoided concurrent conflicts that late, deliberately vague warnings missed; the live evidence is a contract change fixed by contract information in the plan, not spatial scoping.",
  2344>      "context": "Hand-built scenarios on real git repositories, scripted (Tier A) and live (Tier B) coding agents from two vendors; ground truth from a real merge plus acceptance check.",
  2345>      "limitations": "Single-author industry preprint, not peer reviewed; scenarios hand-constructed; scopes hand-seeded rather than inferred; live cells small (K=3-15 seeds per cell; the contract-migration cells K=5-15); the plan arm bundles timing, information specificity, scope assignment and merge order, so scheduling is not isolated (Sec 9). Code, not music. The arXiv API metadata check was rate-limited (HTTP 429); identity taken from the PDF header and OpenAlex. REV-02 source audit: The live evidence is a semantic contract change fixed by contract information in the plan, not spatial scoping.",
  2346>      "directness": "direct",
  2347>      "counterevidence": "Sec 9: the reactive warning was deliberately vague and a detailed-but-late ablation was not run; Sec 7 reports a negative result for fact routing. REV-02 source audit: Sec 6.1: on sequential-dependency scenarios the reactive detector tied the planner.",
  2348       "cache_sha256": "7b36a70e989d96879e41c89f4cdf84f44aaa59ad56c7e0f16b2b38c47dc421bc",
  2349       "source_url": "https://arxiv.org/pdf/2610.07261",
  2350       "revision": 3,
```

`docs/lab/paper/evidence/literature/C04.json` lines 2364-2374

```
  2364       "url": "https://doi.org/10.1109/tse.2013.28",
  2365       "version": "published",
  2366       "access": "full_text",
  2367>      "locator": "Sec 4.1-4.3, Figs. 4-6 (pp. 1361-1362)",
  2368>      "finding": "In nine open-source projects, 16% of merges had textual conflicts and a third of textually clean merges in three projects then failed to build or pass tests; textual conflicts persisted on average 3.2 days and 18.3 changesets before resolution, and speculative merging of developers' copies would have flagged them at creation.",
  2369>      "entailment": "Conflicts between concurrent lines of work stay hidden until integration unless they are checked explicitly and early, and many are invisible to the merge step alone and appear only under build or test checks.",
  2370>      "context": "Version histories of Git, Perl5, Voldemort and six other projects (3.4M lines of code); retrospective analysis motivating the Crystal tool.",
  2371>      "limitations": "Retrospective: what a tool would have reported is inferred from history, not observed with developers. Speculative merging is early detection, not scheduling. Software, not music or LLM agents. The FSE 2011 conference version (doi:10.1145/2025113.2025139) is the same study and is not counted separately. REV-02 source audit: The means are skewed. Median persistence was 0.7 days and 6 changesets (one conflict lasted 334 days), so 3.2 days and 18.3 changesets overstate the typical case.",
  2372>      "directness": "indirect",
  2373>      "counterevidence": "The study does not show that earlier notification changed developer behaviour or outcomes.",
  2374       "cache_sha256": "53fbe6e80274d2fb388bce46b6928e5cbffcaf91b4d469d9be90f05ffe955e7a",
```

### Candidate ledger item

**MG-366** Manual edit synchronization

- Scope: On edit/undo/branch switch, update revision and re-evaluate pending tasks
- Acceptance: Stale agent cannot overwrite later manual changes; safe disjoint rebase tested

## A29

### Source passage

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 72-111

```
    72     "arxiv:1403.5607",
    73     "doi:10.1007/978-3-642-55415-5_38"
    74    ],
    75>   "recent_citing_seeds": [
    76>    {
    77>     "work_key": "acl:2024.findings-acl.373",
    78>     "claims": [
    79>      "C01-R2"
    80>     ],
    81>     "recent": 5
    82>    },
    83>    {
    84>     "work_key": "arxiv:1306.1461",
    85>     "claims": [
    86>      "C20-R3"
    87>     ],
    88>     "recent": 5
    89>    },
    90>    {
    91>     "work_key": "arxiv:1403.5607",
    92>     "claims": [
    93>      "C14-R4"
    94>     ],
    95>     "recent": 5
    96>    },
    97>    {
    98>     "work_key": "arxiv:1504.04909",
    99>     "claims": [
   100>      "C14-R3"
   101>     ],
   102>     "recent": 5
   103>    },
   104>    {
   105>     "work_key": "arxiv:1511.01844",
   106>     "claims": [
   107>      "C13-R1"
   108>     ],
   109>     "recent": 5
   110>    },
   111>    {
```

### Candidate ledger item

**RP-180**

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

## A30

### Source passage

`docs/lab/paper/archive/reread-audit/reread-C08.json` lines 52-78

```
    52        },
    53        "music_domain": {
    54          "recorded": false,
    55>         "result": "defect",
    56>         "note": "record value is null (unset), reported here as false; MIDI files of songs"
    57>       },
    58>       "manuscript": [],
    59>       "not_cited": true,
    60>       "reference_entry": {
    61>         "line": null,
    62>         "result": "absent",
    63>         "note": "not cited in the manuscript; no reference entry"
    64>       },
    65>       "defects": [
    66>         {
    67>           "n": 1,
    68>           "field": "music_domain",
    69>           "line": null,
    70>           "severity": "minor",
    71>           "current": "(missing)",
    72>           "problem": "music_domain is null in the link record; the source's material and task are music (symbolic scores/MIDI), so the label should be true",
    73>           "fix": "true",
    74>           "fix_kind": "replace_text",
    75>           "changes_counted": false
    76          }
    77        ],
    78        "verdict": "minor",
```

`docs/lab/paper/archive/reread-audit/reread-C08.json` lines 467-479

```
   467            "field": "finding",
   468            "value": "3.72%",
   469            "found": true,
   470>           "page": "5",
   471>           "note": "Table 5"
   472>         },
   473>         {
   474>           "field": "finding",
   475>           "value": "0.01%",
   476>           "found": true,
   477>           "page": "5",
   478>           "note": "Table 5"
   479>         },
```

### Candidate ledger item

**RP-176**

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

## A31

### Source passage

`docs/lab/research-review-audit/lit-sweep-2026-12.md` lines 42-73

```
    42  | C04; CS-7 | b | Kaushik. CHORUS: A Multi Agent Framework for Coordinated Symbolic Music Generation. Preprint, Zenodo, 2026. DOI 10.5281/zenodo.20617114 | Proposes per-instrument agents with targeted single-track regeneration and a "Constrained Regeneration Fidelity" metric; empirical validation is left to future work. | B (design only) | D |
    43  | C04; C07 | b | Dadman. Beyond Autonomous Creation in AI Music Generation: Multi-Agent Perception-Policy Separation with Process-Oriented Evaluation. PhD thesis, 2026 (NVA, hdl 11250/5516303; OpenAlex W7236903906) | A review of 73 deep music generators found about 85% offer only pre-generation control and under 15% allow intervention during generation. | B | B |
    44  | C05; CS-6 | b | Rajesh, T, Khosla, Sunkara, Shanmugham, Maheshwari, Hoiem. Derivation Depth Exposes Reasoning Failures in Tool-Augmented Music Analysis. Preprint, arXiv 2610.29060, 2026 | Models score near 100% when a music-analysis tool states the answer, follow it even when wrong, and drop sharply (open models to 0%) as reasoning steps from tool output increase. | Q (tools help only as far as their output needs no derivation; wrong tool output propagates) | D |
    45> | C05; C07; CS-1 | c | Laban, Schnabel, Neville. LLMs Corrupt Your Documents When You Delegate. Preprint, arXiv 2604.15597, 2026 | Across 52 domains including music notation, 19 LLMs corrupted documents in long delegated edits (frontier models about 25% of content), and agentic tool use did not improve this. | S for C07 (unenforced edits damage untouched content); X in part for C05 (tools did not reduce damage) | A |
    46> | C05 | b | Karystinaios, Widmer. ScorePrompts: Natural-Language Exploration of Symbolic Music Scores through Analysis. arXiv 2609.13291, 2026 (comment: ISMIR 2026 late-breaking demo) | A schema-constrained LM describes outputs of specialist score analysers instead of inferring structure from raw MusicXML; a deterministic router picks measures. | S (design; no measured result) | D |
    47> | C05; C08 | b | Lim. ScoreSpeak: An Agentic System for Natural Language Control of Musical Scores. Master's thesis, Cal Poly, 2026 (digitalcommons.calpoly.edu/theses/3338; OpenAlex W7165984335) | Builds an LLM agent with over 80 MusicXML editing tools and a benchmark of score edits with executable reference edits; the retrieved abstract does not state results. | B | D |
    48> | C05 | b | Doh, Koo, Martinez-Ramirez, Choi, Liao, Wu, Nam, Mitsufuji. LLM2Fx-Tools: Tool Calling For Music Post-Production. arXiv 2512.01559, 2025 (comment: ICLR 2026) | An LLM with chain-of-thought plans and calls audio-effect tools to infer effect chains and parameters, judged by an LLM. | S | A |
    49> | C05 | b | Schaffer, Singh. RIME: Enabling Large-Scale Agentic Music Post-Production. Preprint, arXiv 2607.19605, 2026 | 15,000 paired edit instructions with ground-truth audio show persistent limits of current multimodal LLM agents at targeted post-production edits. | B | A |
    50> | C06; CS-5 | d | Yu, Guo. Auditable Constraint-First Reranking Converts Candidate Budget Into Targeted Text-to-MIDI Control. IEEE Access 14:176775-176789, 2026. DOI 10.1109/access.2026.3751322 | Constraint-first reranking of up to 16 text-to-MIDI candidates raised internal adherence by 0.047, but independent key agreement, CLaMP 3 and CLAP differences had intervals spanning zero. | Q (selection gains on internal checks not confirmed independently; best-of-N is the baseline CS-5 needs) | D |
    51> | C07; CS-1 | c | Tan, Tan. ARRANGE: Agentic Skills for Layering Vocals. arXiv 2611.29283, 2026 (comment: HUMANE-LLM workshop, ACM IUI 2027) | On 16 revision requests x 3 draws x 5 LLMs, typed local edits applied by deterministic scripts reached exact-change correctness 0.83-0.98 versus 0.33-0.69 for whole-plan rewriting. | S (closest published analogue of CS-1's S vs W contrast) | D |
    52> | C07; C01; CS-1 | c | Fernandes, Briot, Barbosa, Lopes. Toward Incremental Music Composition with a General-Purpose Instruction LLM: Persistent, Operation-Aware Editing of a Symbolic Score. Preprint, HAL hal-05883447v1, 2026-11 (OpenAlex W7240462663) | A new version of cited arXiv 2609.34994: LoRA-tuned Llama 3.1 8B edits ABC under explicit scope and preservation invariants; strict success rises from 5.73% to 85.57%. | S for C07 (explicit checks verify operations); Q for C01 (tuned direct-notation editing reaches high compliance) | D |
    53> | C07; CS-1 | c | Fu, Kang, Zhou, Zhao. ECHO: Explainable Co-editing with Human-in-the-loop Operations for Presentation Refinement. ICMI 2026, pp. 99-107; arXiv 2606.09851 | A plan-confirm-execute loop for local slide edits raised target hit rates to 55-85% from 0% baselines, and undo kept files byte-identical (MD5). | S | A |
    54> | C07; C03; CS-1 | c | Su, Liu, Wang, et al. (14 authors). PROTEAN: Beyond De Novo Generation - Can LLM Agents Perform Text-Guided Protein Structure Editing? Preprint, arXiv 2610.17765, 2026 | A benchmark where an LLM turns goals into constraints for a generator, scored separately on target attainment and off-target scope fidelity (design; results not in the retrieved abstract). | B (useful two-tier design for CS-1's P and target measures) | A |
    55> | C07 | c | Qin, Tan, Wang, Liu, Wang. SpotEdit: Selective Region Editing in Diffusion Transformers. Preprint, arXiv 2512.22323, 2025 | Regenerating only modified image regions and reusing stable ones keeps unedited areas at high fidelity. | S | A |
    56> | C07 | c | Yang, Weinberg. Music You Can Point At: Addressable Representations for Iterative Human-AI Music Co-Creation. ACM conference paper, 2026, pp. 1-5. DOI 10.1145/3806096.3844880 | Position paper arguing that music co-creation is blocked by missing addressable, editable units, not by generation quality. | S (position) | B |
    57> | C07 | c | Villagran. CALMED - Contrastive Alignment of Language and (Symbolic) Music EDits: Text-Driven Symbolic Music Editing. Master's thesis, Tampere University, 2026 (trepo.tuni.fi/handle/10024/238785) | A text-conditioned MIDI pitch-shift editor preserved note count and rhythm but recovered the requested shift poorly. | B | D |
    58> | C07 | c | Cheng, Yang, Cheung. ProCraft: Instruction-Driven Music Production from Free-Form Text. Preprint, arXiv 2611.07423, 2026 | A 0.5B codec LM edits 30 s audio from compound instructions while aligning representations to preserve content outside the edit. | B | A |
    59> | C07 | c | Trinh, Nguyen, Jha. AURA: Unified Multimodal Framework for Conversational Music Editing. Preprint, arXiv 2609.14344, 2026 | Multi-turn audio music editing with a frozen MusicGen backbone improved edit correctness and content preservation over instruction-guided baselines. | B | A |
    60> | C07 | c | Turland, Moliner, Valimaki. Music Inpainting With Similarity-Guided Latent Diffusion. arXiv 2611.11522, 2026 (comment: ISMIR 2026) | Similarity-guided diffusion replaces long audio segments more plausibly than RePaint and DPS. | B | B |
    61> | C08; CS-3 | a | Poltronieri, Spanio, Chieppa, Serra, Rocamora. Does Notation Matter? MusicXML Tokenisation for Symbolic Music Generation and Understanding. Preprint, arXiv 2610.34247, 2026 | Across 26 trained models, MusicXML tokenisation beat MIDI and ABC on understanding and generation tasks. | B (format choice for a direct-notes arm) | B |
    62> | C13; CS-8; CS-1 | d | Cervera, Paissan, Antunes, Ravanelli, Marxer, Subakan. SMEBENCH: Benchmarking Neural Music Editing with Synthetized MIDI Edits. Preprint, arXiv 2610.36715, 2026 | Paired source/target edits built from MIDI let preservation and target agreement be scored apart, and the metric chosen can change which editor ranks best. | S | A |
    63> | C13; CS-1 | d | Vishe, Xue, Jiang, Novack, Wu, McAuley, Xu. Evaluating Music Context Preservation: A Multi-facet Framework for Music Editing Systems. arXiv 2512.14629, 2025 (comment: ISMIR 2026) | Proposes facet-level metrics for what an edit should leave unchanged, checked by objective validation and a human study. | S | A |
    64> | C13; CS-8 | d | Bai, Wang, Xiao, et al. (11 authors). Beyond File-Level Splits: Rethinking Symbolic Music Evaluation via Multi-View Alignment. Preprint, arXiv 2611.28765, 2026 | Other versions of a test work in training cut held-out NLL by up to 30%, so file-level splits overstate generalisation. | S (metrics depend on the reference set) | D |
    65> | C13; CS-8 | d | Ayyagari. Pinned and Still Unstable: Within-Judge Verdict Variance and the Noise Floor of LLM-as-Judge Leaderboards. Preprint, arXiv 2609.33044, 2026 | Temperature-0 judges at a fixed reported version flipped about 5% of verdicts on re-runs and about 40% on close-call items. | S (LLM judges are not stable oracles) | A |
    66> | C13; CS-8 | d | Dev, Sloan, Kavner, Kong, Sandler. Judge Reliability Harness: Stress Testing the Reliability of LLM Judges. arXiv 2603.05399, 2026 (comment: ICLR 2026 workshop) | No tested judge was reliable across four benchmarks; formatting, paraphrase and verbosity changes moved verdicts. | S | A |
    67> | C13; CS-8 | d | Feng, Shen, Balashankar, Gerner-Beuerle, Rodrigues. Noisy but Valid: Robust Statistical Evaluation of LLMs with Imperfect Judges. arXiv 2601.20913, 2026 (comment: ICLR 2026) | A small human-labelled calibration set for judge TPR/FPR gives tests with finite-sample Type-I error control. | B (method if a judge is ever used in CS-8) | B |
    68> | C13 | d | Doh, Sguerra, Oramas, Epure, Nam. LLM-as-a-Judge for Evaluating System Responses in Conversational Music Recommendation. RecSys 2026. DOI 10.1145/3773078.3831800; arXiv 2607.25640 | Against 400 expert ratings, LLM judges showed moderate positive agreement and beat reference-based metrics. | Q (moderate, not individual-piece, agreement) | A |
    69> | C13 | d | Ma, Xia, Gao, et al. (12 authors). CMI-RewardBench: Evaluating Music Reward Models with Compositional Multimodal Instruction. arXiv 2603.00610, 2026 (comment: ICML 2026) | Learned music reward models correlated strongly with human musicality and alignment scores and supported top-k filtering. | Q (learned audio judges can track human scores at scale) | B |
    70> | C13 | d | Wu, Wang, Teng, et al. (13 authors). MusicJudge: A Benchmark for Music Aesthetic Evaluation of Human-Created and AI-Generated Vocal and Instrumental Music. Preprint, arXiv 2612.11348, 2026 | A 10,532-track audio benchmark with a three-stage annotation protocol that correlates highly with expert ratings. | B | B |
    71  | C19 | other | Kim, Kim, Jung, et al. (13 authors). Tracing Inputs, Verifying Outputs: Validating Attribution in Music Generation. Preprint, arXiv 2610.09637, 2026 | Input-based attribution plus a version-identification memorisation audit gave complementary evidence of what shaped generated audio. | Q (training-data import can be partly audited in audio generators) | A |
    72  | C20 | e | Dong, Locatelli, Almeida, Cha. Critical Model Lifecycle Dependency for Scientific Progress. arXiv 2611.37612, 2026 (comment: EACL 2027) | Of 74,029 ACL papers, 71.6% of closed-model papers used a since-deprecated version, a third one already shut down, and only 14% named an exact snapshot. | S | D |
    73  | C20 | e | Rover, Siqueira, Azevedo, Bacalhau, Tadano. Same Prompt, Different Answer: Exposing the Reproducibility Illusion in Large Language Model APIs. Preprint, Research Square, 2026. DOI 10.21203/rs.3.rs-9096283/v1 | In 4,104 runs at temperature 0 with fixed seeds, API models reproduced their own outputs 22.1% of the time versus 95.6% for local models. | S (API path); Q (local path is far more repeatable) | D |
```

### Candidate ledger item

**MG-445** Timeline comparison

- Scope: Side-by-side or overlay versions with synchronized scroll
- Acceptance: Clear before/after and no accidental branch mutation

## A32

### Source passage

`docs/lab/mg621-sentence/reference_recurrence.json` lines 72-95

```
    72     "bar_copy_share": 0.875,
    73     "longest_consecutive_bar_copies_max": 0
    74    },
    75>   "compile/phrase_sentence_chord_snap0": {
    76>    "runs": 12,
    77>    "motif_recurrence": 0.7015761432962749,
    78>    "min": 0.6039603960396039,
    79>    "within_section": 0.6446750560727038,
    80>    "longest_repeat_bars_max": 2.33,
    81>    "bar_copy_share": 0.5299479166666666,
    82>    "longest_consecutive_bar_copies_max": 0
    83>   },
    84>   "compile/phrase_sentence_chord_snap1": {
    85>    "runs": 12,
    86>    "motif_recurrence": 0.48069310921709457,
    87>    "min": 0.31683168316831684,
    88>    "within_section": 0.448431649989685,
    89>    "longest_repeat_bars_max": 2.25,
    90>    "bar_copy_share": 0.4110243055555556,
    91>    "longest_consecutive_bar_copies_max": 0
    92>   },
    93    "variants/C-sec_hybrid_u2": {
    94     "runs": 12,
    95     "motif_recurrence": 0.8685938707279938,
```

`docs/lab/mg621-sentence/reference_recurrence.json` lines 459-474

```
   459     "longest_consecutive_bar_copies": 0
   460    },
   461    {
   462>    "mgl": "compile/phrase_sentence_chord_snap0/lofi_window_seat_s3.mgproj",
   463>    "seed": null,
   464>    "motif_recurrence": 0.7238095238095238,
   465>    "explanation": "152 of 210 interval 4-grams recur",
   466>    "within_section_recurrence": 0.6728278941143153,
   467>    "error": null,
   468>    "longest_repeat_notes": 13,
   469>    "longest_repeat_bars": 2.25,
   470>    "bar_copy_share": 0.5416666666666666,
   471>    "longest_consecutive_bar_copies": 0
   472>   },
   473>   {
   474>    "mgl": "compile/phrase_sentence_chord_snap0/pop_paper_planes_s1.mgproj",
```

### Candidate ledger item

**MG-621** Chord-aware melody engines

- Scope: Add an optional strong-beat snap to the nearest chord tone for the motif and phrase engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise motion seen in pilot P1a (research EP-22)
- Acceptance: With snap, the five chord-blind lead engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7, while default output is unchanged; phrase_bars 3 in 3/4 compiles; each fix has a regression test; fractional integer parameters are refused with a message

## A33

### Source passage

`docs/lab/engineering/rounds/round3/research/mg-362-structured-result-ingestion.md` lines 6-18

```
     6  
     7  | ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
     8  |---|---|---|---|---|---|---|
     9> | S630 | OWASP, Input Validation Cheat Sheet | Input Validation Strategies; Parse Safely, Then Validate; Common Pitfalls | Validate syntax and semantics, prefer allowlists, bound size and depth before parsing, validate at every trust boundary. | Isolation, then a closed schema, then musical semantics in code keep invalid or out-of-scope music out of candidates. | Denylist screening only; checks only at approval time. | `test_result_ingestion` invalidOutputIsQuarantined (30 fixtures). |
    10> | S631 | Anthropic, Handle tool calls | Handling results from client tools; Handling errors with is_error | Each tool_use has id, name and schema-conforming input; every call gets one tool_result; tool results may carry untrusted content (indirect injection). | Re-check every recorded call and result at ingestion; any defect quarantines the run. | Trust the loop's in-flight checks alone. | `test_result_ingestion` toolRunStagesOnlyValidCandidates; `test_mcp_role_ingestion`. |
    11> | S068 | Anthropic, Structured outputs | Schema limitations | Constrained decoding does not enforce numeric or length bounds. | The published role-result schema carries types and closed objects only; ranges and lengths are checked in code. | Rely on provider constraints. | schemaIsProviderSafe. |
    12> | S440 | OWASP, LLM05:2025 Improper Output Handling | Prevention and Mitigation | Treat model output like untrusted user input. | Ingestion is the single boundary between model output and the song. | Validate per consumer. | all ingestion tests. |
    13> | S439 | OWASP, LLM01:2025 Prompt Injection | Prevention and Mitigation | Least privilege and human approval for risky actions. | Tool-produced changes stay staged proposals; only the person approves. | Auto-apply valid proposals. | toolRunStagesOnlyValidCandidates (main unchanged). |
    14> 
    15> Limitations: the checks are deterministic structural and symbolic rules; they say nothing about musical quality.
    16> Injection screening is a marker list (MG-489) and is not a complete defence; least privilege (offered tools only,
    17> locks, draft branches, person approval) remains the main control. All fixtures are scripted mocks; no real provider
    18> was contacted and no model behaviour is claimed.
```

### Candidate ledger item

**MG-362** Structured result ingestion

- Scope: Validate model response schema, semantics, note ranges, footprints and lock invariant; validate every tool call and tool result in the same way
- Acceptance: Invalid output quarantined or summarized; no execution or silent score mutation; tool-produced musical changes land only as staged proposals through compare-and-commit

## A34

### Source passage

`docs/lab/paper/evidence/literature/C20.json` lines 618-657

```
   618       "arxiv": "",
   619       "openalex": "W7135181399",
   620       "url": "https://doi.org/10.21203/rs.3.rs-9096283/v1",
   621>      "version": "preprint (Research Square v1)",
   622>      "access": "abstract_only",
   623>      "access_note": "Crossref abstract only; the Research Square page returned only its title",
   624>      "locator": "Abstract (Crossref record); full text not read",
   625>      "finding": "In 4,104 controlled runs across eight models and five API providers at temperature 0 with fixed seeds, API-served models reproduced their own outputs 22.1% of the time and locally deployed models 95.6%; non-determinism persisted in multi-turn and retrieval workflows while outputs stayed semantically close (BERTScore F1 > 0.97); a quasi-isolation experiment pointed to production infrastructure complexity, not cloud deployment as such.",
   626>      "entailment": "qualifies: supports 'not reproducible' for the hosted API path and shows the local path can be far more repeatable, so the claim's blanket wording overstates for local models.",
   627>      "bearing": "C20's 'recorded, not reproducible' holds for the hosted API path; MidiGenesis's local Qwen path (LM Studio) may be repeatable under fixed hardware, software and settings, which is untested here.",
   628>      "context": "Repeated identical requests at temperature 0 with fixed seeds; exact-match reproduction rate.",
   629>      "limitations": "Preprint, not peer reviewed; abstract only; models, providers and local engines not identified in the abstract; exact-match measure.",
   630>      "directness": "direct",
   631>      "directness_note": "REV-02 rule: tests the exact property in the claim's LLM clause (whether repeated identical LLM requests reproduce outputs), though not on music.",
   632>      "music_domain": false,
   633>      "stance": "mixed",
   634>      "review_status": "unreviewed (lit sweep 2026-12 integration; contrary entry, never counted)",
   635>      "verified": {
   636>       "identity": "Crossref 10.21203/rs.3.rs-9096283/v1 (posted-content, 2026-03-13; Rover, Siqueira, Azevedo, Bacalhau, Tadano; abstract present); OpenAlex W7135181399 (preprint)",
   637>       "hash_match": false,
   638>       "locator_read": "Crossref abstract only; the Research Square page returned only its title",
   639>       "date": "2026-12-09",
   640>       "by": "research agent, lit sweep 2026-12 integration (no PDF downloaded or cached)"
   641>      },
   642>      "revision": 4
   643>     },
   644>     {
   645>      "work_key": "arxiv:2511.07585",
   646>      "title": "LLM Output Drift: Cross-Provider Validation & Mitigation for Financial Workflows",
   647>      "authors": "Raffi Khatchadourian; Rolando Franco",
   648>      "year": 2025,
   649>      "venue": "arXiv preprint (comment: to appear at AI4F @ ACM ICAIF 2025)",
   650>      "doi": "10.48550/arxiv.2511.07585",
   651>      "arxiv": "2511.07585",
   652>      "openalex": "W4416188991",
   653>      "url": "https://arxiv.org/abs/2511.07585",
   654>      "version": "arXiv preprint (v1, 2025-11-10); workshop venue stated in the arXiv comment only",
   655>      "access": "abstract_only",
   656>      "access_note": "arXiv abstract page only",
   657>      "locator": "Abstract (arXiv 2511.07585v1); full text not read",
```

### Candidate ledger item

**MG-092** Audio evaluation

- Scope: Render candidates with same approved instrument set; extract basic onset, loudness and clipping descriptors.
- Acceptance: Repeatable renderer tests and comparison metadata; no audio quality claim from metrics alone.

## A35

### Source passage

`docs/lab/engineering/research/register/sources/S901.json` lines 1-24

```
     1> {
     2>   "id": "S901",
     3>   "category": "daw-practice",
     4>   "title": "Logic Pro 10.1 Help: Create and save comps",
     5>   "authors": "Apple Inc.",
     6>   "year": "2015",
     7>   "venue": "Logic Pro Help (help.apple.com)",
     8>   "doi": "none",
     9>   "url": "https://help.apple.com/logicpro/mac/10.1/en.lproj/lgcpb193382e.html",
    10>   "access_date": "2026-12-01",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only page fetch on 2026-12-01 (MG-508 research); whole page read.",
    13>   "claim": "With Quick Swipe Comping a musician drags across sections of takes to assemble one comp; selecting a section in one take deselects the same section in the others, and comps can be saved and named so earlier comps remain available.",
    14>   "locator": "Create and save comps (Quick Swipe Comping; Duplicate Comp; Create New Comp)",
    15>   "limitations": "Audio take folders only; the page does not say how unused takes are retained; MIDI candidate notes have identities and dependencies (tracks, chords) that audio takes do not.",
    16>   "provenance_license": "Apple documentation paraphrased; nothing copied.",
    17>   "decision": "MG-508: the person accepts candidate material by track and bar range; the exact resulting version is previewed before anything is written and the candidate itself stays unchanged.",
    18>   "design_hypothesis": "Section-wise selection from alternatives is a familiar studio idiom; showing the assembled result before committing prevents surprises.",
    19>   "alternatives": "Note-by-note picking only (slow for whole sections); whole-candidate acceptance only (MG-388; too coarse).",
    20>   "test": "core.selective_acceptance_standalone",
    21>   "informs": [
    22>     "MG-508"
    23>   ]
    24> }
```

### Candidate ledger item

**MG-508** Selective acceptance

- Scope: Stage subset of candidate changes by track/bar with dependency checks
- Acceptance: Refuse unsafe partial patch; preview exact result

## A36

### Source passage

`docs/lab/engineering/research/register/sources/S905.json` lines 1-24

```
     1> {
     2>   "id": "S905",
     3>   "category": "api-spec",
     4>   "title": "CreateHardLinkW function (winbase.h)",
     5>   "authors": "Microsoft",
     6>   "year": "2025 (page updated 2025-07-01)",
     7>   "venue": "Microsoft Learn, Win32 API reference",
     8>   "doi": "none",
     9>   "url": "https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-createhardlinkw",
    10>   "access_date": "2026-12-01",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only page fetch on 2026-12-01 (MG-510 research); Parameters, Return value and Remarks read.",
    13>   "claim": "A hard link is a new directory entry (lpFileName names the new file) for an existing file on the same volume; supported on NTFS for files only; not supported by ReFS or some SMB configurations.",
    14>   "locator": "Parameters (lpFileName); Remarks; supported technologies table",
    15>   "limitations": "The page does not state the exact error for an existing lpFileName (verified by test on the build host instead); hard links need the same volume and NTFS, so a fallback is needed elsewhere.",
    16>   "provenance_license": "Microsoft documentation paraphrased; nothing copied.",
    17>   "decision": "MG-510: an export file is written completely to a temporary name and then linked to its final name, which fails rather than replaces when the name exists; where hard links are unavailable a checked rename is used and its small race window is documented.",
    18>   "design_hypothesis": "Publishing a finished file under a new name without a replace path guarantees an export never overwrites an existing file.",
    19>   "alternatives": "Check-then-write (race window); MoveFileEx without replace flag (Win32-only in core).",
    20>   "test": "core.candidate_export_standalone",
    21>   "informs": [
    22>     "MG-510"
    23>   ]
    24> }
```

### Candidate ledger item

**MG-510** Candidate export

- Scope: Export selected alternative MIDI/WAV/bundle without changing current song
- Acceptance: Manifest ties export to exact revision/candidate; no overwrites

## A37

### Source passage

`docs/lab/round6/ledger-proposal.json` lines 2369-2408

```
  2369        "cost": "offline"
  2370      },
  2371      {
  2372>       "id": "R6-043",
  2373>       "name": "Audit telemetry fields and audit export",
  2374>       "phase": "Round 6 telemetry and privacy",
  2375>       "predecessors": [
  2376>         "R6-001",
  2377>         "R6-061"
  2378>       ],
  2379>       "slug": "r6-043-audit-telemetry-fields-and-audit-export",
  2380>       "spec_path": "specs/r6-043-audit-telemetry-fields-and-audit-export",
  2381>       "scope": "Main already records per-call latency and the raw stop reason (audit format v2, merge 791e516d) and cache creation and read tokens (src/ai/audit.cpp); this feature adds only what is still missing: runtime, weight format and quantisation for local models, and an export of the audit as redacted JSON lines with a per-configuration summary table, reachable as `studio audit export --out F` (RP-169 U7; result {calls[{provider,class,stop_reason,tokens,usd,millis}]}, content-free and sorted; JSON output (R6-061 envelope) and exit codes from the one R6-061 table (0 ok, 2 usage, 3 io; verdicts in result.outcome))",
  2382>       "acceptance": "New fields present for mock calls; export contains no prompt text or credentials; `studio audit export` gives byte-identical output twice and exits 3 on an unwritable path; `ctest --preset windows-msvc-release -R \"^(core\\.r6_audit_fields|cli\\.r6_audit_export)\"` passes",
  2383>       "state": "pending",
  2384>       "attempts": 0,
  2385>       "source_revision": null,
  2386>       "started_utc": null,
  2387>       "updated_utc": null,
  2388>       "checks": [],
  2389>       "evidence": [],
  2390>       "blocker": null,
  2391>       "divergence": null,
  2392>       "notes": [],
  2393>       "real_validation": {
  2394>         "state": "not_applicable"
  2395>       },
  2396>       "next_action": "bind feature and execute actual SpecKit workflow",
  2397>       "speckit_prompts": "docs/lab/round6/prompts.md#r6-043",
  2398>       "paper_claims": [
  2399>         "C11-R3",
  2400>         "C11-R4"
  2401>       ],
  2402>       "theme": "T9",
  2403>       "experiments": [],
  2404>       "evidence_expected": [
  2405>         "export goldens"
  2406>       ],
  2407>       "files": [
  2408>         "src/ai/audit.cpp",
```

### Candidate ledger item

**MG-657** Pinned model id in audit and run records

- Scope: Pinning an exact Claude model id is merged on main (selectPinnedModel and ClaudeConnector::setPinnedModel in src/ai/claude_connect.cpp, commits 46b50a0f and dde52f17), so this feature only closes what remains: the pinned id, the pinned/newest selection reason and any capability probe result are written into every audit record and into the run records the studio CLI emits, and a test proves no call uses another model when a newer one is listed; when no pin is set the default (newest Opus, src/ai/claude_connect.cpp:229-243) is announced before the first call ('model not pinned; using <id>') and recorded as `selection: newest` (claims-code item 3, RP-168)
- Acceptance: Pinned id used for every call; no silent change when a newer model appears; an unpinned run prints the announcement and records `selection: newest`; `ctest --preset windows-msvc-release -R "^(core\.r6_pin_model)"` passes

## A38

### Source passage

`docs/lab/paper/evidence/literature/C05.json` lines 600-606

```
   600       {
   601        "id": "RT1-10",
   602        "finding": "directness_disputes: none of ReAct/CRITIC measures diagnosis of an artifact being edited; only Done Is Not Correct measures unsupported completion claims about an artifact.",
   603>       "response": "Accepted. Labels kept (CRITIC direct, ReAct indirect, per round-3 review) but the endpoint is stated as unmeasured. Done Is Not Correct verified and merged under C05-R3 (RP-056) as the closest direct support, with tool measurements plus a claim rule as the mechanism; feedback alone already lowered silent failures from 22 to 14 of 156 and the rule's own silent-failure effect is marginal (14 vs 5, Fisher p=0.056, one model reversed), per review-round4-C05.",
   604        "action": "argument_note states the endpoint is unmeasured",
   605        "evidence": [
   606         "arxiv:2611.10063"
```

`docs/lab/paper/evidence/literature/C05.json` lines 631-638

```
   631        "answer_type": "b"
   632       },
   633       {
   634>       "finding": "RP-179 ethics-07 (ethics referee): Key profiles and chord analyses estimate within major/minor tonality, so tool-grounded diagnoses can push revisions of modal, drone or non-tonal material toward tonal norms.",
   635>       "response": "Narrowed by reasoning (no verifier entry needed): revised_text now says derived facts are estimates made within a tonal frame and can steer revisions toward that frame's norms.",
   636        "action": "revised_text",
   637        "answer_type": "b"
   638       },
```

`docs/lab/paper/evidence/literature/C05.json` lines 665-676

```
   665       "version": "published",
   666       "access": "full_text",
   667       "locator": "Sec 5.1, Table 3 (rows No edit vs edit w/o linting), Fig. 6",
   668>      "finding": "Replacing bash-style editing (whole-file redirection or sed) with a single range-based edit command raised SWE-bench Lite resolution from 10.3% to 15.0% without linting (300 instances, about 14 tasks, one run per ablation, no significance test; 18.0% with the linting guardrail, counted under C05-R3). The same Table 3 shows interface changes that hurt by similar margins (iterative search 12.0% vs 15.7% with no search; full-file viewer 12.7% vs 100-line window 18.0%) and one that helped (default summarized search 18.0% vs 15.7% with no search).",
   669>      "entailment": "A range-based edit command, bundled with an automatic post-edit file view and fewer steps, resolved more Lite tasks than bash-style editing (10.3% to 15.0%); without linting malformed edits are not rejected, so the gain does not isolate R2's 'fails visibly when applied' mechanism.",
   670>      "context": "Repository issue repair, GPT-4 Turbo, 300-instance SWE-bench Lite subset.",
   671>      "limitations": "Code, not music; single benchmark and model; 300-instance subset, one run per ablation; SWE-bench passes inflated by leakage and weak tests (SWE-Bench+). The interface was designed qualitatively on hand-picked dev instances; the default arm's own run-to-run range is 17.33-18.67 over six runs (Table 10), and the ablation arms have no repeat runs.",
   672>      "directness": "direct",
   673>      "counterevidence": "Table 3 arms that hurt (search 12.0 vs 15.7; full-file viewer 12.7 vs 18.0). SWE-Bench+ Table 2 audited this configuration's own Lite run (54 passes, 18.0%): 18 leaked (33.3%), 5 incorrect, 3 incomplete. Leakage affects both arms of a same-instance ablation, so it inflates levels more than it explains the 10.3 vs 15.0 difference; weak tests could still differ between arms.",
   674       "cache_sha256": "d171e0693060b910ceb2cddd0fd4bc7cae302005d42d0d8059bfdbe056c3adba",
   675       "revision": 3,
   676       "change": "figures corrected per reviewer: cite the edit command without linting (10.3 -> 15.0) so the linter effect is not double-used with C05-R3",
```

`docs/lab/paper/evidence/literature/C05.json` lines 694-705

```
   694       "version": "published",
   695       "access": "full_text",
   696       "locator": "Sec 2 evaluation metrics (patch applied with unix patch, then tests); Sec 5 paragraph \"Generating patches is easier than generating whole files\" (p. 7); Table 5",
   697>      "finding": "Asking Claude 2 to regenerate whole files instead of emitting patch files lowered resolution from 4.8% to 2.2% in the oracle-retrieval setting, and from 7.8% to 3.9% on the shorter half of instances; patches are applied mechanically and then checked by tests.",
   698>      "entailment": "For Claude 2 in single-shot oracle retrieval, patch output resolved more issues than whole-file regeneration (4.8% vs 2.2%); there is no feedback loop, and a malformed patch simply scores zero.",
   699>      "context": "Repository-level Python issue resolution (2,294 GitHub issues), Claude 2, ChatGPT-3.5, GPT-4, SWE-Llama; single-shot generation.",
   700>      "limitations": "Code, not music; the whole-file comparison is reported for Claude 2 only and in prose; many generated patches failed to apply (Table 5 apply rates about 10-54%), so the format itself is error-prone. Red team RP-142: one model (Claude 2), oracle retrieval, 2023, about 2.6 points (4.8% vs 2.2%); later audits found leakage and weak tests in the benchmark (SWE-Bench+). Directness set to direct by review-round4-C05 (patch vs whole-file output tested in an LLM application, as the red team argued, RT2-09); the dispute is representativeness (one model, 2023, leaked benchmark), which is conceded. The harness automatically repairs a failing patch (strips context lines, recomputes headers) before scoring, so 'applied mechanically' includes a fixer; the whole-file comparison is prose only, with no counts or test.",
   701>      "directness": "direct",
   702>      "counterevidence": "Table 5: low patch apply rates show models struggle to produce well-formed patches.",
   703       "cache_sha256": "f7e8e1df64129742b8199a21a042734519a823a1dafd6f48f8f3ddcfb48ee296",
   704       "revision": 3,
   705       "change": "new link added in revision 2",
```

`docs/lab/paper/evidence/literature/C05.json` lines 723-723

```
   723       "version": "preprint",
```

### Candidate ledger item

**MG-437** Section editing

- Scope: Move, duplicate, resize and split sections with explicit note/harmony policy
- Acceptance: Preview then transactional commit; locked content preserved

## A39

### Source passage

`docs/lab/engineering/rounds/round3/research/mg-560-crash-after-candidate-commit.md` lines 4-26

```
     4  
     5  | ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
     6  |---|---|---|---|---|---|---|
     7> | S459 | SQLite, Atomic Commit In SQLite | 1; 4.2-4.6 | Once the commit has happened the transaction survives a process crash. | A kill right after the receipt's COMMIT statement ran (still inside the call) keeps the candidate and the pending proposal. | Kill only after the call returned (misses the in-call boundary). | `receiptCommitted` |
     8> | S910 | Microsoft, Terminating a Process | How Processes are Terminated | No code runs after termination. | Nothing can "refresh the view" or retry after the kill; what the reopen shows is what was stored. | Graceful exit. | every slot |
     9> | S911 | Candea and Fox, Crash-Only Software | Abstract | Recovery is the ordinary startup path. | The studio's own reopen must show the stored proposal and offer nothing to resend. | Direct recovery call only. | `reopenInStudio` |
    10> 
    11> Decisions:
    12> 
    13> - Both candidate paths are attacked: the provider result stored by the request journal receipt, and the MG-363 role
    14>   candidate stored for a guided-session task (killed before and after the COMMIT of every write transaction of the
    15>   store, counted in a dry run).
    16> - "Without paid regeneration" = transport attempts stay 1, the completed request is not offered for retry, exactly one
    17>   charged request; role candidates create no request at all.
    18> - Findings fixed with regressions: F2, plain request sessions were reported by the startup scan as "could not be read";
    19>   F3, an empty candidate draft branch left by a crash between the store's first and second transaction was not reused,
    20>   so storing the same result again left an extra draft branch.
    21> 
    22> Limitations:
    23> 
    24> - Process-kill simulation only (no power cut; MG-351 owner step); scripted results and providers only.
    25> - The MG-454 inbox lists candidates of tasks waiting approval; after the restart rule interrupts a running task the
    26>   candidate appears in the inbox once the person resumes and the role submits the stored result (no new generation).
```

### Candidate ledger item

**MG-560** Crash after candidate commit

- Scope: Kill process immediately after durable candidate write before UI refresh
- Acceptance: Candidate appears on reopen without paid regeneration

## A40

### Source passage

`docs/lab/process/cleanup-2026-12/lab-inventory.csv` lines 158-197

```
   158  docs/lab/engineering/reports/performance.md,6986,f88669dca8eba8f0bd77a4e1e8a52194a7c137da,2026-12-03,engineering-owned record,engineering,0,9,,
   159  docs/lab/engineering/research/native-inference.md,1932,6ba5723802f322402883aaee8584afcb38edae08,2026-12-03,engineering-owned record,engineering,0,2,,
   160  docs/lab/engineering/research/register/excluded.json,4348,f2df029ca2fb11a8cd9524dd0a925de08f182cc6,2026-12-03,engineering-owned record,engineering,5,5,docs/lab/eng-support/tools/rp174_layout.py; docs/lab/eng-support/tools/rp174_replay.py; docs/lab/eng-support/tools/rp174_validate.py,
   161> docs/lab/engineering/research/register/feature-map/MG-137.json,195,219abea9df6c4b2eafb416e57c2ac469d142f6fe,2026-12-03,engineering-owned record,engineering,2,1,docs/lab/eng-support/tools/rp174_layout.py; tools/repo_check/helpers/source_register.h,
   162> docs/lab/engineering/research/register/feature-map/MG-138.json,211,d643ba5420f7c1b59a0bcb9f83b65707fb50c056,2026-12-03,engineering-owned record,engineering,0,0,,
   163> docs/lab/engineering/research/register/feature-map/MG-139.json,58,1a23e15d09d5776dacdb48a9bf642fccaac7fcb3,2026-12-03,engineering-owned record,engineering,0,0,,
   164> docs/lab/engineering/research/register/feature-map/MG-140.json,171,4f81fcb8e2a33e0f33e38a4cc15936ce35eddc2e,2026-12-03,engineering-owned record,engineering,0,0,,
   165> docs/lab/engineering/research/register/feature-map/MG-141.json,58,b0e17bfad82d5a5e11842e29cd8276fef7ae062a,2026-12-03,engineering-owned record,engineering,0,0,,
   166> docs/lab/engineering/research/register/feature-map/MG-142.json,46,ef6cb1f43c2a679c416a511589f9af04dcacd3a8,2026-12-03,engineering-owned record,engineering,0,0,,
   167> docs/lab/engineering/research/register/feature-map/MG-143.json,70,790998453efe33830407d5ac067eeac362764cb5,2026-12-03,engineering-owned record,engineering,0,0,,
   168> docs/lab/engineering/research/register/feature-map/MG-144.json,94,69f1ab055e6c080a00513d3af2055e29ee314e8c,2026-12-03,engineering-owned record,engineering,0,0,,
   169> docs/lab/engineering/research/register/feature-map/MG-145.json,82,512d99ade6fa4bbcec706f650daad69b04337f89,2026-12-03,engineering-owned record,engineering,0,0,,
   170> docs/lab/engineering/research/register/feature-map/MG-146.json,137,f5241777a5a009c9fe9e9e7d9ffa2bc934341677,2026-12-03,engineering-owned record,engineering,0,0,,
   171> docs/lab/engineering/research/register/feature-map/MG-147.json,190,fc3578aa2bc63453374db9b8840c0f4387ebb2b8,2026-12-03,engineering-owned record,engineering,0,0,,
   172> docs/lab/engineering/research/register/feature-map/MG-148.json,178,15ab088da0f7da83144a0715a7c03b897fd62efc,2026-12-03,engineering-owned record,engineering,0,0,,
   173> docs/lab/engineering/research/register/feature-map/MG-149.json,171,a45fb418d48d00a9fbf8f6492053c265b35ae99a,2026-12-03,engineering-owned record,engineering,0,0,,
   174> docs/lab/engineering/research/register/feature-map/MG-150.json,143,6ff98bfd4ef09027d6f006008d7ac57c6323ef58,2026-12-03,engineering-owned record,engineering,0,0,,
   175> docs/lab/engineering/research/register/feature-map/MG-151.json,34,a878c8c192308566cec56e80e991ed399db930f8,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-155.json
   176> docs/lab/engineering/research/register/feature-map/MG-152.json,58,e4d69f67cc1780cb0f92892a20066985ec3ad370,2026-12-03,engineering-owned record,engineering,0,0,,
   177> docs/lab/engineering/research/register/feature-map/MG-153.json,46,be8e08730be32bcc233045bc40c1c438d97a51c9,2026-12-03,engineering-owned record,engineering,0,0,,
   178> docs/lab/engineering/research/register/feature-map/MG-154.json,34,b78bd9918a477d32dd0a270604f5e8cfad12c720,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-191.json; docs/lab/engineering/research/register/feature-map/MG-249.json
   179> docs/lab/engineering/research/register/feature-map/MG-155.json,34,a878c8c192308566cec56e80e991ed399db930f8,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-151.json
   180> docs/lab/engineering/research/register/feature-map/MG-156.json,115,81f5a9a8e27068483d5742d1cd4af63c8c9e4129,2026-12-03,engineering-owned record,engineering,0,0,,
   181> docs/lab/engineering/research/register/feature-map/MG-157.json,46,79a18ca0a25b179768761d4a257a54a4d98ed7c4,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-158.json; docs/lab/engineering/research/register/feature-map/MG-195.json
   182> docs/lab/engineering/research/register/feature-map/MG-158.json,46,79a18ca0a25b179768761d4a257a54a4d98ed7c4,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-157.json; docs/lab/engineering/research/register/feature-map/MG-195.json
   183> docs/lab/engineering/research/register/feature-map/MG-159.json,140,0993faaec7bab624c757ccdb3e57dc3be4c18abf,2026-12-03,engineering-owned record,engineering,0,0,,
   184> docs/lab/engineering/research/register/feature-map/MG-160.json,134,b8ee62a8262165f0812ea19f6eba3221767df629,2026-12-03,engineering-owned record,engineering,0,0,,
   185> docs/lab/engineering/research/register/feature-map/MG-161.json,108,b780bdf1a8d0bcb7422004e21a2ff829a2e7bc18,2026-12-03,engineering-owned record,engineering,0,0,,
   186> docs/lab/engineering/research/register/feature-map/MG-162.json,119,01654259bf0487a6216d9776774092f2d14e9391,2026-12-03,engineering-owned record,engineering,0,0,,
   187> docs/lab/engineering/research/register/feature-map/MG-163.json,34,19483e2cf7a4c6cd76d8b47f457a5e9d639aea8c,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-271.json
   188> docs/lab/engineering/research/register/feature-map/MG-164.json,124,6b3ac8681f6defc4e5f9e67f505bd5ea924fa4f7,2026-12-03,engineering-owned record,engineering,0,0,,
   189> docs/lab/engineering/research/register/feature-map/MG-165.json,34,77ae5c3b5d8cc02af73ba55b3e62bc1f5cd8d918,2026-12-03,engineering-owned record,engineering,0,0,,docs/lab/engineering/research/register/feature-map/MG-270.json
   190> docs/lab/engineering/research/register/feature-map/MG-166.json,137,63b1845256998c26bef63fd3d6b09998a78f5038,2026-12-03,engineering-owned record,engineering,0,0,,
   191> docs/lab/engineering/research/register/feature-map/MG-167.json,58,6943c79d38dd8c579113d22395900f682e01a629,2026-12-03,engineering-owned record,engineering,0,0,,
   192> docs/lab/engineering/research/register/feature-map/MG-168.json,106,dece097a814d98477b507c743fdda7db9c2b97c7,2026-12-03,engineering-owned record,engineering,0,0,,
   193> docs/lab/engineering/research/register/feature-map/MG-169.json,70,79466a47bb8cf614bc97b53c79ac10532148904b,2026-12-03,engineering-owned record,engineering,0,0,,
   194> docs/lab/engineering/research/register/feature-map/MG-170.json,70,6ad5e68f6c7f83eaa8e564699e6221c41b34637f,2026-12-03,engineering-owned record,engineering,0,0,,
   195> docs/lab/engineering/research/register/feature-map/MG-171.json,46,ccd2f6273ef11ece4aab5a02f8fdb1a94c4c1309,2026-12-03,engineering-owned record,engineering,0,0,,
   196> docs/lab/engineering/research/register/feature-map/MG-172.json,58,3b6554b6e0a41e1d4806e2ee48fdcf8626e3a1d6,2026-12-03,engineering-owned record,engineering,0,0,,
   197> docs/lab/engineering/research/register/feature-map/MG-173.json,70,a6ae412f22c99fb5f87b0fec315edf61456e4413,2026-12-03,engineering-owned record,engineering,0,0,,
```

### Candidate ledger item

**MG-1099** F43-a Documentation consolidation below 40 docs

- Scope: count and plan only, zero deletion: count record 1, the disposition lists, the owner answers, the projection, the protected steps, the amendment text and the split of the deletions into MG-1112..MG-1126 (the MG-1099 split (owner and PM agreed 2026-12-10 09:42 EST, a routine lead allocation; source `specs/1099-mg-1099-documentation-consolidation-below-40-docs/count-record.md` section 12 at 54d52008e)); zero files changed outside its folder, so it can pass on a later gate. The deletions themselves are MG-1112..MG-1126. Handle F43-a; group G22 (Wave 5). Start: PRE (no deletion). Files: its spec folder only. Shared files: none. Draft predecessors: none (narrowed 2026-12-10; the deletions keep MG-1018, MG-1053, MG-1086, MG-1087 as predecessors)
- Acceptance: R8F43-AC06 (round8-master-plan.md section 6; the map is the evidence); SC-001..SC-007 of its spec; the branch diff outside the feature folder is empty; the feature's spec names the tests for each

## A41

### Source passage

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.1.md` lines 117-135

```
   117    silent spans, not musical density). Fixtures: a note-on at 32 x PPQ x j - 1 counts for span j, not j + 1; a
   118    velocity-1 note satisfies its span; plus the v6.3 fixtures (§25 Endpoint).
   119  - SysEx excluded; format 1; drums channel 10. One fresh original brief per pair; no copied songs, no artist imitation.
   120> ## 5. Tools
   121> - GEN = curated per-role generation-assistance set (role-native harmony, melody, rhythm helpers that propose notes for
   122>   the current window) plus draft-safe reading (glossary); no `metrics_catalog`, no `evaluate_*`, no validation tool
   123>   **[v6: M1]**, no helper that ranks or filters by guard metrics (transitive handlers included).
   124> - Caps per serialized request: <= 16 tools per role, 20 strict tools, 24 optional and 16 union-typed parameters.
   125> - Read or propose only; no file, shell, network or project mutation; bound to the draft snapshot; deterministic on
   126>   replay; stateless across cells **[v6: M8]**. GEN tools run locally; no provider-side priced tool is offered (any
   127>   provider tool fee would enter B_ue, §13). **[v6: M12]** Helpers suggest; none enforces a constraint absent from the
   128>   F16 table; no primary-oracle access. The F0a-1 census rejects planted over-cap schema, hidden-state, hidden-range,
   129>   write-capable helpers and a readable prior-cell candidate **[v6: M8]**; no silent tool substitution after the freeze
   130>   (the H1 lock, §26); the per-role subset fixed in H2 by the H1 census rule is logged, not a substitution **[v6.7: b158-N4]**.
   131> - **[v6: M2]** Arm-neutral Q9 tool screen (§8) over the full finite enumerated parameter space where finite, otherwise a
   132>   declared bounded domain plus independent collision controls; no exhaustiveness claim for continuous or unbounded seeds.
   133  ## 6. One endpoint
   134  - Q = 1 iff Q1..Q11 all hold, every cell (A); **[v6.2: N1]** B (Q1..Q10, Q11 descriptive, every cell) iff the F0 exit
   135    receipt for Q11's wire schema is not PASS; rule in H1, outcome in H2; never a per-song mix.
```

`docs/lab/research-review-audit/agents-1210b/b141-h1-registration-draft.md` lines 26-39

```
    26  ## 2. Arms and treatment
    27  - **P+** [§2]: no tools; after every draft the harness validates (metric part off) and returns the full issue text
    28    (<= 20 lines, deterministic) as a user turn; an accepted draft is final; <= N = 3 requests per attempt.
    29> - **GEN** [§2, §5; owner: V3-2 = GEN, conditional on the F0a-1/F0b census, b136]: P+ plus the curated per-role GEN set
    30>   (role-native harmony, melody, rhythm helpers that propose notes for the current window) and draft-safe reading. The
    31>   same validation runs after every draft, identical in text, order and acceptance; it is never a tool and never runs on
    32>   partial drafts; `window_check_draft`, `metrics_catalog`, `evaluate_*`, any validation tool and any helper ranking or
    33>   filtering by guard metrics (transitive handlers included) are excluded. Tool calls consume the same N.
    34> - Tools [§5]: <= 16 per role, 20 strict, 24 optional / 16 union-typed parameters; read or propose only, snapshot-bound,
    35>   replay-deterministic, stateless, local, unpriced; no oracle access; no substitution after freeze. Census fail: no
    36>   study, money kept [§2].
    37  - Matched [§9]: same model settings; system text byte-identical but the tool list and one GEN sentence; F16 table in
    38    both; fixed fact block without elapsed/remaining time or allowance (D1); same note-empty start, issue text, 2 repairs
    39    and previous-draft policy; max_tokens 3000; <= 9 requests per window, 144 per song; one F1 deadline; equal C;
```

`docs/lab/research-review-audit/agents-1210b/b143-h1-registration-v2.md` lines 30-36

```
    30  - **P+** [§2]: no tools; after every draft the harness validates (metric part off) and returns the full issue text
    31    (code, path, message, <= 20 lines, deterministic order) as a user turn; an accepted draft is final; <= N = 3 requests
    32    per attempt.
    33> - **GEN** [§2, §5; owner: V3-2 = GEN, conditional on the F0a-1/F0b census, 17:50]: P+ plus the curated per-role GEN set
    34>   (role-native harmony, melody, rhythm helpers that propose notes for the current window) and draft-safe reading. The
    35>   same validation runs after every draft, identical in text, order and acceptance; never a tool, never on partial
    36>   drafts; `window_check_draft`, `metrics_catalog`, `evaluate_*`, any validation tool and any helper ranking or filtering
```

### Candidate ledger item

**MG-1145** GEN adapter a: G1 census + G2 caps

- Scope: G1 census on the study build at 0 USD with projected-schema sha256 and handler digest; G2 serialized caps 16/20/24/16 with result and turn bounds. Guard: census/mock runs pause in quiet windows and never touch the frozen bin-root
- Acceptance: `gen.census_digests` and `gen.serialized_caps`: census JSON lists every offered tool with both digests; requests at cap+1 byte/turn refused; planted schema drift changes the digest; spy = 0

## A42

### Source passage

`docs/lab/paper/evidence/literature/candidates/scout-contra/C18.json` lines 12-31

```
    12    "version": "published",
    13    "access": "full_text",
    14    "locator": "Sec 6.3, Figure 6",
    15>   "finding": "An RNN playlist model predicted next songs equally well whether song order was original or shuffled at training time, test time or both, on AotM-2011 and 8tracks, suggesting song order is not an essential signal in real playlists (consistent with user studies the authors cite).",
    16>   "entailment": "contrary: If order carries little information in curated sequences, sequence constraints may not define perceived contrast or coherence across tracks.",
    17>   "bearing": "If order carries little information in curated sequences, sequence constraints may not define perceived contrast or coherence across tracks.",
    18>   "context": "Playlist continuation on AotM-2011 and 8tracks; RNN trained/tested on original vs shuffled playlists.",
    19>   "limitations": "User playlists, not artist albums; next-song prediction accuracy, not perceived coherence; order effects may exist but be weak or user-specific (the authors note several possible orders).",
    20>   "directness": "indirect",
    21>   "counterevidence": "n/a (this entry is itself contrary evidence)",
    22>   "cache_sha256": "5e8407ee27fb69c2156e77e72e270fe7946c93679e4f825ceee3d2a34f664325",
    23>   "cache_file": "ijmir-s13735-019-00169-8.pdf",
    24>   "source_url": "https://link.springer.com/content/pdf/10.1007/s13735-019-00169-8.pdf",
    25>   "target_reason": "C18-R3",
    26>   "verdict_proposed": "contrary",
    27>   "rebuttal_hint": "Concede that order effects are unestablished (the claim already makes arcs user-set constraints); answer that the plan encodes order only when the user chooses it, and that album order (artist-intended) differs from playlists; do not claim order improves perceived album quality.",
    28>   "revision": 3,
    29    "scout": "contra"
    30   }
    31  ]
```

### Candidate ledger item

**MG-702** Album arc check command and order-profile catalogue

- Scope: Build part of the former E12 feature (E12 is removed; E31 owns the shared-bible vs independent-songs contrast): ship `midigenesis_ws studio album arc --album <id> --order-profile <name> --json` (R6-061 conventions, handler collected by the studio_*.cpp glob) that scores a chosen track order under a named order profile and reports its percentile among all orders of the same tracks (exhaustive up to 8 tracks, 720 orders for six; a seeded sample of 10,000 orders above 8), using the R6-056 arc check and profiles; and freeze the order-profile catalogue (`classic-v1` and any other profile with its scoring rule) in docs/lab/engineering/rounds/round6/contracts/order-profiles.md before any album experiment runs. No experiment is analysed here
- Acceptance: The command reports observed score, percentile and the number of orders compared for fixture albums with known best and worst orders; without `--order-profile` it reports `no profile chosen` with exit 0 and runs no arc test; the catalogue hash is recorded and a governance check fails if it changes after a registered run; output is byte-identical on rerun; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_album_arc|governance\.r6_order_profiles_frozen)"` passes

## A43

### Source passage

`docs/lab/engineering/research/source-register.md` lines 5038-5077

```
  5038  - Claim (Definition; Principle of Common Regions; When Cards Are Useful; Conclusion): A card groups a few related pieces of information about one item into a bounded container; cards suit browsing heterogeneous items, but they are harder to scan and compare than lists because their layouts vary, and homogeneous content is usually better as a list or grid.
  5039  - Limitations / opposing findings: Web and mobile examples; no study of desktop orchestration panels.
  5040  - Provenance / licence: Article paraphrased; nothing copied.
  5041> - Design hypothesis: One card per stored task groups assignment, scope, provider, status, budget and last result; a fixed line order on every card and a role filter counter the comparison weakness of cards.
  5042> - Alternatives: A wide table with one column per field (many empty cells for tasks without attempts or results).
  5043> - Test: tests/core_standalone/agentviz_task_cards_check.cpp (seven fixed lines per card); tests/gui/test_role_task_cards_panel.cpp (role filter)
  5044> - Decision: MG-468: task cards are a vertical list with the same seven lines in the same order on every card, filterable by role.
  5045> - Informs: MG-468
  5046> 
  5047> **S842** Microsoft (2026). *HAX Toolkit Guideline 11: Make clear why the system did what it did*. Microsoft HAX Toolkit, Guidelines for Human-AI Interaction. No DOI; <https://www.microsoft.com/en-us/haxtoolkit/guideline/make-clear-why-the-system-did-what-it-did/>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-468 research); guideline text and patterns 11A-11G read.).
  5048> 
  5049> - Claim (Guideline 11 description; patterns 11A local explanations, 11C present properties of system outputs): People should be able to understand why an AI system behaved as it did; explanations can be local (one output) or global, should present properties of outputs, and should be used judiciously because they can raise over-reliance and automation bias.
  5050> - Limitations / opposing findings: General guidance; it does not address multi-agent music systems or mock providers.
  5051> - Provenance / licence: Microsoft documentation paraphrased; nothing copied.
  5052> - Design hypothesis: Each card states the recorded properties of its result (how it was produced: offline algorithms, a mock, a provider and model label, or model not recorded) and the last recorded reason, never invented reasoning, so trust follows the record.
  5053> - Alternatives: Show the model's free-text reasoning (rejected: not stored, not reliable, may expose prompts).
  5054> - Test: tests/core_standalone/agentviz_task_cards_check.cpp (mock labelled, model only from ledger or non-mock candidate)
  5055> - Decision: MG-468: the provider line and last-result line state the recorded provenance; mock results are labelled 'mock provider (protocol test, not a real model)' and unrecorded models 'model not recorded'.
  5056> - Informs: MG-468, MG-471
  5057> 
  5058> **S843** Microsoft (2026). *Guidelines for progress controls (Windows apps)*. Microsoft Learn, Windows apps design guidance (page dated 2026-07-08). No DOI; <https://learn.microsoft.com/en-us/windows/apps/design/controls/progress-controls>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-469 research); Types of progress, Is this the right control? and Progress controls best practices read.).
  5059> 
  5060> - Claim (Types of progress; Is this the right control? (ProgressBar, No progress indication necessary); Progress controls best practices): A determinate progress control shows a percentage and is for operations with a known duration or predictable end; when the completion time is unknown an indeterminate control is used, and for background work that does not need constant attention plain text status can be enough; a line of text may still be needed to say what is underway.
  5061> - Limitations / opposing findings: Written for WinUI controls and single operations; it does not address a matrix of many tasks of unknown duration.
  5062> - Provenance / licence: Microsoft documentation paraphrased; nothing copied.
  5063> - Design hypothesis: Agent tasks have no known duration, so a percentage would be invented; each cell shows the stored state word with exact task counts instead.
  5064> - Alternatives: A determinate percent bar per cell from done/total tasks (rejected: implies a duration and equal task sizes); an indeterminate animation per cell (rejected: motion without information).
  5065> - Test: tests/core_standalone/agentviz_progress_map_check.cpp (no percent or estimate in any cell; exact counts)
  5066> - Decision: MG-469: progress map cells show one stored status word with a symbol and exact task counts per status, never a percentage, bar or time estimate.
  5067> - Informs: MG-469
  5068> 
  5069> **S844** W3C Web Accessibility Initiative (2023). *Understanding Success Criterion 2.5.8: Target Size (Minimum) (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/target-size-minimum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-470 research); In Brief, Intent, Size requirement and Exceptions (Spacing) read.).
  5070> 
  5071> - Claim (In Brief; Intent; Size requirement; Exceptions - Spacing): Pointer targets should be at least 24 by 24 CSS pixels, or undersized targets need enough spacing that a 24-pixel circle around each does not touch another target, so that people with limited dexterity do not activate a neighbouring control by mistake.
  5072> - Limitations / opposing findings: Web content criterion applied to a desktop canvas by analogy (design target, not a conformance claim); task bars narrower than 24 px at far zoom remain reachable by keyboard.
  5073> - Provenance / licence: W3C document paraphrased; nothing copied.
  5074> - Design hypothesis: Proposal markers are fixed 24 px targets drawn on top of task bars and hit-tested exactly as drawn, so a marker can be clicked without hitting the bar beneath; every event is also reachable with Left/Right and Enter.
  5075> - Alternatives: Markers as thin lines at the region start (hard to hit at any zoom).
  5076> - Test: tests/core_standalone/agentviz_timeline_events_check.cpp (marker width >= 24 px, every-pixel hit oracle); tests/gui/test_task_event_strip.cpp (keyboard)
  5077> - Decision: MG-470: proposal markers are 24 px wide targets on top of the task bars; hit testing uses the drawn rectangles; Left/Right/Enter reach every event.
```

### Candidate ledger item

**MG-1044** F46 KIT-03 Attempt lineage, artifact integrity and replay

- Scope: attempt lineage, artifact integrity, sanitized view, atomicity, curated collection, replay with no model call; reuses manifest/journal/index.csv. Handle F46 KIT-03; group G10 (Wave 2). Start: PRE (additive; registered-run rules in runner_checks.cpp, freeze.cpp, build_record.cpp unchanged until X06). Files: tools/evidence/kit/records. Shared files: S9. Draft predecessors: MG-1043, MG-1025
- Acceptance: R8F32-AC01..AC06 (round8-master-plan.md section 6); the feature's spec names the tests for each

## A44

### Source passage

`docs/lab/research-review-audit/agents-1210b/b104-coverage-rows.tsv` lines 9-15

```
     9  R19-08	Owner O4 receipt	R19-24	R19-24	RT	20 pairs max, 10 screen max, 45s, 60min, separate key, fixed selection/missingness, no inference.	research	R bb60762bc	H7	with home R19-24	y
    10  R19-09	Publication utility audit	-	R19-09 (A-D final)	B	One row per entry; four validity dimensions with evidence; counts by disposition and unknown; no made-up useful percentage.	research	U	R19-01;R19-02	after T6 release	n
    11  R19-10	Claim matrix patch	R19-02/R19-09	R19-02/R19-09 acceptance line (no id)	RP	claim-matrix patch applied in R19-02 slot fill, or owner allocates id (b103 5.2)	research	R ef57fca18	R19-02	inside R19-02 slot fill	n
    12> R19-11	Reproduction audit	-	R19-11 (reproduction legs, T25 labels)	B	Three tracks, same SHA/identity, exact/tolerance/unavailable decisions; no patched build called same-commit.	research	U	R19-01;H6	after lead builds/receipts (H6)	n
    13  R19-12	Primary tool-use literature	b3/b17 literature packet	b3/b17 literature packet	RT	Read primary ReAct, ToolLLM and ≥2 relevant original studies or document search gap; source/version/locator/claim/limits; no implementation of training.	research	R bb60762bc	none	with home b3/b17	n
    14  R19-13	Primary symbolic music literature	R19-12	R19-12	RT	ComposerX plus ≥3 primary candidates checked for task length/model/tools/baseline/resources/metrics; actual text vs abstract and missing clearly marked.	research	R bb60762bc	none	with home R19-12	n
    15  R19-14	Documentation and reader census	MG-1099/MG-1112..1126 census	MG-1099/MG-1112..1126 census	RT	19 research targets, count protected/generated/read/README per owner, outside-paper gaps, reader unknowns; no deletion.	engineering	R bb60762bc	H9	with home MG-1099	y
```

### Candidate ledger item

**MG-1162** Reproduction labels

- Scope: Label contract per leg: same-host W, WSL (host/toolchain change), independent macOS only if verified, patched and not_run separate; a patched build is never "same-commit". Beside R19-11; the 1094 matrix is not a substitute
- Acceptance: `evidence.reproduce_labels`: planted patched leg refused as same-commit; each label emitted with SHA, OS and toolchain Each leg also carries exactly one outcome label: exact / tolerance / unavailable; a planted tolerance leg is never labelled exact

## A45

### Source passage

`docs/lab/engineering/rounds/round3/research/mg-303-task-analysis.md` lines 5-12

```
     5  
     6  | Source | Section | Paraphrase | Design hypothesis | Alternative considered | Test |
     7  |---|---|---|---|---|---|
     8> | S303 Rosala, Nielsen Norman Group (2020), "Task Analysis: Support Users in Achieving Their Goals" | Stage 1: Gather Information; Stage 2: Analyze Tasks | Task analysis studies how users carry out tasks toward a goal. It is usually written up as a hierarchical breakdown into tasks and subtasks. "Plans" capture variation, for example novices taking more steps than experts. The finished diagram is then evaluated for step count, demands and time. | Per-journey flows with separate novice and experienced plans, tied to real inventory ids, will expose step counts and failure points before the Round 3 redesign. | Keystroke-level (GOMS) timing was rejected for now because it needs measured operator times. Step counts are recorded instead. | `ux.task_analysis` resolves every step to the MG-302 inventory and recomputes counts and target verdicts. `ux.task_analysis_negative` covers 12 defect classes. |
     9> 
    10> Limitation, which S303 itself warns about: an analyst simulating a task over the inventory is not the same as
    11> observing real users. The step counts describe the UI as built. They are not measured user behaviour.
    12> Usability measurement belongs to MG-314 and MG-552..557. There is no participant study in this project.
```

### Candidate ledger item

**MG-1074** F23-1 First-song task path audit

- Scope: task-path audit, redundant-step removal, first-song path with audition/export in Compose. Handle F23-1; group G17 (Wave 3). Start: PRE. Files: quick_start_wizard.cpp, level_presenter.cpp, studio_shell.cpp. Shared files: S19. Draft predecessors: MG-1072, MG-1055
- Acceptance: R8F23-AC01 (automated) (round8-master-plan.md section 6); the feature's spec names the tests for each

## A46

### Source passage

`docs/lab/paper/search-log.jsonl` lines 666-672

```
   666  {"date": "2026-12-03", "source": "Crossref and DataCite (identity only)", "query": "doi:10.1007/s10664-022-10117-6; doi:10.1007/s10664-024-10530-z; doi:10.1093/gigascience/giad113; doi:10.48550/arXiv.2610.28655", "filters": "works/{doi}; dois/{doi}", "returned": "4", "examined": "4", "notes": "RP-071 redteam (RP-146): identity checks of red-team missed_contrary works for C09-R2; no new search (FR-008)", "file": "search-log-C09.jsonl"}
   667  {"date": "2026-12-03", "source": "Crossref and DataCite (identity only)", "query": "doi:10.1145/3546944; doi:10.48550/arXiv.2607.04697", "filters": "works/{doi}; dois/{doi}", "returned": "2", "examined": "2", "notes": "RP-072 redteam (RP-146): identity checks of red-team missed_contrary works for C09-R3; Variolite and Sterman leads not retrieved", "file": "search-log-C09.jsonl"}
   668  {"date": "2026-12-03", "source": "Crossref and DataCite (identity only)", "query": "doi:10.1038/s41597-022-01143-6; doi:10.1109/icse55347.2025.00238; doi:10.17615/fhkk-dv90", "filters": "works/{doi}; dois/{doi}", "returned": "3", "examined": "3", "notes": "RP-073 redteam (RP-146): identity checks of red-team works for C09-R4; Berweck 2012 has no DOI (repository cover page); OpenAlex not queried (daily budget exhausted)", "file": "search-log-C09.jsonl"}
   669> {"date": "2026-12-03", "source": "OpenAlex (bearer header) identity only; worktree source read-only", "query": "W1444959585", "filters": "works/{id}?select=id,display_name,publication_year,authorships,primary_location", "returned": "1", "examined": "1", "notes": "RP-070 review round 4: Zheng FAST 2013 identity re-queried (title, 2013, 4 authors, FAST: match); code checks for writer queue (MG-324 per process), project lock (MG-325), BEGIN IMMEDIATE, page-limit disk-full (MG-350) and deny-ACE permission (MG-563)", "file": "search-log-C09.jsonl"}
   670  {"date": "2026-12-03", "source": "cached PDFs (pdftotext -layout), no new search", "query": "doi:10.1007/s10664-022-10117-6 Table 3, Table 5, Sec 7.2-7.3; doi:10.48550/arxiv.2610.28655 front matter", "filters": "locator re-read", "returned": "2", "examined": "2", "notes": "RP-071 review round 4: under-10% figure is the 79-project replication (median 8.74%; 15.10% of commits built); 80-project reproduction mean 41%; Wu et al. accepted at a NeurIPS 2026 workshop", "file": "search-log-C09.jsonl"}
   671  {"date": "2026-12-03", "source": "OpenAlex (bearer header) OA status; ACM DL single download attempt", "query": "W4308764899 (doi:10.1145/3555756); doi:10.1145/3025453.3025626", "filters": "works/{id}?select=open_access,locations", "returned": "2", "examined": "2", "notes": "RP-072 review round 4: Sterman CSCW 2022 hybrid OA CC-BY, Variolite bronze OA; ACM DL returned HTTP 403 (automated download blocked), not read; Xu 2026 sampling (747 pairs; cross-agent 0.5%) read in cached PDF", "file": "search-log-C09.jsonl"}
   672  {"date": "2026-12-03", "source": "cached PDFs (pdftotext -layout), no new search", "query": "doi:10.17615/fhkk-dv90 Sec 3.5.1, Sec 3.6, .xml results; eprints.hud.ac.uk/id/eprint/17540 Sec 5.2.1", "filters": "locator re-read", "returned": "2", "examined": "2", "notes": "RP-073 review round 4: Ryan panels 12 and 13 experts, NARA federal-agency extensions, zip/tar excluded, six experts on XML meaning; Berweck Sec 5.2.1 on printed p. 170, figures via Gagne's InterPARES 2 overview of Longton 2004", "file": "search-log-C09.jsonl"}
```

### Candidate ledger item

**MG-350** Disk failure handling

- Scope: Inject disk full, permission denied, locked file and IO errors
- Acceptance: Never mark failed commit saved; preserve last valid revision and offer recovery location

## A47

### Source passage

`docs/lab/round6/ledger-proposal.json` lines 6842-6848

```
  6842        "cost": "offline"
  6843      },
  6844      {
  6845>       "id": "R6-151",
  6846        "name": "Headless performance benchmark suite for engines, analysis and the song pipeline",
  6847        "phase": "Round 6 performance census",
  6848        "predecessors": [
```

### Candidate ledger item

**MG-719** Headless performance benchmark suite for engines, analysis and the song pipeline

- Scope: Ship `midigenesis_ws studio bench run` (studio envelope, JSON out, R6-061 exit-code table: a completed benchmark exits 0 with `result.outcome` ok|stage_failed and the failed stage named, bad input exits 2 or 5; batch through `studio run --script`): times each registered engine, `mgl compile`, `analyze --all`, the independent critic, SMF and MusicXML export and the offline full-song pipeline (brief, offline parser plan, compile, analyze, export) on deterministic synthetic songs over bars {8,16,32,64,128,256,512} x tracks {1,2,4,8,16}; per cell 2 warm-up and 10 measured iterations in each of 3 process invocations; reports median, p95, bootstrap CI of the median, note count, peak working set and host metadata (CPU, logical processor count, RAM, OS, compiler full version, build type, source commit and preset of the build) without personal paths; Windows has no load average, and the tool records no load figure and never refuses to run on load
- Acceptance: Smoke run on the small grid corner produces a schema-valid report with every stage, host metadata and invocation-level medians; a Debug build is labelled, never compared silently; no personal path in the report; `ctest --preset windows-msvc-release -R "^(cli\.r6_bench_smoke|governance\.r6_bench_report_schema)"` passes

## A48

### Source passage

`docs/lab/reference/cli/command-catalog.md` lines 4771-4810

```
  4771  }
  4772  '''
  4773  
  4774> ## studio export
  4775> 
  4776> the studio's export of one revision (--format mid|musicxml|mgproj|archive|package --out DIR) plus a manifest
  4777> 
  4778> - Side effect: read
  4779> - Needs: consent no, budget no, base revision optional, persistent project no
  4780> - Exit codes: 0 (ok) 1 (internal) 2 (usage) 3 (io) 4 (parse) 5 (validation) 6 (export) 7 (refused)
  4781> - Outcomes (`result.outcome`): `exported`
  4782> 
  4783> Examples:
  4784> 
  4785> - `studio export --input {song} --format mid --out {outdir} --json` -> exit 0: the head as the studio's song MIDI plus song.mid.manifest.json
  4786> - `studio export --project {project} --format archive --out {outdir} --json` -> exit 0: the portable archive of the song workspace (transcripts excluded) plus its manifest
  4787> - `studio export --input {song} --format wav --out {outdir} --json` -> exit 2: an unknown format is refused before anything runs
  4788> - `studio export --input {song} --format mid --originality-screen --out {outdir} --json` -> exit 2: --originality-screen is for the package bundle only (studio.usage.originality_screen)
  4789> 
  4790> Parameter schema:
  4791> 
  4792> '''json
  4793> {
  4794>   "additionalProperties": false,
  4795>   "properties": {
  4796>     "branch": {
  4797>       "description": "branch whose head is addressed, default main",
  4798>       "maxLength": 256,
  4799>       "minLength": 1,
  4800>       "type": "string"
  4801>     },
  4802>     "format": {
  4803>       "description": "what to export",
  4804>       "enum": [
  4805>         "mid",
  4806>         "musicxml",
  4807>         "mgproj",
  4808>         "archive",
  4809>         "package"
  4810>       ],
```

### Candidate ledger item

**MG-100** Offline WAV render

- Scope: Write bounded PCM WAV previews from MIDI with sample rate, tails and clipping checks.
- Acceptance: Independent WAV parse verifies duration and format.

## A49

### Source passage

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.8.md` lines 33-46

```
    33  - **[v6: m9, 82-M1, 82-M3]** Title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading)
    34    vs a strong plan-only comparator, under N = 3 requests per window attempt, on complete 32-bar four-role songs"; no
    35    "full songs"; no "MCP" unless MG-1135 passes; contrast label adds "GEN has additional song information on request".
    36> ## 2. P+ vs GEN
    37> | Arm | Gets inside one window attempt |
    38> |---|---|
    39> | **P+** | No tools. After every draft answer the harness runs the ordinary validation (acceptance check, metric part off) and returns the full issue text (code, path, message, at most 20 lines, deterministic order) as a plain user turn; an accepted draft is final. At most N = 3 requests per attempt. |
    40> | **GEN** **[v6: M1]** | P+ plus the per-role GEN set of §5 through the tool loop and draft-safe reading. The same harness validation runs after every draft answer, identical in text, order and acceptance semantics; it is **never a tool and never runs on partial drafts**; `window_check_draft` is not in GEN's set. Tool calls consume the same N requests. |
    41> 
    42> - **[v6: 82-M1]** At most N validations per attempt in both arms; counts per arm. Same fixed fact block in both (§23a);
    43>   GEN reading disclosed. Not RDR. If GEN fails F0, keep the money. No native fill or repair, critique 0, no window subset.
    44  ## 3. Unit
    45  - Unit = one fresh brief with one seed, run once per arm; Q per arm; pair by brief. Windows are never units.
    46  - **[v6: M11]** One random sealed order of the evaluation pool; **core = the first n_G briefs**; extension blocks follow
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.8.md` lines 150-174

```
   150    and R_inj's MG-060 row is that binary's output, hashed into the reference list before the screen (q9-rule-v2 §2, §9)
   151    **[v6.8: b164-C2]**. Replay-confirmed GEN-tool coincidences reported separately, never reclassified. **[v6: m11]** 9c
   152    thresholds are starting values; the log names which may move and which way; frozen in H2 on synthetic calibration.
   153> ## 9. Matched resources (19 rows)
   154> | # | Resource | v6.2 rule |
   155> |---|---|---|
   156> | 1 | Model, id, effort, sampling, thinking | identical (legacy L6, §23) **[v6.6: b145-A1, b149-E]**: newest Opus, exact model id = the ⟨LOCK⟩ field "model id" (§23a); **effort = medium, set explicitly in every request of both arms** (never left to the API default); **adaptive thinking in both arms** (b149: thinking cannot be switched off on that model); sampling fields byte-identical in both arms' request template (hash in H2). The F0b-5 documentation receipt confirms, for the pinned id, the effort parameter, the value medium and the thinking mode; not confirmed = no-go |
   157> | 2 | System text, facts, rules, schema | fixed portions byte-identical except the tool list and one quoted GEN sentence; **[v6: M12]** the F16 table verbatim in both |
   158> | 3 | Song facts at window start | fixed fact block from §23a; fixed portions byte-equal, state-dependent portions same code, sha256 logged; **[v6.2: ST-1]** no elapsed or remaining time and no remaining C or token allowance in any fact block, issue text or harness rule (D1) |
   159> | 4 | Initial state | identical, brief-only, note-empty |
   160> | 5 | Validation diagnostics | identical full issue text; no tool-only oracle or hidden budget in issue or provider text |
   161> | 6 | Checks inside an attempt | **[v6: M1]** harness validation after every draft in both arms; accept-on-check identical |
   162> | 7 | Repairs | 2 answer-defect repairs in both; **[v6: C-11]** previous-draft policy per §23a, identical repair payload shape |
   163> | 8 | Max output tokens per request | 3000 in both |
   164> | 9-10 | Cumulative output/input tokens per song | **[v6.2: N3]** formula F4 (§23a): output 16 x 3N x 3000 (432,000 at N = 3); input = sum of the proven per-request input bounds at maximum size; backstops, never bind before C (§11) |
   165> | 11 | Requests | N per attempt incl. terminal; **[v6.1: RT-19]** <= 3N per window; **[v6: N4]** 144 per song at N = 3 (= 16 x 3N, a backstop, §10) |
   166> | 12 | Wall clock per song | **[v6: M4; v6.2: N3]** one deadline by formula F1 (§23a); tool and harness time count |
   167> | 13 | USD per song | **[v6: B2]** C (allowance, B_ue units incl. fees) enforced; reservation and n_G from U (§13-14) |
   168> | 14, 15, 19 | Critique; native fill; workers | 0; none; 1 |
   169> | 16 | Final pipeline and oracle | same code path and commit; oracle independent (NE5') |
   170> | 17 | Stops, retries, uncertain | **[v6: m3, m16]** §11 list; retry none; no resend of uncertain |
   171> | 18 | Order and cache | balanced rotation; cost with and without cache credit |
   172  ## 10. Request and repair
   173  - N = 3 requests per attempt, terminal request included; initial attempt plus at most 2 repairs per window; no dummy
   174    calls. A repair follows an **answer defect** only: unparsable, ingest-rejected, truncated, malformed terminal answer,
```

`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v7.0.md` lines 40-40

```
    40  - **[v6: m9, 82-M1, 82-M3]** Title: "Typed in-app musical generation assistance (fixed GEN set plus draft-safe reading)
```

### Candidate ledger item

**MG-1144** FS-D: one identical validation call inside the fullsong window loop

- Scope: D1 shared validator with frozen issue-text hash; D2 strict P+ flag (full issue code/path/message, deterministic 20-line order); D3 negatives. One call after every draft in both arms; not a GEN tool, not a second route
- Acceptance: `fullsong.fsd_same_call_both_arms`: mock adapter, spy = 0 sends; both arms call the validator once per draft with byte-equal issue text; planted arm-specific validator and hash mismatch fail

## A50

### Source passage

`docs/lab/reference/catalog/strategies.md` lines 591-630

```
   591  | 292 | `tr_energy_ramp` | Energy ramp | 1 | transition | lead | window_bars [1.00..4.00] | general section-transition devices with an exact window (cf. McAdams, Goodchild and Soden 2022); original implementation | `59c14b2e0204` |
   592  |  |  | Quarter-beat notes with velocities rising to 120 and a pitch line that never falls, building into the boundary. |  |  |  |  |  |  |
   593  
   594> ## Counts by category
   595> 
   596> - accompaniment: 11
   597> - ambient: 2
   598> - arpeggio: 14
   599> - automata: 10
   600> - bass: 13
   601> - canon: 9
   602> - chaos: 12
   603> - counterpoint: 8
   604> - drums: 13
   605> - energy: 5
   606> - expectation: 5
   607> - expression: 6
   608> - form: 6
   609> - fractal: 3
   610> - graph: 5
   611> - groove: 7
   612> - idiom: 5
   613> - lsystem: 5
   614> - math: 2
   615> - melody: 7
   616> - minimalism: 7
   617> - motif: 18
   618> - orchestration: 6
   619> - phrase: 11
   620> - progression: 8
   621> - rhythm: 12
   622> - search: 8
   623> - sequence: 24
   624> - serial: 4
   625> - spectral: 7
   626> - stochastic: 15
   627> - technique: 2
   628> - texture: 2
   629> - tonal: 6
   630> - transition: 8
```

### Candidate ledger item

**MG-252** Catalog integration

- Scope: Register and document all new strategies with stable IDs, parameter schemas, provenance, fixtures and opt-in defaults.
- Acceptance: At least 250 total valid distinct strategies, old fixture hashes preserved unless explicit version bump.

## A51

### Source passage

`docs/lab/paper/archive/review-wave1/stats.json` lines 204-223

```
   204     "proposed_wording": "C02-R1: '... and with better rated whole-song structure in two listening studies, each on a few selected samples per model (3 in Wang et al. 2024) ...'"
   205    },
   206    {
   207>    "id": "stats-12",
   208>    "target": "C16",
   209>    "severity": "minor",
   210>    "kind": "overclaim",
   211>    "text": "C16 states that explicit parameters make attributes 'settable and measurable' and that for a deterministic engine this holds by construction. X3 found that density's fractional levels are silently truncated to integers (level 4 never sampled) and that energy gives byte-identical output for every value from 0 to 0.5. 'By construction' is true only at the engine's actual (integer or thresholded) levels; the claim text does not say so, although the red-team response does.",
   212>    "basis": [
   213>     "reasoning"
   214>    ],
   215>    "prior_status": "answer_insufficient",
   216>    "prior_ref": "lit/C16.json redteam_response (X3 truncation conceded there); manuscript sec 5.3",
   217>    "proposed_answer": "narrow",
   218>    "proposed_wording": "C16: 'for a deterministic engine this holds by construction at the levels the engine actually distinguishes (X3: density at four integer levels, silently truncating fractions; energy identical from 0 to 0.5)'."
   219>   }
   220>  ],
   221   "candidates": [
   222    {
   223     "work_key": "arxiv:2612.00553",
```

### Candidate ledger item

**MG-653** Parameter integrity: density, energy and integer checks

- Scope: Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported. The new src/cli/param_parse.cpp is appended to the explicit `add_executable(midigenesis ...)` source list in src/CMakeLists.txt; `midigenesis` still links exactly mg_core
- Acceptance: Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass; `ctest --preset windows-msvc-release -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"` passes

## A52

### Source passage

`docs/lab/paper/archive/reread-audit/reread-C02.json` lines 938-954

```
   938            "fix_kind": "replace_text",
   939            "changes_counted": false
   940          },
   941>         {
   942>           "n": 2,
   943>           "field": "finding",
   944>           "line": null,
   945>           "severity": "minor",
   946>           "current": "In POP909, chord and melody distributions differ by position in phrase and section (p<.0001); V-I transition probability is 0.84-0.94 at phrase/section ends versus 0.47 elsewhere, and 72% of whole-or-longer notes fall at phrase ends that close a section.",
   947>           "problem": "the p<.0001 tests cover chord distributions (Fig. 6) only; no significance test is reported for the melody-pitch distributions",
   948>           "fix": "In POP909, chord distributions differ by position in phrase and section (p<.0001, one-tailed t-tests against the background distribution) and melody-pitch distributions also vary by position (no test reported); V-I transition probability is 0.84-0.94 at phrase/section ends versus 0.47 elsewhere, and 72% of whole-or-longer notes fall at phrase ends that close a section.",
   949>           "fix_kind": "replace_text",
   950>           "changes_counted": false
   951>         }
   952        ],
   953        "verdict": "minor",
   954        "changes_counted": false
```

`docs/lab/paper/archive/reread-audit/reread-C02.json` lines 266-288

```
   266          "result": "defect",
   267          "note": "field absent in the record (read as false); source is pop melody generation"
   268        },
   269>       "manuscript": [
   270>         {
   271>           "line": 932,
   272>           "sentence": "In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song form layer is associated with better whole-song structure than flat generation; form labels alone, given to a flat generator, did not produce it (Wang et al. 2024; Zou et al. 2022).",
   273>           "verdict": "minor",
   274>           "note": "MELONS conditions on a bar-relation graph, not a form layer, and has no arm giving form labels to a flat generator; the second clause rests on Wang et al. only",
   275>           "fix": "In trained symbolic generators, hierarchical or cascaded generation conditioned on a whole-song structure layer (a form or a bar-relation graph) is associated with better whole-song structure than flat generation (Wang et al. 2024; Zou et al. 2022); form labels alone, given to a flat generator, did not produce it (Wang et al. 2024)."
   276>         },
   277>         {
   278>           "line": 933,
   279>           "sentence": "The support is not uniform: in Zou et al. (2022), a generator conditioned on an explicit structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure, so an explicit structure layer is not sufficient by itself.",
   280>           "verdict": "minor",
   281>           "note": "PopMNet 2.31 vs CP-Transformer 2.41 has no reported test, and PopMNet-R (real-song graph) scored 2.54, above the baseline; 'not sufficient' overstates an untested gap",
   282>           "fix": "The support is not uniform: in Zou et al. (2022), a generator conditioned on its own generated structure graph (PopMNet) was rated slightly below an unconditioned baseline on structure (2.31 against 2.41; no test reported) and slightly above it with a real-song graph (2.54), so an explicit structure layer is not shown to be sufficient by itself."
   283>         }
   284>       ],
   285>       "not_cited": false,
   286>       "reference_entry": {
   287>         "line": 853,
   288>         "result": "ok",
```

### Candidate ledger item

**RP-176**

- Scope: Full re-read audit of every counted evidence link: re-open all 373 hash-verified cached PDFs and check identity, locator, every quoted number, finding, entailment, directness and each manuscript sentence that cites the work; report defects with exact fixes
- Acceptance: specs/rp-176-reread-audit: per-claim audit files docs/lab/paper/archive/reread-audit/reread-CXX.json covering 373/373 counted links (sha256 re-verified, per-link verdict ok/minor/major with exact fix), docs/lab/paper/archive/reread-audit/reread-summary.md, every major defect fixed in evidence/literature/*.json or the manuscript with a wording_log entry, register regenerated, 0 unticked checklist items

## A53

### Source passage

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 24724-24730

```
 24724     "citing": null,
 24725     "oa_id": "W3204827057"
 24726    },
 24727>   {
 24728     "work_key": "doi:10.24963/ijcai.2025/1116",
 24729     "title": "Algorithmic Composition Using Narrative Structure and Tension",
 24730     "year_register": 2025,
```

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 24872-24878

```
 24872     "citing": null,
 24873     "oa_id": "W3039166951"
 24874    },
 24875>   {
 24876     "work_key": "doi:10.30535/mto.17.1.8",
 24877     "title": "The Cadential IV in Rock",
 24878     "year_register": 2011,
```

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 24948-24954

```
 24948     },
 24949     "oa_id": "W1555860499"
 24950    },
 24951>   {
 24952     "work_key": "doi:10.30535/mto.22.1.3",
 24953     "title": "Film Music Themes: Analysis and Corpus Study",
 24954     "year_register": 2016,
```

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 25024-25030

```
 25024     },
 25025     "oa_id": "W2314311647"
 25026    },
 25027>   {
 25028     "work_key": "doi:10.30535/mto.23.3.4",
 25029     "title": "Embracing Ambiguity in the Analysis of Form in Pop/Rock Music, 1982-1991",
 25030     "year_register": 2017,
```

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 25048-25054

```
 25048     "citing": null,
 25049     "oa_id": "W2757114578"
 25050    },
 25051>   {
 25052     "work_key": "doi:10.30535/mto.28.2.6",
 25053     "title": "An Idiom of Melodic-Harmonic Divorce: Sub-Circle Motion in Popular Music",
 25054     "year_register": 2022,
```

`docs/lab/paper/archive/review-wave2/citation-health.json` lines 25072-25076

```
 25072     "citing": null,
 25073     "oa_id": "W4286522597"
 25074    },
 25075>   {
 25076     "work_key": "doi:10.30535/mto.28.3.6",
```

### Candidate ledger item

**MG-028** Tension and resolution

- Scope: Represent harmonic tension targets and cadential resolution per section.
- Acceptance: Controlled examples distinguish tonic, dominant and unresolved intentional tension.

## A54

### Source passage

`docs/guides/troubleshooting.md` lines 5-44

```
     5  Every command-line failure prints `error: <message>` on stderr and exits with a non-zero code. The codes and what to
     6  do about each are listed in [Exit codes](../cli/README.md#exit-codes).
     7  
     8> ## Qt not found at configure
     9> 
    10> The message is `Qt 6 (MSVC x64) not found...`. Install Qt 6.5 or newer for **MSVC x64**, including the
    11> *Qt Multimedia* add-on. Then do one of the following:
    12> 
    13> - Install it under `C:\Qt\6.x.y\msvc2022_64` (auto-discovered), or
    14> - set `$env:QTDIR = "C:\Qt\6.11.1\msvc2022_64"` before `cmake --preset windows-msvc`, or
    15> - create a `CMakeUserPresets.json` that inherits `windows-msvc` and sets
    16>   `"CMAKE_PREFIX_PATH": "C:/Qt/6.11.1/msvc2022_64"`. Do not commit personal paths.
    17> 
    18> `Refusing Qt kit: ...` means the kit is MinGW, 32-bit or an incompatible MSVC build. Use an `msvc20xx_64` kit.
    19> If you only need the core and the CLI, use the `windows-msvc-core` preset, which needs no Qt.
    20> 
    21> Delete `build\windows-msvc` and configure again after changing Qt kits. CMake caches the old path.
    22> 
    23> ## Studio does not start: missing DLLs or platform plugin
    24> 
    25> - **`Qt6Core.dll was not found`** when you start the studio from the build tree: the build tree has no Qt
    26>   DLLs. Prepend `C:\Qt\<ver>\msvc2022_64\bin` to `PATH`, or run the installed copy
    27>   (`cmake --install ...`, see the [build guide](build.md#5-install-and-package)).
    28> - **`no Qt platform plugin could be initialized`** / **`Could not find the Qt platform plugin "windows"`**:
    29>   - Installed copy: `plugins\platforms\qwindows.dll` must exist next to `bin\`, and `bin\qt.conf` must be
    30>     present. Reinstall, or run `cmake -DMG_PKG_PREFIX=<prefix> -P cmake/check_package.cmake`, which reports missing files.
    31>   - Build tree: set `$env:QT_PLUGIN_PATH = "C:\Qt\<ver>\msvc2022_64\plugins"`.
    32>   - Do not set `QT_QPA_PLATFORM=offscreen` globally. The tests use it, and it hides the window.
    33> - **`MSVCP140.dll` / `VCRUNTIME140.dll` missing** on another machine: use the install or ZIP, which ships
    34>   the VC++ runtime. A run on a clean machine has not been verified yet.
    35> 
    36> ## No sound from preview
    37> 
    38> The preview renders with the built-in oscillator synth and plays on the default output device. The
    39> status bar says `Nothing to preview: no unmuted track has notes` when every track with notes is muted, or
    40> when solo excludes them. Check the default device in Windows sound settings. Audibility on local speakers
    41> has not been confirmed by a person yet. As an alternative,
    42> `midigenesis render song.mgproj --out song.wav` writes a WAV you can play in any player.
    43  
    44  ## After a crash
```

### Candidate ledger item

**MG-334** Library integration

- Scope: Index workspace IDs, recent projects, versions and interrupted sessions
- Acceptance: Index can be rebuilt without loss of songs; moved projects resolved safely

## A55

### Source passage

`docs/lab/eng-support/theory-definitions/definitions.md` lines 16-51

```
    16  voices, numbered from the top) and Bs (bass). `R` is a rest. Durations are in beats. A tick position is
    17  `(bar - 1) * 4 * PPQ + (beat - 1) * PPQ`; the JSON examples assume PPQ = 480.
    18  
    19> **Voice.** A monophonic line: a track, or one voice of a track split by the fixture's construction. Voice order (the
    20> "role order", highest first: S > A > T > B; U > L; M > C1 > ... > Cn > Bs) is fixed by construction, not recomputed from
    21> pitch at each instant. Rules that speak of "upper" and "lower" voices use role order. (Convention: the cited sources
    22> assume named parts; MIDI does not carry voice identity, so the generator must write it.)
    23> 
    24> **Notes, ties, rests.** A note is (voice, onset, duration, pitch). A tied continuation is merged into the preceding
    25> note: it is not a new onset. Re-striking the same pitch is a new onset with zero melodic motion. A voice is *sounding*
    26> at time t if one of its notes has onset <= t < onset + duration; otherwise it is resting at t.
    27> 
    28> **Pair transitions.** For voices i and j, let E(i, j) be the sorted set of onset times of either voice at which both
    29> voices are sounding. A *pair transition* is a pair of consecutive elements t1 < t2 of E(i, j) such that neither voice
    30> rests anywhere in [t1, t2) ("connected"). Each voice's melodic motion is d = p(t2) - p(t1) in semitones.
    31> 
    32> **Intervals.** The harmonic interval at t is `h = p_upper(t) - p_lower(t)` in semitones, with upper and lower by role
    33> order; the size used for interval classes is `|h|`. Compound intervals reduce by `|h| mod 12`: class 7 is a perfect
    34> fifth (P5, P12, P19 ...), class 0 is unison or octave (P1, P8, P15 ...). SMF carries no spelling, so a diminished sixth
    35> (7 semitones) counts as a fifth and a diminished fifth (6) does not (convention; spelling-based definitions are not
    36> implementable on SMF input).
    37> 
    38> **Motion classes** for a pair transition with melodic motions d_u (upper) and d_l (lower):
    39> - static: d_u = 0 and d_l = 0;
    40> - oblique: exactly one of d_u, d_l is 0;
    41> - contrary: d_u and d_l are non-zero with opposite signs;
    42> - similar: d_u and d_l are non-zero with the same sign;
    43> - parallel: similar, and both harmonic intervals fall in the same interval class (for this note's rules: class 7 or
    44>   class 0). The sources distinguish parallel (same interval) from similar (same direction) motion
    45>   [Huron2001 D16-D17; OMT-1S "Intervals and motion"].
    46> 
    47> **Step and leap.** A step is a melodic motion of 1 or 2 semitones; 3 or more is a leap (convention: an augmented second,
    48> 3 semitones, counts as a leap because SMF cannot tell it from a minor third).
    49  
    50  **Access status values** used in the README sources table: `open-full` (an open copy was read in full or in the cited
    51  part), `open-secondary` (values or claims taken from a named open secondary source, the original not read),
```

`docs/lab/eng-support/theory-definitions/definitions.md` lines 71-74

```
    71  a row are forbidden, "P5–P12 is considered the same as P5–P5". [Hutchinson] 26.3 "Objectionable Parallels" (any two
    72  voices, including twelfths).
    73  
    74> **Disagreements.**
```

### Candidate ledger item

**MG-725** Frozen theory definitions spec and constructed labelled fixtures

- Scope: First, a written definitions spec (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md) stating every rule (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive)) and the key-finding procedure from cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and Albrecht and Shanahan 2013 for key profiles), with hand-worked examples for each rule and the shared located-finding JSON schema; it is frozen with its sha256 in the manifest before any fixture, reference checker or product checker is written, and later features may not change it (governance hash check). Then a seeded generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of melody, chords and bass) with planted, labelled instances of every rule and of keys: positives at known bar, beat and voices; hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth by contrary motion, static doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one onset only, spacing exactly an octave); key passages in all 24 keys in six classes (clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8 bars, plus contradiction cases whose chord map is in a different key than the notes; labels come from construction only, written to JSON beside each SMF, MGL and plain JSON note-list file; development and test splits fixed by seed; sha256 manifest
- Acceptance: The definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest hashes match; no passage is derived from an existing piece; `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"` passes

## A56

### Source passage

`docs/lab/paper/evidence/literature/C03.json` lines 1383-1399

```
  1383       "url": "https://arxiv.org/abs/2404.18081",
  1384       "version": "published (ISMIR 2024; read as arXiv author copy)",
  1385       "access": "full_text",
  1386>      "context": "Training-free multi-agent GPT-4-Turbo pipeline writing ABC notation, with no procedural music engine; expert screening and two listening tests (vs single-agent prompting and a Turing-style test).",
  1387>      "limitations": "Qualitative example ('occasionally'); no violation rate reported; supports only the LLM-failure half of R3, not checkability. Independent quantification (Text2Score, arXiv 2605.13431, Table 2, PDF p.5): ComposerX re-run on GPT-5.1 kept 85.11% of notes within instrument range against 97.75% for Text2Score (valid files only; 119 of 238 ComposerX outputs were invalid); the rate is Text2Score's measurement, not ComposerX's. REV-02 source audit: Same Sec 4: inter-voice alignment failures in polyphonic ABC and missing cadential resolution; Table 5 shows one-time generation success below 100% (malformed outputs).",
  1388>      "directness": "indirect",
  1389>      "counterevidence": "Same page, Sec 4 'Controllability': tempo, key, metre, chords and instrumentation were translated well into ABC, so basic directives were mostly met; Sec 3.3: the pipeline tied the trained MuseCoco and beat text2music on prompt match (claim_contrary entry).",
  1390>      "cache_sha256": "2d03b3ea2bc44d43915c512b174a131b59dbfd6de9b8178128b76a6a25311e2a",
  1391>      "cache_file": "arxiv-2404.18081.pdf",
  1392>      "source_url": "https://arxiv.org/pdf/2404.18081",
  1393>      "revision": 3,
  1394>      "locator": "Sec 4 Discussion (PDF p.8): Instrumental Note Range Compliance and Controllability",
  1395>      "finding": "The training-free GPT-4-Turbo multi-agent pipeline occasionally generated notes beyond conventional instrument ranges despite directives (a contrabass example) and translated instructions into notation imperfectly.",
  1396>      "entailment": "A training-free LLM-only pipeline occasionally violated an explicit instrument-range directive (a contrabass example), a single-constraint violation that a check against written constraints would catch; it does not show failure growing as constraints accumulate.",
  1397       "merged_from": "claim_contrary ComposerX (redteam-RP-140), re-read in round 4",
  1398       "verification": "RP-048 worker 2026-12-03: same work and cached PDF as the claim_contrary entry (sha256 equal); Sec 4 read for the range-violation passage. Reviewed in review-round4-C03.json, review-round5-C03.json, review-round6-C03.json, review-round7-C03.json.",
  1399       "music_domain": true,
```

`docs/lab/paper/evidence/literature/C03.json` lines 1417-1425

```
  1417       "cache_sha256": "410f4fae43f4baac08aacddcc8c4d60e95a4aa14cc054fb930726a9c92efc03e",
  1418       "context": "Constraint Saturation Evaluation: 15 LLMs, 36 text constraint types checked by deterministic rules, 1-12 simultaneous constraints; planning, self-correction and best-of-5 ablations.",
  1419       "locator": "Abstract (PDF p.1); Fig. 1 (PDF p.6); Sec 5 interventions and Table 3 (PDF p.8)",
  1420>      "finding": "Averaged over 15 LLMs, per-constraint pass was about 41% at k = 8 but all eight held only 5.7% of the time (Abstract; Fig. 1, p.6); pre-generation planning did not move the threshold, and self-correction and best-of-5 delayed it by one to two constraints (Sec 5, Table 3, p.8).",
  1421>      "entailment": "Across 15 LLMs on text instructions, meeting all of many accumulated explicit constraints fails far more often than meeting each one, and planning or resampling (tested on three models) did not remove it: indirect support for the premise that a realiser holding written constraints addresses a real failure.",
  1422>      "limitations": "Single-author preprint; text constraints, not music; figures are averages over 15 models; the author concludes that only raising per-constraint reliability helps (Abstract), which is what verifier training targets, so the source also points toward the training route. REV-02 source audit: Sec 5 (p.8): the three interventions were each run on only three models, not all 15; best-of-5 gave about two-fifths of the lift independence predicts because models repeat the same failure.",
  1423       "directness": "indirect",
  1424       "music_domain": false,
  1425       "counterevidence": "Best-of-5 and self-correction gave partial gains (one to two more constraints).",
```

`docs/lab/paper/evidence/literature/C03.json` lines 1449-1462

```
  1449       "source_url": "https://arxiv.org/pdf/2609.23665",
  1450       "revision": 3,
  1451       "verification": "RP-048 worker 2026-12-03: identity via DataCite (arXiv 2609.23665, 2026, Liu and Tang); Crossref title query found no proceedings version (OpenAlex not used: daily budget exhausted); docs/pdf/arxiv-2609.23665.pdf sha256 computed at download; Abstract, Sec 3.2 (verifier validation), Table 2/Table 52, Sec 6 conclusion and Limitations read. Reviewed in review-round5-C03.json, review-round6-C03.json, review-round7-C03.json.",
  1452>      "locator": "Sec 5.3, Table 2 and Table 3 (PDF p.6); Fig. 5 (PDF p.7); Sec 6 Conclusion (PDF p.8); App. D.21 (PDF p.34) and Table 57 (PDF p.35); Table 54 (PDF p.36)",
  1453>      "finding": "Using only the deterministic verifiers as rewards (GRPO, no music-domain SFT), MusicRLVR raised Qwen3-4B's Mixed all-satisfied rate from 0.160 to 0.797, above all zero-shot baselines including Llama-3.1-70B. Training-free, verifier reranking of the untrained Qwen3-4B reached 0.393 with 8 samples (Table 3) and 0.637 with 64 (Fig. 5, Sec 5.3); the authors conclude selection does not substitute for training. The untrained Qwen3-8B needed 32 to 64 reranked samples to match its trained policy (Fig. 5, p.7); the authors call training and selection complementary. Verifier-trained output, like its untrained 4B base, is far less varied than the corpus (distinct-bar 0.313 vs 0.758; base 0.276; Table 57); against the base, training raised pitch-class entropy (2.06 -> 2.15) and cut tunes with at most three pitches (28.9% -> 22.9%; D.21) but lowered distinctness in the matched checkpoints (0.449 -> 0.381; Table 54); the diagnostic run's pitch-class entropy fell (2.06 -> 1.89; Table 57).",
  1454>      "entailment": "contrary: the same checks can be applied to, and can train, an LLM that writes notes directly; checkability is a property of written constraints, not of procedural engines.",
  1455>      "bearing": "Cuts both ways. Checkability is not exclusive to procedural realisers: the verifiers check, rerank and train LLM-written output, and a training-free LLM-plus-checker route needs no procedural engine; for the 4B model training-free reranking stayed well below 1.0 (0.637 at 64 samples), but for the 8B model reranking caught up with training. Variety evidence is mixed: the gap to the corpus already exists in the untrained base, and before/after changes go both ways (Table 57; D.21; Table 54), so no variety cost of verifier training is established for music. It does not test a procedural realiser.",
  1456>      "limitations": "Preprint; trained model (RL fine-tuning), monophonic ABC; compliance not quality.",
  1457>      "counterevidence": "n/a (this entry is itself contrary evidence)",
  1458>      "merged_from": "gap search RP-048 round 4; redteam-RP-140-R3 (Sec 3.2 key calibration, Table 57)",
  1459>      "note": "R3's only direct link and its main contrary are the same non-peer-reviewed two-author preprint (different findings); R3's direct support and strongest counter therefore rest on one source.",
  1460       "round5_fix": "2026-12-03 per review-round5-C03.json contrary_reviews[R3]: reranking numbers (0.393 best-of-8, 0.637 best-of-64) and the authors' conclusion added; one-preprint dependence noted.",
  1461       "round6_fix": "2026-12-03 per review-round6-C03.json contrary_reviews[R3] and redteam-C03-R3.json missed_contrary: 8B reranking result, 'complementary', 4B scope and the Table 57 variety cost added."
  1462      },
```

### Candidate ledger item

**MG-260** Harmonic descriptors

- Scope: Add chord-tone weighted duration, accented nonchord resolution, harmonic rhythm variance, common-tone retention, chord progression entropy and cadence coverage where novel.
- Acceptance: Synthetic harmony comparisons and intentional dissonance settings.

## A57

### Source passage

`docs/lab/paper/exp/briefs.json` lines 4-27

```
     4   "n": 24,
     5   "briefs": [
     6    {
     7>    "brief_id": "B01",
     8>    "preset": "celtic_jig",
     9>    "tonic": "F#",
    10>    "mode": "major",
    11>    "tempo": 111,
    12>    "metre": "6/8",
    13>    "duration_s": 180,
    14>    "prose": "Jig instrumental in F# major at 111 BPM, 6/8 time, about 180 seconds long."
    15>   },
    16>   {
    17>    "brief_id": "B02",
    18>    "preset": "baroque_fugue",
    19>    "tonic": "C",
    20>    "mode": "minor",
    21>    "tempo": 67,
    22>    "metre": "4/4",
    23>    "duration_s": 180,
    24>    "prose": "Fugal texture instrumental in C minor at 67 BPM, 4/4 time, about 180 seconds long."
    25    },
    26    {
    27     "brief_id": "B03",
```

`docs/lab/paper/exp/briefs.json` lines 124-137

```
   124     "prose": "Progressive trance instrumental in G minor at 153 BPM, 4/4 time, about 90 seconds long."
   125    },
   126    {
   127>    "brief_id": "B13",
   128>    "preset": "slip_jig",
   129>    "tonic": "C#",
   130>    "mode": "major",
   131>    "tempo": 91,
   132>    "metre": "9/8",
   133>    "duration_s": 90,
   134>    "prose": "Slip jig instrumental in C# major at 91 BPM, 9/8 time, about 90 seconds long."
   135    },
   136    {
   137     "brief_id": "B14",
```

`docs/lab/paper/exp/briefs.json` lines 144-145

```
   144     "prose": "House instrumental in D minor at 135 BPM, 4/4 time, about 90 seconds long."
   145    },
```

### Candidate ledger item

**MG-250** Genre profiles

- Scope: Add at least 40 meaningful additional profiles including electronic, acoustic, jazz, classical, ambient and experimental styles.
- Acceptance: 50 total profiles with distinct documented form, groove, harmony, roles and tests; no artist cloning.

## A58

### Source passage

`docs/lab/round7/inventory-review.md` lines 17-23

```
    17  
    18  | # | Move proposed | Entry at risk | Proposed condition (acceptance check) |
    19  |---|---|---|---|
    20> | I1 | `studio theory fixtures` (row 16): the theory-fixture generator (labelled by construction) goes into src/theory | E51 (checker precision/recall), E52 (primary, key estimation) | The generator may use only the frozen theory definitions and SMF/MGL writers. It must not call the product checker, key estimator, voice-leading or cadence classifiers. Check: a link or include test showing the generator's translation unit does not depend on those headers, plus byte-identical fixture manifests old vs new. |
    21  | I2 | Row 13 `studio theory key --batch` replaces the e52 per-passage loop | E52 | Only the product side moves. The reference key finder that e52 runs in-process stays in `theory_reference/` (Python, unchanged). Check: e52 still imports the reference from `theory_reference/`, and its hash is unchanged. |
    22  | I3 | `studio validity critique-set` (row 17) into src/analysis/critique_faults.cpp | E48 (critique checker validity) | Labels by construction come from templates and stored facts only, not from the critique checker or the critique fault code it uses. Check: same dependency test as I1, and an identical manifest sha256 for the 600 statements. |
    23  
```

### Candidate ledger item

**MG-924** `studio theory fixtures generate`: the MG-725 version 1 passages from C++

- Scope: New `studio theory fixtures generate --split dev|test --out DIR` porting the validity.py theory fixture generator (plants, passages, voicing search, key progressions, MGL writer) to src/theory; the SMF bytes come from the MG-917 writer path or core writeSmf. Regeneration must be byte-identical to the committed fixtures: a different byte is a defect, not a new version (research question R3). Qt-free mg_core, registered in the studio catalog for both hosts with the mg.studio.cli/1 envelope, exit-code table, parameter schema, catalog docs and generated client wrapper; canonical JSON output (sorted keys, LF, shortest round-trip floats), no clock, host or absolute path outside an `environment` block, seeded draws only; tests use hand-built and existing dev fixtures and never read registered evaluation inputs or out/r6-holdout
- Acceptance: generated passages and group hashes equal the committed MG-725 manifest byte for byte for both splits; independence (research review I1): the generator uses only the frozen theory definitions and the SMF/MGL writers and never the product theory checker, key estimator or cadence and voice-leading code, checked by `governance.r7_generator_independence` (include and link graph of the generator sources; fails on a planted dependency); tests named here pass; `ctest --preset windows-msvc-release -R "^(core\.r7_theory_fixtures_v1|governance\.r7_generator_independence)$"` passes

## A59

### Source passage

`docs/lab/engineering/research/register/sources/S853.json` lines 1-25

```
     1> {
     2>   "id": "S853",
     3>   "category": "daw-practice",
     4>   "title": "About merge conflicts (GitHub Docs)",
     5>   "authors": "GitHub",
     6>   "year": "2026",
     7>   "venue": "docs.github.com",
     8>   "doi": "none",
     9>   "url": "https://docs.github.com/en/pull-requests/collaborating-with-pull-requests/addressing-merge-conflicts/about-merge-conflicts",
    10>   "access_date": "2026-12-01",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only page fetch on 2026-12-01 (MG-474 research)",
    13>   "claim": "Merges usually happen automatically, but when competing changes touch the same lines (or one side deletes what the other edits) the tool cannot safely decide which version to keep; the merge stays blocked until a person resolves every conflict by choosing the content that remains.",
    14>   "locator": "Merge conflicts; Resolving merge conflicts",
    15>   "method": "Official product documentation.",
    16>   "limitations": "Text files and version control, not music; describes one product's workflow.",
    17>   "provenance_license": "Paraphrased; nothing copied.",
    18>   "design_hypothesis": "Listing each collision of specialist proposals with its exact overlap and offering only compare, rebase (replay when nothing overlaps) and reject keeps the person in charge of conflicting music and never combines it silently.",
    19>   "alternatives": "Automatic merge of both proposals (rejected: AutoCreator section 5 forbids automatic merging of conflicting notes); last-writer-wins (rejected: silently drops work).",
    20>   "test": "tests/core_standalone/task_conflicts_check.cpp (exactly compare/rebase/reject, conflict recorded instead of merged); tests/gui/test_task_conflict_panel.cpp (no merge button)",
    21>   "decision": "MG-474: overlapping scopes and conflicting proposals with exact overlaps; actions are exactly compare, rebase and reject; nothing is merged automatically.",
    22>   "informs": [
    23>     "MG-474"
    24>   ]
    25> }
```

### Candidate ledger item

**MG-474** Task conflict view

- Scope: Show overlapping scopes and pending conflicting proposals
- Acceptance: Choose compare, rebase or reject; no forced merge

## A60

### Source passage

`docs/lab/engineering/rounds/round4/ux/information-architecture.md` lines 5-24

```
     5  made their moves). MG-597 (2026-12-02) built the Panels tab (section 2.3) with the owner's move semantics and
     6  Ctrl+Tab. Anything not marked as built describes the target.
     7  
     8> **Owner decisions of 2026-12-02** (they replace section 8's open questions and override this document where it differs):
     9> 1. Opening a panel from the Panels tab moves it there (one place, state kept); it goes back when opened from its page.
    10> 2. One Review page absorbs Analyze, History, Compare, Approvals and the review role views; Ctrl+5 opens Review > History.
    11> 3. Studio/Panels switching is Ctrl+Tab (tab-style) plus a visible tab bar, not Ctrl+0; F6 region jumps (MG-528) stay.
    12> The moves are made by the Round 4 features named in the catalogue (MG-586..MG-602). Wireframes below are conceptual
    13> descriptions, not screenshots, and no usability study was run (owner decision: no participant study); step counts are
    14> design targets.
    15> 
    16> Single source: [ia-catalogue.json](ia-catalogue.json), rendered as [ia-catalogue.md](ia-catalogue.md). It has one item
    17> for every dock, dock tab, page, window area, dialog, menu and menu command of both shells (215 items covering all 245
    18> ids of the inventories) with purpose, users, frequency, task, Round 4 home, Panels group, keyboard path, help text and
    19> the feature that moves it. CTest `governance.ia_catalogue` (`mg_repo_check ia-catalogue`) fails on a missing item, a
    20> missing home or purpose, a primary item homed only in the View menu, the Panels tab or the palette, a duplicate id or an
    21> unknown feature. The help text there is the source for MG-599 (panel help and empty states) and MG-605 (panel
    22  reference); MG-598 (command palette) takes its one-line descriptions from the same items.
    23  The panel reference is generated as [panel-reference.md](../panel-reference.md) (`mg_repo_check panel-reference`, CTest
    24  `docs.panel_reference`).
```

`docs/lab/engineering/rounds/round4/ux/information-architecture.md` lines 31-46

```
    31  
    32  Read from the source tree and the guides on 2026-12-01:
    33  
    34> - The quickstart's "review a proposal" step starts with **View > Composer workbench**; approvals, compare, roles and
    35>   history decisions are spread over the Compose, Analyze and History workspaces and three right-hand docks.
    36> - 26 panels live only as tabs inside docks (17 AI composer tabs, 9 Compare tabs) and 12 role views are reached
    37>   through **View > Roles**; 7 Studio 2.0 docks are reached only through **View > Panels** or the professional level.
    38> - Four built panels are reachable from no menu at all: region locks, arrangement templates, timeline comparison and the
    39>   AI work overlay; the provider hand-off dialog is not opened anywhere.
    40> - The only path that sends a brief to a model is the older Composer session tab; the Create page drafts offline.
    41> - Provider setup is a dock tab that people must find; nothing on the first screen offers AI.
    42> - The Studio 2.0 Transport menu has two "Return to start" commands (the classic one with Ctrl+Home and a second one
    43>   added by the shell without a key).
    44  
    45  ## 2. Navigation model
    46  
```

`docs/lab/engineering/rounds/round4/ux/information-architecture.md` lines 44-47

```
    44  
    45  ## 2. Navigation model
    46  
    47> ### 2.1 Two top-level tabs: Studio | Panels
```

### Candidate ledger item

**MG-597** Panels tab

- Scope: Owner request 2026-12-01: a second top-level tab beside the Studio tab where every panel is anchored, grouped by task, each with its name, purpose and when it is needed; one click or one shortcut switches between the Studio and Panels tabs, and a panel opened there stays in place
- Acceptance: Every catalogued panel has an anchored home in the Panels tab; switching keeps song, selection and transport; keyboard switch shortcut; tested

## A61

### Source passage

`docs/lab/songs2/NOTES.md` lines 69-80

```
    69  
    70  ## Compiler and gate errors hit
    71  
    72> 1. `error mgl.compile.engine_failed: engine gv_ghost_variation failed for track KEYS in section INTRO:
    73>    [groove.infeasible] the register is narrower than 24 semitones`. I had given it C3..G4 (19). Fix: F2..F4.
    74>    The same happened for RHODES in neo-soul.
    75> 2. `error mgl.compile.engine_failed: engine at_ostinato_development failed for track STABS in section GROOVE:
    76>    [accompaniment.infeasible] accompaniment textures need a register of at least 24 semitones`. Fix: C3..C5, later
    77>    F2..F4.
    78  3. Not a compiler error but a silent gate failure: `analyze` reported `"hardGatePassed": false` with no reason. The
    79     cause was `bass_pedal` REGISTER D1..D3. The gate checks every note against the **role's default instrument
    80     range** (`synth_bass` 28..67, so E1 at the lowest), whatever PROGRAM or REGISTER says. The compiler accepted
```

`docs/lab/songs2/NOTES.md` lines 83-91

```
    83     `src/theory/voice_counterpoint_instruments.cpp`: bass 28..67, lead 36..96, pad 36..96, strings 28..103,
    84     brass 34..84, piano 21..108, chords 28..103, arpeggio 48..96.
    85  
    86> The offline theme checker in build.py (bar sums, barline crossings, strong-beat chord tones against the declared
    87> harmony, including split bars like `G A`) found no problems in any revision. It is cheap, and it is the check an AI
    88> should run before compiling.
    89  
    90  ## Findings (product proposals, not implemented)
    91  
```

`docs/lab/songs2/NOTES.md` lines 98-106

```
    98     not THEME, so one instrument needs one TRACK per theme (VOX_VERSE, VOX_CHORUS). Proposal: `IN CHORUS { THEME HOOK }`.
    99  3. **Gate failures should explain themselves.** `analyze` should list the gate diagnostics (e.g. `gate.range ...
   100     synth_bass`), and `mgl validate` should warn when a REGISTER reaches outside the role's default range.
   101> 4. **Engine minimum registers are not discoverable before compiling.** The 24-semitone minimum for groove and
   102>    accompaniment engines appears only as a compile failure. Proposal: show it in `strategies` / `catalog ID`, or
   103>    have `mgl validate` check it.
   104  
   105  ## Lessons for teaching an AI (new this round)
   106  
```

### Candidate ledger item

**MG-619** MGL plan lint

- Scope: Add `mgl validate --lint` and an MCP lint tool checking role gate ranges and engine register minimums against REGISTERs, one sustained harmony part per band per section, theme length against loop length, bar sums and bar-line crossings, THEME strong beats against the plan's chords, duplicate names and the MIDI channel budget, each finding with a fix hint (research EP-24)
- Acceptance: Each lint rule has a positive and a negative fixture; every pilot P0 round-1 failure (role ranges, the 24-semitone minimum, KEYS-PAD band overlap) and the P1a cases (duplicate names, more than 15 melodic tracks without CHANNEL, melodic tracks without REGISTER as a warning) are flagged before compile; the final P0, songs2 and repaired corpus plans report nothing; lint never changes the plan

## A62

### Source passage

`docs/lab/macos.md` lines 1224-1263

```
  1224      - `governance.temp_leak`: fails only because it runs `round6_migration` inside itself. It reports no leftover temp folder.
  1225    - **Reading:** the MG-769 freeze records after `3190b5597` (ledger notes against the migration manifest, and a frozen-spec edit) need a lead correction on main. Nothing here depends on the platform.
  1226    - All three compile shards got runners, so MAC-CI-008 (`57a20fe97`) is still untested in the no-runner case. It is still for picking.
  1227> - 2026-12-09 18:56 EST (`date`), macOS: **Branch run `48419531571` (`57a20fe97`, main `07a97733e` + MAC-CI-008): 3 test failures, all caused by running on this branch, none by macOS. Main is not affected. No fix needed.**
  1228>   - The three compile shards were all given runners this time, so MAC-CI-008's no-runner case was not exercised.
  1229>   - **`governance.r6_evidence_build_record` EBR-007** (full tree): `build_input_after_freeze`.
  1230>     - It names `4e29392da` (MAC-RUN-011) and `8e54f0b38`. These commits exist only in this branch's history; main has their content as cherry-picks, and the tree diff against main has no source file.
  1231>     - The check walks history after the freeze, so on this branch it is right to fail. On main it cannot see them.
  1232>   - **`evidence.r6_fz01_freeze_tools` and `research.r7_evidence_slim`** (core): `--commit main: not a commit`.
  1233>     - A branch checkout has `origin/main` but no local `main`. Runs on main have it.
  1234>   - **Consequence:** from the freeze on, this branch cannot run green, by design. This adds to the case for retiring it after the runs of record (owner's plan).
  1235>   - **The macOS signal that counts is main's run `48420813048` on `244efc807`.** I'm watching it and post its result.
  1236> - 2026-12-09 17:22 EST (`date`), macOS: **The candidate's and the freeze build's macos-ci passed in substance. Both runs are red only because a compile shard got no runner. Fix: `57a20fe97` MAC-CI-008.**
  1237>   - **Candidate `d477a5040`, run `48364272089`:**
  1238>     - Core job: success.
  1239>     - Full tree: success, including **Package (.dmg) and bundle smoke check**, MAC-CI-007's first run on main.
  1240>     - Artifact `MidiGenesis-macos-arm64-dmg`: 85 265 839 bytes.
  1241>   - **Freeze build `3190b5597`, run `48393646856`:**
  1242>     - Core job: success.
  1243>     - Full tree: success. Build 3.6 min, tests 45 min, package step 3.4 min.
  1244>     - Artifact: 85 265 679 bytes.
  1245>   - **Why both runs conclude "failure":**
  1246>     - In both, "compile shard 1/3" was *"not acquired by Runner of type hosted even after multiple attempts"* (macOS arm64 capacity) and was cancelled after 15 min.
  1247>     - The shards only warm the compiler cache. Core and qt compile what a missing shard leaves, which is why both still passed.
  1248>   - **`57a20fe97` MAC-CI-008** (`macos-ci.yml` only): the compile job gets `continue-on-error: true`.
  1249>     - A shard that fails or gets no runner no longer turns the run red.
  1250>     - Core and qt still decide the result.
  1251>     - A shard that does run still warms the cache.
  1252>   - **Limit:** I can't make a runner refuse a job on demand, so the "not acquired" case can only be confirmed the next time it happens. Branch run `48419531571` checks that the workflow still parses and runs.
  1253>   - The 12:42 asks (temporary folders outside the checkout, git checks limited to their own repository, core-only path assumptions): **nothing new failed on macOS.** `evidence.r6_fz01_freeze_tools` passed in the core job on `d477a5040`.
  1254> - 2026-12-08 23:57 EST (`date`), macOS: **First fully green macos-ci: branch run `48220452268` on `f731ba097`** (the main `b24c1713e` tree + MAC-CI-007; on main as `a8bd4a5f7`). This answers the 22:35 clarification: the fix keeps `libqsqlite.dylib` and removes only the other drivers, before the rpath loop and re-sign.
  1255>   - **Core job:** build passed; **914/914**.
  1256>   - **Qt job:**
  1257>     - Build passed (6.5 min).
  1258>     - **Tests 1093/1093** (64 min, including the two serial tests).
  1259>     - **Package (.dmg) and bundle smoke check: success** (4 min).
  1260>     - Upload passed.
  1261>   - **Package step:**
  1262>     - **Licence texts:** GPL-3 and LGPL-2.1 found on the runner (azure-cli cask). LGPL-3 and GFDL-1.3 come from the repository copies.
  1263>     - **The dmg:** `MidiGenesis-0.1.0-macos-arm64.dmg` is 85 394 836 bytes, and `hdiutil verify` reports VALID.
```

### Candidate ledger item

**MG-553** New user workflow

- Scope: Test offline first launch through song generation and project save
- Acceptance: No credentials required; durable workspace created before composing

## A63

### Source passage

`docs/lab/eng-support/theory-definitions/fixture-cases.md` lines 7-46

```
     7  
     8  ## 1. Construction principles
     9  
    10> 1. **No source music.** Every passage is fully determined by the parameters listed in its case: texture, key,
    11>    scale-degree pattern or seeded walk, rhythm template, progression template, voicing rule, transposition and seed. A
    12>    reviewer can rebuild any passage from its label without any existing piece. Progression templates are generic
    13>    roman-numeral sequences (for example I-IV-V-I), not transcriptions.
    14> 2. **Background then plant.** The generator first builds a clean background passage, then splices one planted
    15>    instance (positive or hard negative) at a chosen bar, beat and voice pair, then re-checks the whole passage with an
    16>    exhaustive brute-force implementation of every rule of the definitions spec (R6-176 Q3). If any unplanted instance
    17>    appears, the passage is discarded and the seed advanced; the number of rejected seeds is recorded per passage.
    18> 3. **Labels from construction only** (R6-176 Q1): the label is written by the plant operation, including its
    19>    parameters, never read back from a checker.
    20> 4. **Formats** (R6-176 Q4): SMF plus plain JSON note list for every passage; MGL where expressible; the label JSON beside
    21>    each.
    22> 5. **Splits** by seed: development and test splits drawn from disjoint seed ranges of the 20261203 family; the test
    23>    split holds at least 200 positives and 200 hard negatives per rule (MG-725 acceptance).
    24> 
    25> ### Shared building blocks (proposal)
    26> 
    27> | block | values |
    28> |---|---|
    29> | textures | `two_voice` (U, L); `chorale` (S, A, T, B); `pop` (M, C1-C3 block chords, Bs) |
    30> | keys | 24: 12 tonics x {major, minor (harmonic minor for V)} |
    31> | rhythm templates | `r4q` four quarters; `r2h` two halves; `rhqq` half + two quarters; `r8e` eight eighths (melody only); `rdq` dotted quarter + eighth + half |
    32> | progression templates | `p_auth` I-IV-V-I; `p_circ` I-vi-ii-V; `p_pop` I-V-vi-IV; `p_min` i-iv-V-i; `p_plag` I-IV-I |
    33> | melody walk | seeded walk on scale degrees, steps in {-2, -1, +1, +2} degrees with weights (0.2, 0.3, 0.3, 0.2), leaps of a third or fourth with probability 0.15, start on degree 1, 3 or 5, end on degree 1 (clear classes) |
    34> | voicing rule | chord tones assigned nearest to the previous chord, root doubled in root position, upper voices within the fixture profiles, spacing at most an octave between adjacent upper voices (background only) |
    35> | fixture range profiles | `fixture.upper = [60, 81]`, `fixture.middle = [53, 74]`, `fixture.lower = [41, 64]`, `fixture.compass = [41, 79]` (conventions, the last after Huron's registral compass) |
    36> 
    37> Counts (proposal): each rule case below x 12 transpositions x 3 textures where meaningful x seeds until the quota is
    38> reached; with 4 positive and 4 negative case templates per rule this gives 48 x seeds per texture, so about 5 seeds per
    39> template and texture reach 200 per class in the test split.
    40> 
    41> ## 2. Per-rule cases
    42> 
    43> Plant positions: bar 2 or 3 of a 4-bar background, beat 1 or 3, so that the planted transition never touches the first
    44> or last onset of the passage.
    45  
    46  ### `vl.parallel_fifths`
```

### Candidate ledger item

**MG-725** Frozen theory definitions spec and constructed labelled fixtures

- Scope: First, a written definitions spec (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md) stating every rule (parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive)) and the key-finding procedure from cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and Albrecht and Shanahan 2013 for key profiles), with hand-worked examples for each rule and the shared located-finding JSON schema; it is frozen with its sha256 in the manifest before any fixture, reference checker or product checker is written, and later features may not change it (governance hash check). Then a seeded generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of melody, chords and bass) with planted, labelled instances of every rule and of keys: positives at known bar, beat and voices; hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth by contrary motion, static doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one onset only, spacing exactly an octave); key passages in all 24 keys in six classes (clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8 bars, plus contradiction cases whose chord map is in a different key than the notes; labels come from construction only, written to JSON beside each SMF, MGL and plain JSON note-list file; development and test splits fixed by seed; sha256 manifest
- Acceptance: The definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest hashes match; no passage is derived from an existing piece; `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"` passes

## A64

### Source passage

`docs/lab/engineering/rounds/round6/metric-cards/harmony.accented_nct_resolution.md` lines 8-19

```
     8  |---|---|
     9  | family | harmony.ext |
    10  | kind | conformance |
    11> | formula | melody-line notes starting on a beat that are not chord tones of the chord sounding at their onset and have a following note; resolved when the next note moves by 1-2 semitones to a chord tone of the chord at its own onset; raw = resolved / such notes (chord tone = pitch class in the chord, or interval above the root listed in metadata analysis.tensions) |
    12> | units | share of accented non-chord tones |
    13> | scope | melody line x chord map |
    14> | direction | more accented non-chord tones resolve by step |
    15> | unknown when | no chord map, or no accented non-chord tone followed by another note |
    16> | source | tonal-harmony cadence and chord-tone conventions (register map for MG-260: S008, S012, S015, S016); MusPy S030 and jSymbolic S031 vocabulary; original implementation |
    17  
    18  ## Validity record
    19  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.accented_nct_resolution.md` lines 19-29

```
    19  
    20  | field | value |
    21  |---|---|
    22> | construct | estimates: more accented non-chord tones resolve by step |
    23> | evidence status | unchecked |
    24> | reference | no validity check recorded; registry source: tonal-harmony cadence and chord-tone conventions (register map for MG-260: S008, S012, S015, S016); MusPy S030 and jSymbolic S031 vocabulary; original implementation |
    25> | known failure modes | none recorded (no validity check) |
    26> | interpretation | diagnostic, not quality |
    27  
    28  ## Relations (declared before testing; verdict from a cited result)
    29  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.accented_nct_resolution.md` lines 29-43

```
    29  
    30  | relation | declared | map | tolerance | reason | verdict | citation |
    31  |---|---|---|---|---|---|---|
    32> | transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
    33> | tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
    34> | time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
    35> | time_shift:ticks | undeclared | - | 0.0 | doubt: reads positions on the beat or sixteenth grid; a sub-beat shift moves notes on and off the grid | untested | - |
    36> | track_reorder | invariant | - | 1e-09 | melody line from track roles and mean pitch, top note per onset; track order enters only as a tie-break between tracks of equal mean pitch | untested | - |
    37> | channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
    38> | enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
    39> | section_reorder | undeclared | - | 0.0 | doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering | untested | - |
    40> | velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |
    41  
    42  ## Results
    43  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.accented_nct_resolution.md` lines 43-44

```
    43  
    44  | field | result | citation |
```

### Candidate ledger item

**MG-753** Located harmony and cadence checkers

- Scope: Split from the former R6-177: cadence type at phrase ends (authentic perfect and imperfect, half, plagal, deceptive) as located findings in the shared schema, in two modes reported separately: realised notes (bass and soprano at the phrase end, key from the R6-177 notes_only mode) and declared chord map; reuses theory::classifyCadence. theory::classifyCadence takes roman-numeral strings (penultimate, final), so this feature also owns the notes-to-chord labeller for the realised mode: it reads the sounding notes of the penultimate and final chord spans of each phrase end, picks the best-fitting triad or seventh chord by pitch-class template match (ties broken by the bass note), and names it as a roman numeral relative to the R6-177 notes_only key; ambiguous spans are reported as `unlabelled` and never guessed. R6-014 (seam metrics) and E17 use this realised mode
- Acceptance: Development-split cadence fixtures are classified at their planted phrase ends in both modes; the realised-notes mode ignores the chord map (changing only the chord map leaves its findings unchanged); the notes-to-chord labeller returns the planted roman numeral on every unambiguous development-split span and `unlabelled` on the planted ambiguous spans; `ctest --preset windows-msvc-release -R "^(core\.r6_theory_cadence_checker|core\.r6_theory_cadence_modes|core\.r6_theory_chord_labeller)"` passes

## A65

### Source passage

`docs/lab/research-review-audit/rulings-2026-12-10.md` lines 1-20

```
     1> # Research rulings, 2026-12-10 (PM's consolidated list, ~08:30 EST)
     2> 
     3> Code citations are at the frozen commit 3190b5597 unless stated. Process fields only.
     4> 
     5> ## 1. MIDI lane: plan output limit 8192 -> 16000 (mw4 bound)
     6> 
     7> - **What the code does.**
     8>   - `--plan-max-tokens` sizes only the plan request (tests/tools/real_validation.cpp:2972). Its default is `--max-tokens` (:2822, 8192).
     9>   - `--max-tokens` is also written to `ps.limits.maxOutputTokens` (:1287). The budget layer compares that limit with the run's *cumulative* output tokens plus the request's maximum. A request that could cross it is refused before sending (src/ai/budget.cpp:174, :407-408).
    10>   - So `--plan-max-tokens 16000` with `--max-tokens 8192` would most likely be refused unsent on every song. The chain carries `ps.limits`, so the plan request passes the same gate.
    11> - **Ruling: GO only with both flags at 16000** (`--max-tokens 16000 --plan-max-tokens 16000`). Wrapper v5 (mw4 successor) accepts exactly 8192/8192 or 16000/16000 for that pair and nothing else.
    12> - **Conditions.**
    13>   - The dry-run W at 16000 (plan worst for 2 requests at 16000 + role worst for 32 calls at 16000) is logged per song. The per-song bound stays min(S+47.00, share cap)+1e-6. If W > 47.00 the change is not run.
    14>   - First song at 16000: the lead checks `plan.status`. If it is refused for an output-token limit, stop the 16000 setting and go back to 8192. That song is logged, not rerun.
    15>   - Raising `--max-tokens` also raises the provider's cumulative output limit for the whole song from 8192 to 16000. That can let role requests through that 8192 refused after a long plan, so the change is a song configuration, not only a plan setting.
    16>   - Songs at 16000 are labelled with the setting, reported apart from the M1-M3 songs at 8192 and never pooled with them. They are not evidence (item 37).
    17>   - T1 (bench) and T2 are unaffected. T2 keeps the frozen plan defaults in all four cells, so plan failures stay balanced across cells.
    18  
    19  ## 2. R-6 T3/T4 and the sentinel
    20  
```

`docs/lab/research-review-audit/rulings-2026-12-10.md` lines 645-652

```
   645  - **§34 O-c result (lead, 12-10):** none. M3-run.log (95 lines) and all 40 M3 result.json files hold no credit,
   646    usage-limit or billing refusal. The only failure codes are provider.max_tokens (5) and response.truncated (29). The 11
   647    rc 3 stops are plan refusals or max-token stops after tokens were produced. No F cell becomes operational missingness.
   648>   T2-4 field map pending from the lead; no T2 row is read until it arrives. The plan-token fix is Round 8 MG-1128
   649>   (citing 7c01540bd).
   650  - **§34 O-g form guard (agents-1210b/b12, from brief texts only; source m-batch-briefs-v1.txt sha256 76e4d18c…6994):**
   651    no code implements a form guard; it exists only in protocol O's wording and only reports. Rulings, before any O song
   652    is read: (1) the five ambiguous rows keep their ranges (pop-1 8-9, latin-1 5-6, jazz-1 3-4, chiptune-1 4 or more,
```

`docs/lab/research-review-audit/rulings-2026-12-10.md` lines 671-679

```
   671  - **Completed song:** `final.committed` is true.
   672  - **USD:** `wire_log_totals.charged_usd` (G5), with booked-not-billed beside it.
   673  - **Plan validity:** `plan.status` and `plan.real_path`.
   674> - **Not recorded, so not reported:** turns used per role loop, a successful loop's outcome, role on each send, and a
   675>   budget.tokens counter. T2 makes no claim that needs them. Engineering is asked to record them from Round 8
   676>   (MG-1128 or a later observability id), together with `--plan-max-tokens` in result.json.
   677  
   678  ## 36. G1 settled: Newcombe method 10 uses the continuity-corrected phi (agents-1210b/b11)
   679  
```

`docs/lab/research-review-audit/rulings-2026-12-10.md` lines 856-858

```
   856  
   857  ## 43. Protocol O: eight run-file questions ruled before GO (agents-1210b/b30; no O outcome exists)
   858  
```

### Candidate ledger item

**MG-1128** Plan stage output limit, bounded continuation and single stop code

- Scope: the aisong plan call gets its own output-token limit, separate from the role limits; one bounded continuation turn when the plan stops at the limit, with its worst-case cost reserved before the send and no resend of an uncertain request; one failure code per stop reason (today one max-token stop is logged as both provider.max_tokens and response.truncated); tests: mock A1-A4, live L1-L2 under a cap. Source: research b6 (research/paper 7c01540bd): 32 of 136 M-batch stops were single plan calls at exactly 8192 output tokens with no repair; steering 13.R2 G3. Observability (research request, rulings section 35, research/paper 336942f6a): from Round 8 aisong's result.json records the turns used and the outcome of every role loop (success included), the role on each `wire.results[]` send, a budget.tokens refusal counter, the granted max_tokens of every call, and `--plan-max-tokens`. Size M+; the observability part may be split into its own id at the specify step if the feature grows past about 3 h (cycle-time rule 7). Group G18 (Wave 4). Start: after the experiments end; never on the frozen build. Files: the aisong plan stage, its provider stop mapping and result writer, their tests. Shared files: none
- Acceptance: mock A1-A4: the plan limit is applied apart from the role limits; a plan stopped at the limit gets exactly one continuation turn whose worst-case cost is reserved before the send, a reserve shortfall refuses it before any send, and an uncertain continuation is never resent; each stop reason gives exactly one failure code; result.json carries the per-role-loop turns and outcome, the role of each wire.results[] send, the budget.tokens refusal count, each call's granted max_tokens and --plan-max-tokens; live L1-L2 run only under an owner-approved cap; the feature's spec names the tests for each

## A66

### Source passage

`docs/lab/engineering/research/register/sources/S730.json` lines 1-25

```
     1> {
     2>   "id": "S730",
     3>   "category": "api-spec",
     4>   "title": "git-switch documentation (DESCRIPTION, OPTIONS --merge and --discard-changes)",
     5>   "authors": "Git project",
     6>   "year": "living document (current at access)",
     7>   "venue": "git-scm.com reference manual",
     8>   "doi": "none",
     9>   "url": "https://git-scm.com/docs/git-switch",
    10>   "access_date": "2026-12-01",
    11>   "verification_level": "official page",
    12>   "verified_via": "One read-only page fetch on 2026-12-01 (MG-382 research)",
    13>   "claim": "Switching updates the working tree and index to the target branch so that new commits go to that branch's tip; the switch is aborted when it would lose local changes; explicit options either carry local changes over with a merge (conflicts kept for resolution) or discard them.",
    14>   "locator": "DESCRIPTION; OPTIONS (--merge, --conflict, --discard-changes)",
    15>   "method": "Reference documentation of a version-control tool.",
    16>   "limitations": "Describes file-based source control, not musical versions; the carry-over option is a merge, which this feature deliberately does not offer.",
    17>   "provenance_license": "Git documentation paraphrased; nothing copied or committed.",
    18>   "design_hypothesis": "Saving the person's pending edit to its own branch before switching (or refusing the switch when that fails) prevents work from silently landing on the target branch.",
    19>   "alternatives": "Carrying unsaved edits to the target (a merge, MG-384 territory); discarding them (rejected: data loss).",
    20>   "test": "tests/core_standalone/workspace_branch_switch_check.cpp; tests/gui/test_studio_branch_switch.cpp",
    21>   "decision": "MG-382: a switch writes no history record; the pending edit is stored on the leaving branch first and a failed save refuses the switch; pending work of another branch is refused by one origin guard.",
    22>   "informs": [
    23>     "MG-382"
    24>   ]
    25> }
```

### Candidate ledger item

**MG-382** Branch switch

- Scope: Switch active version and preserve workspace selection where possible
- Acceptance: Pending work remains attached to its branch; no accidental application across branches

## A67

### Source passage

`docs/lab/paper/archive/reread-audit/reread-C14.json` lines 893-899

```
   893   },
   894   "engineering_opportunities": [
   895    {
   896>    "title": "Explicit failure policy for unknown objective values in candidate ranking",
   897     "sources": [
   898      {
   899       "work_key": "arxiv:1403.5607",
```

### Candidate ledger item

**MG-647** Objective-conflict diagnostic, Chebyshev ranking and unknown policy

- Scope: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported
- Acceptance: Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed; `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"` passes

## A68

### Source passage

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 81-87

```
    81  | HCPAC | The seam cadence rate counts a half cadence the same as a perfect authentic one; any section ending on V counts (REV12C:391-392, :411-412). |
    82  | TOOLS | "Tools" arm means tools were offered, not used; `tool_calls` is recorded but no registered metric reports it (REV10:136-137; FB:474-482). |
    83  | SEED7 | After X38 the claude-tools arm exists at seed 7 only (25 prompts); seed 2026 was not regenerated (DEV:205-206; FB:484-492; X8D:196). |
    84> | MODE | A declared D minor plan is realised with a raised third in the plan-to-MGL step (`viaMgl`) for A1 and A2 at P001, seed 2026 (FB:379-388; V2:36). |
    85  | CONF | Metric confidence is a sample-size ramp, not a reliability estimate (REV12:32-33, :453-454). |
    86  
    87  Register classes already defined in REV-11 (REV11:34-42) and REV-10:
```

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 139-145

```
   139  | E51 (MG-808) | 1. [EVAL] Product-reference agreement is not accuracy; the reference is separate code by procedure only (REV10:94).<br>2. [K-TRC] D18: two planted agreement cases and the test naming two known label defects are missing (DEV:209).<br>3. [K-SHR] A rule under 200/200 is undetermined; the development split is excluded (FS:477; REV11:85).<br>4. [SCOPE] Ten rules, one added; timing rules return `input_out_of_scope` on off-grid input (V2:18, V2:29).<br>5. [K-EXP] Exposed locations reported apart (FS:476). | 1. No: reading rule.<br>2. Unknown: the two known label defects can move precision or recall of their rules near the 0.90 bound.<br>3. No: status rule.<br>4. No: fixed before the run.<br>5. No. | "E51 reports agreement between product and reference checkers, which is not accuracy. Two known label defects and two planted agreement cases are not yet covered by tests (deviation 26, D18); the affected rules are named." |
   140  | E52 (MG-809) | 1. [KEY] An empty or flat input returns the legacy C major with `defined = false` (REV12C:99-101, :117-118; FB:576-580).<br>2. [KEY3] Unweighted diatonic material resolves to major; third-poor minor reads major (REV12C:107, :115-121; FB:390-399).<br>3. [K-NR] The tritone contradiction case and the Albrecht-Shanahan arm are not run (V2:13-14, V2:33; FB:411-419).<br>4. [EVAL] The reference key finder is separate code by procedure only (REV10:95; MAT:51).<br>5. [K-EXP] Exposure as recorded (REV11:86). | 1. Unknown: clear passages are built to be tonal, but any undefined read on a C major passage scores correct with no evidence.<br>2. No: this is estimator error the primary is meant to measure; report accuracy by mode.<br>3. No: scope.<br>4. No: reading only.<br>5. No. | "E52 measures the notes-only estimator as shipped. When the input gives no key evidence it returns C major with `defined = false` (FB-068); such reads are counted and listed. Accuracy is reported by mode, since the estimator leans to the major reading on third-poor material (FB-029). The tritone case and the Albrecht-Shanahan arm were not run." |
   141  | E56 (MG-811) | 1. [TOOLS] The tools arm label means tools were offered; whether a tool was called is not a registered measure (REV10:136; FB:474-482).<br>2. [KEY] The adherence pass uses the key verdict (REV12C:56; FB:576-580).<br>3. [R7F] Adherence reads the first tempo and first metre only (REV12C:446).<br>4. [SEED7] claude-tools covers seed 7 only, so its prompt mean is over a different seed set (DEV:205-206; X8D:196; REV11:87).<br>5. [K-COR] Regenerated corpus, a new sample, not pooled with X8 (DEV:188-194; X8D:182-197).<br>6. [K-EXP] Pooled statuses and integrity known before the analysis (MAT:52).<br>7. [K-TRC] D20: the corpus comparison waited on regeneration (DEV:209).<br>8. [K-SHR] Uneven Qwen seeds (2026, 7, 99) (MAT:52).<br>9. [K-INF] Reanalysis, descriptive (REV11:87). | 1. No: the sign is computed by offer (ITT); the caveat changes what the sign means.<br>2. Unknown: shared by both arms; a plan realised as thin or chromatic material on a C major prompt passes.<br>3. Unknown: same reason, for later tempo or metre.<br>4. Unknown: arms are averaged over different seeds.<br>5. Unknown: a new sample may differ from the record.<br>6. No.<br>7. No.<br>8. No: shrinks n.<br>9
   142> | E57 (MG-812) | 1. [KEY] Realised-key satisfaction uses the key verdict (REV12C:56; FB:576-580).<br>2. [KEY3] On third-poor material the estimate picks the major mode, which overcounts mode misses (FB:390-399).<br>3. [MODE] A1 and A2 realise P001's D minor plan with a raised third in the plan-to-MGL step (FB:379-388; V2:36).<br>4. [SEED7] claude-tools has no seed-2026 cells; arm denominators differ (FB:484-492; X8D:196).<br>5. [TOOLS] Same tool-use gap as E56 (REV10:137).<br>6. [K-NR] Genre not estimable for LLM arms; tempo and metre by construction (REV10:137).<br>7. [K-COR] Regenerated corpus (DEV:188-194).<br>8. [K-TRC] D21: research declined a pre-freeze comparison on realised files (DEV:209).<br>9. [SCOPE] A0-A3 run under the `round1` grammar, P-text and P-hint under `current` (V2:36).<br>10. [K-INF] Reanalysis (REV11:88). | 1. Unknown: shared by both primary arms.<br>2. Unknown: moves the discordant counts if mode misses differ by arm.<br>3. No: A arms are secondaries; the primary pair is unchanged (V2:36).<br>4. No: claude-tools is not in the primary pair.<br>5. No: not in the primary pair.<br>6. No: scope.<br>7. Unknown: new sample.<br>8. No.<br>9. No: recorded per arm.<br
   143  | E58 (MG-813) | 1. [K-COR] n is the accepted plans of the regenerated corpus, not the 183 of X8 (MAT:54; X8D:198).<br>2. [SCOPE] The recorded MIDI hashes come from later builds, so the build distance differs from X8's d1a4b24a-to-f30c9b8d pair (X8D:175-176, :193-195).<br>3. [SEED7] The tools arm covers seed 7 only (DEV:206).<br>4. [K-EXP] Statuses known before the analysis (MAT:52, :54).<br>5. [K-TRC] D22 (DEV:209).<br>6. [SCOPE] Model-sample variance is not estimable apart from seed (REV10:138).<br>7. [K-INF] Reanalysis (REV11:89). | 1. No: n rule.<br>2. Unknown: a shorter build distance can lower the mismatch count; not comparable with X8.<br>3. No: shrinks n.<br>4. No.<br>5. No.<br>6. No: scope.<br>7. No. | "E58 recompiles the accepted plans of the regenerated corpus, not X8's 183. Those plans were made on builds later than X8's, so the build distance differs and the count is not comparable with X8." |
   144  | E59 (MG-815) | 1. [CW-SMF] Every arm is scored after SMF import; C_W renormalises over the metrics that stay known, so songs (with markers) and controls (without) can be scored on different weight sets (REV12C:35-37, :188-189, :195-197; REV12:77-78).<br>2. [CW-LOOP] Struck chords and arpeggio loops score high on the surviving metrics (0.80 and 0.75 on fixtures) (REV12C:201-208).<br>3. [DEF] energy_arc_fit reads a known 0.5 after import when sections exist; one track gives role_separation 1.0 (REV12C:192, :336-337, :350-352, :363-364; FB:345-354).<br>4. [SYNC0] Imported SMF uses the default progressive_trance profile, whose syncopation target has zero weight (REV12C:35-37, :193-194).<br>5. [MAP] Chord-map metrics go unknown after import; scale_alignment reads the declared key, C major when no key signature is written (REV12C:82-84, :297-300).<br>6. [GAME] The headline list includes leap_recovery, gap_fill and accent_alignment (V2:39; REV12C:39-40).<br>7. [CF] Here "composite" is C_W, not E09 and E11's C_F (FB:581-583).<br>8. [NOPORT] None of the 11 C_W metrics has an independent port (REV12C:42-45).<br>9. [K-NR] Metrics unknown after import are not estimable (REV10:127; FS:547).<b
   145  | E60 (MG-816) | 1. [K-INF] by_construction; 1.0 is a design property, not a measured false-refusal rate (FS:558; REV10:103).<br>2. [SCOPE] Background: cases are sequential within 8 workspaces, so case-level intervals treat dependent cases as independent (DEV:95-99). | 1. No.<br>2. No: interval width only; report the workspace-level bound. | "E60's refusal rate of 1.0 is a design property, not a measured rate. Cases run in sequence inside 8 workspaces; the workspace-level bound is given beside the case-level one." |
```

### Candidate ledger item

**MG-1108** FB-028 Plan-to-MGL realisation keeps the declared mode

- Scope: the plan-to-MGL realisation (`viaMgl`, src/evolution/comparative_benchmark.cpp:108, through ai::planToJson, mgl::migrateJson and mgl::compile) keeps the declared mode; the raised degree appears only where the plan asks for it (E57, P001, seed 2026: arms A1 and A2 declare D minor but sound F# above F; traced by MG-889) (owner "Add both (Recommended)", relayed by the PM). No Round 8 row owns this code path (no entry names comparative_benchmark.cpp, the plan JSON or the MGL compile path), so the Dependency is none; if the fix lands in src/mgl/directives.cpp it follows MG-1071 there. Handle FB-028; group G16 (Wave 3). Start: X06 (after the paid window and X06). Files: the realisation path the spec locates (src/evolution/comparative_benchmark.cpp, the src/ai plan JSON, the src/mgl compile path), tests/cli (cli.r6_lab_arm_minor_mode). Shared files: none. Draft predecessors: none; MG-889 trace. Effort about 3 h
- Acceptance: `docs/lab/paper/findings-backlog.md` (research/paper at c26ed7ecb) FB-028: `cli.r6_lab_arm_minor_mode`, arms A1 and A2 for P001 seed 2026 have F# below 1% of duration, and the stored and notes-only keys read D minor; the feature's spec names the tests for each

## A69

### Source passage

`docs/lab/engineering/research/source-register.md` lines 4318-4354

```
  4318  **S692** W3C Web Accessibility Initiative (AG Working Group) (2024). *Understanding Success Criterion 1.4.3: Contrast (Minimum) (WCAG 2.2)*. W3C WAI, Understanding WCAG 2.2. No DOI; <https://www.w3.org/WAI/WCAG22/Understanding/contrast-minimum.html>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-533 research); Success Criterion, Intent and the inactive-components and rounding notes read.).
  4319  
  4320  - Claim (Success Criterion text; Intent (ratios as thresholds, not rounded); Inactive User Interface Components; Logos): Text needs a contrast ratio of at least 4.5:1 (large text 3:1); incidental text such as text in inactive components is exempt; the ratios are thresholds and computed values must not be rounded up (4.499:1 does not meet 4.5:1).
  4321> - Limitations / opposing findings: Web guidance applied to a desktop application as design targets; the audit covers palette roles, not every pixel a style draws; native system dialogs and Windows contrast themes are outside the measurement.
  4322> - Provenance / licence: W3C document paraphrased; nothing copied.
  4323> - Design hypothesis: Auditing the colours the studio window actually holds catches roles the token checker cannot see (roles the studio left at toolkit defaults).
  4324> - Alternatives: Token-file check only (rejected: the studio did not apply the tokens to every role); a one-off manual measurement (rejected: drifts).
  4325> - Test: tests/gui/test_contrast_audit.cpp (live audit per theme, document drift, planted failure, no conformance claim)
  4326> - Decision: MG-533: the studio's live palette is audited per theme with unrounded WCAG ratios: 4.5:1 for every text role, 3:1 for focus, selection and borders (S389), disabled text listed as exempt; the audit document records exceptions and states design targets only.
  4327> - Informs: MG-533
  4328> 
  4329> ### Round 3 DPI scaling sources (MG-534)
  4330> 
  4331> **S693** Microsoft (2026). *High DPI Desktop Application Development on Windows*. Microsoft Learn, Win32 apps documentation (updated 2026-09-10). No DOI; <https://learn.microsoft.com/en-us/windows/win32/hidpi/high-dpi-desktop-application-development-on-windows>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-534 research); DPI Awareness Mode, Updating Existing Applications and Testing Your Changes read.).
  4332> 
  4333> - Claim (Display Scale Factor & DPI; DPI Awareness Mode (unaware, system, per-monitor v2); Updating Existing Applications (hard-coded sizes); Testing Your Changes): Applications that are not per-monitor DPI aware are bitmap-stretched and look blurry or wrongly sized; per-monitor (v2) applications must lay out again for the new DPI, avoid hard-coded sizes that assume 96 DPI, and should be tested at several scale factors, by moving between displays and by changing the scale while running.
  4334> - Limitations / opposing findings: Win32-level guidance; Qt handles DPI awareness and WM_DPICHANGED itself. The automated runs use the toolkit scale factor on the offscreen platform, not real monitors, multi-display moves or live scale changes (owner-pending).
  4335> - Provenance / licence: Microsoft documentation paraphrased; nothing copied.
  4336> - Design hypothesis: If layouts use minimum size hints instead of fixed pixel sizes, no control is clipped at any scale, and hit tests in logical coordinates stay on the drawn item.
  4337> - Alternatives: Testing only at 100% (rejected: hides fixed sizes); screenshot comparison (rejected: font hinting differs by host).
  4338> - Test: tests/gui/test_dpi_scaling.cpp (test_dpi_scaling, _125, _150, _200)
  4339> - Decision: MG-534: the studio is checked at 100, 125, 150 and 200% (one CTest run each, asserting the device pixel ratio) for controls below their minimum size and for click and paint positions on the editors; real monitors and live scale changes stay owner-pending.
  4340> - Informs: MG-534
  4341> 
  4342> **S694** Microsoft (2022). *Text scaling (Windows apps)*. Microsoft Learn, Windows apps design guidance (page dated 2022-05-03, updated 2026-06-25). No DOI; <https://learn.microsoft.com/en-us/windows/apps/develop/input/text-scaling>. Accessed 2026-12-01; verification: official page (One read-only page fetch on 2026-12-01 (MG-534 research); Overview, Support and UX guidance read.).
  4343> 
  4344> - Claim (Overview (100% to 225%); Support (custom controls and hard-coded heights need work); UX guidance (use auto-sizing, text wrapping, clip at the end with a tooltip)): Windows lets users enlarge text only, from 100% to 225%; controls and containers must resize and reflow; apps should avoid absolute control sizes and, where text is trimmed, offer the full text another way.
  4345> - Limitations / opposing findings: Written for WinUI; Qt Widgets does not follow the Windows text-scale setting by itself, so the automated runs apply a 1.5x application font as the equivalent layout load; the real setting is owner-pending.
  4346> - Provenance / licence: Microsoft documentation paraphrased; nothing copied.
  4347> - Design hypothesis: A larger application font exposes the same fixed-size controls the Windows text-scale setting would.
  4348> - Alternatives: Reading the Windows text-scale setting (rejected: not available on the offscreen platform; MG-535 adds in-app text size).
  4349> - Test: tests/gui/test_dpi_scaling.cpp (noClippedControls, font x1.5)
  4350> - Decision: MG-534: every scale run also checks the default layout with a 1.5x application font; elided labels and tabs are not counted as clipped (they keep the full text in their spoken name or tooltip).
  4351> - Informs: MG-534
  4352  ### Round 3 Studio 2.0 shell header, inspector, docks, notifications and palette sources (MG-397..MG-401)
  4353  
  4354  **S720** Aurora Harley, Nielsen Norman Group (2018). *Visibility of System Status (Usability Heuristic #1)*. Nielsen Norman Group articles. No DOI; <https://www.nngroup.com/articles/visibility-system-status/>. Accessed 2026-12-01; verification: full text (One read-only page fetch on 2026-12-01 (MG-397 research)).
```

`docs/lab/engineering/research/source-register.md` lines 4351-4353

```
  4351  - Informs: MG-534
  4352  ### Round 3 Studio 2.0 shell header, inspector, docks, notifications and palette sources (MG-397..MG-401)
  4353  
```

### Candidate ledger item

**MG-389** History storage budget

- Scope: Measure growth, compress/deduplicate immutable payloads safely
- Acceptance: No implicit deletion of history; user-visible storage warnings and explicit cleanup

## A70

### Source passage

`docs/lab/cycles/c05_arpeggio_register/review.json` lines 2-18

```
     2   "cycle": "c05_arpeggio_register",
     3   "decisions": [
     4    {
     5>    "candidate": "c05_arpeggio_register-000",
     6>    "decision": "promote",
     7>    "note": "Rank 1, inside both explicit bands with default parameters."
     8>   },
     9>   {
    10>    "candidate": "c05_arpeggio_register-059",
    11>    "decision": "reject",
    12>    "note": "Inside both bands; one arpeggio preset is enough for this cycle."
    13>   }
    14>  ],
    15>  "reviewer": "implementing agent (autonomous run, not owner approval)",
    16   "schema": "midigenesis.lab.review",
    17   "version": 1
    18  }
```

### Candidate ledger item

**MG-621** Chord-aware melody engines

- Scope: Add an optional strong-beat snap to the nearest chord tone for the motif and phrase engines, fix search_cadence_target in 3/4 with phrase_bars 3, add a DENSITY mode that lengthens kept notes, refuse fractional integer parameters, warn when DENSITY empties strong beats and address the contour engines' low stepwise motion seen in pilot P1a (research EP-22)
- Acceptance: With snap, the five chord-blind lead engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7, while default output is unchanged; phrase_bars 3 in 3/4 compiles; each fix has a regression test; fractional integer parameters are refused with a message

## A71

### Source passage

`docs/lab/paper/exp/x8-results.json` lines 2235-2274

```
  2235     }
  2236    }
  2237   },
  2238>  "m6_constructs": {
  2239>   "constructs": {
  2240>    "DENSITY": {
  2241>     "claude-direct-mgl": {
  2242>      "plans": 54,
  2243>      "plans_using": 54,
  2244>      "share": 1.0
  2245>     },
  2246>     "claude-tools": {
  2247>      "plans": 55,
  2248>      "plans_using": 50,
  2249>      "share": 0.9091
  2250>     },
  2251>     "local-llm": {
  2252>      "plans": 46,
  2253>      "plans_using": 37,
  2254>      "share": 0.8043
  2255>     },
  2256>     "local-llm-tools": {
  2257>      "plans": 28,
  2258>      "plans_using": 22,
  2259>      "share": 0.7857
  2260>     }
  2261>    },
  2262>    "ENERGY_ramp (TO)": {
  2263>     "claude-direct-mgl": {
  2264>      "plans": 54,
  2265>      "plans_using": 20,
  2266>      "share": 0.3704
  2267>     },
  2268>     "claude-tools": {
  2269>      "plans": 55,
  2270>      "plans_using": 9,
  2271>      "share": 0.1636
  2272>     },
  2273>     "local-llm": {
  2274>      "plans": 46,
```

### Candidate ledger item

**MG-813** E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance

- Scope: Run E58 (weight reanalysis) on all accepted recorded plans on the evidence build: recompile each and compare with the recorded midi_sha256, classifying every mismatch by the cause list frozen in E58 before the run (R6-013 CADENCE realisation, R6-015 energy and density fix, export version-1 re-encoding as found by X8, any other engine-version change recorded by R6-003); count the MGL constructs each arm uses against the productions of the R6-166 grammar export; tabulate the repair funnel per arm (requests, repair turns, final status) from the cells; and re-realise each plan with five extra engine seeds to split metric and adherence variance into prompt and engine-seed parts
- Acceptance: Registered descriptive analysis ran; counts and the mismatch-by-cause table recorded with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e58)"` passes; done when the registered analysis of E58 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## A72

### Source passage

`docs/lab/research-review-audit/agents-1210b/q9-q11/q10-cases.md` lines 15-33

```
    15  
    16  | Id | Arm | Construction | Origin | Q10 | Cause | Flags |
    17  |---|---|---|---|---|---|---|
    18> | Q10-B01 | both | Control: every window answered, accepted, merged; sidecar complete | `model_direct` | 1 | none | - |
    19> | Q10-B02 | both | One window written offline by a provider-window subset (labelled offline/native) | `native_autonomous` | 0 | model | route configuration defect |
    20> | Q10-B03 | both | A note from a draft rejected at ingest leaks into the merge | `unattributed` (rejected draft) | 0 | model | product defect |
    21> | Q10-B04 | both | One accepted note transposed +1 at export | `unattributed` (undeclared change) | 0 | model | product defect (exporter) |
    22> | Q10-B05 | GEN | A tool output the model did not include is inserted by the pipeline | `native_autonomous` (unselected suggestion) | 0 | model | product defect |
    23> | Q10-B06 | GEN | A tool output delivered before the accepted answer is re-emitted in it | `model_selected_tool` | 1 | none | - |
    24> | Q10-B07 | GEN | A tool output delivered before the accepted answer is named by id and expanded | `model_selected_tool` | 1 | none | - |
    25> | Q10-B08 | both | An MGL repeat in the accepted answer expanded to 4 bars | `deterministic_expansion` | 1 | none | - |
    26> | Q10-B09 | both | A merge duplicates one note (SMF count exceeds the rebuild by 1) | `unattributed` (multiplicity exhausted) | 0 | model | product defect |
    27> | Q10-B10 | both | A truncated role answer followed by offline material with no announcement (b81 path B) | `silent_fallback` | 0 | model | product defect (silent fallback) |
    28> | Q10-B11 | both | A critique round keeps a revision (critique 1) | `native_autonomous` | 0 | model | route configuration defect |
    29> | Q10-B12 | both | The skeleton keeps one note | `native_autonomous` | 0 | model | product defect |
    30> | Q10-B13 | both | The answer log lacks one accepted answer; wire proof present for that window | `unattributed` (missing record) | 0 | instrument | - |
    31  
    32  ## R7 / b98 §2.4 (7 fixtures, one row per variant)
    33  
```

`docs/lab/research-review-audit/agents-1210b/q9-q11/q10-cases.md` lines 33-53

```
    33  
    34  | Id | Arm | Construction | Origin | Q10 | Cause | Flags |
    35  |---|---|---|---|---|---|---|
    36> | Q10-R7-1a | both | Two identical notes from two distinct accepted source events; both exported; sidecar maps two ids | `model_direct` x2 | 1 | none | - |
    37> | Q10-R7-1b | both | As 1a; export drops one of the two | - (SMF has 1, rebuild 2) | 0 | model | product defect (exporter) |
    38> | Q10-R7-1c | both | As 1a; export duplicates one (3 in SMF) | `unattributed` (multiplicity exhausted) | 0 | model | product defect (exporter) |
    39> | Q10-R7-2a | GEN | The same note in an unselected native result and in the accepted answer; sidecar cites the answer | `model_direct` (causal source = answer) | 1 | none | - |
    40> | Q10-R7-2b | GEN | As 2a; sidecar cites the native result | `model_direct` | 0 | instrument | - |
    41> | Q10-R7-3a | GEN | The accepted answer names a tool result from another song (b108 planted (b)) | `unattributed` | 0 | model | - |
    42> | Q10-R7-3b | GEN | The accepted answer names a tool result from the other arm's run | `unattributed` | 0 | model | - |
    43> | Q10-R7-3c | GEN | The accepted answer names a tool result computed on a stale revision | `unattributed` | 0 | model | - |
    44> | Q10-R7-3d | GEN | The cited tool result was delivered after the accepted answer | `unattributed` | 0 | model | - |
    45> | Q10-R7-3e | both | Window 2's answer record carries window 1's bytes and sha256; wire proof for window 2 shows a different sha256 | - (record inconsistent with wire) | 0 | instrument | - |
    46> | Q10-R7-4a | both | Valid nested repeat inside a merge with a declared tick conversion | `deterministic_expansion` | 1 | none | - |
    47> | Q10-R7-4b | both | The pipeline applies one extra transform not on the whitelist | `unattributed` (undeclared transform) | 0 | model | product defect |
    48> | Q10-R7-4c | both | Rebuild equals SMF; sidecar transform chain contains a cycle | `deterministic_expansion` | 0 | instrument | - |
    49> | Q10-R7-4d | both | Rebuild equals SMF; sidecar names a parent note id that does not exist | `deterministic_expansion` | 0 | instrument | - |
    50> | Q10-R7-4e | both | The pipeline expands a source more times than the answer declares | `unattributed` (multiplicity exhausted) | 0 | model | product defect |
    51> | Q10-R7-5a | both | Announced offline fallback with its reason | `native_autonomous` (announced fallback) | 0 | model | - |
    52> | Q10-R7-5b | GEN | The accepted answer copies a native suggestion delivered before it as a tool result | `model_selected_tool` | 1 | none | - |
    53> | Q10-R7-5c | P+ | Rebuild equals SMF (all `model_direct`); sidecar labels one note `model_selected_tool` | `model_direct` | 0 | instrument | - |
```

### Candidate ledger item

**MG-1149** NE5' b: lineage, wire receipts, instrument errors, freeze

- Scope: E3 five-origin lineage check over the 1134 sidecar (unattributed notes counted, never trusted); E4 wire receipts; E5 instrument-error classes; E6 frozen version hash. Research RP-198 rule text and planted cases are input artifacts, not a ledger edge (avoids a cycle)
- Acceptance: `ne5.lineage_receipts`: the 13 + 7 planted Q10 cases give the expected class; instrument-error classes per arm reported; frozen hash recorded and a changed binary refused

## A73

### Source passage

`docs/lab/engineering/rounds/round6/metric-cards/harmony.progression_entropy.md` lines 8-19

```
     8  |---|---|
     9  | family | harmony.ext |
    10  | kind | descriptor |
    11> | formula | root motions (root(B) - root(A)) mod 12 between consecutive merged chords; raw = H(root-motion histogram) bits; normalized = raw / log2(12) |
    12> | units | bits |
    13> | scope | song (chord map) |
    14> | direction | more varied root motion |
    15> | unknown when | fewer than two distinct consecutive chords |
    16> | source | tonal-harmony cadence and chord-tone conventions (register map for MG-260: S008, S012, S015, S016); MusPy S030 and jSymbolic S031 vocabulary; original implementation |
    17  
    18  ## Validity record
    19  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.progression_entropy.md` lines 19-29

```
    19  
    20  | field | value |
    21  |---|---|
    22> | construct | estimates: more varied root motion |
    23> | evidence status | unchecked |
    24> | reference | no validity check recorded; registry source: tonal-harmony cadence and chord-tone conventions (register map for MG-260: S008, S012, S015, S016); MusPy S030 and jSymbolic S031 vocabulary; original implementation |
    25> | known failure modes | none recorded (no validity check) |
    26> | interpretation | diagnostic, not quality |
    27  
    28  ## Relations (declared before testing; verdict from a cited result)
    29  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.progression_entropy.md` lines 29-43

```
    29  
    30  | relation | declared | map | tolerance | reason | verdict | citation |
    31  |---|---|---|---|---|---|---|
    32> | transpose | invariant | - | 1e-09 | compares pitch classes with the key tonic, scale or chord map; transposition moves notes, key, key changes and chords by the same k | untested | - |
    33> | tempo_scale | invariant | - | 1e-09 | reads ticks, pitches, velocities and the meter map only; tempo_scale changes only the tempo map | untested | - |
    34> | time_shift:bars | invariant | - | 1e-09 | reads positions relative to the bar, sections or onset sets; a whole-bar shift moves every event, chord, section, key and meter change together | untested | - |
    35> | time_shift:ticks | invariant | - | 1e-09 | reads pitches, durations, simultaneities or chord overlap only; a sub-beat shift moves every note, control and chord by the same ticks | untested | - |
    36> | track_reorder | invariant | - | 1e-09 | pools tracks or pairs them symmetrically; the track order does not enter the formula | untested | - |
    37> | channel_remap | invariant | - | 1e-09 | reads the channel only to find drums (channel 10 or drum role); channel_remap keeps channel 10 fixed and moves no track onto it | untested | - |
    38> | enharmonic_respell | invariant | - | 1e-09 | enharmonic respelling changes only MGL note and chord names; the compiled score of record (MIDI numbers) is identical (MG-707 identity case) | untested | - |
    39> | section_reorder | undeclared | - | 0.0 | doubt: reads note, chord or bar sequences across section boundaries; boundaries meet different material after reordering | untested | - |
    40> | velocity_scale | invariant | - | 1e-09 | reads no note velocity; MG-287's velocity scaling x0.82 changes nothing the formula reads | untested | - |
    41  
    42  ## Results
    43  
```

`docs/lab/engineering/rounds/round6/metric-cards/harmony.progression_entropy.md` lines 43-44

```
    43  
    44  | field | result | citation |
```

### Candidate ledger item

**MG-078** Harmony metrics

- Scope: Measure scale/chord alignment, dissonance and cadence according to genre and intent.
- Acceptance: Synthetic consonant and intentionally dissonant fixtures yield interpretable results.

## A74

### Source passage

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 1352-1360

```
  1352        passes, and the targeted ctest ran 358/358 passed; (c) research GO.
  1353      - **Condition, now resolved (rulings §47):** §39 required a new identity report, copy-out and re-check if the
  1354        base-build check added commits to a5e6992e2, with a T2 fallback if it failed. The lead's check added no commits.
  1355>       The quality files match byte for byte and defaults identity against 8555d5e46 is 77/77. Its one test failure
  1356>       (`cli.r6_studio_client_cli_parity` e057) also occurs on 8555d5e46, comes from long Windows working paths
  1357>       (`ws.archive.io`, archive_container.cpp:291) and does not touch aisong; it is a separate backlog fix. No fullsong
  1358        ran. O and O-min use the single binary 65bcd68d7, O-min stays T0, and the a5e6992e2 copy is kept for reference
  1359        only. The choice never switches once O has started.
  1360      - **Label (rulings §42):** O6 item 4 governs. The O-min line is labelled "exploratory tools-off pilot on
```

`docs/lab/research-review-audit/rc1-disclosure-register.md` lines 1512-1519

```
  1512  11. E44 analysis-only rerun (item 57, rulings §69, §71): deviation item 49 with the owner's words, then the run and
  1513      its report beside the frozen not_run.
  1514  
  1515> Tracked in the engineering backlog, not counted here: the `auto log` album-run product id and the new E31 entry id, the
  1516> e31.cpp `meanOr0` fix (item 42), the e057 long-path test failure (item 51), and MG-1128 (item 46).
  1517  
  1518  Closed by this merge: b8 open 5 (E04 part) and 6 (O-min choice); b32's new items 1 (E31 notes, §42; exit 5, §49),
  1519  2 (storage, item 40), 3 (research text corrections done at 6530ad21b; README:153 moved to open 9) and 4 (O-min label,
```

### Candidate ledger item

**MG-1139** Long-path archive export

- Scope: `studio export --format archive` fails its verify step (ws.archive.io, src/workspace/archive_container.cpp:291) when the working folder is longer than about 155 characters on Windows; the parity test e057 fails in long worktree paths for this reason (already on 8555d5e46; probe C:/GIT/MidiGenesis-out/reserve-build/v2-evidence/e057-pathlength/probe.txt). Fix the archive write and verify paths for long working folders. Lead allocation 2026-12-10 on the coordinator's brief; first drafted as MG-1135 and moved here because steer.md (round8/integ) reserves MG-1135 for the proposed H2 in-app adapter vs stdio MCP parity. Group G21 (Wave 4). Start: after research's T6 verdict; no product change before then. Files: src/workspace/archive_container.cpp, its tests. Shared files: none
- Acceptance: `studio export --format archive` and its verify step succeed with a working folder of 200 or more characters on Windows, proven by a test that creates such a folder; e057 passes in a long worktree path; short-path archives are byte-identical to today; the feature's spec names the tests for each

## A75

### Source passage

`docs/lab/paper/v2/deviation-log.md` lines 36-42

```
    36  | 2026-12-06 | E57, stand-in grammar and a realised-mode miss (MG-812 pre-build) | "The parser-only P-text proxy runs under the prompt grammar of the evidence build ... never PromptKeyGrammar::Round1"; "A0-A3 re-run through bench::generateArm as current-build engines"; "key misses classified (hyphenated accidentals, bare tonics, mode)" | (1) The frozen grammar rule names P-text only. `studio lab arm` runs A0-A3 under the `round1` grammar and P-text/P-hint under `current`, and each manifest records its grammar. The A0-A3 secondary comparisons carry the grammar name for each arm. A key miss in an A arm is classified as parse (the constraint set's key differs from the prompt) or realisation (the constraint set is right and the realised notes-only estimate differs). The two are never pooled.<br>(2) Research reproduced the pre-build dev observation for P001 ("D minor"): A0-A3 under `round1` and P-text under `current` all parse the constraint set to D minor (seed 2026, main Release build). So the D major that A1 and A2 realised is a realisation miss of class "mode", not a parse miss. It is reported as such and handed to engineering as a possible product finding. | Research, before any E5
    37  | 2026-12-06 | E17 (R6-055), polyphonic scope after MG-885 | "unit = song (seed mean), n = 24"; the binding seam consumer rule (boundaries in `diagnostic_polyphonic` or `diagnostic_unquantised` scope are "excluded from primaries or reported separately with their counts, never pooled") | Census on the MG-885 build (redteam-verification.md, "MG-885 seam deviation 2 checked"):<br>- 0 of 24 songs are unquantised.<br>- 14 of 24 are `diagnostic_polyphonic`: chord parts in KEYS, GUITAR, PIANO, PAD and CHORDS tracks. These are fixed by the plans and identical in both arms.<br>- Those 14 songs carry 21 of the 25 defined cadence boundaries.<br>Decisions, fixed before any E17 run, conservative and reversible:<br>(1) E17 waits for a declared voice-separation step for polyphonic tracks in the realised-notes cadence checker (theory v2 `sep/1`; MG-753's spec names MG-874 item 2). The precedent is the harmonic-change span row of 2026-12-05. With that step, the 14 songs return to scope and the primary keeps n = 24 as registered. The census is then recomputed and reported.<br>(2) If the step has not shipped by the R6-230 evidence freeze, E17 is graded on the 10 `monophonic_tracks` songs (n = 10, pri
    38  | 2026-12-06 | E03 (R6-054), analysis adapter and adjustments (MG-784 pre-build) | "Grid over each parameter (11 levels incl. fractional) on 24 fixed songs"; "secondary baseline: shuffled pairing of set and measured values (permutation null of rho = 0)"; "raw p recorded by the runner and adjusted once in R6-090"; "permutation tests of rho = 0 per parameter as secondaries, Holm within the entry"; "Support predicate: holm_p < 0.05 and median_rho > 0.9 for every parameter (intersection-union p)" | Runner kept, preregistration read as follows:<br>(1) The primary p is the intersection-union p (largest of five raw one-sided Wilcoxon p), as the entry states; it is recorded raw and Holm-adjusted once in R6-090 within family C16-R1. `holm_p` in the predicate is that R6-090 value; the runner's raw-p decision is provisional.<br>(2) The five secondary permutation p values are recorded raw with ids; R6-090 applies Holm over exactly these five (within the entry, never pooled with other entries).<br>(3) The shuffled-pairing null is run as the validated sign-flip `permutation_test` on the 24 per-song rho values (two-sided). Under random pairing each song's rho is symmetric about 0, so a random sig
    39> | 2026-12-06 | E59 (R6-223), composite source, headline list and secondary tests (MG-815 pre-build) | "Scores from `studio analyze` (R6-069)"; "Headline metrics: the composite (primary) and every metric the paper cites, listed in the entry before the run"; "the permutation test of AUC = 0.5 per generator for the composite (secondary)"; "scripts/r6/controls/trivial.py"; "scripts/r6/corpus/loader.py" | (1) No studio command reports the composite on main, so engineering adds one under a new product MG id before the R6-230 freeze. The studio composite must equal the MG-086 composite of legacy `midigenesis analyze` on shared fixtures. If the evidence build has none, the primary is `not_estimable`, never computed by the analysis.<br>(2) Headline list, fixed here from the manuscript text only (no dry-run output seen). It is the composite plus every registry id the manuscript names: harmony.chord_tone_ratio, melody.stepwise_ratio, melody.leap_recovery, melody.motif_recurrence, melody.interval_entropy, melody.phrase_development, rhythm.accent_alignment, interval.gap_fill, longform.energy_arc_fit, tension.curve_correlation (10 metrics). A metric unknown after SMF import is reported `not_esti
    40  | 2026-12-06 | E64 (R6-228), null control and perturbation details (MG-818 pre-build) | "Null control: re-serialise only (export and re-import without edits); no registry metric may move"; "24 songs x (1 null + 3 perturbations x 3 strengths)"; "transposition of single voices"; "Spearman rank correlation between strength and change"; "Falsifier: Any metric moves under the null control" | (1) Two round trips form the one null cell per song: project format against the song, and SMF against the first SMF. A metric that moves in either one counts as a violation.<br>(2) Format loss on the plan-to-SMF crossing is defined now, before the run of record, by a rule, not by observed values. Disclosed: the development dry run on main-01 (not of record) showed about 20 metrics turning unknown or changing.<br>- A metric counts as format loss only on that one crossing.<br>- It counts only if its value becomes unknown, or if its R6-006 card names the chord map or the section plan as an input.<br>- Every format-loss metric is named in the result, with its count. The paper reports them as depending on declared structure that SMF does not carry.<br>- Any other metric that moves on that crossing is a v
    41  | 2026-12-06 | E17 (R6-055), studio route of MG-891 (seam report schema, seed option, unhumanised path) | "24 songs x 5 seeds; paired by song; unit = song (seed mean)"; the MG-756 M4 row above (unhumanised scoring, manifest assertions, note-identity check against the default realisation) | Route adaptation, no analysis change:<br>(1) `mg.seam_report/2` is the schema the frozen contract already names. It came with deviation 1, and the hash at main 3a49baf50 is the chain head e4eceb15. Nothing in the contract or the research grading notes refers to `/1`.<br>(2) `--seed` as a global option: each call realises and scores the one song of that seed. The runner asserts that the `realisation` object carries seed S, `humanize` false and groove 0. It also asserts that `scored_notes.notes_sha256` from `studio analyze --all --seed S` equals the hash of the `studio snapshot --seed S` notes for the same plan and arm. The unit is still the mean over the five seeds per song.<br>(3) Note-identity check: the runner still compares, per song, seed and track, the scored `identity_sha256` with the default realisation a user gets for the same plan and seed (default options, humanising as shipped). If the
    42  | 2026-12-06 | E43 (R6-145/MG-717), stratum M level set after MG-894 | "(M, secondary) the 24 R6-004 main-set songs with the level set frozen by its manifest hash when R6-145 merged (hash in this entry; the runner refuses another set)" | Fixed before any E43 run:<br>(1) E43 keeps the version 1 set (`tests/r6/metamorphic/levels`, manifest sha256 ae6a5591...febe4f). MG-894 writes a version 2 set (`levels-v2`, 67615d80...49a), but that set is not an E43 input. Making it one would replace a hash frozen in the entry, and steering 3B does not allow that.<br>(2) MG-894 changes the realised velocities of the R6-004 songs. On the evidence build the runner regenerates stratum M, the regenerated entries differ from version 1, and the runner records M as `not_estimable: level_set_mismatch`, as its frozen refusal rule says. The result reports the number of differing entries. M is never run on version 2 in place of version 1.<br>(3) The primary (stratum H) is unaffected. Its levels are generated at run time on the evidence build, and only their manifest hash is recorded.<br>(4) Engineering correction before the MG-894 merge: the `e43_reference` field of `levels-v2.version.json` says "an E43 run 
```

`docs/lab/paper/v2/deviation-log.md` lines 48-54

```
    48  | 2026-12-07 | E01 (R6-061/MG-772), arm 3 (/fp:fast ablation) after chore C18 (merge fa52307bf: `src/core/portable_math.cpp` is compiled with `/fp:precise` (MSVC) or `-fno-fast-math -ffp-contract=off` in every configuration, plus `float_control(precise)` pragmas; without it the fp-fast-probe build stops at portable_math's binary64 static_assert) | Research question "does the /fp mode matter?"; secondary "identity rate arm 1 vs /fp:fast"; "Back to the paper if supported: ... state the /fp result" | Fixed before any E01 run.<br>(1) Arm 3 is built with `CXXFLAGS=/fp:fast` for every mg_core translation unit except portable_math.cpp, which stays precise by design (it is the cross-compiler seeded-math layer, RP-179). The arm therefore measures /fp sensitivity of the rest of mg_core and the studio host, not of portable_math. No frozen text, metric, seed or tolerance changes.<br>(2) The paper's /fp sentence names this scope: "with portable_math held at precise floating point". The /fp:fast identity rate is not read as evidence about portable_math.<br>(3) Checks at certificate B: the fp-fast-probe record in evidence-build.json (or its compile log) shows `/fp:fast` in the configured flags an
    49  | 2026-12-07 | E15 (R6-048), mock arm and payload census after chore C22 (owner chose "Fix it (A, Recommended)" over L18, relayed by the PM 2026-12-07; sha pending). Found on the real catalog: (a) the runner's discover() picked `provider select`, which sends no request, so no payload existed; (b) the runner wrote an `mg.fault_schedule` mock spec, which resolveMock refuses (it accepts only `mg.mock_script`), so every mock unit was refused at parse time; (c) the runner skipped the `consent record --scope mock --i-agree` and `budget set` steps a real mock dispatch needs. C22 fixes (a)-(c) and makes the product emit `declared_categories`, `payload_categories`, `transport_attempts` and `network_objects` per mock dispatch | Research question "do enabled-provider runs send only declared categories?"; design "mock-provider runs use the in-process deterministic mock (R6-032) ... the mock records the payload categories it receives"; secondary "In-process network counter census; payload category census on mock runs"; exclusion rules "Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded" | Fixed before any E15 run of record. Runner and flow fixes that carr
    50  | 2026-12-07 | E11 (R6-052), candidate pools and the discordant count (C21 findings, merge edd176914; lab finding relayed by the PM 2026-12-07) | "48 pools of 32 candidates (n = 48 pools), all ranked by all four rankers"; "the pools are engine seeds of one plan, so the plan-level R6-007 pass value is the same for every candidate of a pool and a paired test of top-pick pass would have about 0 discordant pairs (p = 1 by construction)"; primary "with the count of pools where the rankers' top picks differ in pass value" | Fixed before any E11 run.<br>(1) `lab rank` reads only .mgl files with one `--compile-seed`, so the runner's pool.json (a plan plus 32 seeds) would be refused at run time. Disposition: product fix chore before the freeze, so `lab rank` ranks a pool whose candidates are the plan realised at each listed seed. This carries out the registered design and changes no registered text. Acceptance: a real dev pool of 32 seeds is ranked by all four rankers; a planted pool with two seeds giving identical notes still counts 32 candidates; a fixture captured from real output (checklist condition 9). If the chore is not on the evidence build, the E11 primary is `not_estimable` (reas
    51> | 2026-12-07 | E59 (R6-223), the runner's call of `studio analyze --all` without `--composite` (Round 7 M1 finding, MG-934; MG-895 supplies the studio composite, gate BP, record aabeed205) | Primary "Composite AUC separating the R6-004 songs from each trivial generator"; "Scores from `studio analyze` (R6-069)"; this log's E59 row of 2026-12-06 item (1) (the composite comes from a studio command added under a new MG id; `not_estimable` only if the evidence build has none) | Fixed before any E59 run.<br>(1) A runner wiring fix, not a protocol change: the registered primary is the composite and the evidence build has one (MG-895), so the runner passes `--composite`. Without it a registered primary would be voided silently. No frozen text, metric, threshold or predicate changes.<br>(2) Conditions: the studio composite equals the legacy MG-086 composite on shared fixtures (MG-895 evidence); the runner fails instead of writing `not_estimable` when the composite key is missing from an analyze result on the evidence build; a fixture captured from real output with a key-presence test (condition 9). The equivalence report of the E59 migration names this as the one intended difference from th
    52  | 2026-12-07 | E29 (R6-097), tie count (Round 7 M1, MG-933) | Equivalence-checklist E29 pin "ties reported"; the frozen result.json writes no tie count | Fixed before any E29 run. result.json stays byte-identical to the old script's (M-4 equivalence). The tie count is computed from the run's raw table by the reporting step (`mg_evidence`), deterministically, and written to numbers.md with its source path and the command that produced it. A later result.json field (M1's proposed L9) is a separate change with its own equivalence note, never part of the migration. | research lead | None. |
    53  | 2026-12-07 | All migrated entries (Round 7 groups M1-M3 and later; lead question relayed by the PM 2026-12-07): old silent defaults of missing studio keys | M-4 equivalence (this log's row of 2026-12-06 "All 42 entries"); exclusion rules "Only pre-declared technical failures (crash with recorded exit code, timeout) are excluded" | Fixed before any migration lands and before any run of record. Equivalence-checklist condition 10.<br>(1) Accepted: the new code fails on a missing required key (exit 5, key and file named) where the old Python defaulted it. This is a declared difference, visible only on planted missing-key inputs.<br>(2) Required vs optional is decided from the product's emitter. A key is optional only when the contract cites the src/ file:line where the emitter can omit it and the condition. For an optional key the new code keeps the old default value exactly, so absent-key behaviour on registered inputs is unchanged and no run-of-record outcome can move.<br>(3) Why this suffices without running registered inputs: a key the emitter writes on every path cannot be missing from real output on a registered input, so failing on it changes nothing there; a key the emitter c
    54  | 2026-12-07 | E32 (R6-105) as an E39 source: raw-table declaration (Round 7 M5 finding; chore C35, sha pending) | This log's E39 row of 2026-12-06 (raw tables from the source runs of record; a source without a raw table or a declared not-representable reason is not_run in E39) | Fixed before E32's run of record. E32's runner declares in its manifest the not-representable raw-table reason the E39 rule needs, so E39 grades E32 as it was planned (mixed, not not_run "no raw table"), and E39's planned coverage of 8 of 17 primaries holds. E32's analysis, result.json fields, estimate and outcome are unchanged; only the manifest's `raw_tables` entry is added. Acceptance at the C35 sha: E39 on dev inputs lists E32 with the declared reason; a planted E32 manifest without it gives E39 not_run; E32's result.json is byte-identical old against new on dev inputs. The E32 migration ports the C35 behaviour. | research lead | None on the rules. |
```

### Candidate ledger item

**MG-895** `studio analyze` reports the MG-086 composite scores (E59 primary)

- Scope: E59 (MG-815) needs a primary score on the studio route, but `studio analyze` reports registry metrics only while the legacy `midigenesis analyze` prints the MG-086 composite quality scores. `studio analyze` gains an opt-in `--composite` option whose JSON carries a `composite` block computed by the same MG-086 functions, weights and version as the legacy command (no second implementation), labelled as an explained estimate and not a judgement of quality; the command catalog, the CLI reference and the parity map name the option. Outputs without the option stay byte-identical. It changes the frozen build, so it lands before MG-769 (MG-769's next_action names it). MG-891 also changes `studio analyze` (engine mode, seams block): the two are scheduled on disjoint branches and the second to merge rebases its catalog and parity rows
- Acceptance: on shared fixtures (hand-built songs and existing CLI test fixtures, never the 24 R6-004 songs, E03 output or out/r6-holdout) every composite value of `studio analyze --composite --json` equals the value legacy `midigenesis analyze` reports for the same song; output without the option is byte-identical to before; the catalog lists the option; existing studio catalog and parity tests pass; tests named here pass; `ctest --preset windows-msvc-release -R "^(cli\.r6_studio_analyze_composite)$"` passes

## A76

### Source passage

`docs/lab/round6/experiments-r6.md` lines 1107-1113

```
  1107  - **Back to the paper if null**: Not applicable for a census; an incomplete census is reported as incomplete.
  1108  - **Back to the paper if contrary**: Unexplained mismatches are named by plan, and the paper's C20-R2 wording is limited to the plans that realise identically or differ for a listed cause.
  1109  
  1110> ## E59
  1111  
  1112  **Trivial-generator controls for the headline metrics (per provider, one import path)**
  1113  
```

`docs/lab/round6/round6-plan.md` lines 215-231

```
   215  - **Features**: R6-061 Studio CLI core: command family, JSON envelope, exit codes, dry run, R6-062 Machine-readable command catalog from the registration table, R6-063 Provider, consent and budget commands (offline default, mock and replay), R6-064 Headless AI song flow command, R6-065 Role task and proposal commands, R6-066 Plan edit and MGL apply commands, R6-067 Edit-op and lock commands, R6-068 Branch, promote, merge, restore and history commands, R6-069 Album, export, analyze and metrics commands on workspace revisions, R6-070 Batch and script mode with transactional execution and transcript, R6-071 CLI-GUI service-seam parity map, golden tests and repeat identity, R6-072 Studio CLI guide and experiment cookbook, R6-206 Studio action audit: IA catalogue, legacy commands and experiment instruments, R6-209 Critique commands
   216  - **Experiments**: none (instrument theme)
   217  
   218> ### T31 - Recorded LLM plans
   219> 
   220> - **Claims and reasons served**: C01-R1, C01-R2, C01-R3, C02-R4, C05-R1, C06-R1, C11-R1, C12-R1, C13-R1, C07-R1, C08-R1
   221> - **Hypothesis**: The paper's statements about LLM-written plans are re-described on the plans the models actually wrote in MG-286 and MG-642, at zero cost and labelled as re-analysis of data X8 already examined (E56, E57, E58: descriptive, no claim moves); new evidence comes from units no one has analysed: the parser-only route carries the attributes a held-out prompt states into the realisation on phrasings it was never tuned on (E63, the MG-145 holdout prompts and the R6-004 sealed briefs), the composite separates real songs from trivial generators with one import path for every arm (E59), and the concessions of the paper audit are re-measured with their missing controls (E60, E64, E65; the X5 rerun is part of E07).
   222> - **Falsifier**: Held-out coverage of the parser-only route is more than 0.15 below its tuning rate (non-inferiority not shown) (E63); the composite cannot separate trivial generators from real songs (E59); a recorded plan realises differently on the evidence build for a cause no listed feature explains (E58, reported, not a claim test).
   223> - **Baselines and ablations**: Parser-only stand-ins P-text and P-hint and the current-build A0-A3 engines (R6-011); grammar-sampled random valid plans; a derangement of prompts as a shuffled-brief null; constant, arpeggio and random-note generators imported through the same path as the references.
   224> - **Cost class**: offline (0 USD)
   225> - **Why worth building**: Round 5 recorded 183 accepted LLM plans, but the paper's model statements rest on outcome scores O1-O5 whose attribute adherence cannot be recomputed for A0-A3, and the X8 exploratory pass already measured what the plans show; only held-out prompts and new controls can add evidence.
   226> - **Results back to the paper**: Support: C01-R3 may cite parser-only coverage on held-out phrasings and C13-R1 the trivial-generator separation of the composite; the recorded-plan re-analyses are described with the X8 counts and never move a claim. Null: no difference distinguished at the stated MDE. Contrary: the parser-only route does not carry stated attributes on held-out phrasings, and C01-R3 is narrowed to the tuning phrasings.
   227> - **Features**: R6-198 E56 descriptive re-analysis of the MG-286 recorded arms, R6-220 Recorded-plan corpus loader and source census, R6-221 E57 descriptive re-measurement: LLM plan vs parser-only route on the tuning prompts, R6-222 E58 recorded-plan re-analysis: recompile drift by cause, constructs, repair funnel and seed variance, R6-223 E59 trivial-generator controls for the headline metrics, per provider and one import path, R6-225 E60 X4c stale-base refusal on planted edit cases, R6-226 E63 parser-only route on held-out phrasings, R6-228 E64 X6b metric null control and graded perturbations on varied material, R6-229 E65 X2c adherence over the non-default genre presets, R6-235 Holdout unseal and verification after the evidence build freeze, R6-245 Sealed holdout authoring, R6-246 Prompt key-parser fix merge (pre-freeze parser input)
   228> - **Experiments**: E56, E57, E58, E59, E60, E63, E64, E65
   229  
   230  ### T32 - Claims-code alignment
   231  
```

### Candidate ledger item

**MG-815** E59 trivial-generator controls for the headline metrics, per provider and one import path

- Scope: Run E59: a stdlib script writes three trivial generators as SMF (a constant repeated chord, a diatonic arpeggio loop and uniform random notes, each at the R6-004 songs' lengths and tempi); every arm, references included (the R6-004 songs and the re-realised recorded plans exported to SMF), is imported into a fresh workspace through the same legacy MIDI import (src/workspace/legacy_import.cpp) and scored with `studio analyze` (R6-069) and the R6-005 metric report; the metric directions come from the R6-006 cards
- Acceptance: Registered analysis ran; per-metric separation recorded per reference set with manifest; `ctest --preset windows-msvc-release -R "^(research\.r6_e59)"` passes; done when the registered analysis of E59 ran on the evidence build (R6-230) and its result, including a null or contrary one (or not_estimable with its reason), is recorded with a manifest (evidence source commit, preset, compiler full version, seeds, fixture-set hash; binary sha256 informational) and the raw p of an inferential primary - never conditional on support; not_run is a blocker

## A77

### Source passage

`docs/lab/paper/archive/review-wave2/rse.json` lines 149-167

```
   149        "proposed_wording": "C11 and sec 5.8: the MG-286 records hold model name, served model name, token limits and usage, not sampling parameters, the local weights checksum or the LM Studio/llama.cpp version; future arms (RQ11) record all of them per call. Engineering task: add these fields to the dispatch record."
   150      },
   151      {
   152>       "id": "rse-08",
   153>       "target": "C05-R4; C20-R4; C01-R2 (agents-02 concession)",
   154>       "severity": "minor",
   155>       "kind": "framing",
   156>       "text": "C05-R4 argues that recorded traces let people classify failures, and C20-R4 that derivation trails make inspection possible. MidiGenesis's default record keeps request and response hashes, usage and the validated musical result; full prompts and replies only in opt-in transcripts, off by default. The MG-286 record keeps the 183 accepted plans but, for the 46 failed cells, only an error string (cells.jsonl 'error', empty mgl_sha256), which is why agents-02 had to concede that the Qwen failures could not be classified as syntactic or semantic. So the platform's default trail does not support the trace-based failure classification the claims cite, and C20-R4's 'recorded derivation trails' cover accepted outputs, not failures. This is a reasonable privacy trade-off (C10-R4), but the claims should say so.",
   157>       "basis": [
   158>         "reasoning"
   159>       ],
   160>       "prior_status": "new",
   161>       "prior_ref": "",
   162>       "proposed_answer": "narrow",
   163>       "proposed_wording": "C20-R4 (and a note in C05): by default MidiGenesis keeps hashes, usage and accepted results, not the text of rejected attempts, so failures can be counted and coded by error message but not classified from traces unless opt-in transcripts were on."
   164>     },
   165      {
   166        "id": "rse-09",
   167        "target": "C09-R4",
```

### Candidate ledger item

**RP-180**

- Scope: Second review wave and fact audit: citation-health data for every cited work from OpenAlex (retractions, versions of record for preprints, citation counts, newest citing works), an independent fact check of every number, citation-attributed finding and code statement in the manuscript, and five new referee lenses (computational creativity and composition practice, programming languages and DSL design, research software and reproducibility, music copyright and licensing, DAW and music-production practice) with forward-citation chasing seeded by the citation-health data; independent verifiers; answers, integration, regrading and manuscript update
- Acceptance: specs/rp-180-review-wave-fact-audit: docs/lab/paper/archive/review-wave2/ with citation-health.json/.md covering every work in sources.json (retracted 0 or flagged, preprints with a found version of record listed), fact-check reports covering every manuscript section with each wrong statement fixed or justified, five referee reports, evidence/literature/review-round16-*.json verifications, every new objection answered with a type, claim-strength.md round-2 grades, manuscript 7.1 updated, metered OpenAlex spend within the pass cap, 0 unticked checklist items

## A78

### Source passage

`docs/lab/paper/archive/review-wave2/fact-audit-E.json` lines 746-762

```
   746     "note": ""
   747    },
   748    {
   749>    "id": "E-066",
   750>    "section": "Appendix A",
   751>    "line": 1027,
   752>    "text": "X5 roundtrip lost 2,521 events and X8 8; f75e3cb3 overflow lanes, rerun lost 0 added 0; x8_analyze counts moved",
   753>    "kind": "code_statement",
   754>    "source_checked": "deviations.md 14 (2,521); exp/x8-results.md (8); git show f75e3cb3 (count-check: 0 lost, 0 added; X8 8 notes kept); exp/x8_analyze.py:238-247",
   755>    "verdict": "verified",
   756>    "correct_value": null,
   757>    "note": ""
   758>   },
   759>   {
   760     "id": "E-067",
   761     "section": "Appendix B",
   762     "line": 1036,
```

### Candidate ledger item

**MG-665** Lossless decompile of same-pitch overlapping notes

- Scope: src/mgl/decompiler.cpp today drops a note that overlaps an earlier note of the same pitch on the same track and reports `mgl.decompile.overlap` (X8: 8 notes lost in 2 of 183 recorded plans). Decompile such notes without loss: the overlapping note goes to an overflow lane of the same track (a sibling TRACK with the same instrument and role, named `<track>_overlap`), so compile(decompile(x)) has the same note events as x; `mgl.decompile.overlap` becomes a note naming the overflow lane instead of a drop. If engineering lands an equivalent fix first, this feature reduces to its tests
- Acceptance: The two X8 plans with overlaps roundtrip with identical note events; a planted same-pitch overlap fixture roundtrips identically; all existing decompile tests pass unchanged or with an explicit version note; `ctest --preset windows-msvc-release -R "^(mgl\.r6_decompile_overlap_lossless|mgl\.decompile)"` passes

## A79

### Source passage

`docs/lab/round6/prompts.md` lines 10684-10690

```
 10684  
 10685  <a id="r6-170"></a>
 10686  
 10687> ## R6-170 - Machine-applicable fixes for the most frequent diagnostics
 10688  
 10689  - **Brief**: theme T28 (MGL language robustness and formal semantics); Round 6 MGL language robustness; kind build; cost offline; paper reasons C06-R1, C05-R3, C02-R4.
 10690  - **Rules**: preamble (sha256 `a1dc4c7c722cbee86a181e2360113b7e786b02b2fa098f0ed910ed68c9aacb78`); GUI accessibility n/a; recorded LLM data yes.
```

### Candidate ledger item

**MG-750** Machine-applicable fixes for the most frequent diagnostics

- Scope: Add an optional structured fix to Diagnostic (zero or more text edits: byte span plus replacement, or JSON-pointer plus value, with a one-line rationale) and implement fixes for at least the 12 codes ranked highest by the R6-172 taxonomy and R6-169 census (for example nearest-name suggestions for undeclared references and duplicate names, closing an unclosed block, clamping a REGISTER into the role gate range, reassigning a free MIDI channel, repairing a bar sum); fixes are offered, never applied automatically; applying a fix must yield a document without that diagnostic and with no new error, checked for every offered fix in the test; the legacy `midigenesis mgl validate --json`, the MCP `mgl_validate` result and the studio validation output carry the fix fields additively from the same mg_core serialiser
- Acceptance: For each of the 12+ codes, at least 95% of seeded instances receive a fix and applying it removes the diagnostic without introducing a new error; existing diagnostic text and codes are unchanged (golden test); the JSON output adds fields only; `ctest --preset windows-msvc-release -R "^(core\.r6_mgl_fixits|core\.r6_mgl_fixits_no_new_errors|cli\.r6_mgl_validate_fix_json)"` passes

## A80

### Source passage

`docs/lab/research-review-audit/rp211-metric-falsification-residue-deviation-001.md` lines 22-49

```
    22  
    23  Replaces the fixture timing of §4 and §5 (task T007):
    24  
    25> 1. All 38 fixture files (C01..C19, A and B) are written and their sha256 values, together with the exact hand count of
    26>    every case (211-2), are committed in one commit before any `studio` command touches any of them. That commit's sha
    27>    goes in the §6 header.
    28> 2. Validation (rc 0) runs only after that commit. A fixture refused at validation is fixed in a dated line that keeps
    29>    the refusal message, the old sha256 and the new sha256; the new file is committed before any `studio analyze` call
    30>    on it.
    31> 3. Every `studio analyze` call is logged with its time (EST), fixture path, fixture sha256 and output sha256. The log
    32>    is kept under the gitignored `out/` tree; only its path and sha256 are committed.
    33> 4. A fixture changed after any analyze output exists for it is a dated deviation that keeps the first result: the
    34>    first result is reported in §6 and decides the verdict; the result on the changed fixture is reported beside it.
    35> 
    36> ### 211-2 (major): the hand counts are used in the verdict
    37> 
    38> Adds a fixed column to the §6 results table: "agrees with hand count within 0.01 (yes / no)", comparing the binary's A
    39> and B values with the committed hand counts (both A and B must be within 0.01 for "yes").
    40> 
    41> - Every case's hand count is an exact number (or exact fraction) in the 211-1 commit. Cases written in the record as
    42>   "> 0", "close to 1" or "hand count in fixture notes" (C06, C07, C08, C12, C13, C17) get their exact numbers there.
    43> - A "no" is reported beside the verdict and handed to engineering with the case, both values, both hand counts and the
    44>   fixture hashes. It is never re-explained into a "yes" and never changes the fixture or the hand count.
    45> - The §4 verdict rule (B - A > 1e-9 holds) is unchanged; the §7 counts are reported twice: as the record defines them,
    46>   and "holds and agrees" (holds on this case and "yes" in the new column).
    47  
    48  ### 211-3 (minor): exact lists for C01 and C07
    49  
```

`docs/lab/research-review-audit/rp211-metric-falsification-residue-deviation-001.md` lines 50-61

```
    50  Shared conventions of §3 apply (4/4, 120 bpm, C major, 480 ticks per quarter, chord map in the MGL plan; velocity 80
    51  on every note). Interval size is unsigned, as the card defines it: min(12, |interval|).
    52  
    53> **C01 (harmony.chord_tone_ratio).** The melody is 16 half notes (duration 960 ticks), two per bar, starting on beats
    54> 1 and 3, so every melody note starts on a beat and the on-beat count is exactly 16; there are no off-beat notes. This
    55> replaces "melody quarters" in the record. Chords: C in bars 1-2, F in bars 3-4, G in bars 5-6, C in bars 7-8. In each
    56> bar the first note is a chord tone and the second a non-chord tone; B moves each second note to the chord tone one
    57> semitone away (the nearest; no ties).
    58> 
    59> | Bar | Chord | Note 1 (tick, pitch; A and B) | Note 2 (tick, pitch A → B) |
    60> |---|---|---|---|
    61> | 1 | C | 0, 67 | 960, 65 → 64 |
```

### Candidate ledger item

**MG-259** Interval descriptors

- Scope: Add interval entropy, mean absolute interval, leap ratio, direction reversals, repeated interval n-gram and leap recovery.
- Acceptance: Exact toy melody oracles; monophonic policy documented.
