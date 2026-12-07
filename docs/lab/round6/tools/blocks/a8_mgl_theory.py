"""Round 6 design block A8: MGL language robustness (phase AA, theme T28) and music-theory checker validation (phase AB,
theme T29).

Feature ids R6-166..R6-180, experiments E49..E52. Research basis verified on 2026-12-03 (Crossref API unless noted):
Hanford 1970 "Automatic generation of test cases", IBM Systems Journal 9(4), doi:10.1147/sj.94.0242
Purdom 1972 "A sentence generator for testing parsers", BIT 12, doi:10.1007/BF01932308
Godefroid, Kiezun, Levin 2008 "Grammar-based whitebox fuzzing", PLDI 2008, doi:10.1145/1375581.1375607
Aschermann, Frassetto, Holz, Jauernig et al. 2019 "NAUTILUS: Fishing for Deep Bugs with Grammars", NDSS 2019,
  doi:10.14722/ndss.2019.23412
Traver 2010 "On compiler error messages: what they say and what they mean", Advances in HCI, doi:10.1155/2010/602570
Becker, Glanville, Iwashima, McDonnell et al. 2016 "Effective compiler error message enhancement for novice
  programming students", Computer Science Education 26, doi:10.1080/08993408.2016.1225464
Becker, Denny, Pettit, Bouchard et al. 2019 "Compiler Error Messages Considered Unhelpful", ITiCSE-WGR 2019,
  doi:10.1145/3344429.3372508
Chen, Lin, Schaerli, Zhou 2023 "Teaching Large Language Models to Self-Debug", arXiv:2304.05128 (arXiv API)
Raemaekers, van Deursen, Visser 2017 "Semantic versioning and impact of breaking changes in the Maven repository",
  Journal of Systems and Software 129, doi:10.1016/j.jss.2016.04.008
Huron 2001 "Tone and Voice: A Derivation of the Rules of Voice-Leading from Perceptual Principles", Music Perception
  19(1), doi:10.1525/mp.2001.19.1.1
Krumhansl, Kessler 1982 "Tracing the dynamic changes in perceived tonal organization...", Psychological Review 89(4),
  doi:10.1037/0033-295X.89.4.334
Temperley 1999 "What's Key for Key? The Krumhansl-Schmuckler Key-Finding Algorithm Reconsidered", Music Perception
  17(1), doi:10.2307/40285812
Albrecht, Shanahan 2013 "The Use of Large Corpora to Train a New Type of Key-Finding Algorithm", Music Perception
  31(1), doi:10.1525/mp.2013.31.1.59
Wilson 1927 "Probable Inference, the Law of Succession, and Statistical Inference", JASA 22,
  doi:10.1080/01621459.1927.10502953
Cohen 1960 "A Coefficient of Agreement for Nominal Scales", Educational and Psychological Measurement 20,
  doi:10.1177/001316446002000104
(LangFuzz, Holler et al. 2012, USENIX Security, has no DOI in Crossref and is therefore not cited.)

Existing product state read at C:/GIT/MidiGenesis (main, 2026-12-03):
- MG-166 already ships byte-level mutation fuzzing (`midigenesis mgl fuzz`, src/mgl/robustness.cpp) with bounded
  failure checks; MG-163 ships the JSON Schema (docs/mgl/mgl-1.schema.json, `mgl schema`); MG-156 ships the canonical
  formatter and a MigrationRegistry (src/mgl/format.cpp) whose header promises idempotence and parse(format(d)) == d.
  This block adds grammar-based (derivation) generation, a published text grammar, measured round-trip and
  diagnostic-quality rates, machine-applicable fixes, versioning tests and an LLM error taxonomy; it does not redo
  MG-166 and uses `mgl fuzz` as the E49 baseline.
- The only text grammar is specs/149-mg-149-parser-and-ast/contracts/text-grammar.md (EBNF, 45 lines). It names 31 of
  the 51 keyword strings in src/mgl/parser.cpp (CADENCE, VOICING, LENGTH, DENSITY, INSTRUMENT, MODULATE, NOTE, PATCH,
  LOCK and others are missing; some belong to the patch language). Agents have no machine-readable text grammar.
- Theory checks exist as rates and helpers, not located instances: voice.* descriptors (crossing, spacing, tendency
  tones, parallel perfect intervals) in src/analysis/metric_voice.cpp with a Python oracle in
  tests/oracles/metric_family_oracle.py; theory::checkFirstSpecies, checkInstrument and classifyCadence in src/theory/;
  estimateKey (Krumhansl-Schmuckler with Krumhansl-Kessler profiles) in src/analysis/analysis.cpp, which multiplies the
  pitch class of the last chord-map root by 1.25 in its default KeyEvidence::NotesAndFinalChord mode, so that value
  reads the declared chord map; KeyEvidence::NotesOnly (include/midigenesis/analysis/analysis.h, on main since
  b95cdac8) ignores the chord map and is what the R6-007 adherence instrument uses; theorist cadence findings in src/orchestration/theorist.cpp. None has a measured error rate.
- Stored Round 5 LLM attempts with diagnostics: .autonomy/evidence/MG-642/real-song/ (stages/*.json including
  S1.turn1.refused.json, wire-claude.jsonl, wire-qwen.jsonl) and docs/lab/p1/RESULTS.md (refusals with codes such as
  mgl.sem.duplicate_name and mgl.arr.too_many_tracks). The corpus is small; counts are observational.

Does not overlap: E05/R6-021 (validator false-pass/false-reject on seeded patches; this block measures parser crash
freedom, round trips, diagnostic information and fix effectiveness), E13/R6-046 (overall refusal and repair rates; this
block counts per diagnostic code), E41/R6-140 (transposition equivariance of analyzers; this block measures accuracy
against constructed labels). R6-177 extends the one key estimator (estimateKey with KeyEvidence) with profile sets and a
bass-weight option; it is off the critical path (lead decision D4): R6-007 uses the existing KeyEvidence::NotesOnly and
does not depend on R6-177; no second key estimator is built anywhere.
Main baseline (99d77469): section and prompt key estimates already read notes only (merge b95cdac8,
src/analysis/structure_adherence.cpp and analysis.cpp call estimateKey with KeyEvidence::NotesOnly); the default
estimateKey mode still multiplies the last chord-map root by 1.25 (src/analysis/analysis.cpp), so E52's
chord-following secondary measures that default mode and its remaining callers.
Review changes (2026-12-03): R6-177 split into R6-177 (key module), R6-216 (voice-leading checkers), R6-217 (harmony and
cadence checkers) and R6-218 (studio theory CLI); every instrument is a `midigenesis_ws studio <group> <verb>` command
(groups `mgl` and `theory`, handlers src/cli/studio_mgl.cpp and src/cli/studio_theory.cpp in mg_studio_cli); the
reference checkers (R6-178) are built from a definitions spec frozen in R6-176 before any product checker exists, and
their agreement with the product is reported as inter-implementation agreement, not accuracy. Rework 2026-12-03 (lead
D4): the cassette stack is replaced by the R6-220 recorded-plan corpus loader; E50 has no replay arm (the recorded
repair-turn funnel is E58 part 3 in block a10).
New files: src/mgl/grammar_export.cpp, src/mgl/grammar_fuzz.cpp, src/mgl/roundtrip_check.cpp, src/mgl/fixits.cpp,
src/mgl/diagnostic_registry.cpp and their headers, src/analysis/key_estimate.cpp, src/theory/checkers_voice.cpp,
src/theory/checkers_harmony.cpp, include/midigenesis/analysis/key_estimate.h, include/midigenesis/theory/checkers.h,
include/midigenesis/theory/checkers_harmony.h, src/cli/studio_mgl.cpp, src/cli/studio_theory.cpp, docs/mgl/grammar/*,
tests/r6/mgl/*, tests/r6/theory/*, scripts/experiments/corpus.py*, scripts/experiments/validity.py*.
"""
from r6_features import F, PH, THEMES, R, FIX
from r6_themes import th, OFF
from r6_experiments import X, PROVIDER

PH.update({
    "AA": "Round 6 MGL language robustness",
    "AB": "Round 6 music-theory checker validation",
})
THEMES.update({
    "T28": "MGL language robustness and formal semantics",
    "T29": "Music-theory checker validation",
})

B_GF = ("Basis: Hanford 1970, doi:10.1147/sj.94.0242; Purdom 1972, doi:10.1007/BF01932308; Godefroid, Kiezun & Levin "
        "2008, doi:10.1145/1375581.1375607; Aschermann et al. 2019, doi:10.14722/ndss.2019.23412")
B_DIAG = ("Basis: Traver 2010, doi:10.1155/2010/602570; Becker et al. 2016, doi:10.1080/08993408.2016.1225464; "
          "Becker et al. 2019, doi:10.1145/3344429.3372508")
B_REPAIR = "Basis: Chen et al. 2023, arXiv:2304.05128"
B_SEMVER = "Basis: Raemaekers, van Deursen & Visser 2017, doi:10.1016/j.jss.2016.04.008"
B_VL = "Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1"
B_KEY = ("Basis: Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; "
         "Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59")
