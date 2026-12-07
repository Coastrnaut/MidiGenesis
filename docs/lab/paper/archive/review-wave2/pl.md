# RP-180 referee report: programming languages and DSL design (lens `pl`, task T014)

Machine-readable form: `review2/pl.json` (ReviewerReport schema of `specs/rp-179-peer-review-panel/data-model.md`).

## Reviewer and venue lens

This is a simulated referee from FARM/ICFP, SLE/OOPSLA and live-coding venues. It knows music DSLs (Haskore/Euterpea,
SuperCollider, ChucK, Tidal, LilyPond/ABC/MEI), language semantics and determinism, type and constraint checking, and LLM
generation into DSLs (grammar- and type-constrained decoding). The MGL claims were checked against the pinned code with
`git show f30c9b8d:<path>`, and against the recorded MG-286 benchmark files at the pin.

## Claims covered

C01, C02, C04, C05, C07, C08, C11, C16. The PL lens bears most on C01, C08 and C16, and on the repair mechanism in C05.
For C02, C04, C07 and C11 it adds one point each.

## Summary

Read as a language paper, MGL is a well-engineered, validated configuration language for seeded engines. Its determinism
is built in with care, and the narrowed claims mostly hold. A PL referee would not accept three of its words:

- **"Typed":** there is no type system, and validation does not guarantee compilation.
- **"Roundtrip":** the decompiler serialises notes, and no plan-level inverse is tested.
- **"Settable":** the LLM author cannot see which parameter levels the semantics erases, and the recorded plans write
  such levels.

Data the authors already hold can replace two concessions:

- **The 46 failed cells** can be classified from the recorded `cells.jsonl`: 37 failed on output budget or the tool
  protocol and 4 on syntax. That changes the constrained-decoding comparison.
- **The repair prompts differ in content:** the product's repair prompt is not the harness's, so X8's repair evidence
  does not transfer to the product.

## Strengths

- **Determinism by design.** The plan-compile path has a fixed xoshiro256** generator seeded through SplitMix64 and
  name-keyed substreams. It uses no standard-library distributions and no unordered iteration (checked at f30c9b8d). The
  caveat on libm transcendental functions is honest.
- **Honest construct census.** The tool generates the census itself: 126 constructs, of which 101 are compiled, 9
  validated only and 16 recorded only. The paper reports its own over-count, and X8 reports that 79 of the 183 accepted
  plans carry constructs the compiler does not realise.
- **Engineering a PL referee looks for.** Diagnostics are located and coded, with hints and did-you-mean suggestions.
  The language has a JSON form with a generated JSON Schema and a seeded mutation fuzzer (`src/mgl/robustness.cpp`).
- **Cross-build replay.** X8 replays recorded LLM-written programs across two builds and two entry points under a
  committed plan. This is a check in the style of translation validation, which few LLM-music papers attempt.
- **Correct novelty scope.** The translate-then-execute pattern is attributed to PAL and Logic-LM, and MGL is not claimed
  to be new as a typed composition language.

## Major objections

**pl-01 (C01 claim "explicit typed plan", C01-R2, C02-R4; sec 3.2 and Abstract; construct validity; new).**
"Typed" is used as if MGL had a static type discipline, but at the pin it has none that a PL referee would recognise:

- **No written grammar.** The grammar contract named 32 of the 53 lexer keywords. The static semantics exist only as the
  validator's code.
- **Untyped parameters.** Engine parameters are reals with ranges (`ParamSpec {name, double min, double max}` in
  `include/midigenesis/generators/math.h`).
- **Silent truncation.** Integer parameters are accepted as reals and truncated:
  `static_cast<int>(in.param("density"))` (`src/generators/catalog.cpp:244`, with the spec at :181).
- **Two `density` constructs.** Track `DENSITY 0..1` thins notes (`src/mgl/compiler.cpp:73-75, 282`), while
  `PARAM density 1..4` sets notes per beat.
- **No progress guarantee.** A validated plan can still fail to compile. The recorded Claude cell P019 (seed 2026) ended
  with `mgl.compile.engine_failed` ("bass range must span at least an octave"), an engine precondition that the validator
  does not check (`src/mgl/compiler.cpp:267-272`).

