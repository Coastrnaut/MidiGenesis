# Track C1: record check of the MG-769 freeze and its post-freeze gate (XR-08, research, 2026-12-09)

Scope: the four records named in the PM brief for XR-08. Read from committed files only, with `git show`,
`git merge-base --is-ancestor` and `sha256sum`. Nothing was built, run or tested. The bin-root folder, gate
worktrees, out/, .autonomy/evidence and the holdout were not opened. The MG-769 ledger entry was read from
`origin/main` (244efc807) and not changed.

Plan: [rev13-reproduction-plan.md](rev13-reproduction-plan.md) section 5 (Track C, step C1). Checklist:
[x06-research-closeout-checklist.md](x06-research-closeout-checklist.md) row XR-08. Pins:
docs/lab/paper/v2/reproduction-rules.md, "Record pins".

Label: "record check of the MG-769 freeze and gate records, from committed files, after the freeze". It is not a
reproduction of any result.

## Commits

| Commit | Time (EST) | Role |
|---|---|---|
| 3190b5597e03c27e7654af6060f7b9c455e4675c | 2026-12-09 15:05:47 | Freeze commit (source of the frozen build) |
| 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed | 2026-12-09 16:26:08 | Freeze record: evidence-build.json, freeze-env.json, qt-listing.txt |
| 06b90be17bd4a59c869fe1a89b01b465b3945518 | 2026-12-09 16:33:34 | Post-freeze gate commit (CLAUDE.md line only) |
| cddd8b152b4ed623070401a459b1293605e5d939 | 2026-12-09 16:40:51 | Bin-root release manifest |
| 244efc807fa104aa859ba4441b0db0cd82bed4cd | 2026-12-09 17:29:41 | MG-769 pass record (ledger), on origin/main |

## 1. Freeze record (3b30d4a9b)

| Record | Claim | Check | Result |
|---|---|---|---|
| evidence-build.json | Exists at 3b30d4a9b | `git show --stat 3b30d4a9b` | Pass. Added in that commit, with freeze-env.json and qt-listing.txt (3 files, nothing else) |
| evidence-build.json | sha256 43dd397e... (plan section 0; freeze-env.json field `evidence_build_sha256`) | `git show 3b30d4a9b:<path> \| sha256sum` | Pass. 43dd397e4e4069cd4b5878128c0f9cee116407d3b1832aba50e1d581d041b869 |
| evidence-build.json | `source_commit` is the freeze commit | Read field | Pass. 3190b5597e03c27e7654af6060f7b9c455e4675c |
| evidence-build.json | Recorded 2026-12-09T21:25:24Z | Compare with commit message (16:05:58-16:25:24 EST) | Pass. 21:25:24Z is 16:25:24 EST |
| evidence-build.json | `fixture_set.sha256` b9cc8ccd... for tests/fixtures/r6/manifest.json | `git show 3190b5597:tests/fixtures/r6/manifest.json \| sha256sum` | Pass. b9cc8ccd7e79179653b201d741ab7ededb59ae4cf937319cf30ae8795a11a181. `set_sha256` (e274c2e7...) is a derived value and was not recomputed |
| evidence-build.json | `holdout_hash_file.sha256` 647199e7... for tests/fixtures/r6/holdout/sealed.sha256 (a committed hash file, not the holdout) | `git show 3190b5597:<path> \| sha256sum`, content not printed | Pass. 647199e7f94fe2b5d3764d5cb541845024ba4b3d70959e324aefbd7c03761019 |
| evidence-build.json | `checked`: every predecessor passed and is in the freeze commit | Compare with the MG-769 predecessors on origin/main; `merge-base --is-ancestor <rev> 3190b5597` for each revision | Pass. 102 entries, all `pass`: the 97 ledger predecessors plus MG-890, MG-891, MG-894, MG-895, MG-897. All 25 distinct revisions are ancestors of 3190b5597 |
| evidence-build.json | Parser inputs merged (merge 1fe09d72, checked 4effd7d0 and 68d69280) | `merge-base --is-ancestor` to 3190b5597 | Pass. All three are ancestors |
| evidence-build.json | Release binary sha256 (8 tools) | Compare with the cddd8b152 manifest rows | Pass. All 8 equal (see section 2) |
| freeze-env.json | sha256 0e65b221... (reproduction-rules "Record pins") | `git show 3b30d4a9b:<path> \| sha256sum` | Pass. 0e65b221d8236286b9fa1486a5923fbd2b3725ec084cf3bf6810df7c3d3fd4ea |
| freeze-env.json | `record_source_commit` and `root_head` are the freeze commit | Read fields | Pass. Both 3190b5597e03c27e7654af6060f7b9c455e4675c |
| freeze-env.json | MSVC 19.51.36260.0, Python 3.12.10 isolated, ucrtbase 10.0.26100.10248, MSBuild.exe (plan section 0) | Read fields | Pass. All equal. The Python interpreter sha256 (4d6f5f81...) names an uncommitted file and was not recomputed |
| qt-listing.txt | sha256 3aa654f4... (reproduction-rules "Record pins") | `git show 3b30d4a9b:<path> \| sha256sum` | Pass. 3aa654f4f3dd017dc5a5b80be5716db08c38566bc343a58f4b83350e1cb71569 |
| qt-listing.txt | Qt 6.11.1, 266 hashed Qt DLLs (commit message) | Read header; count `.dll` rows | Pass. Header `qt_version 6.11.1`; 266 DLL rows of 268 lines. The DLL hashes name files of the Qt install, which is not committed; not recomputed |
| All three | Unchanged since the freeze record | sha256 at origin/main; `git log origin/main -- <path>` | Pass. Same hashes at origin/main. Only commit touching each file is 3b30d4a9b |

