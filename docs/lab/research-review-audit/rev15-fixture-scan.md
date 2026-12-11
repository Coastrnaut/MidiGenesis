# REV-15 follow-up: fixture and recorded-data scan (open items 5, 6 and 10)

Date: 2026-12-09. Branch `research/paper` at `1386e257b`. Read-only scan; nothing else was edited.

## Scope and method

- Tracked files only, from `git ls-files` and `git grep -I` (text files): `tests/r6/e05/fixtures/recorded/` (62 files),
  `tests/fixtures/` (862), `tests/r6/` (3250, includes the recorded folder), `tests/r7/` (96) and `docs/lab/`
  without `docs/lab/pdf` (2774). Nothing under `out/` was searched.
- Hit classes: secret shapes, local absolute paths, user names and e-mail addresses, machine names.
- Secret matches are masked: first 6 characters and total length only. No full token appears here.
- "Placeholder" means the value is visibly synthetic (contains FAKE, mock, test, abc, a fixed canary word, or is
  far shorter than a real key). A real Anthropic key is about 108 characters; the longest `sk-ant-` match here is 47.

## Summary

| Class | Lines | Real items | Action |
|---|---|---|---|
| `sk-ant-` key shapes | 13 (10 files) | 0 | None |
| Other key shapes (`sk-...`, AWS `AKIA...`) | 2 (1 file) | 0 | None |
| `Bearer <token>` | 7 (5 files) | 0 | None |
| `x-api-key` with a value; `Authorization:` with a literal value | 0 | 0 | None |
| Auth word followed by a 32+ character token | 1 (1 file) | 0 | None |
| Keys in URL query strings; PEM private keys; GitHub, Slack, Google, JWT shapes | 0 | 0 | None |
| `C:\Users\...` paths | 6 (5 files) | 0 (all `you`, `x`, `someone`) | None |
| `C:/GIT/...` paths | 1389 (136 files) | machine layout only | Rewrite or exclude before packaging (see below) |
| `C:\GIT\...` paths | 23 (11 files) | machine layout only | Same |
| `/home/`, `/Users/`, `/mnt/c/`, `/c/GIT/` | 0 | 0 | None |
| Owner's OS user name | 0 | 0 | None |
| Owner's e-mail (full or local part) | 0 | 0 | None |
| Other e-mail-shaped strings | 27 (19 files) | 0 | None |
| GitHub handle of the repository owner | 59 (24 files) | repository URLs | Anonymize only for a double-blind package |
| Machine names | 0 | 0 | None |

Recorded studio responses (`tests/r6/e05/fixtures/recorded/real-2`, item 10): **clean**. See section 4.

## 1. Secrets

### 1.1 `sk-ant-` shapes (13 lines, all placeholders)

| File:line | Masked | Kind |
|---|---|---|
| docs/lab/eng-support/bug-audit/BRIEF.md:22 | `sk-ant.. len=27` | "obviously fake" example (contains FAKE) |
| docs/lab/eng-support/bug-audit/area-1-first-run.md:64 | `sk-ant.. len=27` | same fake example |
| docs/lab/eng-support/bug-audit/area-1-first-run.md:66 | `sk-ant.. len=12` | prefix in prose |
| docs/lab/eng-support/bug-audit/area-1-first-run.md:69 | `sk-ant.. len=12` | prefix in prose |
| docs/lab/reference/guides/provider-operations.md:205 | `sk-ant.. len=47` | key-file example, contains FAKE |
| docs/lab/reference/guides/provider-operations.md:208 | `sk-ant.. len=47` | same |
| tests/r6/autonomy/log/decision_log_check.cpp:18 | `sk-ant.. len=32` | test canary (contains SECRET) |
| tests/r6/multikey/multikey_check.cpp:246 | `sk-ant.. len=19` | bad-label test value |
| tests/r6/multikey/multikey_redaction_check.cpp:119 | `sk-ant.. len=12` | test prefix |
| tests/r6/operator/skills/skills_executables.cmake:33 | `sk-ant.. len=35` | all-lowercase canary word |
| tests/r6/operator/transcript/transcript_redaction.cmake:17 | `sk-ant.. len=41` | redaction case, contains FAKE |
| tests/r6/operator/transcript/transcript_redaction.cmake:26 | `sk-ant.. len=27` | redaction case, contains FAKE |
| tests/r7/linux_qt/test_r7_credential_store.cpp:20 | `sk-ant.. len=12` | mock key prefix plus a random UUID and `-notreal` |

