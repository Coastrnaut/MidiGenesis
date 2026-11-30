# Implementation Plan: MG-299 Packaging and licensing

**Branch**: `worktree-agent-a470481d01d320ebf` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Turn the MG-133 license review and the MG-294/MG-296 optional-component decisions into a checkable distribution
claim register and an offline checker, without changing the package layout or any product code:

1. **Register** `docs/licenses/distribution-claims.json` (schema `midigenesis.distribution-claims` v1): one claim
   per distribution statement (project MIT code, Qt, FFmpeg, SQLite, VC++ runtime, each optional not-bundled item,
   API/model services, the SBOM, the LGPL source mechanism, the clean-machine install). Status is one of
   `verified`, `not-shipped`, `open-owner-decision`, `pending-human-validation`.
2. **Review** `docs/licenses/packaging-review.md`: facts per topic (Qt LGPL relinking and source, VC++
   redistribution, optional assets, API terms, SBOM), the open owner decision list (`OD-n`), and the clean
   Windows Sandbox/VM install procedure (recorded pending).
3. **Notices** `docs/licenses/THIRD_PARTY_NOTICES.md`: a dedicated section "Qt and FFmpeg (LGPL): relinking and
   corresponding source"; API/local-model terms paragraph. `dependencies.json`: Qt `release_hold` text points to
   the MG-299 decisions; API services listed as `external_services` (not shipped).
4. **Checker** `scripts/distribution_check.py` (standard library only, offline): register rules, owner-decision
   cross-reference, dependency coverage, notices terms and LGPL statements; optionally a package manifest
   (`check_package.py --manifest` output) or a package tree, and an SPDX SBOM (`sbom.py --package` output).
5. **Tests** `tests/scripts/test_distribution_check.py` as CTest `governance.distribution` (live repository
   documents + synthetic packages + one negative case per rule on temporary copies).
6. **Evidence**: red-phase log, CTest logs, and one run against a locally staged Release install
   (`cmake --install` to `build/stage-mg299`, `check_package.py --manifest`, `sbom.py --package`), never published.
7. **Research**: S170 (Visual Studio 18 Redist.txt pointer, local), S171 (Qt 6.11.1 installation license file,
   local full text), S172 (local Qwen GGUF metadata, no license field) in `sources.json` and `source-register.md`;
   feature map MG-299 extended.

## Technical Context

**Language/Version**: Python 3.10+ standard library (development tool only; never a product requirement)

**Primary Dependencies**: existing `scripts/check_package.py` (manifest), `scripts/sbom.py` (SPDX 2.3), docs/licenses

**Storage**: JSON and Markdown files under `docs/licenses/`

**Testing**: CTest `governance.distribution` (Python unittest), existing `governance.sbom`, `governance.research_register`

**Target Platform**: Windows x64 development host; check is platform-neutral

**Project Type**: governance tooling + documentation

**Performance Goals**: check of the full staged package (about 80 files) in under 5 s

**Constraints**: no network; never read key/credential files; no product code change; mg_core untouched; no
wording in `scripts/` that the SBOM source scan treats as third-party license text

**Scale/Scope**: about 20 claims, 6 open owner decisions, about 80 package files

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Package from the MSVC Release preset; no installer framework change. |
| II Offline deterministic core | Core untouched; checker offline and deterministic. |
| III Optional integrations | FluidSynth, SoundFonts, projectM, GLEW, models stay user-installed; checker refuses them in a package. |
| IV MIDI correctness | Not affected. |
| V Test-first evidence | Red-phase log before the checker exists; negative cases per rule. |
| VI Honest claims | Clean install recorded pending; owner decisions open; unverifiable sources stated as limitations. |
| VII Licenses | MIT preserved; unresolved items held from release via open owner decisions. |

Gate: PASS. Re-check after design: PASS.

## Project Structure

```text
scripts/distribution_check.py                    (new)
tests/scripts/test_distribution_check.py         (new)
tests/CMakeLists.txt                             (register governance.distribution)
docs/licenses/distribution-claims.json           (new)
docs/licenses/packaging-review.md                (new)
docs/licenses/THIRD_PARTY_NOTICES.md             (LGPL section, API terms)
docs/licenses/dependencies.json                  (external_services, release_hold text)
docs/licenses/review-register.md                 (pointer to MG-299 review)
docs/research/sources.json, source-register.md, round2-musical-intelligence.md
```

## Migration

None for product data. `check_package.py` and `sbom.py` keep their behaviour; `dependencies.json` gains an
`external_services` list (ignored by `sbom.py`, which reads `build_tools`, `runtime`, `vendored_code`).

## Negative tests

Unknown status / `unresolved`; verified without existing evidence; not-shipped without patterns; open decision not
listed in review; review lists a decision with no open claim; dependency uncovered; clean install marked verified
without evidence; notices missing LGPL heading / each statement; notices claiming a written offer is provided while
OD open; runtime dependency absent from notices; package with each optional-asset family (case-insensitive, nested);
missing and empty license text; shipped family absent from notices; SBOM missing file / NOASSERTION / hash mismatch.

## Gate

`governance.distribution` passes; real staged package check exits 0 with the open decisions listed; clean install
reported pending-human-validation; no unresolved claim.

## Complexity Tracking

No violations.