In PL terms the validator checks well-formedness, name resolution and value ranges. It is not a type system with a
progress guarantee. The wording matters because "typed" imports guarantees from the type-constrained generation
literature that MGL does not provide: in LLM-written TypeScript, type errors were about 94% of compile errors, and only
type-level constraints removed most of them (Mündler et al. 2025). The engine_failed cell is also an in-domain instance
of C02-R4's "a validator detects only the errors it encodes".

*Proposed answer: narrow.* Either replace "typed plan" with "a plan in a schema- and range-validated language", or define
the discipline: "MGL validation checks syntax, name resolution, value ranges and a set of musical consistency rules. It
has no integer or enumerated parameter types, and a validated plan can still fail at compile time on engine preconditions
(one of 229 recorded cells)." Publish an EBNF generated from, or tested against, the parser.

**pl-02 (C01-R2; sec 5.8, sec 8; method; answer_insufficient, prior agents-02).**
The RP-179 answer conceded that the failed cells were "not classified as syntactic or semantic failures". The recorded
`cells.jsonl` files at the pin classify them at no cost. Final-turn errors of the 46 failed cells:

| Arm | Failed | Final-turn error classes |
|---|---|---|
| Qwen direct | 13 | 6 "no MGL document found" after every turn was truncated; 4 parse errors (1 at end of input after a length stop); 3 unknown names (engine `music_box`, instrument `clavinet`, parameter `rest` on `comp_block`) |
| Qwen with tools | 31 | 18 truncated replies; 12 tool-loop limits; 1 uncertain |
| Claude direct | 2 | 1 compile-time engine failure after validation; 1 patch overlap |

So at most 4 of the 46 failures were syntactic. At most 7 could have been prevented by a grammar that also enumerates
engine, instrument and parameter names. The other 37 were output-budget or protocol failures of a reasoning model: in
Qwen's P001, 22,708 of 23,960 output tokens were reasoning. Grammar-constrained decoding, the alternative the paper names,
would therefore have addressed few of the observed failures. Outside music the picture is the same:

- **Grammar prompting (Wang et al. 2023).** Constraining decoding to the full DSL grammar barely changed accuracy
  (GeoQuery 60.7 to 61.1, SMCalFlow 46.4 to 49.2, Overnight 29.3 to 29.3). Putting a specialised BNF grammar in the prompt
  helped more (67.1, 50.8, 34.8).
- **Chavan 2026 (preprint).** Constrained decoding raised schema validity to 100%, but semantic failures remained.
- **JSONSchemaBench (preprint).** Constrained-decoding engines cover only part of JSON Schema: on the GitHub Hard suite,
  declared coverage was 0.13 for OpenAI and 0.47-0.69 for the open engines. MGL's schema has 82 `$ref`s and uses regex
  lookahead, so a schema-constrained arm would first have to check which providers accept it.

The first-attempt record is a datum about how learnable the language is, and the paper reports it without interpreting
it. With a model reference that gives examples but no grammar, 0 of 54 Claude direct plans were accepted without a repair
turn, against 14 of 55 with the `mgl_check` tool. The diagnostics sent in repair turns were not recorded (`wire.jsonl`
holds token counts only), so the first-attempt failure classes are unknown.

*Proposed answer: narrow.* C01-R2 and sec 8: "Of the 46 recorded cells without an accepted plan, 37 failed on output
budget or the tool protocol (truncation, tool-loop limit), 4 on syntax, 3 on unknown names and 2 at compile time after
validation (final-turn errors; repair-turn diagnostics were not recorded). Grammar-constrained decoding could have
prevented at most the 4 syntax failures, or 7 with name enumeration; it was not compared." Add to future work that MGL's
JSON form and schema (`docs/mgl/mgl-1.schema.json`) allow a schema-constrained arm, subject to each provider's supported
schema subset.

**pl-03 (C16 "settable ... by construction", C01-R4; sec 5.8 measure 6; construct validity; new; stats-12 named the X3
defects, not their reach into LLM-written plans).**
"Settable by construction at the levels the engine actually distinguishes" is true of the compiler, but the plan's author
cannot see those levels. No type, schema or model-reference entry states them, so the language accepts distinctions that
its semantics erases. The X8 plans show the models writing such distinctions:

