# Data model: RP-163

- **Feature record (R6-NNN)** - fields as `.autonomy/ledger.json` pending records (id, name, phase, predecessors,
  slug, spec_path, scope, acceptance, state=pending, attempts=0, checks=[], evidence=[], blocker=null,
  real_validation={state: not_applicable}, ...) plus extras speckit_prompts, paper_claims, theme, experiments,
  evidence_expected, files, kind (build|experiment|research-only), cost (offline). Unique sorted ids; predecessors
  form a DAG rooted at MG-643; experiment features reach R6-061.
- **Experiment entry (E-NN)** - 16 fields (validator EXP_FIELDS); Cost class "offline"; Features field lists its one
  owning experiment feature.
- **Theme (T-N)** - id, title, claims/reasons, six plan fields; at least one feature.
- **Block module** - Python file in `tools/blocks/` that updates PH/THEMES and calls th/F/X in its own id range.
- **Spot-check row** - doi, block, cited first author/year, Crossref first author/year, verdict (ok/mismatch/404).
- **Research ledger entry (RP-163)** - id, title, kind, priority, acceptance, status=implemented_awaiting_review,
  evidence[], blockers[], spec, progress.speckit.
