# Continuity oracle proposal for the 400 USD study (closes the R05 gap "no independent continuity oracle")

Status: research proposal, 2026-12-09, research/paper worktree. It registers nothing, allocates no MG id and spends
nothing. No run output was read. out/, the holdout, its backup and MidiGenesis-out were not opened. Every value below
is a hand computation on a constructed fixture. A scratch script (`python -I`, standard library only, exact fractions,
no repo import) checked the arithmetic.

Input: [r05-design-memo.md](r05-design-memo.md) section 3. Arm C is meant to improve continuity with the rest of the
song, but the closed scope checks (key, range, density, program, bar count) do not measure continuity. Primary
candidate (2) of master 7.3 ("an independent boundary or continuity measure") has no oracle row. Format of the goldens
follows [mg1106-port-rules-goldens.md](mg1106-port-rules-goldens.md).

**No listening validity exists for either measure in this project.** No listener has heard an edited span and judged
its continuity. The validity evidence below is external and indirect. Both measures are construct proxies. Neither
may be reported as "continuity" without the word "proxy" or an equivalent caveat.

## 1. Recommendation in short

Two measures, both computed from note tuples alone:

| Id | Name | What it reads | Unit | Direction |
|---|---|---|---|---|
| PCO | Pitch-class overlap with the context | Pitch-class mass of the edited span against the bars just before and after it | none, in [0, 1] | higher = closer to the context |
| SJ | Seam jump | Pitch distance between the last note before the span and the first note in it, and between the last note in it and the first note after it | semitones, ≥ 0 | lower = smaller jump at the seams |

They are complementary. PCO is blind to register and order; SJ sees only the two seams. A span that games one tends
to show on the other (cases CO-4 and CO-5), but not always: a reversed copy of the neighbour passes both (CO-5). So a
copy guard flag (section 3.4) is reported beside them, and neither measure is ever read alone: each is paired with
requested-edit success (primary candidate 1).

Both measures work for every arm of both designs (section 6). The binary endpoint compares each candidate with the base
song's own span, so it needs no threshold. That matters because nine A5 briefs cannot set a threshold (R05 section 6).

## 2. Literature check

Method: OpenAlex (keyed, bearer header), Crossref and the arXiv API only. No Semantic Scholar. No PDF was downloaded.
Where a cached text extract already existed in `docs/lab/pdf` it was read locally; otherwise only the API record
(title, authors, venue, year, abstract when served) was used. Queries (generic, no project names): "music infilling
evaluation symbolic", "symbolic music inpainting evaluation metrics", "pitch class histogram overlapping area
generative music evaluation", "melodic interval size distribution pitch proximity", "tone and voice perceptual
principles voice leading", "why do skips precede reversals melodic", "groove pattern similarity jazz transformer";
arXiv: infilling + boundary, inpainting + transition + smooth, infilling + evaluation + coherence, symbolic + continuity
+ metric; and record lookups by DOI and title.

"In sources.json" means `docs/lab/paper/sources.json` already holds the work.