B_STAT = "Wilson 1927, doi:10.1080/01621459.1927.10502953; Cohen 1960, doi:10.1177/001316446002000104"
RULES = ("parallel fifths, parallel octaves and unisons, hidden (direct) fifths and octaves in the outer voices, voice "
         "crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, "
         "unresolved leading tone, unresolved chordal seventh, and cadence type at phrase ends (authentic perfect and "
         "imperfect, half, plagal, deceptive)")
STORED = ("the records yielded by the R6-220 corpus loader scripts/experiments/corpus.py, and only the sources its "
          "census lists: MG-642 real-song stages and wire logs, MG-375 and MG-286 wire logs, the MG-201 session "
          "transcript, the stored MG-624 refused plan .autonomy/evidence/MG-642/real-song/stages/S1.turn1.refused.json "
          "and the refusal rows of docs/lab/p1/RESULTS.md; records the census grades unbindable are still read for "
          "their diagnostic lines and counted under that grade; no own scan of the evidence tree and no source the "
          "census does not list")

# ---------------------------------------------------------------- themes
th("T28", "C01-R2, C05-R3, C05-R1, C06-R1, C02-R4, C03-R3, C03-R4, C11-R4, C20-R1, C20-R3, C20-R4, C09-R4",
   "MGL is a published, machine-readable language: grammar-derived sentences parse, every input fails in bounded "
   "time with stable diagnostics, formatting is idempotent and round-trips (E49), every error carries a code, locator "
   "and fix hint, and richer diagnostic information raises one-turn mechanical repair success on seeded and mined "
   "errors (E50). " + B_GF + "; " + B_DIAG + ".",
   "A crash, timeout or unbounded diagnostic on any generated input, a grammar-derived sentence the parser rejects, a "
   "non-idempotent format (E49), or no repair gain from hints and fixes over locator-only diagnostics (E50).",
   "MG-166 byte-mutation fuzzer at matched case count; uniform (not coverage-guided) grammar expansion; locator-only "
   "and code-only diagnostics as information ablations; the recorded repair-turn funnel is E58 part 3 (block a10) and is "
   "not repeated here.",
   OFF,
   "C01-R2 rests on a typed, parse-checked plan making malformed output detectable, and C05-R3 on validation with fix "
   "hints; neither the parser's robustness beyond mutation nor the value of hints has been measured, and the text "
   "grammar agents would need is incomplete (31 of 51 keywords).",
   "Support: C01/C05 may say the language was fuzzed from its published grammar with counts and bounds, and that "
   "hints and fixes measurably help a mechanical repairer. Null: hints reported as present but of unshown benefit. "
   "Contrary: crashing or drifting productions named; C05-R3 narrowed to codes whose hints work.")

th("T29", "C15-R1, C15-R4, C03-R1, C03-R3, C02-R3, C17-R3, C13-R1, C01-R3, C01-R4, C20-R2",
   "The music-theory checks MidiGenesis uses (" + RULES + ", and key estimation) report located instances with measured "
   "precision and recall against labels known by construction (E51); a reference implementation built earlier from a "
   "frozen definitions spec gives a descriptive inter-implementation agreement figure, not an accuracy; and the "
   "notes-only key estimate (KeyEvidence::NotesOnly, which R6-007 uses; R6-177 wraps it byte-identically) is accurate on constructed passages and does not follow "
   "the declared chord map, while the shipped mode's chord-map dependence is measured (E52). " + B_VL + "; " + B_KEY +
   ".",
   "Any rule whose precision or recall upper Wilson bound is below 0.90 against construction labels (E51), notes_only "
   "key accuracy upper bound below 0.90 on the clear class, or notes_only chord-following above 0.10 (E52).",
   "Reference implementation (Python, standard library, built from the frozen definitions spec before the product "
   "checkers); the existing tests/oracles/metric_family_oracle.py and hand-worked examples in the definitions spec as "
   "external anchors; a trivially permissive and a trivially strict checker as known-bad controls; Krumhansl-Kessler, "
   "Temperley and Albrecht-Shanahan profile variants; notes_only vs shipped key mode; bass weight 2.0 vs 1.0.",
   OFF,
   "C15 and C03 say rules are checkable and hold by construction, and R6-007 uses a realised-key estimate as a "
   "non-circular check, yet no theory checker has an error rate and the shipped key estimate reads the chord map.",
   "Support: C15/C03 cite per-rule precision and recall with intervals; R6-007 cites the notes_only key accuracy. Null: "
   "rules listed as undetermined. Contrary: failing rules named and removed from evidence; notes_only classes that "
   "miss keys are named and R6-007 reports them as low confidence; the shipped mode is labelled circular where it "
   "follows the chord map.")

# ---------------------------------------------------------------- AA MGL language robustness
F(166, "Machine-readable MGL text grammar generated from the parser", "AA", [R + "001"], "T28", "build", "offline",
  ["C01-R2", "C05-R3", "C03-R3"], [],
  ["src/mgl/grammar_export.cpp", "include/midigenesis/mgl/grammar_export.h", "docs/mgl/grammar/mgl-1.ebnf",
   "docs/mgl/grammar/mgl-1.grammar.json", "tests/r6/mgl/grammar/"],
  "Publish the complete MGL version 1 text grammar (plan and patch languages) in two forms generated from one Qt-free "
  "production table in mg_core: ISO 14977-style EBNF (docs/mgl/grammar/mgl-1.ebnf) and a JSON grammar "
  "(`midigenesis.mgl.grammar.v1`: productions, terminals with lexical patterns, singleton and repeat limits, keyword "
  "list, the diagnostic code each production can raise, the AST node it builds, and the schema revision); a "
  "conformance test ties the table to the lexer and parser so the grammar cannot drift: every keyword the lexer "
  "accepts appears in a production, every production is exercised by at least one sentence that parses, and the "
  "MG-149 contract EBNF is superseded by a pointer to the generated file",
  ["core.r6_mgl_grammar_export", "core.r6_mgl_grammar_conformance", "governance.r6_mgl_grammar_fresh"],
  "Keyword coverage 51 of 51 (today 31 of 51 in the MG-149 EBNF); one parsing sentence per production; the generated "
  "files are byte-identical to the committed ones (stale check); the JSON grammar validates against its own schema; "
  "tests named here pass",
  ["docs/mgl/grammar/mgl-1.ebnf", "docs/mgl/grammar/mgl-1.grammar.json", "core.r6_mgl_grammar_conformance log"],
  "Behaviour: an agent or person can read one complete, generated MGL grammar that matches what the parser accepts "
  "(C01-R2, C03-R3). " + B_GF + ".",
  "A keyword the lexer accepts is missing from the grammar, or a production has no parsing sentence.",
  "Sentences derived from the grammar table plus R6-004 MGL songs.",
  [("Hand-written or generated?", "Generated from one table in mg_core; the parser keeps its recursive-descent code "
    "and the conformance test checks the two agree."),
   ("Patch language included?", "Yes, as a second start symbol `patch`, so PATCH, NOTE, LOCK and similar keywords are "
    "covered."),
   ("Semantic rules?", "Out of the grammar; each production lists the semantic and lint codes that can follow, with a "
    "pointer to docs/mgl/README.md."),
   ("Format for agents?", "EBNF for reading, JSON for tools; both carry the schema revision and sha256.")],
  "mg_core MGL module (Qt-free, no I/O beyond the CLI writer): a static production table next to the parser; "
  "export functions return text; the CLI and governance script write files.")

F(167, "Grammar-based sentence generator and fuzz harness", "AA", [R + "166"], "T28", "build", "offline",
  ["C01-R2", "C05-R3", "C20-R3"], [],
  ["src/mgl/grammar_fuzz.cpp", "include/midigenesis/mgl/grammar_fuzz.h", "tests/r6/mgl/fuzz/"],
  "Seeded derivation generator over the R6-166 table: Purdom-style production coverage (every production and every "
  "alternative at least k times), depth and size control, semantically plausible terminals (declared names reused, "
  "pitches and chords from the key, bar counts that sum); an invalid-by-construction mode with 10 grammar-level "
  "mutation classes (token deletion, wrong keyword in slot, swapped items, unclosed block, duplicate singleton, "
  "out-of-range number, undeclared reference, bad duration, bad chord, excess nesting) that labels the expected "
  "diagnostic code and span; each case runs through lex, parse, semantic, lint, format and compile with the MG-166 "
  "bounds (no exception, per-case time budget, bounded sanitized diagnostics); diagnostic stability is checked by "
  "rerunning and by whitespace and comment perturbation that must not change codes or relative locators",
  ["core.r6_mgl_grammar_fuzz", "core.r6_mgl_grammar_fuzz_coverage", "core.r6_mgl_grammar_fuzz_planted"],
  "Production coverage 100% at k >= 50 in the default run; a planted parser bug (an injected exception on a rare "
  "production in a test build) is found; same seed gives byte-identical case lists and reports; per-case time and "
  "input size are recorded for the scaling fit",
  ["tests/r6/mgl/fuzz/report-sample.json", "core.r6_mgl_grammar_fuzz log"],
  "Behaviour: the parser and validator are exercised on every production of the published grammar, valid and "
  "invalid by construction, with labelled expectations (C01-R2, C05-R3). " + B_GF + ".",
  "A production is never generated, or the planted bug is missed.",
  "Generated sentences from seeds of the 20261203 family; R6-004 songs as derivation templates.",
  [("Relation to MG-166?", "Complementary: MG-166 mutates bytes; this derives sentences and makes grammar-level "
    "mutations with expected codes. Both run in E49."),
   ("Coverage guidance?", "Production and alternative coverage counters steer expansion toward unvisited "
    "alternatives; uniform expansion is the E49 ablation."),
   ("Time budget per case?", "2 s for all stages on the reference build, recorded per case; the MG-166 10 s cap stays "
    "the hard limit."),
   ("Compile stage note budget?", "MG-166 CompileLimits default (20,000 notes); refusals counted, not failures.")],
  "mg_core MGL module (Qt-free): deterministic PRNG from core/random; reuses robustness.cpp checkInput for the "
  "bounded-failure checks; no threads, no wall-clock dependence except the measured time.")

