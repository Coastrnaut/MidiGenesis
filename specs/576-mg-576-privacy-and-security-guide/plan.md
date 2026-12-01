# Implementation Plan: MG-576 Privacy and security guide

**Branch**: `576-mg-576-privacy-and-security-guide` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Write `docs/guides/privacy-security.md` (provider data flow, transcript retention, archive/backup/export exclusions,
credential controls, audit, threat model alignment). Extend the MG-144 threat register with Round 3 threats T26..T32
whose mitigations cite existing tests; teach `scripts/threat_check.py` to find tests registered in `tests/*.cmake`
and by `mg_add_qtest`; regenerate `docs/security/threat-model.md`. Add a `privacy-security` entry to
`scripts/guide_facts_check.py` with two guide-specific rules (`threat`, `retention`) and their self-test mutations.
Link the guide from `docs/security.md`. CTest `docs.guide_privacy_security`.

## Technical Context

**Language/Version**: Markdown, JSON register, Python 3.10+ standard library.
**Testing**: `docs.guide_privacy_security`, `docs.guide_facts_negative`, `governance.threat_model`,
`governance.threat_model_negative`, `governance.provider_privacy`.
**Constraints**: offline, no product code change, no new provider statements (privacy notice stays the source), no
blanket retention promises, threat IDs continue at T26.
**Scale/Scope**: one guide (~250 lines), 7 new register threats, ~35 source facts.

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| V Test-first | pass | Red: checker on missing guide (exit 2) and on the register before T26+ (guide threat rule fails). |
| VI Honest claims | pass | No retention promises; provider facts only as the providers' statements via the privacy notice link. |
| VII Privacy | pass | Guide documents existing controls; secret-shape rule. |
| Studio 2.0 | pass | No credentials in workspace; transcripts opt-in, excluded from archives by default; deletion keeps music. |

Post-design: pass.

## Project Structure

```text
docs/guides/privacy-security.md          # new
docs/security.md                         # one Round 3 section with link
docs/security/threat-register.json       # T26..T32 added
docs/security/threat-model.md            # regenerated (threat_check.py --write)
scripts/threat_check.py                  # test discovery: tests/*.cmake, mg_add_qtest names
scripts/guide_facts_check.py             # privacy-security guide entry, threat + retention rules, mutations
tests/round3_guides.cmake                # docs.guide_privacy_security
.autonomy/evidence/MG-576/               # logs
```

## Phase 0/1 outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/privacy-guide-rules.md](contracts/privacy-guide-rules.md),
[quickstart.md](quickstart.md).

## Complexity Tracking

None.