| Work | Record checked | In sources.json | What it gives this proposal |
|---|---|---|---|
| Yang and Lerch, "On the evaluation of generative models in music", Neural Computing and Applications 32(9):4773-4784, 10.1007/s00521-018-3849-7 | Crossref, OpenAlex | yes | Pitch-class histogram as an evaluation feature; overlapping area of feature distributions between sets. Set-level, not per edit. Full text not re-read in this pass |
| Wu and Yang, "The Jazz Transformer on the Front Line", ISMIR 2020, arXiv 2008.01307 (ISMIR copy 10.5281/zenodo.4245389) | arXiv, OpenAlex, cached text | yes (arXiv) | Defines pitch-class histogram entropy and grooving pattern similarity GS = 1 - (1/Q)·Σ XOR over a 64-slot onset grid; used to contrast generated and human pieces. No per-item listener correlation reported for these features |
| Chang, Lee and Yang, "Variable-Length Music Score Infilling via XLNet ...", arXiv 2108.05064 | arXiv, OpenAlex, cached text | yes | Infilling evaluated with pitch-class histogram entropy (1 and 4 bars) and GS "since the goal of the task is to connect contexts"; a separate listening test. No reported link between the two |
| Tan, Chang, Su and Yang, "Music Score Expansion with Variable-Length Infilling", arXiv 2111.06046 | arXiv, OpenAlex (abstract) | no | Closest boundary measure found: checks "the degree to which the VLI model preserves musical boundaries" with a new Register Histogram Similarity. 20 segments; abstract only |
| Tan, Su and Yang, "Melody Infilling with User-Provided Structural Context", arXiv 2210.02829 | arXiv, OpenAlex (abstract) | yes | Notes that infilling "connects smoothly locally" yet can be "overly smooth": local continuity is not the whole goal. Supports pairing PCO and SJ with edit success |
| Malandro, "Composer's Assistant: ... Multi-Track MIDI Infilling", ISMIR 2023, arXiv 2301.12525 | arXiv, OpenAlex, cached text | yes, as 10.5281/zenodo.10265291 (OpenAlex resolves it to 10.5281/zenodo.10265290; Crossref has no record, the DOI is DataCite) | Per-example pitch-class histogram entropy difference and groove similarity against the masked ground truth; Wilcoxon signed-rank with Holm. A separate preference test |
| Guo, Simpson, Kiefer and Magnusson, "MusIAC", LNCS 2022 pp. 341-356, 10.1007/978-3-031-03789-4_22 (arXiv 2202.05528) | Crossref, cached text | yes | Compares chromagram, interval, duration and onset-interval histograms of the infill with the original span; says the listening check is future work |
| von Rütte et al., "FIGARO", ICLR 2023, arXiv 2201.10936 | arXiv, OpenAlex, cached text | yes (stored under the ICLR 2023 venue title, "FIGARO: Controllable Music Generation using Learned ..."; arXiv keeps the v1 title; edition read arXiv v4) | Reports that overlapping area (citing Choi et al. 2020 and Wu and Yang 2021) ignores order: "a sequence has maximal overlapping area with itself in reverse order". Bar-wise chroma and grooving cosine similarity. Notes that reconstruction accuracy and sample quality "are not necessarily correlated" |
| Wu and Yang, "MuseMorphose", IEEE/ACM TASLP 31:1953-1967, 10.1109/taslp.2023.3270726 (arXiv 2105.04090) | Crossref, arXiv | yes | Source of the chroma and groove similarity that FIGARO reuses. Full text not read in this pass |
| Choi et al., "Encoding Musical Style with Transformer Autoencoders", ICML 2020, arXiv 1912.05537 | arXiv, OpenAlex | no | Overlapping-area similarity of feature histograms (via FIGARO's citation; full text not read) |
| Chen et al., "Music SketchNet", arXiv 2008.01291 | arXiv, cached text | no | Splits test songs by past/future context similarity; on repetitive contexts "copying is the correct behaviour". Supports the copy guard being a flag, not a failure |
| Pati, Lerch and Hadjeres, "Learning to Traverse Latent Spaces for Musical Score Inpainting", arXiv 1907.01164 | arXiv | yes | Inpainting connecting past and future context; objective and listening evaluation (abstract only) |
| Huron, "Tone and Voice: A Derivation of the Rules of Voice-Leading from Perceptual Principles", Music Perception 19(1):1-64, 10.1525/mp.2001.19.1.1 | Crossref, OpenAlex (abstract) | no | Voice-leading rules derived from perceptual principles; pitch proximity is one of the core principles. Basis for SJ |
| Vos and Troost, "Ascending and Descending Melodic Intervals: Statistical Findings and Their Perceptual Relevance", Music Perception 6(4):383-396, 10.2307/40285439 | Crossref, OpenAlex (abstract) | no | Corpus study of within-octave melodic intervals in Western music, with a perceptual test of the regularity found |
| von Hippel, "Redefining Pitch Proximity: Tessitura and Mobility as Constraints on Melodic Intervals", Music Perception 17(3):315-327, 10.2307/40285820 | Crossref, OpenAlex | no | Pitch proximity in melodies; caution that interval size partly reflects range |
| von Hippel and Huron, "Why Do Skips Precede Reversals?", Music Perception 18(1):59-85, 10.2307/40285901 | Crossref, OpenAlex | no | Same caution: regression to the middle of the range explains part of post-skip behaviour |
| Cuddy and Lunney, "Expectancies generated by melodic intervals: Perceptual judgments of melodic continuity", Perception & Psychophysics 57(4):451-462, 10.3758/bf03213071 | Crossref, OpenAlex (no abstract served) | no | Listener judgments of melodic continuity after melodic intervals, per its title. Content not checked beyond the record |
| Thompson, Cuddy and Plaus, "Expectancies generated by melodic intervals: Evaluation of principles of melodic implication in a melody-completion task", Perception & Psychophysics 59(7):1069-1076, 10.3758/bf03205521 | Crossref, OpenAlex | no | Same line of work, melody completion. Record only |

What the search did not find: any symbolic-music measure of edit or infill continuity with a reported correlation to
listener continuity judgments of the edited passage. Infilling papers report objective features and listening tests
side by side, not their agreement. The melodic-expectation studies measure continuity judgments for short interval
contexts in lab melodies, not for seams in generated multi-track songs. Motif-reuse measures exist (Jazz Transformer's
structureness, theme recurrence) but need pattern discovery, which is not a short tuple rule (section 8).

## 3. Definitions

### 3.1 Inputs and shared rules

- Note tuple: (track, pitch, onset tick, duration, velocity, channel). PPQ 480. Track role from the composition view.
  The oracle reads tuples only; MG-1102's reader supplies them.
- Base song: the song before the edit. Candidate: the arm's output file. Scope: a set of tracks T and one contiguous
  bar range [s, e), 0-based, half-open, as the brief declares it.
- Bar start tick: sum of the bar lengths before it under the base metre map. In 4/4 at 480 PPQ one bar is 1920 ticks.
  N = the base song's bar count.
- Context depth k = 2 bars **(ruling)**. Left window: bars [max(0, s - k), s). Right window: bars [e, min(N, e + k)).
  Windows are cut at the song ends, never wrapped.
- A note belongs to a window by its onset only: tick(a) ≤ onset < tick(b). A note that starts before s and sounds into
  the span is not in the span. A note with onset exactly tick(e) is in the right window.
- Pitched track: as MG-1106 section 1.2 (role not Drums or Percussion, and channel not 10). Unpitched tracks in T are
  ignored by both measures. A drum-only scope has no value here (section 8).
- **Context comes from the base song, the span from the candidate (ruling).** The span S is the candidate's notes on
  the pitched tracks of T in [tick(s), tick(e)). The windows L and R are the base song's notes on the same tracks. So an
  arm cannot raise its score by rewriting the neighbours. Under locks the candidate's neighbours equal the base's;
  where they differ (an unlocked whole-song arm), P and D_lock already measure that loss.
- Unknown is never 0 and never "met". It is a flag with a reason.

### 3.2 PCO: pitch-class overlap with the context

For a note set Y, h_Y[c] = number of notes in Y with pitch mod 12 = c, for c = 0..11, and |Y| = number of notes.

OA(Y, Z) = Σ_c min(h_Y[c] / |Y|, h_Z[c] / |Z|).

PCO = mean of OA(S, W) over the windows W in {L, R} that hold at least one note. Each side counts once, whatever its
note count **(ruling)**; the two windows are not pooled.

Unknown when S is empty, or when both L and R are empty.

Notes:
- Counts, not durations **(ruling)**: durations crossing a window edge would need a clipping rule; onset counts do not.
- Exact form for the port: OA = Σ_c min(h_Y[c]·|Z|, h_Z[c]·|Y|) / (|Y|·|Z|), all integers until the last division.
- OA = 1 - ½·Σ_c |h_Y[c]/|Y| - h_Z[c]/|Z||. This identity is the R2 cross-check (section 7).

Unit: none (shared pitch-class mass), range [0, 1]. Direction: higher = the span uses the pitch classes of its
neighbours in similar proportions.

### 3.3 SJ: seam jump

For each pitched track t in T, two seams:
- Left seam: a = the latest onset of the base's notes on t in L; b = the earliest onset of the candidate's notes on t
  in S. Jump = |top(b) - top(a)|, where top(x) is the highest pitch among the track's notes with onset x.
- Right seam: a = the latest onset of the candidate's notes on t in S; b = the earliest onset of the base's notes on t
  in R. Jump as above.
- A seam is defined only when both sides hold a note of that track. The search never looks past the k-bar window
  **(ruling)**: a rest of k bars or more breaks the link.

SJ = mean of all defined jumps, over every track of T and both sides. Unknown when no seam is defined.

Top voice per onset **(ruling)**: a chord track is read by its highest note, a bass or lead line by its only note.
Inner voices are not read.

Unit: semitones, ≥ 0. Direction: lower = a smaller jump into and out of the edit. The per-seam jumps are reported too;
the mean alone can hide one large jump.

### 3.4 Copy guard (a flag, not a measure)

Let w = e - s. The guard is true when the sorted pitch-class list of S equals the sorted pitch-class list of the base's
notes on the same tracks in bars [max(0, s - w), s) or in [e, min(N, e + w)), and S is not empty. It flags verbatim,
reordered and octave-shifted copies of a neighbour. It is reported beside PCO and SJ for review. It is not a failure:
music repeats on purpose (Music SketchNet's repetition subset), and the base span itself can trip it (CO-1 base).

## 4. Known validity evidence

PCO:
- Content: pitch-class distributions are standard evaluation features in symbolic music (Yang and Lerch; Wu and Yang
  2020), and overlap or histogram distance between an infill and a reference is used in infilling work (Chang et al.;
  Malandro; Guo et al.). These works compare the infill with the masked original or with real music, not with the
  neighbours as here.
- Criterion (listener) evidence: none found for this use. FIGARO says plainly that such reconstruction measures and
  sample quality "are not necessarily correlated".
- Known limits: order-blind (FIGARO); register-blind; weights pitch classes by note count, so many short notes of one
  class dominate; noisy for spans or windows with few notes.

SJ:
- Content: pitch proximity is among the best-supported principles of melodic organisation and voice-leading (Huron
  2001; Vos and Troost 1989), and listeners' judgments of melodic continuity depend on the preceding interval (Cuddy
  and Lunney 1995, by its record).
- Criterion evidence for edit seams: none. The cited studies concern intervals inside one melody, mostly in Western
  lab or corpus melodies. Transfer to the seam of a generated multi-track edit is an assumption.
- Known limits: interval size partly reflects register and range, not continuity (von Hippel 2000; von Hippel and
  Huron 2000); reads only the top voice and only two moments per track.

In this project: **no listening validity exists for PCO or SJ.** No RC1 or dev output was scored with them. A5 can
report their distributions and the B vs C discordance on nine dev briefs; that is reliability and spread, not validity.

## 5. How each measure can be gamed

| Measure | Gaming route | What catches it |
|---|---|---|
| PCO | Copy a neighbour window into the span (verbatim, reordered or octave-shifted): PCO 1 on that side | Copy guard; requested-edit success fails a "change this" request |
| PCO | Reverse or shuffle the neighbour's notes: same OA (FIGARO's point) | Copy guard (CO-5) |
| PCO | Fill the span with many short notes of the context's commonest pitch classes | Nothing in PCO; the density scope check and edit success are the backstop |
| PCO | A one- or two-note span: OA equals the context share of those classes, high variance | Report |S| per file; A5 may set a minimum note count before registration, never after |
| SJ | Start and end the span on the neighbours' pitches and wander in between: SJ 0 | PCO, which reads the whole span |
| SJ | Empty the span: no seam, so no jump | SJ unknown, never 0; unknown is "not met" when the base is known (CO-3) |
| SJ | Move the large jump to an inner voice or to the second note of the span | Not caught; a stated limit of a seam-only measure |
| Both | An unlocked arm rewrites the neighbours to match the span | Context is read from the base (3.1); P and D_lock count the rewrite |