F(168, "Formatter idempotence and parse-format round-trip property suite", "AA", [R + "167"], "T28", "build", "offline",
  ["C01-R2", "C03-R4", "C20-R1"], [],
  ["src/mgl/roundtrip_check.cpp", "include/midigenesis/mgl/roundtrip_check.h", "tests/r6/mgl/roundtrip/"],
  "One checker for the five properties the formatter contract states or implies: P1 format(format(x)) == format(x) "
  "byte for byte; P2 parse(format(parse(x))) equals parse(x) as AST (source locations ignored); P3 compile(format(x)) "
  "gives the same SMF sha256 as compile(x) for the same seed; P4 text -> JSON -> text equals the canonical text; P5 "
  "patch apply then format equals format then patch apply; each failure is minimised (delta debugging over "
  "statements and items) and stored as a counterexample with its seed",
  ["core.r6_mgl_roundtrip_properties", "core.r6_mgl_roundtrip_shrink"],
  "All five properties hold on the R6-004 songs, the MGL examples (`mgl examples`) and 5,000 generated sentences in "
  "ctest; a planted formatter bug (dropped REGISTER on reformat, test build only) is found and shrunk to one track",
  ["tests/r6/mgl/roundtrip/counterexamples/ (planted sample)", "core.r6_mgl_roundtrip_properties log"],
  "Behaviour: the formatter is idempotent and every representation change round-trips, measured at scale rather "
  "than asserted (C01-R2, C03-R4). " + B_GF + ".",
  "Any property fails on a valid document without a recorded counterexample.",
  "R6-004 songs, MGL examples and R6-167 generated sentences.",
  [("AST equality?", "Structural equality of the AST JSON (src/mgl/ast_json.cpp) with source locations removed."),
   ("Comments?", "Canonical form drops comments by contract; P1-P4 compare after that documented normalisation."),
   ("Failures in product code?", "Recorded with counterexamples; product fixes are separate scoped bugs, not part of "
    "this feature.")],
  "mg_core MGL module (Qt-free): roundtrip_check.cpp calls the parser, formatter, ast_json, compiler and patch APIs in process and checks the five properties, shrinking any failing input to a minimal case. Core tests run the properties on the R6-004 songs and on planted failures with known minimal shrinks.")

F(169, "Diagnostic code registry and diagnostic-quality census", "AA", [R + "167"], "T28", "build", "offline",
  ["C05-R3", "C06-R1", "C02-R4"], [],
  ["src/mgl/diagnostic_registry.cpp", "include/midigenesis/mgl/diagnostic_registry.h",
   "docs/mgl/grammar/diagnostics.json", "tests/r6/mgl/diagnostics/"],
  "A generated registry of every MGL diagnostic code (lex, parse, schema, semantic, lint, compile, patch, transaction): "
  "code, severity, stage, message template, whether a hint is emitted, the grammar production or rule it belongs to, "
  "and a seeded example; a census that seeds each code at least 25 times (R6-167 invalid mode plus hand-written "
  "seeds for codes the generator cannot reach) and scores every produced error on four quality fields: Q1 stable "
  "registered code, Q2 locator (line:column for text, JSON pointer for JSON) inside or adjacent to the seeded span, "
  "Q3 message names the offending token or value, Q4 non-empty hint; codes that no seed reaches are listed as "
  "unreachable or dead",
  ["core.r6_mgl_diag_registry", "core.r6_mgl_diag_quality", "governance.r6_mgl_diag_registry_fresh"],
  "Every code emitted anywhere in src/mgl is in the registry (source scan); every registered code has a seed or an "
  "`unreachable` note; the census reports Q1..Q4 rates per code and per stage with Wilson intervals; tests named here "
  "pass",
  ["docs/mgl/grammar/diagnostics.json", "docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md generated table"],
  "Behaviour: every MGL error has a registered code and a measured share of located, hinted diagnostics, so 'fix "
  "hints' in C05-R3 is a number (C05-R3, C06-R1). " + B_DIAG + ".",
  "A code is emitted that the registry lacks, or Q2 is scored without a seeded span.",
  "Seeded invalid documents from R6-167 plus hand-written seeds in tests/r6/mgl/diagnostics/seeds/.",
  [("Q3 scoring?", "Mechanical: the offending token text or value appears in the message; no judgement."),
   ("Locator tolerance?", "Same line and within the seeded token span, or one token before or after; JSON pointer "
    "equal or a prefix."),
   ("Adding missing hints?", "Not here; a later feature of this phase adds machine-applicable fixes for the most "
    "frequent codes."),
   ("Warnings and notes?", "Scored separately; the primary rates cover errors only.")],
  "mg_core MGL module (Qt-free) for the registry; the source scan and the generated table are Python with "
  "`python -I` under scripts/experiments/corpus.py The registry is a static table in mg_core that every diagnostic site "
  "references by code, and the scan fails when a code in the sources has no registry entry. Core tests check that "
  "each registered code is emitted by a planted input; the governance test regenerates the table and compares it.")

F(170, "Machine-applicable fixes for the most frequent diagnostics", "AA", [R + "169", R + "171", R + "172"], "T28",
  "build",
  "offline", ["C06-R1", "C05-R3", "C02-R4"], [],
  ["src/mgl/fixits.cpp", "include/midigenesis/mgl/fixits.h", "src/mgl/diagnostic.cpp",
   "include/midigenesis/mgl/diagnostic.h", "tests/r6/mgl/fixits/"],
  "Add an optional structured fix to Diagnostic (zero or more text edits: byte span plus replacement, or JSON-pointer "
  "plus value, with a one-line rationale) and implement fixes for at least the 12 codes ranked highest by the R6-172 "
  "taxonomy and R6-169 census (for example nearest-name suggestions for undeclared references and duplicate names, "
  "closing an unclosed block, clamping a REGISTER into the role gate range, reassigning a free MIDI channel, "
  "repairing a bar sum); fixes are offered, never applied automatically; applying a fix must yield a document "
  "without that diagnostic and with no new error, checked for every offered fix in the test; the legacy `midigenesis "
  "mgl validate --json`, the MCP `mgl_validate` result and the studio validation output carry the fix fields "
  "additively from the same mg_core serialiser",
  ["core.r6_mgl_fixits", "core.r6_mgl_fixits_no_new_errors", "cli.r6_mgl_validate_fix_json"],
  "For each of the 12+ codes, at least 95% of seeded instances receive a fix and applying it removes the diagnostic "
  "without introducing a new error; existing diagnostic text and codes are unchanged (golden test); the JSON output "
  "adds fields only",
  ["tests/r6/mgl/fixits/results.json", "docs/lab/engineering/rounds/round6/contracts/mgl-fixits.md"],
  "Behaviour: the most frequent MGL errors come with a fix a tool or model can apply exactly, offered not applied "
  "(C06-R1, C05-R3). " + B_DIAG + "; " + B_REPAIR + ".",
  "An offered fix leaves the diagnostic or introduces a new error.",
  "R6-169 seeded instances and the R6-172 mined error instances (redacted MGL only).",
  [("Auto-apply?", "Never in product paths; agents and people choose; E50 measures what a mechanical repairer "
    "gains."),
   ("Schema change?", "Additive optional fields in diagnostics JSON; schema revision bumped per R6-171."),
   ("Which 12 codes?", "Top codes by R6-172 frequency, ties and gaps filled from R6-169 census order; the list is "
    "frozen in the contract before E50."),
   ("Ambiguous fixes?", "Up to 3 alternatives ranked by edit distance; the first is the default.")],
  "mg_core MGL module (Qt-free): fix generators keyed by code; Diagnostic gains an optional field, all existing "
  "constructors unchanged; CLI and MCP serialisers add the field.")

