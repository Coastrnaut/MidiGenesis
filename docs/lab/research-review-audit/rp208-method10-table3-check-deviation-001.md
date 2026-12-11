# RP-208 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before the MG-1129 comparison (§5) or the §6.2 receipt
was taken. Doc-only research record.

- Applies to: `rp208-method10-table3-check.md` at commit c37055734, blob sha256
  7f8916ebbda81b5e5deb901aed018c852c3df67f36248ae94a3e32d40f24304b (unchanged at the time of writing).
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §1 (208-1..208-3).
- Precedence: where this note and the record differ, this note governs. The record is not edited. Any later change is
  deviation 002, dated, and committed before the comparison it governs.
- Outcome-blind: the author of this note did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane
  log, any run folder or output, or any MG-1129 code, golden or log, and opened, listed or searched no held-out path.
  Nothing was built, run, sent or bought. 0 USD.

## 1. Fixes

### 208-1 (minor): receipt command without a regex

Replaces the §6.1 command for §6.2 and every later receipt. Run four plain searches, each case ignored, each over
`docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md`:

1. `grep -n -i -F "method 8" <files>`
2. `grep -n -i -F "method 10" <files>`
3. `grep -n -i -F "method-8" <files>`
4. `grep -n -i -F "method-10" <files>`

`-F` makes each phrase a plain string. Every hit of every search is listed in the receipt table with its file and line;
a line hit by two searches is listed once and names both phrases. The §6.1 receipt of 2026-12-10 stands as taken; its
command is kept as history only.

### 208-2 (minor): the slip row label

The row (1, 97, 1, 1) is labelled, wherever it appears (§3.2, §4, §7 and the handoff), "printed or transcribed slip,
unresolved until T012". It is not called a printing slip until task T012 checks a cached copy of the paper. If T012
finds the cached copy prints the value this record computes, the row is re-labelled "transcription slip (b11)" in a
dated line; if the copy prints b11's value, "printing slip". The count "17/18 m10" is reported with this label beside
it. T012 stays blocked on a cached copy of the PDF (owner: research lead; nothing is downloaded under this feature).

### 208-3 (minor): fixed tolerance and z rule

- Tolerance between the research values and MG-1129's values: an absolute difference of at most 0.00005 in every
  limit and in phi, whatever precision MG-1129 prints. A value MG-1129 prints with fewer decimals than needed to meet
  0.00005 is a FAIL for that row, handed to engineering as "precision too low", never passed by loosening.
- z: research judges every row at z = 1.959964 with the same 0.00005 cap. If MG-1129 uses another z, its z is recorded
  and reported in the row, and the row is judged against research's values at 1.959964; a difference caused only by
  the other z is still a FAIL, with the cause written beside it.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 208-1 | minor | fixed | §1, 208-1: four plain `-F` searches replace the regex command |
| 208-2 | minor | fixed (label now); resolution deferred to T012, blocked on a cached PDF, owner research lead | §1, 208-2 |
| 208-3 | minor | fixed | §1, 208-3: cap 0.00005, judged at z = 1.959964 |

Counts: 3 findings; 3 fixed (1 with a deferred resolution step); 0 rejected.
