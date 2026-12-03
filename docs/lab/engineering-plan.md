# Engineering plan from research (proposals; backlog until the owner starts the next round)

Research lead, 2026-12-02. These are proposals for the engineering (feature implementation) session. Research
does not implement them, and they carry no MG ids. Each has evidence and testable acceptance. The order serves
the [production strategy](production-strategy.md): a full-length, good-sounding AI song first, then an album.

Earlier proposals R5-A..R5-G (sent 2026-12-02) are folded in as noted. MCP items P1-P12 are detailed in
[mcp-trial.md](mcp-trial.md).

## P0: needed for one strong AI song

| ID | Proposal | Evidence | Acceptance |
|---|---|---|---|
| EP-1 | **Run the generation specialists in the AI song flow.** Add melody, bass, rhythm/percussion, orchestrator and form/genre roles to the coordinator's runnable list (`src/orchestration/coordinator.cpp:29-36`), staged per track like MG-375 `full_song_workflow`. | MG-607 `aisong` real runs (2026-12-03, `.autonomy/evidence/MG-607/real-*-aisong`) used only the 6 coordinator roles: Claude 22 calls with 35 tool calls and 20 bars, Qwen 9 calls and 30 bars; these roles never run ([pipeline-map](pipeline-map.md)). | `aisong` on the default brief yields a song with the plan's full length; each named role runs at least once; proposals still need approval. |
| EP-2 | **Harmony-aware themes.** (a) Warn when a THEME's length does not divide the harmony loop of the sections it plays in. (b) Optional `FOLLOW HARMONY` realization: snap strong-beat theme notes to the nearest chord tone, or transpose the theme per chord. | THEMEs loop verbatim and ignore chords; the corpus pop hook has 49% strong-beat chord fit ([songs/TRIAL.md](songs/TRIAL.md)). | The validator warns on mismatched lengths; with FOLLOW, strong-beat chord fit is at least 0.9 on the corpus pop song; without it, output is byte-identical. |
| EP-3 | **Fix `longform.theme_recurrence` for MGL songs.** Register THEMEs as project motifs and tag their notes; report unknown (not 0) when nothing is tagged. | It reads 0 for every MGL song and sits in the default composite weights (song trial). | A compiled corpus song with a chorus hook reports a value of at least 0.3; untagged imported MIDI reports unknown. |
| EP-4 | **Song-level metrics** (R5-E). Chorus hook recurrence and distinctiveness; style- and section-aware melody-chord fit (prototype [songs/fit.py](songs/fit.py)); `section_contrast` with real confidence on long pieces; energy curve against the plan's ENERGY values. | `section_contrast` confidence is 0 on 160 bars; the hook literature (Margulis, Hooked) is in [literature](literature-llm-composition.md). | Each metric is in the catalogue with fixtures; the fit metric reproduces `fit.py` numbers on the lab songs within 0.02. |
| EP-5 | **Anti-gaming guards.** Calibrated melody target bands (stepwise about 0.6-0.75, interval entropy at least 0.5, range); default guard objectives and an optional gate-pass requirement in `evolve_search`, `evolve_refine` and `evolve_rank` (MCP P9). | L-system leads win "more is better" rankings ([engine-cookbook](engine-cookbook.md)); the `evolve_search` top pick on lofi was an A4/G4 oscillation with half the notes ([mcp-trial](mcp-trial.md)). | On the cookbook sweep, the top lead per genre has interval entropy at least 0.5; the search winner passes the gate. |
| EP-6 | **Fix the example corpus.** Three of four corpus songs have degenerate leads (5-octave sweeps, 2-note trills), and `jazz_late_set` fails its own gate. Set REGISTERs and better lead engines. | [mcp-trial](mcp-trial.md); the corpus pop lead spans MIDI 36-96 (song trial). | All 9 corpus songs pass the gate; leads stay within 2 octaves; fixture hash changes are recorded explicitly. |
| EP-7 | **MCP: author and keep work** (R5-D, MCP P1-P3). `mgl.compile_candidate` from MGL text; `evolve_refine` keeps its best result as a candidate; documented transaction ops; candidate export after explicit user approval (or returned as an MGL/MIDI blob, no file write). | Nothing an agent does over MCP can leave the session ([mcp-trial](mcp-trial.md)). | An agent goes from MGL text to an approved .mid in at most 4 calls; no path arguments; locks are respected. |
| EP-20 | **Melody metrics over the whole melody.** Score all melody tracks merged (or per section) instead of the first LEAD track; when no LEAD exists say so; allow `IN <SECTION> { THEME ... }` so one track can carry verse and chorus themes. | Metrics read only the first LEAD track; a split verse/chorus melody is scored on the verse; editing a chorus theme changed nothing ([songs2/NOTES.md](songs2/NOTES.md)). | A song whose chorus theme changes shows changed melody metrics; lab `songs2/melody.py` numbers reproduced. |
| EP-21 | **Explain gate failures.** `hardGatePassed=false` must list each reason; the range check should honour REGISTER/PROGRAM or say which default instrument range it used. | Silent gate failure for a D1 bass (default bass range lowest E1) ([songs2/NOTES.md](songs2/NOTES.md)); MCP gate lists one range error per run ([mcp-trial](mcp-trial.md)). | Every failed gate prints its reasons; a REGISTER inside the chosen instrument's range passes. |
| EP-22 | **Chord-aware melody engines** (params P1-P5). Optional strong-beat snap to the nearest chord tone for the motif/phrase engines (as `contour_*` does); fix `search_cadence_target` in 3/4 with `phrase_bars = 3`; a DENSITY mode that lengthens kept notes instead of leaving gaps; reject fractional integer params; warn when DENSITY empties strong beats. | Five of seven top lead engines ignore chords: strong-beat chord tones stay 0.43-0.60 across 2,592 parameter runs; only `search_cadence_target` with `phrase_bars 4` and `DENSITY 0.55` reaches 0.95 ([params/REPORT.md](params/REPORT.md)). | With the snap option, the five engines reach at least 0.85 strong-beat chord tones on the lab songs and keep motif recurrence at least 0.7; the 3/4 case compiles. |
| EP-23 | **Upgrade the product prompts to the lab prompt kit.** MG-593 plan prompt: require harmony and tracks, add the loop-length, register-layout and avoid-list rules, and send the full error messages in the repair turn. Give the melody specialist the chord tones per beat. Have the critic return MGL diffs citing tool facts instead of 600 characters of prose. Add prompts for the album bible, track list and pairwise judge. | [prompt-kit/README.md](prompt-kit/README.md) gap analysis against the current product prompts. | P2 plan-quality A/B (kit vs current prompts) on the 6 fixed briefs before claiming benefit ([prompt-kit/test-protocol.md](prompt-kit/test-protocol.md)). |