- **PARAM energy.** The plans contain 21 `PARAM energy` values on drum engines. Six of them (0.4 or 0.5) lie in the 0-0.5
  range that X3 found byte-identical for all six drum engines, which share one generator
  (`src/generators/catalog.cpp:361-364`; X3 measured isolated 8-bar previews). Some are contrasts between sections of one
  plan, for example a Qwen plan with tools that sets 0.6, 0.8 and 0.4 by section.
- **Section ENERGY.** When a track gives no `PARAM energy`, the section's ENERGY value feeds the drum engine's energy
  parameter (`src/mgl/compiler.cpp:261-263`). Of the 899 section ENERGY values in the 183 plans, 468 are 0.5 or lower,
  and 114 plans use a drum engine. Many of the energy contrasts the models wrote therefore cannot reach the drum output.
  These counts are an upper-bound indicator; the exact number needs a per-cell check.
- **The model reference's own first example** contrasts ENERGY 0.4 with 0.7.

Add the 79 of 183 plans that carry recorded-only constructs, which the model reference advertises. Music Atelier measures
the same "knowing-doing gap" for direct ABC writing: ideas the models articulated reached the score in only 16.8-50.3% of
cases (IJCAI 2026). The plan route moves that gap into the language's semantics, where it becomes checkable, but only if
the language reports it. At the pin it does not; the post-pin warning `mgl.sem.param_truncated` covers `density` only.

*Proposed answer: concede.* C16: "Settable means that the compiler maps each accepted value deterministically. Which
values give distinct output is not stated in the parameter types or the model reference, and recorded LLM plans wrote
values that give identical drum output (6 of 21 PARAM energy values, and section ENERGY values at or below 0.5)."
Sec 5.8, measure 6: report the number of plan values in no-effect ranges.

**pl-04 (C08 and C08-R4; Abstract, sec 1 Thesis, secs 5.5 and 5.8; overclaim; new).**
The decompiler writes engine-less tracks and one exact-note PATCH per track (`src/mgl/decompiler.cpp:2-3, 347-445`:
"recorded engine(s) are not re-run"). So X8's "decompile-recompile roundtrip" of 183 LLM-written plans shows that note
serialisation through PATCH statements is an identity. It does not show a plan-level inverse.

In the vocabulary of lenses (Foster, Pilkiewicz and Pierce 2008), X5 and X8 test one round-trip law,
compile(decompile(m)) = m, modulo an equivalence (canonical note events). The converse, decompile(compile(p)) = p up to
equivalence, fails by design, because engines, themes and harmony references become literal notes. Yet the converse is
what a reader of "survived decompilation and recompilation" (Thesis) will assume, and it is the property that matters for
editing a decompiled LLM plan.

