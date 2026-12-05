# Contract: metamorphic relations API (mg_core, Qt-free)

Header `include/midigenesis/analysis/metamorphic_relations.h`, namespace `mg::analysis::mr`. The relation catalogue,
footprints and expectation tables are specified in
`docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md` (deliverable) and plan.md; this file fixes the
call surface.

```text
const std::vector<RelationInfo>& catalogue();                 // 7 entries, catalogue order
const RelationInfo* findRelation(std::string_view name);      // nullptr when unknown
std::string kindName(ExpectationKind); std::string className(ComponentClass); std::string componentName(ScoreComponent);

Result<CaseResult<Composition>> transpose(const Composition&, int semitones);          // mr.bad_parameter unless 1<=|k|<=11
Result<CaseResult<Composition>> scaleTempo(const Composition&, Rational factor);       // factor in {1/2,3/4,3/2,2} or their inverses {2/3,4/3}
Result<CaseResult<Composition>> shiftTime(const Composition&, ShiftUnit unit, int amount); // Bars (n != 0) or Ticks (0<|d|<ticksPerBeat(0))
Result<CaseResult<Composition>> reorderTracks(const Composition&, const std::vector<int>& perm);
Result<CaseResult<Composition>> remapChannels(const Composition&, const std::vector<int>& perm16); // perm16[9]==9
CaseResult<Composition> respellComposition(const Composition&);                         // identity
Result<CaseResult<mgl::Document>> respellDocument(const mgl::Document&, RespellMode);   // BlackKeys | Full, involution
Result<CaseResult<mgl::Document>> reorderSections(const mgl::Document&, const std::vector<int>& perm); // perm[0]==0
std::vector<int> invertPermutation(const std::vector<int>&);

std::vector<Violation> checkDeclared(std::string_view relation, const RelationParams&, const Composition& before, const Composition& after);
std::vector<Violation> checkDeclaredDocument(std::string_view relation, const RelationParams&, const mgl::Document& before, const mgl::Document& after);
std::vector<ScoreComponent> changedComponents(const Composition& before, const Composition& after);  // what differs (sorted)
std::string respellPitchName(std::string_view name, RespellMode);     // enharmonic twin, empty when none ("C#4" -> "Db4")
std::string respellChordSymbol(std::string_view symbol, RespellMode); // root and slash bass twin, empty when none or not equal
std::string outcomeName(CaseOutcome);                                 // applied | identity | inapplicable
std::vector<std::uint8_t> smfBytes(const Composition&);  // midi::writeSmf(midi::compositionToSmf(c)) (current export version)
```

Reason codes (case outcome `inapplicable`): `transpose.out_of_range`, `tempo_scale.not_invertible`,
`tempo_scale.out_of_range`, `time_shift.before_start`. Invalid parameters fail with `mr.bad_parameter` (message names
the rule: `channel_remap.drum_channel`, `section_reorder.first_fixed`, `time_shift.not_sub_beat`, not a permutation,
size mismatch). No exit codes, CLI or MCP surface are added.
