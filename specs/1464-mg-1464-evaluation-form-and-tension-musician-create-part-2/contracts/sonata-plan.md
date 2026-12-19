# Contract: sonata plan (MG-1464)

`bool af::isSonataForm(const std::vector<std::string>& labels)`: true when theme1, theme2, development, recap_theme1
and recap_theme2 are all present.

`std::string af::sonataRole(const std::string& label)`: the role name for a label (unknown labels: "development").

`Result<std::vector<Note>> af::sonataFormNotes(const std::vector<SonataSpan>& sections, const StrategyInput& in,
RandomStream& rng)`: notes for the whole span, sorted by start then pitch; each section's bars hold the statements of
spec FR-002. Errors: `form.infeasible` (limits, bar sum), `form.budget` (step budget).

Song generation: a part with engine `af_sonata` in a song whose section labels form a sonata form takes its notes per
section from this plan (report note), else (refused) the existing route with a report note.