Validity threat, not gaming: a request that asks for new pitch content (transpose, reharmonise, change mode, "darker")
lowers PCO and may raise SJ when the edit succeeds. The paired arm difference (same brief, same request in both arms)
cancels most of this. Any absolute reading of PCO or SJ needs the brief's request kind as a stratum.

## 6. Endpoints and use under either design

Per file, the oracle returns PCO, SJ, the per-side OA, the per-seam jumps, |S|, |L|, |R| and the copy guard. The same
values for the base span (candidate = base) are the reference.

Continuous (paired): per brief, d_PCO = PCO(arm 1) - PCO(arm 2) and d_SJ = SJ(arm 2) - SJ(arm 1), so positive means
arm 1 is more continuous. Seeds are aggregated as the registered protocol says (default: mean over seeds with a known
value). Analysis: the exact Wilcoxon signed-rank already in the memo.

Binary (for exact McNemar), per file:
- PCO kept: PCO(candidate) ≥ PCO(base span) - 1e-9. SJ kept: SJ(candidate) ≤ SJ(base span) + 1e-9. A tie is kept.
- Candidate unknown and base known: not kept. Base unknown (for example a request to write into empty bars): the brief
  is excluded from that endpoint, decided before unblinding, and the excluded count is reported.
- No threshold is needed. The reference is the song's own original span.

