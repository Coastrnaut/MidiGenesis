# RP-194 Document cut after X06: deletion protocol and wave record

Research, 2026-12-10 (EST). Written at `research/paper` f0f2188cb, uncommitted; the research lead commits it. Plan and
record only: **nothing is deleted, moved or renamed by this file or before X06.** Spec:
`specs/rp-194-document-cut-after-x06/spec.md`.

**Ledger acceptance (verbatim)**: "Research count ≤ 19 and total < 40; every reader re-pointed; 0 frozen record,
registration path or parked docs-system record removed; 0 archive copies of non-parked files; governance/docs ctest
green via build token".

**Fixed part and Waves part.** Sections 1 to 7 are fixed at the research lead's commit of this file. After that commit
they are not edited; any change is a dated deviation note in section 8, and the original text stays. Wave records are
appended only under section 9.

**Sources** (read only): `docs/lab/research-review-audit/doc-cut-decision-packet.md` §0 and §2 (owner rule list,
counting rule, owner answers of 2026-12-09); `docs/lab/research-review-audit/lab-consolidation-map.md`;
`specs/rp-189-docs-lab-inventory-merge/spec.md` (terms and classes); `docs/lab/research-review-audit/agents-1210/a9-paper-merge-map.md`
§1 and §2.2 (the 19 research targets); `docs/lab/research-review-audit/agents-1210b/b103/part-2-endpoint-coverage-residuals.md`
(R19-37 research acceptance); `C:/GIT/MidiGenesis-tmp/alloc-research.md` row RP-194.

## 1. Predecessors and when each counts as met

| Predecessor | Counts as met when |
|---|---|
| RP-189 (inventory and map) | its ledger status is pass and its inventory commit sha is named in the wave record |
| RP-223 (merge waves) | the file's merge wave record exists and says its content reached the target (for `merge` rows) |
| X06 (research closeout) | the X06 record is committed; its commit sha is named in the wave record |
| B16, MG-1126 (document-count check, PARKED) | the check is merged and gated; until then counts are made with `git ls-files` by the research lead |
| MG-1099 (engineering documentation volumes and readers) | the paired engineering change re-pointing engineering readers of the wave's files is merged |
| Owner per-path approval | the owner's words name the path, or a list that names it (section 5) |

## 2. Definitions

- **Research targets**: the 19 research files of the RP-189 map: topics T1-T11 and records R1-R8, numbered as in a9 §1
  and §2.2.
- **Research count**: research-owned files left as separate tracked files under `docs/lab/` outside
  `docs/lab/engineering/`. Met when only the 19 targets remain.
- **Total**: every tracked file under `docs/` of any type, plus `README.md`, `CONTRIBUTING.md`, `CLAUDE.md`, `LICENSE`,
  `THIRD_PARTY_NOTICES.md`, the constitution, and every test, script and example README. Excluded: `specs/`, test
  fixtures, tool configuration (`.claude`, `.specify`). Owner rule: "Also count tool READMEs" (packet §2).
- **Protected file**: class `registered`, `frozen` or `parked` in the RP-189 inventory, plus the owner rule list of
  packet §0.
- **Parked record**: the parked documentation-system records (owner 18:19). In research's scope:
  `docs/lab/process/documentation-modernization.md`. Outside it and never touched here: steer.md §11.10 and the DV and
  DM lists (engineering-owned).
- **Emptied file**: RP-189 action `retire-after-X06`, or action `merge` with an RP-223 wave record saying its content
  reached the target.
- **Reader**: a tracked file that names the path, the path relative to `docs/lab/`, or the file name when that name is
  unique among the in-scope files (RP-189 rule).
- **Archive copy**: a file added in a wave change whose content equals a deleted non-parked file, or whose name or
  folder marks it as a copy of one (for example a folder called "archive" or "old").
- **Per-path approval**: the owner's words, relayed verbatim with the EST time and the relaying session, naming the path
  or a list that names it.
- **X06**: the research closeout record.

## 3. Deletion conditions

A file is deleted only if all five hold. If any one fails, the file stays and its row says which.

