# RP-176 status

State: done (2026-12-04).

Outputs
- docs/lab/paper/archive/reread-audit/manifest.json (pin 541a5aa6, 373 counted links), READER-BRIEF.md, FIXER-BRIEF.md
- docs/lab/paper/archive/reread-audit/reread-C01.json .. reread-C20.json (one reader per claim)
- docs/lab/paper/archive/reread-audit/fixes-C01.md .. fixes-C20.md (one fixer per claim)
- docs/lab/paper/archive/reread-audit/reread-summary.md (per-claim table, fixes, manuscript changes, round-14 outcome, totals, RP-177 handoff)
- docs/lab/paper/evidence/literature/review-round14-C05.json
- docs/lab/paper/tools/reread_audit.py (cites, check, counts, pin-check; text_method accepts xml/html/docx/markdown)

Checks
- `reread_audit.py check --complete`: covered=373/373 missing=0 duplicated=0 extra=0 files=20/20
- Verdicts: 207 ok, 158 minor, 8 major; hash failures 0; changes_counted 1
- Link-record fixes: 196 applied, 1 adapted, 0 obsolete; 33 manuscript items passed to the lead or false matches
- Manuscript: 20 sentences (lines 123 and 1078 one repeated sentence) and 5 reference entries changed, each logged in
  the wording_log of every citing claim record
- Round 14: C05-R2 Diff-XYZ partial -> uncounted (manuscript does not cite it)
- integrate.py: 372 counted (was 373), 298 works (was 299); build_sources --offline: 372/372 hash-verified, 0 network requests
- test_integrate_redteam.py: ok
- Checklists: audit.md 0 unticked, requirements.md 0 unticked
- Tasks: T001-T037 done (T025 not needed: no hash failure)