### 1.2 Other key shapes (2 lines, placeholders)

| File:line | Masked | Kind |
|---|---|---|
| tests/r6/operator/transcript/transcript_redaction.cmake:18 | `sk-PLA.. len=31` | placeholder redaction case |
| tests/r6/operator/transcript/transcript_redaction.cmake:20 | `AKIAFA.. len=20` | fake AWS-shaped redaction case |

### 1.3 `Bearer <token>` (7 lines, none real)

| File:line | Masked | Kind |
|---|---|---|
| tests/r6/operator/transcript/transcript_redaction.cmake:19 | `Bearer.. len=29` | redaction test case |
| tests/r7/linux_qt/test_r7_credential_store.cpp:193 | `Bearer.. len=15` | synthetic error text in a test |
| tests/r7/linux_qt/test_r7_credential_store.cpp:268 | `Bearer.. len=15` | same |
| docs/lab/paper/evidence/literature/review-round7-C01.json:331 | `bearer.. len=15` | prose ("bearer OpenAlex call") |
| docs/lab/paper/evidence/literature/review-round8-C01.json:169 | `bearer.. len=22` | prose ("bearer re-verification") |
| docs/lab/paper/evidence/literature/screening-redteam-C15.csv:861 | `Bearer.. len=19` | words in a paper title |
| docs/lab/paper/evidence/literature/screening-redteam-C15.csv:862 | `Bearer.. len=19` | same title |

### 1.4 Auth word plus long token (1 line)

- tests/r6/autonomy/log/decision_log_check.cpp:18 (`Secret.. len=42`): the same test canary as in 1.1.

### 1.5 Header code with no literal value

`docs/lab/paper/tools/build_sources.py:213`, `downloads.py:168` and `oa.py:154` build an `Authorization: Bearer`
header from a key file at run time. No key value is in the repository. The file names `claude-api.txt` and
`openalex_key` appear in one path each under docs/lab; these are names only, with no contents.

## 2. Local absolute paths

### 2.1 User profile paths (6 lines, all placeholders)

- docs/lab/macos.md:815 (`C:\Users\x`, quoted rule text).
- docs/lab/reference/mcp/host-configuration.md:68, :93, :94 (`C:\Users\you\...`, documentation example).
- tests/fixtures/mcp/registry_cases.json:74 (`C:\Users\x\song.mgl`, refusal test case).
- tests/r6/bench/bench_report_schema_check.cpp:103 (`C:\Users\someone\bench`, schema test).

The 30 `AppData` lines all use `%APPDATA%`, `%LOCALAPPDATA%`, `$env:LOCALAPPDATA` or the `you` placeholder.
No line contains the owner's Windows user name.

### 2.2 Repository-root paths (`C:/GIT/...` 1389 lines in 136 files; `C:\GIT\...` 23 lines in 11 files)

These reveal the machine's folder layout, not a person. They are still noise in a paper package and some name
private folders. Targets: `C:/GIT/MidiGenesis/docs` 1035, `.autonomy` 195, `.claude` 111, repository root 15,
`C:/GIT/MG-doc/pdf` 10, `out` 9, `build` 4, `C:/GIT/MidiGenesis-out/rp031` 2, `C:/GIT/MidiGenesis-tmp` 2, the holdout
backup folder name 1 (plus 5 files naming it with a backslash or full path), the two key file names 1 each.

