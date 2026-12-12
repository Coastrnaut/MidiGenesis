# Contract: motif development (MG-1070)

## include/midigenesis/generators/motif_develop.h (namespace mg::gen::motif)
- `Result<NoteFigure> figureFromNotes(const Composition&, const SourceSelection&)`.
- `Result<std::pair<std::vector<Note>, RelationReport>> answer(const Composition&, const NoteFigure&, const AnswerSpec&)`.
- `Result<std::pair<std::vector<Note>, RelationReport>> varyRhythm(const NoteFigure&, const RhythmRelation&)`.
- `Result<std::pair<std::vector<Note>, RelationReport>> alternateEnding(const Composition&, const NoteFigure&,
  const EndingSpec&)`.
- `analysis::Finding landingFinding(const Composition&, StableId track, const Note& last, const EndingSpec&)`.
- `Result<edit::ScopedProposal> placeDevelopment(const Composition& base, std::string baseToken, StableId track,
  std::vector<Note> notes, edit::RegenScope scope, std::vector<StableId> extraProtected = {})`.
- `std::string relationReportText(const RelationReport&)` - deterministic, one pair per line.

## motif_transforms.h
- `Result<Figure> dottedPairs(const Figure&)` - not listed in `transformCatalog()`; errors motif.invalid ("no equal
  pair"), motif.locked.
