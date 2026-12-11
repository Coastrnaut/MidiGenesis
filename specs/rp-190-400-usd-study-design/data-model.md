# Data model: RP-190

- **Acceptance item** (7): id A1..A7, ledger text, verdict {MET, NOT MET, BLOCKED}, evidence (file:line, commit or
  program output), blocker (actor and act) when BLOCKED.
- **Disposition row** (25): id (b140-F1..F20, b141-1..5), disposition (fixed/default/owner), v6.5 sections, v6.6
  sections (grep of the marker in the v6.6 blob), found yes/no.
- **Money value**: name, formula source (§), computed value, stated value, stated line, equal yes/no.
- **Steer value row** (8): steer text, design line, condition, research match note, ST tick (empty).
- **Literal row** (3): id L2/L3/L6, b136 text, design cell text, differences count.
- **Placement row** (6): FB id, subject, v6.6 section or "not applicable" + reason, holding MG row or amendment, commit.
- **Dry hash**: commit, path, blob id, CR count, heading count, byte end, sha256, label "dry, not H1".
- **Design note**: id, v6.6 line, finding, proposed text (for the writer after review).

Rule: a verdict MET needs evidence; a review not given is BLOCKED; the ST column is never filled by research.