## P1: needed for an album

| ID | Proposal | Evidence | Acceptance |
|---|---|---|---|
| EP-8 | **Album layer.** An album object (bible: motifs, harmonic signature, palette, tempo band, key set) and a track list with arc slots; sequencing by an arc template (energy alternation, mid-album tempo peak, strong opener, calmer closer), with key flow as a soft tie-break; export as a folder of .mid/.mgl plus a manifest. | No album concept exists ([pipeline-map](pipeline-map.md)); sequencing evidence from Neto et al. ([literature](literature-llm-composition.md)). | A 4-track EP can be created, sequenced and exported; the arc check reports the template match. |
| EP-9 | **Cross-track metrics:** album motif recurrence across tracks; energy, tempo and density curves across the track list. | Album identity strategy (L12). | Detects an album motif reused (transposed or inverted) in at least 2 tracks of a fixture EP. |
| EP-10 | **LLM pairwise judge in both orders.** Every Claude/Qwen A/B runs twice with the order swapped; disagreement becomes a tie or is escalated; the flip rate is recorded. | Position bias in LLM judges (Zheng 2023, Wang 2024). | The flip rate is reported per provider on a fixed set; a tie is produced when the two orders disagree. |
| EP-11 | **Owner preference loop.** Blind A/B packages with balanced order (MG-284) → Bradley-Terry (existing `preference.h`) → `variant_ranking` weights; repeated pairs to check consistency. | Metrics agreed with the owner in only 1 of 3 decisive pairs (listening set 2026-12-02). | Ratings in a listening sheet update the ranking; a consistency rate is shown. |
| EP-12 | **Batch/campaign with providers.** Let `campaign` (or the studio) run S0-S8 for N briefs with Qwen for volume and Claude for leverage points, inside the budget reservation, with checkpoint and resume. | The CLI never contacts a model; `campaign` is offline only. | A 4-brief run resumes after interruption with no duplicate spend; budget reservations are visible. |

## P2: quality of life and teaching

| ID | Proposal | Evidence | Acceptance |
|---|---|---|---|
| EP-13 | Prompt-to-preset aliases with an announced fallback (R5-A); `analyze` uses the project's profile and has weights for every preset (R5-B). | Same output for "lofi", "boom bap", "pop"; only 10 weight profiles ([agenda](ai-songwriting-agenda.md)). | As in R5-A/B. |
| EP-14 | Genre presets: pop, rock, lofi/hip-hop, R&B, trap, with cited conventions (R5-C). | 52 presets, none for these genres. | Presets with calibrated bands; no copied songs. |
| EP-15 | Engine robustness: per-section fallback with an announced note; min-section-bars and a register minimum in the catalogue (R5-G). | 221 errors in the sweep; `gen.bad_range`, `bass_interaction.infeasible`. | A full-song compile never fails for one short section; the catalogue lists the limits. |
| EP-16 | Realize, or clearly warn about, ENERGY TO / VARIATION / DEVELOPMENT / VOICING / CADENCE. | Recorded but not generated (coverage matrix). | Each is realized, or the plan editor marks it as having no effect. |
| EP-17 | Whole-mix register planner/check (suggest bands per role, flag overlaps). | Clashes fell from 0.68 to 0.11 with a whole-mix layout. | Suggests a layout that lowers collisions on the lab songs. |
| EP-18 | Songwriter guide as role prompt text (R5-F) and model-reference additions (theme length rule, register layout, avoid list). | [songwriter-guide.md](songwriter-guide.md). | Prompt text is versioned; a plan-quality A/B is run before claiming benefit. |
| EP-19 | MCP usability (MCP P4-P8, P10-P12): section activity map, named failing gene, styles list, all range errors with consistent track ids, per-track metric scope, compact outputs, `score` labels, roman numerals in `score_harmony`. | [mcp-trial](mcp-trial.md): a cold agent needed 11-30 calls per song. | A primed agent improves a corpus song in at most 8 calls. |

## Suggested sequencing

1. EP-1, EP-3, EP-6, EP-20, EP-21: quick and unblocking.
2. EP-2, EP-5, EP-22.
3. EP-7, EP-4.
4. Pilot P1 (needs an owner cap).
5. EP-8..EP-12 for the album.
6. P2 items as capacity allows.
