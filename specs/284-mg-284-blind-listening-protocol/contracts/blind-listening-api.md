# Contract: blind listening API (mg::blind)

- `const std::vector<RatingScale>& preregisteredScales()`; `Status validateDesign(design)` (`blind.bad_design`).
- `Result<PreparedStimulus> prepareStimulus(source, design)`: `blind.render_failed`, `blind.silent_stimulus`; `double rmsDbfs(buffer)`.
- `Result<StudyPackage> buildStudy(design, stimuli)`: `blind.incomplete_set`, `blind.mixed_instruments`, `blind.unequal_length`, `blind.order_infeasible`.
- `Json manifestJson(pkg)`, `Json keyJson(pkg)`, `std::string ratingFormCsv(pkg, rater)`, `Status writeStudyPackage(pkg, dir)`.
- `Result<ResponseSet> parseFilledForm(pkg, rater, csv)`: `blind.bad_form`.
- `Result<DataExport> exportData(pkg, responses)`: `blind.not_locked`, `blind.duplicate_rater`.