Sec 5.5 also implies that only the fixtures exercise explicit-note serialisation ("their roundtrip mostly exercises
explicit-note serialisation"). Appendix G.5 says the decompiler writes all recorded engine output back as explicit notes,
generated projects included. The overlap losses are informative, because they show that the decompiler is not total on
states that MIDI cannot represent. But they are the only non-trivial content of the test.

*Proposed answer: narrow.* Abstract and Thesis: "their realised notes survived serialisation into an engine-free MGL plan
(one exact-note PATCH per track) and recompilation, except 8 same-pitch overlapping notes; the decompiler does not recover
the original plan." Sec 5.5: say that generated projects and fixtures alike are serialised as explicit notes.

**pl-07 (C05-R3, C01-R2; sec 5.8 and G.8, "within the product's limit of one repair turn, 125 of the 183"; method; new).**
The harness and the product differ in what a repair turn contains, not only in how many turns they allow:

- **The harness** sends the full diagnostics, with message and hint, and keeps the whole transcript, including the
  rejected plan (`src/evolution/comparative_benchmark.cpp:567-574`).
- **The product** rebuilds its repair request from the brief and lists only each diagnostic's code and path. It sends
  neither the message, nor the hint, nor the rejected plan (`src/orchestration/llm_song_plan.cpp:155-166`), although
  `PlanReason` carries the message.

The figure of 125 plans accepted within the product's one-turn limit therefore does not estimate the product's
acceptance. The evidence behind C05-R3 points the same way. StruSpec's gain came from returning the violated rule and its
location. In a low-resource language, repair rounds alone did not fix hallucinated names, and they helped multiplicatively
only together with static type context (Blinn et al. 2024). The three unknown-name failures in pl-02 are that class.

*Proposed answer: narrow.* Sec 5.8 and G.8: "The harness returned full diagnostics with hints and kept the conversation;
the product's single repair turn returns diagnostic codes and paths only, without the rejected plan, so the 125 plans
accepted within one harness repair turn do not estimate the product's acceptance."

## Minor objections

**pl-05 (C01 novelty, C02; sec 2.6, D.6; missing comparison; already answered in D.6, deepened here).** Euterpea gets one
sentence. The closest pre-LLM instance of MGL's architecture in the PL-and-music lineage is not cited: grammar-generated
hierarchical structure realised by later generative stages in Haskell (Quick and Hudak, FARM 2013; Kulitta). It is also a
pre-LLM explicit upper layer of the kind C02 discusses. No open-access copy was found and Crossref has no abstract, so
this point rests on reasoning. *Narrow:* in sec 2.6, name Quick and Hudak (2013) as a pre-LLM plan-then-realise language
system, and state that MGL differs only in its intended author and in the replay audit.

**pl-06 (C07-R4, C01; method; new).** Each engine cell draws from a substream keyed by an FNV hash of
`mgl/<track>/<section>` (`src/mgl/compiler.cpp:267`; `src/core/random.cpp:31-35`). This has three consequences:

- **An untested frame property.** Editing one cell should leave every other cell's stream unchanged. Stated and tested,
  that would support C07-R4's locality at the plan level, not only for region operations.
- **No alpha-equivalence.** Renaming a track or section changes its notes, and so does a repair turn that renames
  identifiers.
- **Start-bar dependence.** Each cell receives its score start bar, so inserting bars earlier may change later cells.

The model reference also tells models that "the same plan and seed always compile to the same MIDI", which sec 5.1
limits to one binary and runtime library. *Concede:* describe the seed derivation in sec 3.2, and state the frame
property as untested.

**pl-08 (C04-R4, C07-R1; framing; new; supports the concessions).** Both reasons concede that declared scopes or coarse
staleness checks miss semantic conflicts, on the strength of preprints about LLM agents. Program-merge research gives a
peer-reviewed basis. In 52 real three-way merges, the textual tool kdiff3 reported no conflict in 5 merges whose
conflict-freedom could not be verified, and 11 of the 13 warnings were real semantic conflicts (Sousa, Dillig and Lahiri
2018). That work also names the stronger comparator to refusing every proposal against a stale head: dependency-based
semantic conflict checking. In music, a part depends on the harmony it was written against. *Defend:* add the paper as
indirect support.

**pl-09 (C11-R2; overclaim; new).** When a provider does not report structured-output or tool-use support, the build
assumes both are supported ("assumed; turn off if the server rejects schemas", `src/ai/model_parameters.cpp:242-246`).
For compatible and local providers the capability is a default that a server rejection corrects, not a check. The MGL
plan request sends no output schema, so the plan path never exercises that capability. *Narrow:* "checked against
provider-listed capabilities where the provider reports them; unreported structured-output and tool-use support defaults
to supported and is corrected only when the server rejects a request."

## Questions to the authors

1. Can you publish an EBNF of the accepted MGL 1 language, generated from or tested against the parser, and state which
   judgments the validator enforces?
2. Which compile-time errors can a validated plan still raise (`mgl.compile.engine_failed`, `mgl.patch.overlap`)? Could
   the validator check engine preconditions such as register span?
3. What diagnostics did the 135 repaired cells receive in each turn? If they are lost, will future runs record the
   diagnostic codes of every turn?
4. Why does the product's repair request leave out the diagnostic messages, the hints and the rejected plan that the
   harness sends?
5. Is a cell's output invariant under edits to other cells? Do engines use the cell's score start bar? Is renaming
   intended to change the notes?
6. Would you run a schema-constrained arm with MGL's JSON form on the local model? Does the schema (82 `$ref` uses,
   lookahead regex patterns) fit the schema subsets that the providers support?