| Design | Arms compared | Notes |
|---|---|---|
| M (master 7.3) | B vs C (primary candidate 2); D and A as reported | C is meant to raise PCO and lower SJ over B. Both arms keep locks, so the context is identical by construction |
| R (REV-14) | S vs W; S-nolock, E0, Q-S, Q-W as reported | W cannot gain by rewriting neighbours (context from base). R0 returns the base values exactly and is "kept" by tie: a sanity control, not a result |
| Both | Any arm | The measure needs only base, candidate, scope tracks and bar range: no arm-specific input, no product code, no fidelity field |

Neither measure should be a sole primary. If the owner picks candidate (2), the registered primary is "PCO kept" or
the paired d_PCO, with SJ as the pre-declared secondary and requested-edit success as a co-gate. PCO is suggested over
SJ as the primary because it reads the whole span; SJ reads two moments per track.

## 7. Port rules (independence R1-R7, short)

- R1: a standard-library oracle target with no product header or link, listed in `governance.oracle_independence`.
- R2: PCO is computed twice, as Σ min and as 1 - ½·Σ|p - q|, in integer arithmetic; the two must agree exactly. SJ is
  integer arithmetic over at most 2·|T| seams (one method).
- R3: the goldens in section 9, pinned by fixture hash in the test.
- R4: no prior oracle exists. Not applicable; R3 and a mutation log carry the weight.
- R6 tolerance: PCO and SJ 1e-9 absolute (both are exact rationals); unknown flags, binary verdicts, copy guard and
  seam counts exact.