Verdict, freeze record: **pass**. Every stated hash that names a committed file equals the recomputed value. The
values that name uncommitted files (tool binaries, Python interpreter, Qt install DLLs) were checked only against the
other committed records, where such a record exists.

## 2. Bin-root release manifest (cddd8b152)

| Record | Claim | Check | Result |
|---|---|---|---|
| bin-root-release-manifest.txt | Exists at cddd8b152 | `git show --stat cddd8b152` | Pass. Only file of that commit (docs only) |
| bin-root-release-manifest.txt | File sha256 f3557d99... (reproduction-rules "Record pins", plan section 0) | `git show cddd8b152:<path> \| sha256sum` | Pass. f3557d99db5e5a4b3b5b197cb6ff47f13cdf856490c18ad7105757538bc2c763. "blob sha256" in the pins means the sha256 of the file content. The git blob id is 874881e3380e6cb2ab6395ab5d3a4c34ac0c80d4 |
| bin-root-release-manifest.txt | 46 files | Count rows after the header | Pass. 46 rows |
| bin-root-release-manifest.txt | Header names the frozen release folder | Read header | Pass. `out/r6-evidence/3190b5597e03c27e7654af6060f7b9c455e4675c/release` |
| bin-root-release-manifest.txt | 8 tool binaries equal the freeze record | Compare each `<tool>.exe` row with evidence-build.json `configurations.release.binary_sha256` | Pass. mg_evidence, mg_evidence_poll, mg_qt_tests, mg_repo_check, midigenesis, midigenesis_studio_core, midigenesis_ws, midigenesis_ws_mcp all equal |
| bin-root-release-manifest.txt | Deployed Qt files are the recorded Qt 6.11.1 | Look up each row's sha256 in qt-listing.txt | Pass (informational). 25 rows (Qt6*.dll and the plugins) appear in the listing. The other 21 rows are project binaries, test helpers and non-Qt runtime DLLs (ffmpeg, DirectX compiler, opengl32sw), which the listing does not cover |
| bin-root-release-manifest.txt | mg_core_tests.exe, sample_extension.exe and the two projectm stubs | No committed record states their hashes | Not checkable from commits. The manifest is their only record |
| bin-root-release-manifest.txt | Unchanged since cddd8b152 | sha256 at origin/main; `git log origin/main -- <path>` | Pass. Same hash; only commit is cddd8b152 |

Verdict, bin-root manifest: **pass**. The file hash matches its pin. Its 8 tool rows agree with the freeze record.
That the folder bytes still equal the manifest is a custody check on the folder, outside C1.

## 3. Environment and Qt listing pins (reproduction-rules.md "Record pins")

| Record | Claim | Check | Result |
|---|---|---|---|
| reproduction-rules.md | freeze-env.json sha256 0e65b221... "as recorded at the freeze" | Recompute at 3b30d4a9b and at origin/main | Pass. Both 0e65b221d823... |
| reproduction-rules.md | qt-listing.txt sha256 3aa654f4... | Recompute at 3b30d4a9b and at origin/main | Pass. Both 3aa654f4f3dd... |
| reproduction-rules.md | Freeze commit 3190b5597e03..., record commit 3b30d4a9b, manifest commit cddd8b152, 46 files | Compare with sections 1 and 2 | Pass. All equal |