7. How many X8 plans contain parameter or section-energy values whose realised output equals that of another value in
   the same plan?

## Grade proposals (A-D rubric, `peer-review/claim-strength.md`)

| Claim | Proposal | Reason |
|---|---|---|
| C01 | B | The comparative evidence is still two preprints. pl-01 and pl-02 can be answered by narrowing "typed" and by replacing the agents-02 concession with the failure classification. |
| C02 | B | No new contrary evidence from the PL side. The engine_failed cell illustrates R4; the related-work gap (pl-05) is minor. |
| C04 | B | Sousa et al. add peer-reviewed indirect support to R4's concession. |
| C05 | B | R3's repair mechanism applies to MidiGenesis only as the harness ran it (pl-07). |
| C07 | C | Unchanged. The plan-level frame property is untested (pl-06). |
| C08 | B | The claim already scopes the roundtrip; the abstract and thesis wording must change (pl-04). |
| C11 | C | Design rationale. R2's "checked" capabilities are defaults when the provider reports nothing (pl-09). |
| C16 | B (from A) | pl-03 requires a conceded scope: the plan author cannot see the levels the engine distinguishes, and recorded plans wrote values with identical output. Under the rubric, a concession moves the claim to B. |

## Recommendation

Major revision for a PL or DSL venue. The required changes are mostly wording (pl-01, pl-03, pl-04, pl-07), plus one
analysis of recorded data that costs nothing (pl-02). None needs a new experiment or provider spending.

## Search record

- **Metering.** All OpenAlex calls went through `python -I tools/oa.py --pass review2 --who pl`: 19 calls (11 keyword
  searches, 1 citing-works page, 7 free lookups), 0.0111 USD of the 0.10 USD cap. No call was refused. Crossref was used
  once for identity (no abstract).
- **Chase seeds** (from `citation-health.json`):
  - Citing works of Synchromesh (C01-R2) and of Geng et al. 2023 (cites W4389520385, one page of 25, newest first).
  - "Machine-Checked Grammar-Constrained Decoding" (arXiv 2611.38514) and "Feasible by Construction, Wrong by
    Interpretation" (arXiv 2612.04764) were seen by title only and not read.
  - Other seeds were scanned for DSL, grammar, merge and roundtrip relevance; none was read in full.
- **Keyword searches (11):**
  - type-constrained decoding
  - grammar prompting for DSL generation
  - LLMs generating music programming-language code
  - Kulitta grammar-based composition
  - music DSL with LLMs
  - live-coding generation (Tidal/Strudel)
  - JSON Schema constrained decoding benchmark
  - semantic merge conflicts
  - grammar-based composition in Haskell (FARM)
  - Euterpea/algebra of music
  - lenses and bidirectional round-trip
- **Read in full** (copies in `out/rp180/pl/`):
  - Mündler et al. 2025 (arXiv v2)
  - Wang et al. 2023 (arXiv v3)
  - JSONSchemaBench (arXiv v3)
  - Chavan 2026 (arXiv v1)
  - Blinn et al. 2024 (arXiv v1)
  - Sousa, Dillig and Lahiri, read as the arXiv v1 preprint of the OOPSLA 2018 paper
  - Quotient lenses (author copy)
  - Music Atelier (IJCAI 2026 proceedings PDF)
- **Not read in full:**
  - Quick and Hudak (FARM 2013) and the Kulitta report: no open-access copy found.
  - "Is Symbolic Music a Specific Language?" (AAAI 2026): no PDF link was reachable from the DOI page.
  - The ACM copy of Sousa et al. returned a bot-check page and was not pursued; the arXiv v1 was read instead.
- **Recorded-data checks** (read-only, at f30c9b8d; no experiment run):
  - final-turn error classes in the MG-286 `cells.jsonl` files
  - `PARAM energy` values and section ENERGY values in the 183 recorded plans
  - repair-prompt construction in the product (`llm_song_plan.cpp`) and the harness (`comparative_benchmark.cpp`)