- R7: research reviews the spec against this file before implement.

## 8. Considered and not chosen

- Grooving pattern similarity (Wu and Yang 2020) between the span and its neighbours: the obvious rhythm and drum
  measure, and the only one here that would cover a drum-only scope. Not chosen as a primary because the closed
  density check already reads part of the rhythm, and it needs a grid rule (64 slots in 4/4) that metre changes
  complicate. It is the first candidate if drum edits matter.
- Onset-density continuity: largely the existing density scope check.
- Register histogram similarity (Tan et al. 2021): a register variant of PCO. SJ covers register at the seams.
- Macro overlapping area (FIGARO): order-aware, but it partitions a sequence against its own ground truth, which an
  edit does not have.
- Motif reuse: needs pattern discovery or the product's motif ids. The ids are product-side, so not independent.
- Expectation models (information content at the seam): need a trained model; not a short oracle rule.

## 9. Golden cases

Fixture defaults: PPQ 480, 4/4, one bar = 1920 ticks, velocity 80, k = 2. Track "Lead" = role Lead, channel 1; "Piano"
= role Piano, channel 1; "Drums" = role Drums, channel 10. Lead notes are quarter notes (duration 480) at onsets
start + 480·i unless stated. "Base span" = the base's own notes in the scope, scored with the same rules.

Windows used in several cases:
- Lc1 = bars 0-1: 60 62 64 65 | 67 65 64 62 (C1 D2 E2 F2 G1, 8 notes).
- Rc1 = bars 4-5: 60 64 67 72 | 72 67 64 60 (C4 E2 G2, 8 notes).
- Sb1 = bars 2-3 (base span): 64 65 67 65 | 64 62 60 62 (C1 D2 E2 F2 G1).