Files with the most lines:

| File | Lines |
|---|---|
| docs/lab/paper/archive/reread-audit/manifest.json | 373 |
| docs/lab/paper/exp/x8-results.json | 187 |
| docs/lab/eng-support/opportunities.md | 127 |
| docs/lab/paper/archive/reread-audit/reread-C*.json (20 files) | 18-29 each |
| docs/lab/eng-support/opportunities-a.md, -c.md, -d.md | 23, 21, 18 |

By folder: docs/lab/paper 1144 lines in 107 files (archive 774, exp 189, evidence 173), docs/lab/eng-support 210,
docs/lab/research-review-audit 10, docs/lab/engineering 7, docs/lab/params 7, docs/lab/round6 4, docs/lab/cookbook 3,
docs/lab/songs2 1. In tests only 3 synthetic lines: tests/r6/corpus/corpus_loader_check.cpp:349,
tests/r6/evidence_build/evidence_build.cpp:405, tests/r7/corpus/corpus_check.cpp:109.

`C:\GIT\...` files: docs/lab/README.md (2), docs/lab/agents/README.md (2), agents/engineering-lead.md (1),
agents/project-manager.md (1), agents/research-lead.md (2), eng-support/gate-time-profile.md (3),
eng-support/python-check-profile.md (1), eng-support/redteam-verification.md (1),
engineering/rounds/round7/round7-plan.md (1), paper/v2/paid-supplement-draft.md (2), research-review.md (7).

Unix-style home paths (`/home/`, `/Users/`, `/mnt/c/`, `/c/GIT/`, `/c/Users/`): 0.

## 3. User names, e-mail addresses and machine names

- Owner's OS user name: 0 hits. Owner's git e-mail, full or local part: 0 hits.
- E-mail-shaped strings: 27 lines in 19 files. `@example.invalid` 19 and `@example.com` 4 are placeholders. The other
  4 are not addresses: a DOI-style PDF file name in docs/lab/paper/archive/review-wave2/citation-health.json:16337
  and :21694, and the provenance label `claude@api.anthropic.com` in
  tests/fixtures/records/MG-181/real-smoke/20261130T195150Z/evidence.json:158 and :224.
- GitHub handle of the repository owner: 59 lines in 24 files, almost all `github.com/<owner>/MidiGenesis` blob,
  commit and tree links, plus `docs/lab/paper/preregistration.json:7` (`repo` field) and the private repository
  name `MG-doc` in docs/lab/paper/tools/downloads.py:41 and two other lines. Most lines are in
  docs/lab/engineering/rounds/round8/round8-master-plan.md (20) and autocreator-round3.md (10). This is the public
  repository owner, so it is fine for an open package. It must be anonymized for a double-blind submission.