F(171, "MGL semantic versioning contract and migration test corpus", "AA", [R + "166"], "T28", "build", "offline",
  ["C09-R4", "C20-R4", "C03-R4"], [],
  ["docs/mgl/grammar/versioning.md", "tests/r6/mgl/versions/", "tools/repo_check/checks/mgl_grammar_diff.cpp"],
  "Write the MGL version contract: the header integer is the major version; the schema and grammar revision is the "
  "minor (additive productions, fields or enum values); any change that refuses or reinterprets a previously valid "
  "document is major and needs an explicit migration in the MigrationRegistry (src/mgl/format.cpp); build a frozen "
  "corpus of documents per schema revision (1, 2, 3 and the current) and legacy JSON accepted by the registry, each "
  "with its expected outcome (parse ok, compile SMF sha256 on the pinned build, or a named migration note); a grammar "
  "diff tool compares two mgl-1.grammar.json files and classifies each change as additive or breaking",
  ["core.r6_mgl_version_corpus", "governance.r6_mgl_grammar_diff", "core.r6_mgl_migration_registry"],
  "Every corpus document gives its recorded outcome on the current build; a planted breaking change (removing an "
  "enum value in a test grammar) is classified breaking and an added production additive; no document is migrated "
  "silently (MigrationRegistry notes are present for every migrated case)",
  ["tests/r6/mgl/versions/manifest.json", "docs/mgl/grammar/versioning.md"],
  "Behaviour: stored plans from older revisions keep parsing and compiling identically or carry an explicit "
  "migration, so recorded plans stay re-executable across versions (C20-R4, C09-R4). " + B_SEMVER + ".",
  "A corpus document changes outcome without a recorded migration, or the diff tool misclassifies the planted change.",
  "Documents reconstructed from the git history of docs/mgl/ examples per schema revision plus R6-004 songs.",
  [("Where do old documents come from?", "Examples and fixtures at the commits that introduced schema revisions 1-3 "
    "(git history, read-only), copied into the corpus with their commit id."),
   ("SMF identity across builds?", "Same-build identity is required; cross-build identity is E01's question."),
   ("Version bump policy enforcement?", "A governance test fails when the grammar JSON changes without the matching "
    "revision bump.")],
  "Governance plus mg_core tests: Python diff tool with `python -I`; corpus run through the existing parser and "
  "compiler; no new runtime code beyond tests.")

F(172, "LLM-plan diagnostic taxonomy from stored Round 5 attempts", "AA", [R + "220", R + "169"], "T28", "build",
  "offline",
  ["C01-R2", "C11-R4", "C06-R1"], [],
  ["scripts/experiments/corpus.py", "tests/r6/mgl/taxonomy/", "docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md"],
  "Mine every stored redacted Round 5 attempt that carries MGL diagnostics (" + STORED + ") at 0 USD and with no "
  "provider call: per attempt the provider and recorded model id, stage, turn (first or repair), each diagnostic "
  "code with its R6-169 registry stage and grammar production, and whether the next turn removed it; output a "
  "per-code frequency table (first turn vs repair turn, per provider), a mapping of codes to productions and rule "
  "families, and the repair-turn removal rate per code; records without diagnostics are counted, not dropped; the "
  "tool reads only redacted fields and writes no MGL text into the report beyond the diagnostic line",
  ["governance.r6_mgl_mine_diagnostics", "governance.r6_mgl_mine_diagnostics_redaction"],
  "Runs on the stored records offline; every record is counted (with diagnostics, without, unreadable); output is "
  "deterministic; a planted record with an unredacted canary string makes the tool refuse; tests named here pass",
  ["docs/lab/engineering/rounds/round6/mgl-error-taxonomy.md", "tests/r6/mgl/taxonomy/taxonomy.json"],
  "Behaviour: the diagnostics agents actually hit are counted per code and provider, so fixes and grammar work "
  "target observed failures (C01-R2, C11-R4). " + B_REPAIR + ".",
  "A stored record is skipped silently, or a code is counted without a registry entry.",
  "Stored redacted Round 5 attempts only; no new calls.",
  [("Too few records?", "Reported with n per cell; the table is observational and feeds the fix ranking only, never "
    "a rate claim on its own."),
   ("Why not scan the evidence tree directly?", "One loader: the R6-220 corpus loader already enumerates and hashes "
    "every recorded source; this tool reads that list so counts agree with E13 and E58."),
   ("Overlap with E13?", "E13 counts refusal and repair rates overall; this counts per diagnostic code and maps codes "
    "to the grammar."),
   ("Lint lines like `lint.range.role_gate | 33:1 | ...`?", "Parsed into code and locator; free text is not stored.")],
  "Governance-only: Python under scripts/experiments/corpus.py with `python -I`, standard library only, no C++ or CMake, so the "
  "Qt-free core is untouched. mine_diagnostics.py iterates the R6-220 loader's records, parses each diagnostic line "
  "into code and locator, joins codes to the R6-169 registry and writes the taxonomy table. Tests run it on a small "
  "fixture copied from the record schema with planted diagnostics, a record without diagnostics and a planted unredacted canary that must "
  "make the tool refuse.")

STUDIO_EXITS = ("Exit codes are the R6-061 classes only (0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 "
                "consent, 9 budget, 10 provider failure without fallback); verdicts (fuzz finding, repair success, rule "
                "holds) are JSON `outcome` fields, never new exit codes.")
CLI_QTFREE = ("Qt-free: the handler lives in the mg_studio_cli library (src/cli/studio_*.cpp, collected by "
              "src/cli/studio_sources.cmake, links mg_core only) and calls public mg_core APIs; the legacy "
              "`midigenesis` commands are unchanged.")

F(173, "Agent-facing MGL studio commands and grammar bundle", "AA",
  [R + "032", R + "061", R + "166", R + "167", R + "168", R + "169", R + "170"], "T28", "build",
  "offline", ["C05-R1", "C01-R2", "C03-R3"], [],
  ["src/cli/studio_mgl.cpp", "src/mcp/mgl_tools.cpp", "tests/r6/mgl/cli/", "docs/mgl/README.md"],
  "Group `mgl` in the R6-061 studio table, so every MGL instrument an experiment uses is a `midigenesis_ws studio mgl "
  "<verb>` command: `grammar --format ebnf|json`, `diagnostics --list|--explain <code>`, `fuzz --mode "
  "grammar|uniform|bytes` (bytes calls the MG-166 robustness API in src/mgl/robustness.cpp, so the baseline runs "
  "through the same CLI), `roundtrip` (the five properties), `validate --fixes` (diagnostics with the optional fix "
  "fields) and `repair --provider mock --info code|locator|hint|fix` (one repair turn: the document and its "
  "diagnostics at the chosen information level go to the frozen mechanical repairer scripted on the mock provider "
  "(R6-032), the reply is validated and scored; never a live provider). JSON in and out in the mg.studio.cli/1 "
  "envelope, batch mode through `studio run --script`, run manifest. " + STUDIO_EXITS + " One read-only MCP tool "
  "`mgl_grammar` returns the grammar JSON and the registry entry for a code (within the 20-tool role subsets); "
  "docs/mgl/README.md points to the bundle so a Claude Code session can write valid MGL from the grammar instead of "
  "examples alone",
  ["cli.r6_mgl_grammar", "cli.r6_mgl_diagnostics_explain", "cli.r6_mgl_fuzz_modes", "cli.r6_mgl_repair_offline",
   "mcp.r6_mgl_grammar_tool"],
  "Outputs are byte-identical to the committed docs/mgl/grammar files; `--explain` covers every registered code; "
  "`fuzz --mode bytes` gives the same case results as the legacy `midigenesis mgl fuzz` on the same seed; `repair` "
  "refuses any provider other than mock (exit 7); the MCP tool is read-only and offline; every outcome maps to an R6-061 exit class; no "
  "outbound connection",
  ["cli.r6_mgl_grammar golden output", "docs/lab/engineering/rounds/round6/contracts/mgl-studio-cli.md"],
  "Behaviour: an agent can fetch the complete grammar and an explanation of any diagnostic, and experiments can fuzz, "
  "round-trip, validate and run repair turns, all through the studio CLI or MCP (C05-R1, C01-R2).",
  "The CLI or MCP grammar differs from the committed file, a code has no explanation, an experiment step needs a "
  "command outside the studio family, or `repair` reaches a live provider.",
  "Generated grammar and registry files; R6-169 seeded documents; R6-032 mock scripts.",
  [("New MCP tool budget?", "One read-only tool; role subsets that need it swap it in within the 20-tool limit."),
   ("Prompt-kit change?", "A pointer paragraph only; prompt A/B effects are not claimed here."),
   ("Why not a `midigenesis mgl` subcommand?", "Owner requirement 4 and the review: experiments call one command "
    "table, the R6-061 studio family; the legacy `midigenesis mgl` commands stay as they are."),
   ("Handler file?", "src/cli/studio_mgl.cpp, matched by the studio_*.cpp collection, so no CMake edit.")],
  "Thin studio and MCP wrappers over mg_core (Qt-free) following the R6-061 conventions; no Qt, no network. " +
  CLI_QTFREE)