| Case | Fixture | Arithmetic | Expected | Planted wrong |
|---|---|---|---|---|
| CO-1 | 6 bars, Lead, scope [2, 4). Base Lc1 + Sb1 + Rc1. Candidate span 64 65 67 69 \| 67 65 64 60 (C1 E2 F2 G2 A1) | OA(S, L) = C 1/8 + E 2/8 + F 2/8 + G 1/8 = 6/8. OA(S, R) = C 1/8 + E 2/8 + G 2/8 = 5/8. PCO = (6/8 + 5/8)/2 = 11/16. Left seam 62 (onset 3360) → 64 (3840) = 2; right seam 60 (7200) → 60 (7680) = 0; SJ = 1. Base span: OA(Sb, L) = 1, OA(Sb, R) = C 1/8 + E 2/8 + G 1/8 = 1/2, PCO 3/4; seams 62 → 64 = 2, 62 → 60 = 2, SJ 2. Guard: candidate false; base span true (same classes as Lc1) | PCO 0.6875, SJ 1.0; PCO kept: no (0.6875 < 0.75); SJ kept: yes (1 ≤ 2) | PCO 0.3125 (total variation distance reported as the value) |
| CO-2 | 6 bars, Lead, scope [4, 6) at the song end. L = bars 2-3: 57 60 64 57 \| 60 64 57 60 (A3 C3 E2). Span 60 64 67 60 \| 64 67 72 72 (C4 E2 G2). R empty | OA(S, L) = C min(4/8, 3/8) + E 2/8 = 5/8. Only one side: PCO = 5/8. Left seam 60 (7200) → 60 (7680) = 0; right seam undefined; SJ = 0 | PCO 0.625, SJ 0.0 | PCO 0.3125 (empty right side averaged in as 0); SJ unknown (one undefined seam taken as unknown for all) |
| CO-3 | As CO-1, but the candidate span is empty | S empty | PCO unknown, SJ unknown; both "not kept" (base known: 0.75, 2.0) | SJ 0.0 and "SJ kept" (no seam read as no jump: an empty edit wins) |
| CO-4 | 6 bars, Lead, scope [2, 4). L = R = 60 62 64 65 \| 67 65 64 62 (as Lc1, R at bar 4). Base span Sb1. Candidate span = L one octave up: 72 74 76 77 \| 79 77 76 74 | Same pitch classes as both sides: OA 1 and 1, PCO = 1. Left seam 62 → 72 = 10; right seam 74 → 60 = 14; SJ = 12. Base: PCO 1, SJ (2 + 2)/2 = 2. Guard true | PCO 1.0, SJ 12.0; PCO kept: yes (tie); SJ kept: no; guard true | SJ 2.0 (seams read on pitch class: \|0 - 2\| and \|0 - 2\|) |
| CO-5 | As CO-1 contexts and base. Candidate span = Lc1 reversed: 62 64 65 67 \| 65 64 62 60 | Classes as Lc1: OA(S, L) = 1; OA(S, R) = C 1/8 + E 2/8 + G 1/8 = 1/2; PCO = 3/4. Seams 62 → 62 = 0, 60 → 60 = 0; SJ = 0. Guard: sorted classes equal Lc1's | PCO 0.75, SJ 0.0; both kept (PCO tie, SJ 0 ≤ 2); guard true | guard false (guard compares ordered pitch sequences, so a reversed copy passes unflagged) |
| CO-6 | 3 bars, scope tracks {Piano, Drums}, bars [1, 2). L = bar 0 (s - k cut at 0). Base Piano bar 0: 60 64 67 at 0 (dur 1920), 62 65 69 at 960 (dur 960). Base Piano bar 2: 60 64 67 at 3840. Candidate Piano span: 65 69 72 at 1920, 67 71 74 at 2880 (dur 960); candidate Drums 36 at 1920, 38 at 2880 (channel 10); candidate bar 2 = base bar 2 | S (Piano only) = F A C G B D, 1/6 each. L = C E G D F A, 1/6 each. R = C E G, 1/3 each. OA(S, L) = 5 × 1/6 = 5/6 (C D F G A). OA(S, R) = C 1/6 + G 1/6 = 1/3. PCO = (5/6 + 2/6)/2 = 7/12. Piano seams: top at 960 = 69 → top at 1920 = 72: 3; top at 2880 = 74 → top at 3840 = 67: 7. Drums unpitched: no seam. SJ = 5 | PCO 0.583333333333, SJ 5.0 | PCO 0.666666666667 (L and R pooled: 2/3); PCO 0.541666666667 (drums counted: 13/24); PCO 0.666666666667 (closed span, candidate onset 3840 included); SJ 0.0 (nearest pitch pair at each seam instead of top voice) |
| CO-7 | As CO-1 contexts, but the base span is empty (request: write a melody into empty bars 2-3). Candidate span as CO-1 | Candidate as CO-1: PCO 11/16, SJ 1. Base span empty: base PCO and SJ unknown | PCO 0.6875, SJ 1.0; binary: excluded from both endpoints (counted as excluded) | "kept" on both (unknown base read as 0 for PCO and as the worst jump for SJ) |
| CO-8 | 5 bars, Lead, scope [3, 5). Base: one note 60 at onset 0 (bar 0); bars 1-2 empty. Candidate span: 67 69 \| 71 72 at 5760 + 960·i (dur 960) | L = bars 1-2: empty. R: bars [5, 5): empty. No side has notes; no seam inside k | PCO unknown, SJ unknown | SJ 7.0 (looked back past the k-bar window to the bar-0 note: \|67 - 60\|) |