- (a) X06 is recorded.
- (b) The file is emptied.
- (c) The file is not protected.
- (d) The file has per-path approval.
- (e) Every reader is re-pointed in the same change, or in the paired engineering change for engineering-owned readers.
  If the engineering change has not landed, the file stays as "waiting on engineering re-point" with the MG id.

## 4. Protected files and no archive copies

- Protected files never appear as "delete". The wave counts them before and after; the counts must be equal.
- Frozen records that name a deleted path are not edited. The path resolves by commit sha through the locator table in
  `docs/lab/paper/README.md` (owner decision 5 of the packet, accepted 2026-12-09).
- Delete, not archive (owner 2026-12-09): no archive folder or copy of a non-parked file is made. Deleted content is
  reached in git history by commit sha.
- Spec files have one home (`specs/NNN-…`); `specs/` is outside this cut and nothing is copied from it.
- Holdout paths and `out/` are never listed, opened or searched.

## 5. Counting, approval and the record-survival list

**Counting.** Each wave reports three numbers before and after, for research and for the total: pages (prose files),
files (all types) and protected files (steer §11.10 Q7, honest count). Once B16 (MG-1126) exists its report is used;
until then the research lead counts with `git ls-files` by the rule in section 2. Baseline (packet §2, at b2b39e3dc):
2,970 tracked files by the owner's rule, of which 1,013 research-owned under `docs/lab`.

**Approval record.** One line per approval: quoted owner words, EST time, relaying session, and the list id and commit
sha or the path it names. A general "go ahead" with no list is not an approval.

**Record-survival list (R19-37 research acceptance).** Before a wave is recorded, research signs a list at the wave
commit: every protected file and every research record (paper ledger, rulings files, frozen protocols, the
`tools/ledger/repath.cpp` registration paths, deviation items) with its sha256 before and after the wave. All must be
equal. Rulings files are hashed only; their content is not read.

## 6. Wave procedure (research lead, after X06)

1. Build the wave's rows from the RP-189 inventory at a named commit and the RP-223 wave records.
2. For each row, find readers with fixed-string searches (`git grep -F` for the full path, the path from `docs/lab/`,
   and the unique file name), excluding holdout paths.
3. Re-point research readers in the wave change; send engineering readers to engineering as the paired MG-1099 task.
4. Get per-path approval for the rows marked "delete".
5. Delete the approved files in one scoped commit. Check: 0 archive copies added, 0 readers left naming a deleted path
   (frozen records in the locator table excepted), protected count unchanged, record-survival list all equal.
6. Run the governance/docs ctest through the build token at below-normal priority. If it fails, the wave stops; it is
   fixed by a new commit or undone with `git revert` of the wave commit, never by a force push or history rewrite. The
   next wave waits until it passes.
7. Append the wave record in section 9.

## 7. Index text for the lead (research supplies text, the lead writes the index)

- **R19-37** (final research topic merge packet): home RP-194 (research deletion protocol and record-survival review)
  with MG-1099 (engineering readers and volumes). Research acceptance: the signed record-survival list at each wave
  commit (section 5). Start label: after X06.
- **REG:L-07** (allocate RP-190 in the research ledger): RP-190 is allocated in `docs/lab/paper/ledger.json` (bound
  2026-12-10, "400 USD study design v6.5 to an H1-lockable text"); the row's "label, not allocated" wording is
  superseded. RP-194 is also allocated (bound 2026-12-10); the b76 README "Existing RP-194" wording refers to this id.

## 8. Deviation notes

None.

## 9. Deletion list and waves

Deletion list (filled after RP-189 and RP-223; empty now):

| Path | RP-189 class | RP-189 action | RP-223 wave record | Readers (count) | Re-point change | Approval reference | Decision | Reason |
|---|---|---|---|---|---|---|---|---|

Waves: **No wave yet.** Each wave appends: wave id, date EST, commit sha, X06 and RP-189 shas, rows, counts before and
after (pages, files, protected; research and total), archive-copy check, dangling-reader check, record-survival list
result, governance/docs ctest result. The file itself is a dated record; the last wave may delete it, after which it
resolves by commit sha.