Verdict, record pins: **pass**. The truncated pins in reproduction-rules.md (8 hex digits) agree with the full
values above.

## 4. Post-freeze gate MG-769/20261209T213937Z on 06b90be17

| Record | Claim | Check | Result |
|---|---|---|---|
| MG-769 ledger entry (origin/main 244efc807) | State `pass`, `source_revision` 06b90be17bd4a59c869fe1a89b01b465b3945518, run id 20261209T213937Z | `git show origin/main:.autonomy/ledger.json`, MG-769 entry | Pass. 6 checks (configure, build-release, test-release, core-configure, core-build-release, core-test-release), all exit code 0, all run id 20261209T213937Z |
| MG-769 ledger notes | Freeze on 3190b5597, record 3b30d4a9b, manifest cddd8b152 | Compare with sections 1 and 2 | Pass. Same commits |
| Gate commit 06b90be17 | Exists; freeze commit is its ancestor | `merge-base --is-ancestor 3190b5597 06b90be17` | Pass |
| Gate commit 06b90be17 | No build input after the freeze | `git diff --name-only 3190b5597 06b90be17` | Pass. Only CLAUDE.md, the three freeze-record files, docs/lab/paper/deviations.md and docs/lab/paper/v2/deviation-log.md. No src/, include/, cmake/, CMakeLists.txt or CMakePresets.json |
| Gate timing | Gate ran after the freeze record | Run id 21:39:37Z (16:39:37 EST) against commit times | Pass. After the record (16:26:08) and the gate commit (16:33:34) |
| Gate log hashes | log_sha256 values for the 6 logs (configure ffcd8e9d..., build-release 8d34e6f1..., test-release 3a7a8773..., core-configure e9c5dba9..., core-build-release fd3d5db9..., core-test-release 4c13cb66...) | Look for the logs and the gate manifest in git (`git ls-tree -r origin/main -- .autonomy/evidence`) | **Not checkable from commits.** The logs and `.autonomy/evidence/MG-769/20261209T213937Z/manifest.json` are not committed (.autonomy/evidence is gitignored). The hashes exist only in the ledger |
| Counts | 2007/2007 Release and 921/921 core | `git grep` for the run id and the counts on origin/main | **Stated, not verifiable from commits.** The counts appear only in the MG-769 ledger note and the 244efc807 commit message. No committed gate summary or log holds them. The feature-evidence.md row cites the run id, but its notes column is cut before the counts |
| Known-flaky | usability.task_success_smoke passed on rerun | Ledger note | Stated only. Same limit as the counts |

Verdict, post-freeze gate: **pass for the record chain, counts not verifiable from commits**. The gate commit
descends from the freeze commit and adds no build input. The ledger entry is consistent with the freeze record. The
gate logs, the gate manifest and the 2007/2007 and 921/921 counts are not in git. Checking them needs a read of
.autonomy/evidence/MG-769/20261209T213937Z/, which this pass did not do.

## 5. Commit chain

| From | To | `merge-base --is-ancestor` |
|---|---|---|
| 3190b5597 (freeze) | 3b30d4a9b (record) | yes |
| 3190b5597 (freeze) | cddd8b152 (manifest) | yes |
| 3190b5597 (freeze) | 06b90be17 (gate) | yes |
| 3190b5597 (freeze) | 244efc807 (pass record), origin/main | yes |
| 3b30d4a9b (record) | 06b90be17 (gate) | yes |
| 06b90be17 (gate) | cddd8b152 (manifest) | yes |
| cddd8b152 (manifest) | 244efc807 (pass record) | yes |

Order: freeze, record, gate commit, manifest, pass record. The chain is linear and consistent.

## 6. Mismatches and gaps

- No hash mismatch. No custody finding for the PM.
- Gap 1: the gate logs and gate manifest of 20261209T213937Z are not committed. Their hashes and the 2007/2007 and
  921/921 counts rest on the ledger alone.
- Gap 2: scope differs between the documents. Checklist row XR-08 and plan section 5 define C1 as the equivalence
  report, the gate MG-963/20261209T200610Z on 3190b5597 (manifest fc1c9791..., test-release ee46abe2...), the
  r7_equiv_* and research.r7_runner_slim verdicts and deviation item 26. This pass followed the PM brief, which names
  the MG-769 freeze and gate records instead. The MG-963 part of XR-08 is still open. Its gate manifest and logs are
  also under .autonomy/evidence, so the same limit is expected there.
- Gap 3: XR-08 names `docs/lab/paper/v2/reproduction-C.md` as its output. This file is a working check in
  research-review-audit/ and does not replace that output.
