# Research b:new: candidate features (strict 11.7.97 rule), 2026-12-11

## How the 1,280 b:new units are counted

- **Not product work: 208 units.** These are studies, records, owner decisions and process rules (the `not_a_feature` column in bnew-keys-*.tsv). They stay with their RPs or owner lists.
- **Product work: 1,072 units.** These were merged within six label groups (features-A..F.tsv) into 876 candidate features. A cross-group check then found 2 more pairs of the same ask, which are merged here:
  - FA-003 = FE-003: add album links command.
  - FD-108 = FF-164: sign evidence bundle with owner key.
- **Kept apart:** FC-003 and FE-008, "genre field in MGL". FE-008 also checks the field against the brief and uses it in analyze.

**Research candidate features: 874.**

| Group | Labels | Units | Features |
|---|---|---|---|
| A | evaluation-metrics | 183 | 149 |
| B | lab-experiments | 179 | 155 |
| C | generation, arrangement, research-method | 170 | 143 |
| D | provenance-audit, export | 161 | 121 |
| E | cli-mcp, workspace-locks, gui-studio | 173 | 140 |
| F | docs-process, provider-privacy, budget-cost, release-build | 206 | 167 (166 after the cross-group merge) |
| Cross-group merges | | | −2 |
| **Total** | | **1,072** | **874** |

## Caveats

- **Labels:** each unit got one label. The cross-group check compared exact action and artifact only, so a same ask worded differently under two labels may survive as two features.
- **Joint count still to come:** engineering's and Codex's b:new findings are not included here. The joint count needs the join with the lead's eng-*.tsv, and many of research's 874 may match Codex or engineering drafts.