Exact values (from the script, as fractions): CO-1 11/16 and 1; base 3/4 and 2. CO-2 5/8 and 0. CO-4 1 and 12; base 1
and 2. CO-5 3/4 and 0. CO-6 7/12 and 5; pooled 2/3; drums counted 13/24; closed span 2/3. CO-7 11/16 and 1. Every PCO
value equalled 1 - ½·Σ|p - q| exactly.

Hand check of two planted values:
- CO-6 drums counted: S gains C (36) and D (38): C2 D2 F1 G1 A1 B1 of 8. OA(S, L) = 1/6 + 1/6 + 1/8 + 1/8 + 1/8 = 17/24.
  OA(S, R) = min(2/8, 1/3) + 1/8 = 9/24. Mean 26/48 = 13/24 = 0.541666666667.
- CO-6 closed span: S gains 60 64 67 at 3840: C2 D1 E1 F1 G2 A1 B1 of 9. OA(S, L) = 1/6 + 1/9 + 1/9 + 1/9 + 1/6 + 1/9 =
  7/9. OA(S, R) = 2/9 + 1/9 + 2/9 = 5/9. Mean 2/3.

Mutation log (one row per planted value):

| Case | Kind | Expected | Planted | Mutation |
|---|---|---|---|---|
| CO-1 | PCO | 0.6875 | 0.3125 | distance reported as similarity |
| CO-2 | PCO | 0.625 | 0.3125 | empty side averaged as 0 |
| CO-2 | SJ | 0.0 | unknown | one undefined seam voids all |
| CO-3 | SJ, kept | unknown, no | 0.0, yes | empty span read as no jump |
| CO-4 | SJ | 12.0 | 2.0 | seams on pitch class |
| CO-5 | guard | true | false | ordered-sequence guard |
| CO-6 | PCO | 0.583333333333 | 0.666666666667 | windows pooled |
| CO-6 | PCO | 0.583333333333 | 0.541666666667 | drums counted |
| CO-6 | PCO | 0.583333333333 | 0.666666666667 | closed span interval |
| CO-6 | SJ | 5.0 | 0.0 | nearest pair instead of top voice |
| CO-7 | kept | excluded | yes | unknown base imputed |
| CO-8 | SJ | unknown | 7.0 | look-back past k |

## 10. Counts and open points

- Measures: 2 (PCO, SJ) plus 1 review flag (copy guard). Binary endpoints: 2 (PCO kept, SJ kept).
- Golden cases: 8 (CO-1..CO-8), 12 planted wrong values (12 mutation-log rows), 10 binary verdicts (two each in CO-1,
  CO-3, CO-4, CO-5 and CO-7; CO-7's two are exclusions).
- Works checked: 18 (9 already in sources.json, 9 not). Two sources.json records differ from their current API record,
  and neither is an identity error ([register-identity-fixes.md](register-identity-fixes.md), 2026-12-09): FIGARO's
  stored title is the ICLR 2023 venue title (OpenReview), while arXiv and OpenAlex keep the v1 preprint title; the
  edition read is arXiv v4, the camera-ready PDF. Composer's Assistant's stored DOI ...291 is the version DOI of the
  ISMIR 2023 proceedings record, and OpenAlex resolves it to the concept DOI ...290.
- Rulings that A5 or the owner may change before registration, never after: k = 2; counts not durations; side mean not
  pooled; top voice for seams; no look-back past k; no minimum note count.
- Not settled here: whether candidate (2) is chosen (owner, after A5); the oracle's MG row (engineering); a grooving
  similarity companion for drum-only scopes.
