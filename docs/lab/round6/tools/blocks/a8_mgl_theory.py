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
  pitch class of the last chord-map root by 1.25, so the "realised key" reads the declared chord map (a circularity
  R6-007 must not inherit); theorist cadence findings in src/orchestration/theorist.cpp. None has a measured error rate.
- Stored Round 5 LLM attempts with diagnostics: .autonomy/evidence/MG-642/real-song/ (stages/*.json including
  S1.turn1.refused.json, wire-claude.jsonl, wire-qwen.jsonl) and docs/lab/p1/RESULTS.md (refusals with codes such as
  mgl.sem.duplicate_name and mgl.arr.too_many_tracks). The corpus is small; counts are observational.

Does not overlap: E05/R6-021 (validator false-pass/false-reject on seeded patches; this block measures parser crash
freedom, round trips, diagnostic information and fix effectiveness), E13/R6-046 (overall refusal and repair rates; this
block counts per diagnostic code), E41/R6-140 (transposition equivariance of analyzers; this block measures accuracy
against constructed labels), R6-007 (adherence instrument; it may call the notes-only key mode of R6-177).
New files: src/mgl/grammar_export.cpp, src/mgl/grammar_fuzz.cpp, src/mgl/roundtrip_check.cpp, src/mgl/fixits.cpp,
src/mgl/diagnostic_registry.cpp and their headers, src/theory/checkers_voice.cpp, src/theory/checkers_harmony.cpp,
src/theory/checkers_key.cpp, include/midigenesis/theory/checkers.h, src/cli/mgl_grammar_cli.cpp, src/cli/theory_cli.cpp,
docs/mgl/grammar/*, tests/r6/mgl/*, tests/r6/theory/*, scripts/r6/mgl/*, scripts/r6/theory/*.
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
STORED = (".autonomy/evidence/MG-642/real-song/ (stages/*.json, wire-claude.jsonl, wire-qwen.jsonl), docs/lab/p1/, "
          "MG-624 refused-plan drafts in workspace fixtures and the R6-106 replay store")

# ---------------------------------------------------------------- themes
th("T28", "C01-R2, C05-R3, C05-R1, C06-R1, C02-R4, C03-R3, C03-R4, C11-R4, C20-R1, C20-R3, C20-R4, C09-R4",
   "MGL is a published, machine-readable language: grammar-derived sentences parse, every input fails in bounded "
   "time with stable diagnostics, formatting is idempotent and round-trips (E49), every error carries a code, locator "
   "and fix hint, and richer diagnostic information raises one-turn mechanical repair success on seeded and mined "
   "errors (E50). " + B_GF + "; " + B_DIAG + ".",
   "A crash, timeout or unbounded diagnostic on any generated input, a grammar-derived sentence the parser rejects, a "
   "non-idempotent format (E49), or no repair gain from hints and fixes over locator-only diagnostics (E50).",
   "MG-166 byte-mutation fuzzer at matched case count; uniform (not coverage-guided) grammar expansion; locator-only "
   "and code-only diagnostics as information ablations; stored Round 5 repair turns as the observational replay.",
   OFF,
   "C01-R2 rests on a typed, parse-checked plan making malformed output detectable, and C05-R3 on validation with fix "
   "hints; neither the parser's robustness beyond mutation nor the value of hints has been measured, and the text "
   "grammar agents would need is incomplete (31 of 51 keywords).",
   "Support: C01/C05 may say the language was fuzzed from its published grammar with counts and bounds, and that "
   "hints and fixes measurably help a mechanical repairer. Null: hints reported as present but of unshown benefit. "
   "Contrary: crashing or drifting productions named; C05-R3 narrowed to codes whose hints work.")

th("T29", "C15-R1, C15-R4, C03-R1, C03-R3, C02-R3, C17-R3, C13-R1, C01-R3, C01-R4, C20-R2",
   "The music-theory checks MidiGenesis uses (" + RULES + ", and key estimation) report located instances with measured "
   "precision and recall on constructed labelled fixtures, agree with an independent reference implementation written "
   "from textbook definitions (E51), and the shipped key estimate is accurate on notes alone and does not follow the "
   "declared chord map when notes and chords disagree (E52). " + B_VL + "; " + B_KEY + ".",
   "Any rule whose precision or recall upper Wilson bound is below 0.90, product-reference kappa below 0.80 for a rule "
   "(E51), shipped key accuracy upper bound below 0.90 on the clear class, or the shipped estimate following a planted "
   "contradictory chord map in more than 10% of cases (E52).",
   "Independent reference implementation (Python, written from definitions only); a trivially permissive and a "
   "trivially strict checker as known-bad controls; Krumhansl-Kessler, Temperley and Albrecht-Shanahan profile "
   "variants; notes-only vs shipped key mode.",
   OFF,
   "C15 and C03 say rules are checkable and hold by construction, and R6-007 uses a realised-key estimate as a "
   "non-circular check, yet no theory checker has an error rate and the shipped key estimate reads the chord map.",
   "Support: C15/C03 cite per-rule precision and recall with intervals; R6-007 cites the notes-only key accuracy. Null: "
   "rules listed as undetermined. Contrary: failing rules named and removed from evidence; the key check is labelled "
   "circular where it follows the chord map.")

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
  "mg_core MGL module (Qt-free); calls parser, formatter, ast_json, compiler and patch APIs in process.")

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
  ["docs/mgl/grammar/diagnostics.json", "docs/round6/mgl-diagnostic-quality.md generated table"],
  "Behaviour: every MGL error has a registered code and a measured share of located, hinted diagnostics, so 'fix "
  "hints' in C05-R3 is a number (C05-R3, C06-R1). " + B_DIAG + ".",
  "A code is emitted that the registry lacks, or Q2 is scored without a seeded span.",
  "Seeded invalid documents from R6-167 plus hand-written seeds in tests/r6/mgl/diagnostics/seeds/.",
  [("Q3 scoring?", "Mechanical: the offending token text or value appears in the message; no judgement."),
   ("Locator tolerance?", "Same line and within the seeded token span, or one token before or after; JSON pointer "
    "equal or a prefix."),
   ("Adding missing hints?", "Not here; R6-170 adds machine-applicable fixes for the most frequent codes."),
   ("Warnings and notes?", "Scored separately; the primary rates cover errors only.")],
  "mg_core MGL module (Qt-free) for the registry; the source scan and the generated table are Python with "
  "`python -I` under scripts/r6/mgl/.")

F(170, "Machine-applicable fixes for the most frequent diagnostics", "AA", [R + "169", R + "172"], "T28", "build",
  "offline", ["C06-R1", "C05-R3", "C02-R4"], [],
  ["src/mgl/fixits.cpp", "include/midigenesis/mgl/fixits.h", "src/mgl/diagnostic.cpp",
   "include/midigenesis/mgl/diagnostic.h", "tests/r6/mgl/fixits/"],
  "Add an optional structured fix to Diagnostic (zero or more text edits: byte span plus replacement, or JSON-pointer "
  "plus value, with a one-line rationale) and implement fixes for at least the 12 codes ranked highest by the R6-172 "
  "taxonomy and R6-169 census (for example nearest-name suggestions for undeclared references and duplicate names, "
  "closing an unclosed block, clamping a REGISTER into the role gate range, reassigning a free MIDI channel, "
  "repairing a bar sum); fixes are offered, never applied automatically; applying a fix must yield a document "
  "without that diagnostic and with no new error, checked for every offered fix in the test; `mgl validate --json` "
  "and the MCP `mgl_validate` result carry the fix fields additively",
  ["core.r6_mgl_fixits", "core.r6_mgl_fixits_no_new_errors", "cli.r6_mgl_validate_fix_json"],
  "For each of the 12+ codes, at least 95% of seeded instances receive a fix and applying it removes the diagnostic "
  "without introducing a new error; existing diagnostic text and codes are unchanged (golden test); the JSON output "
  "adds fields only",
  ["tests/r6/mgl/fixits/results.json", "docs/round6/contracts/mgl-fixits.md"],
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
  ["docs/mgl/grammar/versioning.md", "tests/r6/mgl/versions/", "scripts/r6/mgl/grammar_diff.py"],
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

F(172, "LLM-plan diagnostic taxonomy from stored Round 5 attempts", "AA", [R + "169"], "T28", "build", "offline",
  ["C01-R2", "C11-R4", "C06-R1"], [],
  ["scripts/r6/mgl/mine_diagnostics.py", "tests/r6/mgl/taxonomy/", "docs/round6/mgl-error-taxonomy.md"],
  "Mine every stored redacted Round 5 attempt that carries MGL diagnostics (" + STORED + ") at 0 USD and with no "
  "provider call: per attempt the provider and recorded model id, stage, turn (first or repair), each diagnostic "
  "code with its R6-169 registry stage and grammar production, and whether the next turn removed it; output a "
  "per-code frequency table (first turn vs repair turn, per provider), a mapping of codes to productions and rule "
  "families, and the repair-turn removal rate per code; records without diagnostics are counted, not dropped; the "
  "tool reads only redacted fields and writes no MGL text into the report beyond the diagnostic line",
  ["governance.r6_mgl_mine_diagnostics", "governance.r6_mgl_mine_diagnostics_redaction"],
  "Runs on the stored records offline; every record is counted (with diagnostics, without, unreadable); output is "
  "deterministic; a planted record with an unredacted canary string makes the tool refuse; tests named here pass",
  ["docs/round6/mgl-error-taxonomy.md", "tests/r6/mgl/taxonomy/taxonomy.json"],
  "Behaviour: the diagnostics agents actually hit are counted per code and provider, so fixes and grammar work "
  "target observed failures (C01-R2, C11-R4). " + B_REPAIR + ".",
  "A stored record is skipped silently, or a code is counted without a registry entry.",
  "Stored redacted Round 5 attempts only; no new calls.",
  [("Too few records?", "Reported with n per cell; the table is observational and feeds R6-170 ranking only, never a "
    "rate claim on its own."),
   ("Overlap with E13?", "E13 counts refusal and repair rates overall; this counts per diagnostic code and maps codes "
    "to the grammar."),
   ("Lint lines like `lint.range.role_gate | 33:1 | ...`?", "Parsed into code and locator; free text is not stored.")],
  "Governance-only: Python under scripts/r6/mgl/ with `python -I`, standard library only, no C++ or CMake.")

F(173, "Agent-facing MGL grammar bundle in CLI and MCP", "AA", [R + "166", R + "169", R + "061"], "T28", "build",
  "offline", ["C05-R1", "C01-R2", "C03-R3"], [],
  ["src/cli/mgl_grammar_cli.cpp", "src/mcp/mgl_tools.cpp", "tests/r6/mgl/cli/",
   "docs/mgl/README.md"],
  "`midigenesis mgl grammar --format ebnf|json`, `midigenesis mgl diagnostics --list|--explain <code>` and `mgl fuzz "
  "--grammar` on the R6-061 conventions (JSON in and out, stable exit codes, batch mode, run manifest); one read-only "
  "MCP tool `mgl_grammar` returning the grammar JSON and the registry entry for a code (within the 20-tool role "
  "subsets); docs/mgl/README.md points to the bundle so a Claude Code session can write valid MGL from the "
  "grammar instead of examples alone",
  ["cli.r6_mgl_grammar", "cli.r6_mgl_diagnostics_explain", "mcp.r6_mgl_grammar_tool"],
  "Outputs are byte-identical to the committed docs/mgl/grammar files; `--explain` covers every registered code; the "
  "MCP tool is read-only and offline; usage errors exit 2; no outbound connection",
  ["cli.r6_mgl_grammar golden output", "docs/round6/contracts/mgl-grammar-cli.md"],
  "Behaviour: an agent can fetch the complete grammar and an explanation of any diagnostic from the shipped CLI or "
  "MCP before writing MGL (C05-R1, C01-R2).",
  "The CLI or MCP grammar differs from the committed file, or a code has no explanation.",
  "Generated grammar and registry files.",
  [("New MCP tool budget?", "One read-only tool; role subsets that need it swap it in within the 20-tool limit."),
   ("Prompt-kit change?", "A pointer paragraph only; prompt A/B effects are not claimed here."),
   ("Subcommand registration?", "One dispatch line in the existing `mgl` command; the code lives in the new file.")],
  "Thin CLI and MCP wrappers over mg_core (Qt-free) following the R6-061 conventions; no Qt, no network.")

F(174, "E49 MGL grammar-fuzz census", "AA", [R + "002", R + "004", R + "061", R + "167", R + "168", R + "173"],
  "T28", "experiment", "offline", ["C01-R2", "C05-R3", "C20-R3", "C03-R4"], ["E49"],
  ["tests/r6/e49/", "docs/round6/results/E-49/"],
  "Run E49 via `midigenesis mgl fuzz --grammar` and the MG-166 mutation baseline: valid derivations, "
  "invalid-by-construction mutants and seeds from R6-004 and stored Round 5 MGL through every stage with crash, time, "
  "diagnostic-bound, stability and round-trip checks",
  ["research.r6_e49"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-49/result.md", "docs/round6/results/E-49/counterexamples/"],
  "See E49.", "See E49 null rule.", FIX + "; R6-167 generated sentences; stored Round 5 MGL as seeds.",
  [("Product bugs found?", "Reported as the result with shrunk inputs; fixes are separate bugs and never re-run into "
    "this entry."),
   ("Time budget changes?", "Frozen in the entry; a case over budget is a finding, not an exclusion."),
   ("Baseline settings?", "MG-166 `mgl fuzz` defaults with the case count matched to the grammar arm.")],
  "Experiment via runner; CLI only.")

F(175, "E50 diagnostic information and fix effectiveness in a repair loop", "AA",
  [R + "002", R + "032", R + "061", R + "106", R + "170", R + "172"], "T28", "experiment", "offline",
  ["C05-R3", "C06-R1", "C02-R4", "C01-R2"], ["E50"],
  ["tests/r6/e50/", "docs/round6/results/E-50/"],
  "Run E50 on the mock provider (scripted mechanical repairer, R6-032) and the replay arm (R6-106) of stored Round 5 "
  "repair turns at 0 USD: seeded and mined errors under four diagnostic-information arms, scored for one-turn repair "
  "and collateral change; songs without a stored repair turn are missing cells. A paid arm is an optional extension "
  "(not part of pass; needs a new owner cap)",
  ["research.r6_e50"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-50/result.md", "docs/round6/results/E-50/manifest.json"],
  "See E50.", "See E50 null rule.",
  "R6-169 seeded error set (frozen), R6-172 mined instances, stored redacted Round 5 repair turns.",
  [("What does the mock repairer show?", "Whether the diagnostic carries enough information for a fixed mechanical "
    "policy to repair; it is a property of the diagnostics, not of any language model."),
   ("Repairer policy frozen?", "Yes; its rules and sha256 are part of the entry, written before the run."),
   ("Replay arm resend?", "Never; recorded responses are re-executed through the CLI only.")],
  "Experiment via runner; CLI only.")

# ---------------------------------------------------------------- AB theory checker validation
F(176, "Constructed labelled theory fixtures", "AB", [R + "001", R + "004"], "T29", "build", "offline",
  ["C15-R1", "C15-R4", "C13-R1"], [],
  ["tests/r6/theory/fixtures/", "scripts/r6/theory/make_fixtures.py", "docs/round6/contracts/theory-fixtures.md"],
  "A seeded generator of small constructed passages (two-voice, four-voice chorale-style, and pop textures of "
  "melody, chords and bass) with planted, labelled instances of every rule (" + RULES + ") and of keys: positives at "
  "known bar, beat and voices; hard negatives (near misses: contrary fifths, fifths across a rest, fifth to twelfth "
  "by contrary motion, static doubled octaves, leading tone in an inner voice moving down by the inner-voice "
  "exception, crossing for one onset only, spacing exactly an octave); key passages in all 24 keys in six classes "
  "(clear diatonic, melody only, bass and chords only, modal Dorian and Mixolydian, relative-pair ambiguous, "
  "chromatic and pentatonic controls) at 2, 4 and 8 bars, plus contradiction cases whose chord map is in a different "
  "key than the notes; labels come from construction only, written to JSON beside each SMF and MGL file; "
  "development and test splits fixed by seed; sha256 manifest",
  ["governance.r6_theory_fixtures_manifest", "core.r6_theory_fixtures_load"],
  "At least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label "
  "carries its construction parameters; manifest hashes match; no passage is derived from an existing piece",
  ["tests/r6/theory/fixtures/manifest.json", "docs/round6/contracts/theory-fixtures.md"],
  "Behaviour: every theory rule and the key estimate can be scored against labels known by construction, including "
  "near misses (C15-R4, C13-R1). " + B_VL + ".",
  "A label disagrees with its construction parameters, or a rule lacks hard negatives.",
  "Generated by the script from seeds of the 20261203 family; no copied music or corpora.",
  [("Who decides the labels?", "The construction: each planted instance is created by an operation with a known "
    "rule label; no checker output is used as a label."),
   ("Definition source?", "docs/round6/contracts/theory-fixtures.md states each rule from textbook definitions "
    "(Huron 2001 for the voice-leading rules) before generation."),
   ("Accidental instances?", "Generation rejects passages containing unplanted instances by an exhaustive brute-force "
    "check of the definition, recorded per passage."),
   ("MGL or SMF?", "Both: SMF for checkers, MGL where the passage is expressible, so CLI and MCP paths are tested.")],
  "Governance and fixtures: Python with `python -I`, standard library only; files read by mg_core tests and the CLI.")

F(177, "Located theory checkers in mg_core with CLI", "AB", [R + "176", R + "061"], "T29", "build", "offline",
  ["C15-R1", "C15-R4", "C03-R1", "C03-R3", "C02-R3"], [],
  ["src/theory/checkers_voice.cpp", "src/theory/checkers_harmony.cpp", "src/theory/checkers_key.cpp",
   "include/midigenesis/theory/checkers.h", "src/cli/theory_cli.cpp", "tests/r6/theory/checkers/"],
  "One Qt-free checker API that reports located findings (track, bar, beat, voices, rule id, severity, evidence "
  "pitches) for " + RULES + ", reusing the existing logic of metric_voice.cpp, theory::checkFirstSpecies, "
  "checkInstrument and classifyCadence; a key checker exposing the shipped estimateKey unchanged plus a notes-only "
  "mode (no chord-map boost) and selectable profile sets (Krumhansl-Kessler, Temperley 1999, Albrecht-Shanahan) with "
  "duration weighting; `midigenesis theory check --rules ... --key-mode shipped|notes-only --json` over SMF, MGL "
  "and .mgproj on the R6-061 conventions (stable exit codes, batch mode, run manifest)",
  ["core.r6_theory_checkers", "core.r6_theory_checkers_consistency", "cli.r6_theory_check"],
  "Every voice.* metric value equals the rate derived from the located findings on the R6-004 songs (consistency "
  "with the shipped metrics); the shipped key mode returns exactly estimateKey's result; development-split fixtures "
  "are found at their planted locations; no existing metric value or golden changes",
  ["cli.r6_theory_check golden reports", "docs/round6/contracts/theory-checkers.md"],
  "Behaviour: each theory rule the product checks reports where it fires, and the key estimate can be run on notes "
  "alone, so adherence and critique can cite located, non-circular evidence (C15-R4, C03-R3). " + B_VL + "; " + B_KEY
  + ".",
  "A voice.* metric disagrees with its located findings, or the notes-only mode reads the chord map.",
  "R6-176 development split and R6-004 songs.",
  [("Change existing metrics?", "No; the checkers sit beside them and a test proves equal rates."),
   ("Notes-only as default for R6-007?", "Offered as an option; R6-007 decides, citing E52."),
   ("Cadence on notes or on the chord map?", "Both modes: realised notes (bass and soprano at the phrase end) and "
    "declared chord map, reported separately."),
   ("Profile values?", "Published profile numbers from the cited papers, entered with their source; no corpus is "
    "read.")],
  "mg_core theory module (Qt-free, no I/O); src/theory gains checker files that call into analysis helpers through "
  "existing headers; thin CLI in src/cli; no Qt, no network.")

F(178, "Independent reference checkers written from definitions", "AB", [R + "176"], "T29", "build", "offline",
  ["C13-R1", "C15-R4", "C20-R2"], [],
  ["tests/r6/theory/reference/", "docs/round6/contracts/theory-reference-protocol.md"],
  "A second implementation of every rule and the key estimate in Python (standard library only), written from the "
  "definitions document of R6-176 without reading src/theory, src/analysis/metric_voice.cpp or "
  "tests/oracles/metric_family_oracle.py (the clean-room protocol is recorded: author, sources read, date); input is "
  "the plain JSON note list exported by the CLI; output is the same located-finding JSON as R6-177; music21 is not "
  "used unless its licence is confirmed compatible and it runs offline without corpus download, decided and recorded "
  "in the protocol before use",
  ["governance.r6_theory_reference", "governance.r6_theory_reference_selftest"],
  "Every rule passes hand-worked unit examples in the definitions document; outputs follow the shared finding "
  "schema; the protocol file lists the sources read; tests named here pass",
  ["tests/r6/theory/reference/", "docs/round6/contracts/theory-reference-protocol.md"],
  "Behaviour: each product checker has an independent second opinion for disagreement analysis, so agreement is not "
  "the product agreeing with itself (C13-R1, C20-R2). " + B_VL + "; " + B_KEY + ".",
  "The reference reads product code, or fails a hand-worked example.",
  "Hand-worked examples in the definitions document; R6-176 development split.",
  [("Why Python?", "Different language and author than the C++ checkers reduce shared mistakes; standard library "
    "keeps it offline."),
   ("Disagreements with the definitions document?", "The document wins; both implementations are scored against "
    "construction labels in E51."),
   ("Relation to tests/oracles?", "Independent of the existing oracle; E51 reports three-way agreement where the "
    "oracle covers a rule.")],
  "Governance-only: Python under tests/r6/theory/reference with `python -I`; no C++ or CMake.")

F(179, "E51 theory-checker precision, recall and disagreement", "AB",
  [R + "002", R + "061", R + "177", R + "178"], "T29", "experiment", "offline",
  ["C15-R4", "C15-R1", "C13-R1", "C03-R1", "C02-R3", "C17-R3"], ["E51"],
  ["tests/r6/e51/", "docs/round6/results/E-51/"],
  "Run E51 via `midigenesis theory check` and the reference checkers on the R6-176 test split and on unlabelled "
  "R6-004 songs and engine output; per-rule precision and recall with Wilson intervals and product-reference "
  "agreement with categorised disagreements",
  ["research.r6_e51"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-51/result.md", "docs/round6/results/E-51/disagreements.json"],
  "See E51.", "See E51 null rule.", "R6-176 test split (frozen); R6-004 songs; engine output from R6-004 briefs.",
  [("Disagreement adjudication on unlabelled songs?", "By the written definition applied by a third mechanical "
    "brute-force check; no listening and no judgement calls."),
   ("Threshold tuning?", "On the development split only, frozen before the test split is read."),
   ("Failing rule?", "Named in the result and on its metric card; product fixes are separate bugs.")],
  "Experiment via runner; CLI only.")

F(180, "E52 key-estimation accuracy, agreement and chord-map circularity", "AB",
  [R + "002", R + "061", R + "177", R + "178"], "T29", "experiment", "offline",
  ["C01-R4", "C01-R3", "C13-R1", "C20-R2"], ["E52"],
  ["tests/r6/e52/", "docs/round6/results/E-52/"],
  "Run E52 via `midigenesis theory check --rules key` in shipped and notes-only modes with three profile sets, and "
  "the reference key finder, on the 4,320 R6-176 key passages including chord-map contradiction cases",
  ["research.r6_e52"], "Registered analysis ran; result recorded (including null or contrary) with manifest",
  ["docs/round6/results/E-52/result.md", "docs/round6/results/E-52/manifest.json"],
  "See E52.", "See E52 null rule.", "R6-176 key passages (frozen).",
  [("Modal passages?", "Scored for tonic only and reported separately; not in the primary."),
   ("Ambiguous relative pairs?", "Separate class; partial credit table reported, excluded from the primary."),
   ("Consequence for R6-007?", "If shipped mode follows contradictory chord maps above 10%, the result recommends "
    "the notes-only mode for adherence; the switch is a separate change.")],
  "Experiment via runner; CLI only.")

# ---------------------------------------------------------------- experiments
X(49, "MGL grammar-fuzz census",
  "Is the MGL pipeline crash-free and bounded on inputs derived from its published grammar, do grammar-derived "
  "sentences parse, and do formatting and representation changes round-trip?",
  ["C01-R2", "C05-R3", "C20-R3", "C03-R4"], ["R6-174"],
  "Arms: (1) coverage-guided grammar derivations (R6-167 valid mode); (2) invalid-by-construction grammar mutants "
  "(10 classes, expected code and span labelled); (3) MG-166 byte-mutation baseline (`mgl fuzz`) at matched case "
  "count; (4) ablation: uniform grammar expansion without coverage guidance. Seeds: R6-004 songs and stored Round 5 "
  "MGL. Every case runs lex, parse, semantic, lint, format, compile and the R6-168 round-trip properties.",
  "20,000 valid derivations, 20,000 invalid mutants (2,000 per class), 20,000 baseline mutants and 20,000 uniform "
  "derivations; unit = case. With zero failures in 60,000 cases of arms 1-3, the failure rate is bounded below "
  "5e-5 (rule of three); per mutation class, Wilson half-width <= 0.01 at a rate of 0.95.",
  "Bounded-failure rate: share of all cases with no exception, no stage over the 2 s per-case budget and bounded "
  "sanitized diagnostics, with Wilson 95% interval and the rule-of-three bound when no failure occurs.",
  "Grammar-parser agreement (valid derivations rejected = grammar drift); invalid-mutant rejection rate and "
  "expected-code match per class; diagnostic stability under rerun and whitespace and comment perturbation; "
  "round-trip property rates P1-P5; production and alternative coverage per arm; p99 time vs input size (log-log "
  "slope with bootstrap CI; slope above 1.2 flagged as superlinear); distinct findings per arm.",
  "Census with Wilson intervals (" + B_STAT + "); arms compared descriptively on coverage and distinct findings; "
  "every finding shrunk and listed with seed; no hypothesis tests.",
  "Fixed case counts; no early stop; a run that exhausts `--max-seconds` is reported as incomplete, never as a pass.",
  "offline",
  "Any reproducible crash, budget overrun or unbounded diagnostic; any valid derivation the parser rejects; any "
  "round-trip property failure on a valid document.",
  "C01-R2 and C05-R3 may say the language was fuzzed from its published grammar with the stated counts and bound, "
  "and that formatting round-trips at that n.",
  "No failures: reported with the rule-of-three bound and the coverage reached; the claim states what was covered.",
  "Failures are listed by production and stage with shrunk inputs; C01-R2 is narrowed until fixed and re-measured "
  "under a new entry.")

X(50, "Diagnostic information and fix effectiveness (mock and replay)",
  "Does richer diagnostic information (locator, message, hint, machine-applicable fix) raise one-turn repair success "
  "of invalid MGL without collateral change, and which codes do recorded model repair turns fail to remove?",
  ["C05-R3", "C06-R1", "C02-R4", "C01-R2"], ["R6-175"],
  "Items: seeded errors from the R6-169 census (each reachable code, 25 items) plus mined error instances from "
  "R6-172 re-seeded into R6-004 songs. Arms (information given to the repairer, within item): A code only; B code, "
  "locator and message; C B plus hint; D C plus R6-170 fix. Mock arm: a frozen mechanical repairer scripted on the "
  "R6-032 mock provider (applies a fix if given; else parses `did you mean` and nearest-name hints; else edits the "
  "located token toward the nearest grammar-valid alternative; else deletes the located item); it measures the "
  "information content of diagnostics, not a model. Replay arm (R6-106): stored Round 5 repair turns where "
  "diagnostics were fed back, scored per code for removal in the next turn (observational). " + PROVIDER,
  "About 1,000 items x 4 arms, paired by item; unit = item, clustered by code. With 1,000 pairs McNemar has about "
  "0.8 power to detect a 5-point difference when at least 8% of pairs are discordant at Holm-adjusted alpha 0.0167. "
  "Replay: all stored repair turns (census; n reported per code).",
  "One-turn repair success (document validates with no error and the AST outside the seeded span is unchanged), "
  "paired difference arm C minus arm B, with code-cluster bootstrap 95% CI.",
  "D minus C and B minus A; collateral-change rate per arm; success per stage and per code; new-error rate; replay "
  "removal rate per code with Wilson intervals, split by whether the code had a hint.",
  "Exact McNemar per contrast (C vs B, D vs C, B vs A), Holm across the 3 at alpha 0.05; code-cluster percentile "
  "bootstrap (10,000, seed 20261203) for differences; replay arm descriptive with Wilson intervals (" + B_STAT + ").",
  "Fixed item set; no interim looks.", "offline",
  "Arm C not better than arm B (Holm p >= 0.05 or CI includes 0) and arm D not better than arm C: hints and fixes "
  "carry no repair information beyond the locator for a mechanical repairer.",
  "C05-R3 and C06-R1 may say hints and fixes measurably carry repair information, with the difference and interval; "
  "C02-R4 may cite replay removal rates per code as observational.",
  "No difference distinguishable: hints described as present but of unshown benefit; the replay table is reported as "
  "observational with its n.",
  "Hints or fixes lower success or add collateral change: the codes involved are named, C05-R3 narrowed and the "
  "hint text filed for repair.",
  seeds="Seeds from the 20261203 family listed in the manifest; binaries pinned by sha256 with compiler full version "
        "and flags (R6-003); seeded item set and repairer policy pinned by sha256; stored-response set pinned by "
        "manifest hash; entry hash checked by the R6-002 runner. Mock arm (R6-032, 0 USD) and replay only; recorded "
        "responses are never resent; no silent provider fallback or switch. Optional extension (not part of pass; "
        "needs a new owner cap): a pinned paid or local model as repairer.")

X(51, "Theory-checker precision, recall and disagreement",
  "How accurately do the product's theory checkers find planted instances of " + RULES + ", and where do they "
  "disagree with an independent reference implementation?",
  ["C15-R4", "C15-R1", "C13-R1", "C03-R1", "C02-R3", "C17-R3"], ["R6-179"],
  "Checkers: product (R6-177) and reference (R6-178); the existing Python oracle where it covers a rule (three-way). "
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
  "F1; recall on hard negatives (false-alarm rate on near misses); Cohen's kappa product vs reference per rule on all "
  "candidate locations with bootstrap CI; disagreement categories with counts; three-way agreement with the oracle; "
  "consistency of voice.* metric rates with located findings; cadence detection on realised notes vs declared chord "
  "map.",
  "Wilson intervals per rule (" + B_STAT + "); passage-cluster percentile bootstrap (10,000, seed 20261203) for kappa; "
  "no hypothesis tests across rules; verdicts `holds`, `fails` (an upper bound below 0.90) or `undetermined`.",
  "Fixed sets; no interim looks; thresholds frozen on the development split.", "offline",
  "A rule's precision or recall upper bound below 0.90, kappa below 0.80 for a rule, or a control checker scoring "
  "inside the passing range (the scoring is then void).",
  "C15-R4 and C03-R3 may cite per-rule precision and recall with intervals; C02-R3 and C17-R3 may cite measured "
  "cadence detection on realised notes.",
  "Undetermined rules are listed; the paper says their error rate is not established at this n.",
  "Failing rules are named, their cards and metric descriptions say so, and the paper stops citing them as checked.")

X(52, "Key-estimation accuracy, agreement and chord-map circularity",
  "How accurate is the shipped key estimate on constructed passages, does it agree with an independent key finder, "
  "and does it follow the declared chord map when notes and chords disagree?",
  ["C01-R4", "C01-R3", "C13-R1", "C20-R2"], ["R6-180"],
  "Estimators: shipped estimateKey (reads chord map); notes-only mode; notes-only with Temperley 1999 and "
  "Albrecht-Shanahan 2013 profiles; reference key finder (R6-178). Data: R6-176 key passages in 24 keys x 6 classes "
  "x 3 lengths x 10 seeds, plus contradiction cases (notes in key X, chord map in key Y at fifth, relative and "
  "tritone distance). Baseline: a most-frequent-pitch-class tonic guess.",
  "4,320 passages plus 720 contradiction cases; unit = passage, clustered by seed. Per class-length cell (n = 240) "
  "Wilson half-width <= 0.065; for the primary (clear class, 8 bars, n = 240) about 0.03 at accuracy 0.95.",
  "Exact key accuracy (tonic and mode) of the shipped estimate on the clear diatonic class at 8 bars, Wilson 95% "
  "interval.",
  "Accuracy per class and length per estimator; weighted score with partial credit (fifth 0.5, relative 0.3, "
  "parallel 0.2); Cohen's kappa shipped vs reference and notes-only vs reference; chord-following rate (share of "
  "contradiction cases where the estimate equals the chord-map key and not the notes' key) per estimator; accuracy "
  "vs length curve.",
  "Wilson intervals (" + B_STAT + "); paired exact McNemar shipped vs notes-only on contradiction cases and on the "
  "clear class, Holm across the 2; seed-cluster percentile bootstrap (10,000, seed 20261203) for kappa.",
  "Fixed set; no interim looks.", "offline",
  "Shipped accuracy upper bound below 0.90 on the clear class, or a chord-following rate above 0.10 for the shipped "
  "estimate (the realised-key check is then partly circular).",
  "C01-R4 and R6-007 may cite the notes-only key accuracy as a non-circular realised-key check with its interval.",
  "Accuracy not distinguishable from 0.90: reported with the interval and the class and length where it holds.",
  "The shipped estimate follows the chord map or misses keys: the realised-key wording in C01-R4 is narrowed, the "
  "adherence instrument switches to the notes-only mode in a separate change, and the failing classes are named.")
