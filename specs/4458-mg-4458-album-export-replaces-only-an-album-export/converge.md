# Converge: MG-4458

Record of the speckit-converge run of 2026-12-28 (T015) on feat/mg-4721-album-export-safe-g12, after the second outside
reading and its spec round (3b33bba060). Nothing was built or run for this record. The logs named are in
MidiGenesis-tmp/spec-handover/mg-4721/.

## Result

Converged: no new findings, so tasks.md was left unchanged. The remaining work is task T012 (plant runs p24-p27, which
need the owner's yes). Added by hand on 2026-12-28, on the lead's order and without a new converge run: FR-006 (g) with ALB-085,
which the record had left out, and its task T016. Checked: FR-001..FR-006 (with (e) ALB-080 and (f) ALB-081), US1-US3 scenarios, the edge cases,
research and Constitution I-VII. No contradicting or unrequested code was found.

## Requirements

| Item | Entry point (src/cli_ws/ws_cli.cpp) | Test | State |
|---|---|---|---|
| FR-001 | `albumLeftovers` (exact prefix and 16 hex; other letter case where the drive ignores case), `noteLeftovers` in every outcome after the listing, also when the put-back is refused; JSON `leftover_folders` | ALB-075, ALB-076, ALB-080, ALB-081 | passes (green-findings.log, green-mac2.log) |
| FR-002 | the put-back: T missing, one `.mgold-`, every listed file present (MG-4721 FR-017) and the FR-013 check passes | ALB-074; ALB-085 (a copy that a person changed isn't put back); MG-4721's ALB-082 and ALB-083 | passes |
| FR-003 | `takeAlbumExportLock` on the parent folder before the listing, held to the end | ALB-077 | passes |
| FR-004 | MG-4721's second check and its last check on the set-aside copy run under the lock | ALB-073 (MG-4721) | passes |
| FR-005 | `testPause("MG_TEST_ALBUM_EXPORT_MOVE_GATE")` between the two moves | ALB-074 | passes |
| FR-006 | tests/scripts/album_cli_check.cpp | ALB-074..ALB-077, ALB-080, ALB-081, ALB-085 | (a)-(f) pass on Windows; (g) passes in `workspace.album_cli` of gate 12 (MG-1807 run 20261228T161514Z, c7e3200f22), its plant p33 is written and not run; ALB-074..077 ran on the Mac at 723199c306 |

## Owner wording (contracts/album-export-leftovers.md)

- busy (`ws.cli.busy`): "another album export to this folder is running; try again when it has finished. Nothing was changed"
- leftovers: "note: folders left by an earlier export that did not finish are kept: <up to three names> and <N> more"
- put back: "the earlier album '<T>' was found set aside as '<folder>' after a stopped export and is put back"
- the put-back fails (`ws.cli.io`): "the earlier album set aside as '<folder>' could not be put back as '<T>': <reason>. Nothing
  was changed"
- a copy not put back because it is not whole: MG-4721's FR-017 notes (recorded in MG-4721's converge.md)

## Open items

- T012: plants p24-p27 are written in make_plants.py and not run (the owner's yes). The plant for ALB-085 is p33-changed-copy-put-back.patch in the same folder, also not run.
- T016: ALB-085 waits for a reader.
- A whole copy whose put-back keeps failing (a program holds a file open) refuses every export to that T, naming the path;
  two `.mgold-` copies are both kept and named and neither is put back. Both are the design, as the outside reading notes.