- Machine names: 0. The host name was searched literally; the 3 exact-case word hits are a Python constant meaning
  "desktop app" in docs/lab/round6/tools/blocks/a9_agent_session_harness.py. No `DESKTOP-XXXX` or `WIN-XXXX` names.
  The `host` fields in tests/r6/e26/fixtures/recorded/*/manifest.json are synthetic (`h1`, `h2`). The VM name
  `MG-CLEAN` in docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1:285 is project-chosen. A CPU model string in
  tests/r6/gate_workflow/fixtures/run-gates-ps1-gate-manifest.json:9 names hardware, not a machine.

## 4. Item 10: recorded studio responses (`tests/r6/e05/fixtures/recorded/real-2`)

- 62 JSON files (`call-NNNN.json` and companions), all text.
- 0 hits in every class: no key shapes, no `Bearer`, `x-api-key` or `Authorization`, no absolute paths, no user,
  host or e-mail strings, no provider request ids (`msg_`, `req_`, `toolu_`).
- Paths in `argv` are already placeholders (`<run>/items/...`, `<src>/tests/fixtures/...`). `file` fields hold bare
  file names. The 78 long hex strings are 64-character content hashes.
- Verdict: ready for a paper package as is.

## 5. Item 5: Qt documentation stubs (`tests/repo_check/r6-281/qt-docs`)

- 8 HTML files (21 to 668 bytes, 4484 bytes total) plus two `.gitkeep` files. All added by the project in commit
  `35ab04e58` (MG-856, 2026-12-05) and `b4dd3e18d`; no earlier history and no import commit.
- Content is synthetic. Each page keeps only the qdoc structure the checker parses (the `$$$...`/`@@@...` comment
  markers, `class="descr"`, a title and an SPDX link). Licence bodies are placeholder sentences such as "LGPL 2.1
  text placeholder." and "Public domain dedication text."; `<title>` is `x`; SPDX links point to `x.html`; one file
  is just `<html>overview</html>`.
- What remains is factual: component names and versions, one-line "used in" notes, source folder names and the
  third-party copyright lines. None of this is Qt's documentation prose.
- The golden output `tests/repo_check/r6-281/golden/Qt-third-party-attributions.html:20-21` already states that text
  taken from the Qt documentation is The Qt Company's and is under GNU FDL 1.3.
- Verdict: **project-written stand-ins; no FDL notice is needed.** Optional: add one line to the fixture folder
  (for example a short README) saying the pages are synthetic test stand-ins shaped like Qt 6.11.1 attribution
  pages. That edit is engineering-owned.

## 6. Item 6: `xml.xsd` (`tests/fixtures/musicxml/xsd-4.0/xml.xsd`)

- File: 5695 bytes, SHA-256 `616a3077...0eb5`, matching `SOURCE.md`. Taken unmodified from `w3c/musicxml` tag
  `v4.0`, which copies the W3C schema for the XML namespace (`http://www.w3.org/2001/xml.xsd`).
- The file has no copyright or licence statement. The live W3C copy has none either (checked
  https://www.w3.org/2001/xml.xsd on 2026-12-09). The `w3c/musicxml` v4.0 tag has no LICENSE file at its root.
- W3C rules: the W3C Intellectual Rights page (https://www.w3.org/copyright/intellectual-rights/) says documents on
  the W3C site are under the W3C Document License unless stated otherwise, and code is governed by the W3C software
  licence. The current text is the "W3C Software and Document License - 2023 version"
  (https://www.w3.org/copyright/software-license-2023/). It allows copying and redistribution if the NOTICE text
  (or, where no notice exists, the W3C short notice) is kept with the copy.
- Verdict: **the W3C Software and Document License (2023) applies; redistribution is allowed.** Action
  (engineering-owned): add to `SOURCE.md` a line naming that licence with its URL and the W3C short notice, for
  example "xml.xsd: Copyright (c) World Wide Web Consortium. W3C Software and Document License,
  https://www.w3.org/copyright/software-license-2023/". Ship the same line in any paper package that includes it.

## 7. Files needing action before a paper package

1. Path clean-up or exclusion (not a secret risk; layout and private folder names): the docs/lab files in 2.2, first
   docs/lab/paper/archive/reread-audit/manifest.json, docs/lab/paper/exp/x8-results.json and
   docs/lab/eng-support/opportunities*.md. Either rewrite `C:/GIT/MidiGenesis/` to a repository-relative path or
   leave these files out of the package.
2. Double-blind only: the 24 files with the owner's GitHub handle (repository URLs, preregistration.json:7,
   downloads.py:41).
3. `tests/fixtures/musicxml/xsd-4.0/SOURCE.md`: add the W3C licence line (item 6).
4. Optional: one-line synthetic note beside `tests/repo_check/r6-281/qt-docs` (item 5).

No secret, personal e-mail, OS user name or machine name was found. The recorded fixtures in
`tests/r6/e05/fixtures/recorded/real-2` need no change.