F(174, "E49 MGL grammar-fuzz census", "AA", [R + "002", R + "004", R + "061", R + "167", R + "168", R + "173"],
  "T28", "experiment", "offline", ["C01-R2", "C05-R3", "C20-R3", "C03-R4"], ["E49"],
  ["tests/r6/e49/", "docs/lab/engineering/rounds/round6/results/E-49/"],
  "Run E49 through the R6-002 runner calling only `midigenesis_ws studio mgl fuzz --mode grammar|uniform|bytes` and "
  "`studio mgl roundtrip` (bytes mode is the MG-166 mutation baseline): valid derivations, invalid-by-construction "
  "mutants and seeds from R6-004 and stored Round 5 MGL through every stage with crash, time, diagnostic-bound, "
  "stability and round-trip checks",
  ["research.r6_e49"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-49/result.md", "docs/lab/engineering/rounds/round6/results/E-49/counterexamples/"],
  "See E49.", "See E49 null rule.", FIX + "; R6-167 generated sentences; stored Round 5 MGL as seeds.",
  [("Product bugs found?", "Reported as the result with shrunk inputs; fixes are separate bugs and never re-run into "
    "this entry."),
   ("Time budget changes?", "Frozen in the entry; a case over budget is a finding, not an exclusion."),
   ("Baseline settings?", "MG-166 defaults through `studio mgl fuzz --mode bytes` with the case count matched to the "
    "grammar arm.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E49`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(175, "E50 diagnostic information and fix effectiveness in a repair loop", "AA",
  [R + "002", R + "032", R + "061", R + "170", R + "172", R + "173"], "T28", "experiment",
  "offline", ["C05-R3", "C06-R1", "C02-R4", "C01-R2"], ["E50"],
  ["tests/r6/e50/", "docs/lab/engineering/rounds/round6/results/E-50/"],
  "Run E50 through the R6-002 runner calling only `midigenesis_ws studio mgl repair` and `studio mgl validate`: "
  "seeded and mined errors under four diagnostic-information arms, scored for one-turn repair and collateral change. "
  "The primary runs on the mock provider (a frozen scripted mechanical repairer, R6-032) and is a mechanism result "
  "about the information in the diagnostics, never a model result. Recorded model repair turns are not re-scored here: "
  "their funnel is E58 part 3 (block a10) on the MG-286 cells. A paid repairer is an optional extension (not part of pass; "
  "needs a new owner cap)",
  ["research.r6_e50"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-50/result.md", "docs/lab/engineering/rounds/round6/results/E-50/manifest.json",
   "docs/lab/engineering/rounds/round6/results/E-50/per-code.json"],
  "See E50.", "See E50 null rule.",
  "R6-169 seeded error set (frozen) and R6-172 mined instances re-seeded into R6-004 songs.",
  [("What does the mock repairer show?", "Whether the diagnostic carries enough information for a fixed mechanical "
    "policy to repair; it is a property of the diagnostics, not of any language model."),
   ("Repairer policy frozen?", "Yes; its rules and sha256 are part of the entry, written before the run."),
   ("Recorded repair turns?", "E58 part 3 owns the recorded funnel; this entry measures the diagnostics with a fixed "
    "mechanical policy only.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E50`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- AB theory checker validation
DEFS = "docs/lab/engineering/rounds/round6/contracts/theory-definitions.md"
F(176, "Frozen theory definitions spec and constructed labelled fixtures", "AB", [R + "001", R + "004"], "T29", "build",
  "offline", ["C15-R1", "C15-R4", "C13-R1"], [],
  ["tests/r6/theory/fixtures/", "scripts/experiments/validity.py", "docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md",
   DEFS],
  "First, a written definitions spec (" + DEFS + ") stating every rule (" + RULES + ") and the key-finding procedure "
  "from cited sources only (Huron 2001 for the voice-leading rules; Krumhansl and Kessler 1982, Temperley 1999 and "
  "Albrecht and Shanahan 2013 for key profiles), with hand-worked examples for each rule and the shared "
  "located-finding JSON schema; it is frozen with its sha256 in the manifest before any fixture, reference checker "
  "or product checker is written, and later features may not change it (governance hash check). Then a seeded "
  "generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of melody, chords "
  "and bass) with planted, labelled instances of every rule and of keys: positives at known bar, beat and voices; "
  "hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth by contrary motion, static "
  "doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one onset "
  "only, spacing exactly an octave); key passages in all 24 keys in six classes (clear diatonic, melody only, bass and "
  "chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8 "
  "bars, plus contradiction cases whose chord map is in a different key than the notes; labels come from "
  "construction only, written to JSON beside each SMF, MGL and plain JSON note-list file; development and test "
  "splits fixed by seed; sha256 manifest",
  ["governance.r6_theory_fixtures_manifest", "governance.r6_theory_definitions_frozen", "core.r6_theory_fixtures_load"],
  "The definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 "
  "is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives "
  "per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest "
  "hashes match; no passage is derived from an existing piece",
  ["tests/r6/theory/fixtures/manifest.json", DEFS, "docs/lab/engineering/rounds/round6/contracts/theory-fixtures.md"],
  "Behaviour: every theory rule and the key estimate can be scored against labels known by construction, including "
  "near misses, under definitions fixed before any checker exists (C15-R4, C13-R1). " + B_VL + "; " + B_KEY + ".",
  "A label disagrees with its construction parameters, a rule lacks hard negatives, or the definitions spec changes "
  "after it is frozen.",
  "Generated by the script from seeds of the 20261203 family; no copied music or corpora.",
  [("Who decides the labels?", "The construction: each planted instance is created by an operation with a known "
    "rule label; no checker output is used as a label."),
   ("Definition source?", "Only the cited works above, with page or section locators; a rule the sources do not "
    "define precisely gets an explicit documented convention, marked as a convention."),
   ("Accidental instances?", "Generation rejects passages containing unplanted instances by an exhaustive brute-force "
    "check of the definition, recorded per passage."),
   ("MGL or SMF?", "SMF and plain JSON note lists for checkers, MGL where the passage is expressible, so CLI and MCP "
    "paths are tested.")],
  "Governance and fixtures: Python with `python -I`, standard library only; files read by mg_core tests, the "
  "reference checkers and the CLI. No C++ or CMake change, so the Qt-free core is untouched; the development and "
  "test splits are generated from the frozen definitions with a fixed seed and hashed in a manifest before any "
  "checker is written. The governance test regenerates both splits and checks the manifest hashes.")

# R6-178 (recorded as MG-728) keeps its recorded predecessors R6-249/R6-250: they were added by finalize_goldens while
# its files were under tests/, and recorded predecessors are frozen; the 2026-12-06 move to scripts/experiments/ does
# not remove them (lead request after governance.round6_migration failed on main).
F(178, "Reference theory checkers built from the frozen definitions spec", "AB", [R + "176", R + "249", R + "250"], "T29", "build",
  "offline", ["C13-R1", "C15-R4", "C20-R2"], [],
  ["scripts/experiments/theory_reference/", "docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md"],
  "A separate implementation of every rule and the key procedure in Python (standard library only, no third-party "
  "package), written only from the frozen definitions spec (" + DEFS + ") and its cited sources. It is built before "
  "any product checker exists (the product checker, key-module and theory-CLI features depend on this one), so its "
  "author cannot see that code; the protocol also forbids reading src/theory, src/analysis/metric_voice.cpp, "
  "src/analysis/analysis.cpp and tests/oracles/metric_family_oracle.py and records author, sources read and date. "
  "Input is the plain JSON note list of the R6-176 fixtures; output is the located-finding JSON schema of the spec. "
  "The reference ships with its own tests and is frozen when this feature closes: the sha256 of every file under "
  "scripts/experiments/theory_reference/ goes into the protocol and a governance check fails if a later feature changes it",
  ["governance.r6_theory_reference", "governance.r6_theory_reference_selftest", "governance.r6_theory_reference_frozen"],
  "Every rule passes the hand-worked examples of the definitions spec and the R6-176 development split labels; "
  "outputs follow the shared finding schema; the protocol lists the sources read; the frozen hashes match; tests "
  "named here pass",
  ["scripts/experiments/theory_reference/", "docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md"],
  "Behaviour: each product checker gets a second implementation fixed in advance, so disagreement analysis is not "
  "the product agreeing with itself after the fact (C13-R1, C20-R2). Both are written by agents from the same "
  "spec, so independence is procedural (frozen spec, build order, no code access, separate tests), not a different "
  "human author; agreement with the product is therefore reported as inter-implementation agreement, never as "
  "accuracy. " + B_VL + "; " + B_KEY + ".",
  "The reference reads product code, changes after it is frozen, or fails a hand-worked example.",
  "Hand-worked examples in the definitions spec; R6-176 development split.",
  [("Why Python?", "A different language and a separate code base from the C++ checkers reduce shared mistakes; the "
    "standard library keeps it offline."),
   ("Third-party music library?", "No: standard library only, no option (no download and no licence decision)."),
   ("Disagreements with the definitions spec?", "The spec wins; both implementations are scored against construction "
    "labels in E51, which is the only accuracy measure."),
   ("Relation to tests/oracles?", "Independent of the existing oracle, which predates Round 6 and serves as a third, "
    "external anchor; E51 reports three-way agreement where the oracle covers a rule.")],
  "Governance-only: Python under scripts/experiments/theory_reference with `python -I`, standard library only; no C++ or CMake, so the Qt-free core is untouched. The reference is written from the frozen definitions spec before any product checker exists and its hash is frozen. Self-tests run it on hand-constructed cases from the definitions spec.")

F(177, "Single key-estimate module with shipped and notes-only modes", "AB", [R + "001", R + "176", R + "178"],
  "T29", "build", "offline", ["C01-R4", "C01-R3", "C13-R1", "C03-R3"], [],
  ["src/analysis/key_estimate.cpp", "include/midigenesis/analysis/key_estimate.h", "src/analysis/analysis.cpp",
   "tests/r6/theory/key/"],
  "Extends the one key estimator of the product, which already has the two evidence modes on main "
  "(`estimateKey(composition, KeyEvidence)` with NotesAndFinalChord and NotesOnly, include/midigenesis/analysis/analysis.h, "
  "b95cdac8): `mg::analysis::estimateKeyWith(composition, KeyOptions)` with `mode = shipped | notes_only` mapping "
  "byte-identically onto those two KeyEvidence values and `profile = kk | temperley | as` (Krumhansl-Kessler, Temperley "
  "1999, Albrecht-Shanahan 2013; published values entered with their source) and duration weighting. Its two "
  "deviations from pure pitch-class counting are documented parameters: `bass_weight` (2.0 in both modes by default, "
  "as shipped; it reads the track role, not the chord map; 1.0 selectable) and `final_root_boost` (x1.25 on the "
  "pitch class of the last chord-map root; shipped mode only, absent in notes_only). `estimateKey` "
  "(src/analysis/analysis.cpp) becomes a wrapper for the shipped mode with byte-identical results. The mode is "
  "selectable by every caller; the adherence instrument keeps calling KeyEvidence::NotesOnly directly and does not "
  "wait for this feature (lead decision D4: off the critical path); cadence checks call the same module, so no "
  "second key estimator exists",
  ["core.r6_key_modes", "core.r6_key_shipped_equivalence", "core.r6_key_notes_only_ignores_chords"],
  "The shipped mode returns exactly estimateKey's result on every existing golden and on the R6-004 songs; changing "
  "only the chord map leaves the notes_only result byte-identical; each profile set reproduces the published profile "
  "values; bass_weight and final_root_boost appear in every result's metadata; no existing metric value or golden "
  "changes",
  ["tests/r6/theory/key/ ctest logs", "docs/lab/engineering/rounds/round6/contracts/key-estimate.md"],
  "Behaviour: one key module whose chord-map dependence is an explicit, selectable mode, so the realised-key check "
  "can be non-circular and every caller states which mode it used (C01-R4, C03-R3). " + B_KEY + ".",
  "The notes_only mode changes when only the chord map changes, the shipped mode differs from estimateKey, or a "
  "second key estimator is added elsewhere.",
  "R6-176 development split (key passages and contradiction cases) and R6-004 songs.",
  [("Default mode for existing callers?", "Unchanged: structure_adherence.cpp keeps estimateKey (shipped); new "
    "realised-key checks use notes_only."),
   ("Why keep the bass weight in notes_only?", "It reads only notes and track roles; it is documented as a deviation "
    "from pure counting and E52 measures bass_weight 1.0 as an ablation."),
   ("Where does the code live?", "src/analysis (mg_core, Qt-free), next to estimateKey; theory checkers call it "
    "through the header.")],
  "mg_core analysis module (Qt-free, no I/O): pure functions in key_estimate.cpp behind key_estimate.h, and estimateKey in analysis.cpp delegates to the shipped mode. Core tests prove byte-identical shipped results on every golden, chord-map invariance of notes_only and the published profile values.")

F(216, "Located voice-leading checkers", "AB", [R + "176", R + "178"], "T29", "build", "offline",
  ["C15-R1", "C15-R4", "C03-R1", "C03-R3"], [],
  ["src/theory/checkers_voice.cpp", "include/midigenesis/theory/checkers.h", "tests/r6/theory/voice/"],
  "Split from the original theory-checker feature (review finding 14): one Qt-free checker API reporting located findings (track, bar, "
  "beat, voices, rule id, severity, evidence pitches) in the R6-176 finding schema for parallel fifths, parallel "
  "octaves and unisons, hidden fifths and octaves in the outer voices, voice crossing, spacing wider than an octave "
  "between adjacent upper voices, range against the instrument profile, unresolved leading tone and unresolved "
  "chordal seventh, reusing the logic of src/analysis/metric_voice.cpp, theory::checkFirstSpecies and "
  "theory::checkInstrument",
  ["core.r6_theory_voice_checkers", "core.r6_theory_voice_consistency"],
  "Every voice.* metric value equals the rate derived from the located findings on the R6-004 songs; "
  "development-split fixtures are found at their planted locations; no existing metric value or golden changes",
  ["tests/r6/theory/voice/ ctest logs"],
  "Behaviour: each voice-leading rule the product checks reports where it fires (C15-R4, C03-R3). " + B_VL + ".",
  "A voice.* metric disagrees with its located findings.",
  "R6-176 development split and R6-004 songs.",
  [("Change existing metrics?", "No; the checkers sit beside them and a test proves equal rates."),
   ("Read the reference checkers?", "Allowed only as a black box (their outputs on the development split); the "
    "reference code is frozen and is not edited.")],
  "mg_core theory module (Qt-free, no I/O): src/theory/checkers_voice.cpp reports located findings and reuses metric_voice.cpp, checkFirstSpecies and checkInstrument through existing headers. Core tests check that every voice.* metric equals the rate derived from the located findings and that development-split fixtures are found at their planted locations.")

F(217, "Located harmony and cadence checkers", "AB", [R + "177", R + "216"], "T29", "build", "offline",
  ["C02-R3", "C17-R3", "C15-R4"], [],
  ["src/theory/checkers_harmony.cpp", "include/midigenesis/theory/checkers_harmony.h", "tests/r6/theory/cadence/"],
  "Split from the former R6-177: cadence type at phrase ends (authentic perfect and imperfect, half, plagal, "
  "deceptive) as located findings in the shared schema, in two modes reported separately: realised notes (bass and "
  "soprano at the phrase end, key from the R6-177 notes_only mode) and declared chord map; reuses "
  "theory::classifyCadence. theory::classifyCadence takes roman-numeral strings (penultimate, final), so this feature "
  "also owns the notes-to-chord labeller for the realised mode: it reads the sounding notes of the penultimate and "
  "final chord spans of each phrase end, picks the best-fitting triad or seventh chord by pitch-class template match "
  "(ties broken by the bass note), and names it as a roman numeral relative to the R6-177 notes_only key; ambiguous "
  "spans are reported as `unlabelled` and never guessed. R6-014 (seam metrics) and E17 use this realised mode",
  ["core.r6_theory_cadence_checker", "core.r6_theory_cadence_modes", "core.r6_theory_chord_labeller"],
  "Development-split cadence fixtures are classified at their planted phrase ends in both modes; the realised-notes "
  "mode ignores the chord map (changing only the chord map leaves its findings unchanged); the notes-to-chord "
  "labeller returns the planted roman numeral on every unambiguous development-split span and `unlabelled` on the "
  "planted ambiguous spans",
  ["tests/r6/theory/cadence/ ctest logs"],
  "Behaviour: cadences are checked on what sounds, not only on what was declared (C02-R3, C17-R3). " + B_VL + "; " +
  B_KEY + ".",
  "The realised-notes mode reads the chord map, or a planted cadence is missed in both modes.",
  "R6-176 development split and R6-004 songs.",
  [("Key source?", "The single key module (R6-177, notes_only) for the realised mode; the declared key for the "
    "chord-map mode."),
   ("Phrase ends?", "Section ends and declared phrase boundaries from the plan; unknown boundaries are reported as "
    "such.")],
  "mg_core theory module (Qt-free, no I/O); own header so the voice checker header is not shared between batches. "
  "The labeller and both cadence modes are pure functions over a composition and a key result from R6-177; core "
  "tests use planted development-split phrase ends and a chord-map-only perturbation.")

F(218, "Studio theory CLI", "AB", [R + "061", R + "177", R + "216", R + "217"], "T29", "build", "offline",
  ["C20-R2", "C15-R4", "C01-R4"], [],
  ["src/cli/studio_theory.cpp", "docs/lab/engineering/rounds/round6/contracts/theory-checkers.md", "tests/r6/theory/cli/"],
  "Split from the former R6-177: group `theory` in the R6-061 studio table: `midigenesis_ws studio theory check "
  "--rules <ids|all> --json`, `studio theory key --mode shipped|notes_only --profile kk|temperley|as --bass-weight "
  "<w> --json` and `studio theory export-notes --json` (the plain JSON note list the reference checkers read) over "
  "SMF, MGL and .mgproj; JSON in and out in the mg.studio.cli/1 envelope, batch mode through `studio run --script`, "
  "run manifest. " + STUDIO_EXITS,
  ["cli.r6_theory_check", "cli.r6_theory_key", "cli.r6_theory_export_notes"],
  "Outputs equal the mg_core checker and key-module results on the R6-004 songs (golden reports); `export-notes` on a "
  "fixture SMF equals the fixture's note-list file; every outcome maps to an R6-061 exit class; no outbound "
  "connection",
  ["cli.r6_theory_check golden reports", "docs/lab/engineering/rounds/round6/contracts/theory-checkers.md"],
  "Behaviour: theory checks and the key modes are reachable headless through the one studio command table, so E51 "
  "and E52 run only through the studio CLI (C20-R2).",
  "A theory or key instrument used by an experiment is reachable only outside the studio family, or the CLI result "
  "differs from the mg_core result.",
  "R6-176 fixtures and R6-004 songs.",
  [("Why not `midigenesis theory check`?", "Owner requirement 4 and the review: one command table (R6-061) for every "
    "research command; `midigenesis` keeps its legacy commands only."),
   ("Handler file?", "src/cli/studio_theory.cpp, matched by the studio_*.cpp collection, so no CMake edit.")],
  "Thin studio wrapper over mg_core theory and analysis APIs. " + CLI_QTFREE)

F(179, "E51 theory-checker precision, recall and disagreement", "AB",
  [R + "002", R + "061", R + "178", R + "216", R + "217", R + "218"], "T29", "experiment", "offline",
  ["C15-R4", "C15-R1", "C13-R1", "C03-R1", "C02-R3", "C17-R3"], ["E51"],
  ["tests/r6/e51/", "docs/lab/engineering/rounds/round6/results/E-51/"],
  "Run E51 through the R6-002 runner calling only `midigenesis_ws studio theory check` and `studio theory "
  "export-notes`, plus the frozen reference checkers on the exported note lists, on the R6-176 test split and on "
  "unlabelled R6-004 songs and engine output: per-rule precision and recall against construction labels with Wilson "
  "intervals (the only accuracy measure), and product-reference agreement reported as descriptive "
  "inter-implementation agreement with categorised disagreements",
  ["research.r6_e51"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-51/result.md", "docs/lab/engineering/rounds/round6/results/E-51/disagreements.json"],
  "See E51.", "See E51 null rule.", "R6-176 test split (frozen); R6-004 songs; engine output from R6-004 briefs.",
  [("Disagreement adjudication on unlabelled songs?", "By the written definition applied by a third mechanical "
    "brute-force check; no listening and no judgement calls; categories are reported as counts, not as accuracy."),
   ("Threshold tuning?", "On the development split only, frozen before the test split is read."),
   ("Failing rule?", "Named in the result and on its metric card; product fixes are separate bugs.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E51`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

F(180, "E52 key-estimation accuracy, agreement and chord-map circularity", "AB",
  [R + "002", R + "007", R + "061", R + "177", R + "178", R + "218"], "T29", "experiment", "offline",
  ["C01-R4", "C01-R3", "C13-R1", "C20-R2"], ["E52"],
  ["tests/r6/e52/", "docs/lab/engineering/rounds/round6/results/E-52/"],
  "Run E52 through the R6-002 runner calling only `midigenesis_ws studio theory key` in notes_only and shipped "
  "modes with three profile sets and both bass weights, plus the frozen reference key finder, on the 4,320 R6-176 "
  "key passages and the contradiction cases. It runs before any experiment that cites the realised-key check",
  ["research.r6_e52"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/lab/engineering/rounds/round6/results/E-52/result.md", "docs/lab/engineering/rounds/round6/results/E-52/manifest.json"],
  "See E52.", "See E52 null rule.", "R6-176 key passages (frozen).",
  [("Modal passages?", "Scored for tonic only and reported separately; not in the primary."),
   ("Ambiguous relative pairs?", "Separate class; partial credit table reported, excluded from the primary."),
   ("Consequence for R6-007?", "None to its design: R6-007 already uses KeyEvidence::NotesOnly, which R6-177's "
    "notes_only mode reproduces byte for byte. E52 measures that mode; classes where it misses keys are reported by R6-007 as low confidence, and "
    "the shipped mode's chord-following is reported as a property of estimateKey and its existing callers.")],
  "Experiment via the R6-002 runner (`python -I scripts/experiments/run_experiment.py E52`), which checks the frozen entry hash, calls only `midigenesis_ws studio` commands (R6-061) with JSON in and out and writes the manifest, attempts.jsonl, deviations.md and the result file with its outcome. No product source changes in this feature, so mg_core stays Qt-free and nothing new links Qt. Test approach: the research ctest runs the entry on its dry-run or mock path and checks the manifest fields, the result schema and the outcome word before the registered run.")

# ---------------------------------------------------------------- experiments
X(49, "MGL grammar-fuzz census",
  "Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived "
  "sentences parse, and do formatting and representation changes round-trip?",
  ["C01-R2", "C05-R3", "C20-R3", "C03-R4"], ["R6-174"],
  "Arms: (1) coverage-guided grammar derivations (R6-167 valid mode); (2) invalid-by-construction grammar mutants "
  "(10 classes, expected code and span labelled); (3) MG-166 byte-mutation baseline (`studio mgl fuzz --mode "
  "bytes`) at matched case count; (4) ablation: uniform grammar expansion without coverage guidance. Seeds: R6-004 songs and stored Round 5 "
  "MGL. Every case runs lex, parse, semantic, lint, format, compile and the R6-168 round-trip properties, all through "
  "`midigenesis_ws studio mgl` commands (R6-173).",
  "20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform "
  "derivations; unit = case. With zero failures in 60,000 cases of arms 1-3, the failure rate is bounded below "
  "5e-5 (rule of three, stated as a bound for the declared generator, not an interval); counts per mutation class.",
  "Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case budget and bounded "
  "sanitized diagnostics, as a count and proportion, with the rule-of-three bound stated when no failure occurs.",
  "Grammar-parser agreement (valid derivations rejected = grammar drift); invalid-mutant rejection rate and "
  "expected-code match per class; diagnostic stability under rerun and whitespace and comment perturbation; "
  "round-trip property rates P1-P5; production and alternative coverage per arm; p99 time vs input size (log-log "
  "slope with bootstrap CI; slope above 1.2 flagged as superlinear); distinct findings per arm.",
  "Census: counts and proportions per arm and mutation class, no intervals and no tests; arms compared descriptively on coverage and distinct findings; "
  "every finding shrunk and listed with seed; no hypothesis tests.",
  "Fixed case counts; no early stop; a run that exhausts `--max-seconds` is reported as incomplete, never as a pass.",
  "offline",
  "Any reproducible crash, budget overrun or unbounded diagnostic; any valid derivation the parser rejects; any "
  "round-trip property failure on a valid document.",
  "C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, "
  "and that formatting round-trips at that n.",
  "No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered.",
  "Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured "
  "under a new entry.",
  weight="check", methods=[], fallback="descriptive", moves=[],
  support_rule="crashes == 0 and timeouts == 0 and rejected_grammar_sentences == 0 and non_idempotent_formats == 0")

X(50, "Diagnostic information and fix effectiveness (mechanical repairer)",
  "Does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn repair success "
  "of invalid MGL by a frozen mechanical repairer without collateral change?",
  ["C05-R3", "C06-R1", "C02-R4", "C01-R2"], ["R6-175"],
  "Items: seeded errors from the R6-169 census (each reachable code, 25 items) plus mined error instances from "
  "R6-172 re-seeded into R6-004 songs. Arms (information given to the repairer, within item): A code only; B code, "
  "locator and message; C B plus hint; D C plus R6-170 fix. The repairer is a frozen mechanical policy scripted on the "
  "R6-032 mock provider (applies a fix if given; else parses `did you mean` and nearest-name hints; else edits the "
  "located token toward the nearest grammar-valid alternative; else deletes the located item); it measures the "
  "information content of diagnostics: the primary is a mechanism result, never a model result. Recorded model "
  "repair turns are E58 part 3's census and are not repeated here. All steps run through `midigenesis_ws studio mgl "
  "repair|validate` (R6-173). " + PROVIDER,
  "About 1,000 items x 4 arms, paired by item; unit = item, clustered by code; items are drawn by the declared seeding "
  "procedure, so intervals describe that item population. The code-level primary has n = 25 codes at least (every "
  "reachable code of the R6-169 census with 25 items; fewer than 25 reachable codes make the primary not_estimable, "
  "and the count is stated before the run). Power (RP-175, power_recheck.py): one-sided paired t test on code-level "
  "mean differences C minus B, n = 25 codes, one-sided alpha 0.05; MDE d 0.51 at the family level (C05-R3, one member) "
  "and 0.77 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at d 0.8 is 0.99 (family) and 0.82 (round). The item-level McNemar is a description "
  "only.",
  "One-turn repair success (document validates with no error and the AST outside the seeded span is unchanged), "
  "paired difference arm C minus arm B per diagnostic code (code-level means, so items of one code are not treated as "
  "independent), with code-cluster bootstrap 95% CI.",
  "D minus C and B minus A; collateral-change rate per arm; success per stage and per code; new-error rate.",
  "Primary: one-sided paired t test on code-level mean differences C minus B (cluster level), raw p recorded by the runner and adjusted once in R6-090 within family C05-R3; "
  "code-cluster percentile bootstrap (10,000, seed 20261203) for the interval (" + B_STAT + "); secondaries D vs C and "
  "B vs A by the same test, plus exact McNemar on items as a description, Holm within the entry; pre-named fallback: "
  "sign test on code-level differences (still cluster level, never an item-level test).",
  "Fixed item set; no interim looks.", "offline",
  "Arm C not better than arm B (Holm-adjusted p >= 0.05 or CI includes 0) and arm D not better than arm C: hints and fixes "
  "carry no repair information beyond the locator for a mechanical repairer.",
  "C05-R3 and C06-R1 may say hints and fixes measurably carry repair information for a mechanical repairer, with the "
  "difference and interval; model repair stays E58 part 3's descriptive reanalysis.",
  "No difference distinguished at the stated MDE: hints described as present but of unshown benefit for a mechanical "
  "repairer.",
  "Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the "
  "hint text filed for repair.",
  seeds="Seeds from the 20261203 family listed in the manifest; the R6-230 evidence build (source commit, preset and "
        "compiler version; binary sha256 informational, R6-003); seeded item set and repairer policy pinned by sha256; entry hash checked by the R6-002 "
        "runner. Mock repairer (R6-032, 0 USD) only; no provider call; no silent provider fallback or switch. Optional "
        "extension (not part of pass; needs a new owner cap): a pinned paid or local model as repairer.",
  weight="contrast", family="C05-R3", moves=["C05-R3"],
  methods=["cluster_mean_t", "cluster_bootstrap_ci", "exact_mcnemar", "holm"], fallback="sign_test",
  support_rule="holm_p < 0.05 and mean_code_difference(C - B) > 0")

X(51, "Theory-checker precision, recall and disagreement",
  "How accurately do the product's theory checkers find planted instances of " + RULES + ", and where do they "
  "disagree with an independent reference implementation?",
  ["C15-R4", "C15-R1", "C13-R1", "C03-R1", "C02-R3", "C17-R3"], ["R6-179"],
  "Checkers: product (R6-216 voice leading, R6-217 cadence, through `midigenesis_ws studio theory check`, R6-218) "
  "and reference (R6-178, built earlier from the frozen R6-176 definitions spec and frozen by hash); the existing "
  "Python oracle where it covers a rule (three-way). Accuracy is measured only against construction labels; "
  "product-reference agreement is inter-implementation agreement (both written by agents from one spec, independence "
  "procedural), reported descriptively, never as accuracy. "
  "Controls: a trivially permissive checker (flags every candidate) and a trivially strict one (flags none) that "
  "must score at the known-bad extremes. Data: R6-176 test split (labels by construction) for accuracy; R6-004 songs "
  "and engine output from R6-004 briefs (unlabelled) for disagreement only. Disagreements are categorised as "
  "definition difference, product error or reference error by a mechanical brute-force application of the written "
  "definition.",
  "Per rule at least 200 positives and 200 hard negatives (Wilson half-width about 0.03 at 0.95); 10 rules; unit = "
  "planted instance for recall, flagged location for precision, clustered by passage. Disagreement set: all "
  "candidate locations in 24 songs x 3 seeds plus engine output.",
  "Per rule: product precision and recall on the test split with Wilson 95% intervals; verdict `holds` when both "
  "lower bounds are >= 0.90.",
  "F1; recall on hard negatives (false-alarm rate on near misses); reference precision and recall against the same "
  "construction labels; Cohen's kappa product vs reference per rule on all candidate locations with bootstrap CI "
  "(descriptive inter-implementation agreement); disagreement categories with counts; three-way agreement with the oracle; "
  "consistency of voice.* metric rates with located findings; cadence detection on realised notes vs declared chord "
  "map.",
  "Wilson intervals per rule (" + B_STAT + "); passage-cluster percentile bootstrap (10,000, seed 20261203) for kappa; "
  "no hypothesis tests across rules; verdicts `holds`, `fails` (an upper bound below 0.90) or `undetermined`.",
  "Fixed sets; no interim looks; thresholds frozen on the development split.", "offline",
  "A rule's precision or recall upper bound below 0.90 against construction labels, or a control checker scoring "
  "inside the passing range (the scoring is then void). Kappa is descriptive and never a falsifier.",
  "C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured "
  "cadence detection on realised notes.",
  "Undetermined rules are listed; the paper says their error rate is not established at this n.",
  "Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked.",
  weight="check", methods=["wilson_ci", "cluster_bootstrap_ci", "cohen_kappa"], fallback="descriptive", moves=[],
  support_rule="precision_lower >= 0.90 and recall_lower >= 0.90 per rule")

X(52, "Key-estimation accuracy, agreement and chord-map circularity",
  "How accurate is the shipped key estimate on constructed passages, does it agree with an independent key finder, "
  "and does it follow the declared chord map when notes and chords disagree?",
  ["C01-R4", "C01-R3", "C13-R1", "C20-R2"], ["R6-180"],
  "Estimators, all from the single key module (R6-177) through `midigenesis_ws studio theory key` (R6-218): "
  "notes_only (the mode R6-007 uses; bass weight 2.0, no chord-map boost); notes_only with bass weight 1.0 "
  "(ablation); notes_only with Temperley 1999 and Albrecht-Shanahan 2013 profiles; shipped (estimateKey: bass weight "
  "2.0 plus x1.25 on the last chord-map root); reference key finder (R6-178, frozen; agreement descriptive). Data: R6-176 key passages in 24 keys x 6 classes "
  "x 3 lengths x 10 seeds, plus contradiction cases (notes in key X, chord map in key Y at fifth, relative and "
  "tritone distance). Baseline: a most-frequent-pitch-class tonic guess.",
  "4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) "
  "Wilson half-width <= 0.065. Primary: the clear class at 8 bars, n = 240 passages (24 keys x 10 seeds, each an "
  "independent draw of the declared R6-176 generator). Power (RP-175, power_recheck.py): one-sided exact binomial test "
  "of accuracy against 0.90, n = 240, one-sided alpha 0.05; critical count 224 of 240 at the family level (C01-R4, one "
  "member) and 229 at the round level (Holm first step 0.05/17 = 0.0029, m = 17 registered primaries); power at an accuracy of 0.97 is 1.00 (family) and 0.94 (round), and 0.90 and 0.46 "
  "at 0.95.",
  "Exact key accuracy (tonic and mode) of the notes_only mode (Krumhansl-Kessler) on the 240 clear diatonic passages "
  "at 8 bars, with Wilson 95% interval and a seed-cluster bootstrap interval.",
  "Accuracy per class and length per estimator; weighted score with partial credit (fifth 0.5, relative 0.3, "
  "parallel 0.2); Cohen's kappa shipped vs reference and notes-only vs reference; chord-following rate (share of "
  "contradiction cases where the estimate equals the chord-map key and not the notes' key) per estimator, named for "
  "`shipped` as a property of estimateKey and its existing callers; the notes_only chord-following rate (Wilson upper "
  "bound <= 0.10; 0 by construction, since notes_only never reads the chord map) as a secondary check, moved out of "
  "the support predicate; shipped accuracy on the clear class; accuracy vs length curve.",
  "Primary: one-sided exact binomial test of notes_only accuracy on the 240 clear-class passages against 0.90, raw p "
  "recorded by the runner and adjusted once in R6-090 within family C01-R4; pre-named "
  "fallback: Wilson lower bound above 0.90. Wilson intervals (" + B_STAT + "); paired exact McNemar notes_only vs shipped on contradiction cases and on the "
  "clear class, Holm across the 2; seed-cluster percentile bootstrap (10,000, seed 20261203) for kappa.",
  "Fixed set; no interim looks.", "offline",
  "notes_only clear-class accuracy not distinguished above 0.90 (Holm-adjusted p >= 0.05); a notes_only "
  "chord-following Wilson upper bound above 0.10 (secondary check) is reported as a defect of the non-circular check.",
  "C01-R4 and R6-007 may cite the notes_only key accuracy as a non-circular realised-key check with its interval; "
  "the shipped mode's chord-following rate is reported as a measured property of estimateKey.",
  "notes_only accuracy not distinguishable from 0.90 (measured, with the interval): reported with the class and "
  "length where it holds.",
  "notes_only misses keys or follows the chord map: R6-007 keeps the notes_only mode (no mode switch) and reports the "
  "failing classes and lengths as low confidence, and the realised-key wording in C01-R4 is narrowed to the classes "
  "where it holds; if the shipped mode follows the chord map, the paper names estimateKey as partly circular wherever "
  "it is cited.",
  weight="contrast", family="C01-R4", moves=["C01-R4"],
  methods=["exact_binomial", "wilson_ci", "exact_mcnemar", "cluster_bootstrap_ci", "cohen_kappa", "holm"],
  fallback="wilson_ci", support_rule="holm_p < 0.05 and notes_only_clear_accuracy > 0.90")
