# Which study files could be published with the papers? (R124, 2026-12-23)

**Answer.** About 21,000 small files, 155 MB in all, can go out; 17,201 of them (104 MB) as they are and 3,822 (51 MB) after a change. They let a reader check the counts, tables and statistics of both papers. About 375,500 files (14.9 GB) should stay private: raw request and answer records, databases, second copies, programs, and songs that are no evidence. Nothing has been published, uploaded or copied, and no account was opened.

**Two packages, not one.** The MGChart paper is the one meant for submission. The RC1 report says of itself that it will not be submitted.

| Package | Files | Size | As it is | After a change |
|---|---|---|---|---|
| MGChart paper | 2,127 | 43 MB | 51 files | 2,076 files |
| RC1 report | 18,896 | 113 MB | 17,150 files | 1,746 files |

The full list, one line per file with size, recorded sum, group and proposal: `C:/GIT/MidiGenesis-tmp/research-r/R124/files.tsv`.

## What you decide

1. **Publish only these two small packages, and not the 14.9 GB behind them?** Recommended: **yes**. The tables are enough to check the statistics. Repeating a run also needs the public source code, and some runs may need stored inputs from the private repository; which ones was not checked. The big files can follow later in a second record.
2. **May the texts go out: the prompts we sent, and the charts and song plans the model wrote (3,687 files, 36 MB)?** Recommended: **yes**, as clean text files without the raw answer records. Without them nobody can check the central counts of the MGChart paper.
3. **Licence: CC BY 4.0 for data and songs, MIT for scripts, and a notice of its own for the genre totals?** Recommended: **yes**. The private results repository already says the first two. This is not legal advice.
4. **Zenodo as the place?** Recommended: **yes**. You open the account. A published record cannot be changed, only followed by a new version.
5. **Hold the RC1 package back until you decide to make that report public in its own right?** Recommended: **yes**. Its texts and result records are on GitHub already; its tables and songs are not.
6. **Wait with the record until the author names are decided?** Recommended: **yes**. The names stay public for good, and the MGChart draft says that they are open.

## What the papers promise

- **RC1 report** (reproducibility section, technical report section 11): source code at commit `f30c9b8d`, scripts, briefs and plans in the public repository; run records in the private one. It says plainly that an outsider cannot repeat the study yet, and that a licence statement per kind of file "will accompany the release".
- **MGChart paper:** had no statement on data or code at all. Appendix A names a source for each number, but nearly all are on this computer only. The lead added a short, honest one today ("not public yet"); it must be rewritten when the package exists.
- **Corrected by the lead today:** both papers said that run outputs lie outside version control. Since 12 December they are in the private results repository; the 11 output files
  of the manifest are there with the right sums.

## The groups

"Private" is the results repository MidiGenesis-out. "PC" means only on this computer.

| Group | Where | Files, size | What it proves | Proposal and reason |
|---|---|---|---|---|
| **MGChart** | | | | |
| M1 number tables | PC | 45, 17 MB | Nearly every printed number: loss, step list, revocations, counterfactual study, corpus scores | 24 publish. 21 after a change: take out local paths and notes about the owner; add the data notice |
| M2 sent prompts, first replies, 195 charts of the later 200 | PC | 1,424, 16 MB | The loss counts and Table 2a | After a change: text files only (question 2) |
| M3 scripts and briefs | PC | 56, 0.5 MB | How the counts were made | 27 publish, 29 after a change: they hold fixed local paths and would not run elsewhere |
| M4 parent songs of the counterfactual study | PC | 602, 9 MB | Start of the 9,000 edits | After a change (question 2) |
| **RC1** | | | | |
| A1 to A4 papers, plans, scripts, result records, audit pages named | Public | 463, 9 MB | Plans fixed before the runs, one result per entry | 462 publish. The MGChart draft after a change: its hidden comments name closed files |
| R2 result tables of X1 to X8 | Private | 17, 4 MB | Section 5 of the report | Publish |
| R4 step and per-case tables of the 35 offline entries | Private | 275, 50 MB | Section 6 | Publish |
| R7 hash list and build record of the frozen programs | Private | 3 | Which programs ran | Publish |
| R10 scores, tables and tests of the paid study | Private | 16,393, 39 MB | The three registered tests | Publish |
| R11 songs and plans of the paid runs | Private | 1,661, 11 MB | What was scored | After a change: take out the cost column (question 2) |
| L1 comparison tables of the Linux repeat | PC | 84, 0.1 MB | "35 of 35 identical" | After a change: first store a copy in the private repository, with sums; today it exists once |

**Local paths.** About 2,900 of the RC1 records name folders such as `C:/GIT/...`, never a person. I would leave them: a changed file no longer fits its recorded sum. The proposal "publish" counts on that.

**Small finds in files that are on GitHub already.** A computer login name stood in six research pages and three test logs. The lead took it out of five pages; the sixth page is frozen, and the logs belong to finished engineering features. It is no secret, and old versions stay in Git history. Three RC1 pages name a provider request id (`deviations.md`, `v2/deviation-log.md`, `rulings-2026-12-10.md`), and about 24 show token counts or costs of single runs. No key. I would leave them.

## What stays private, and why

- **Raw answer records, request logs, databases, spending and usage** (M5, R12: 5,300 files, 270 MB, and the logs). They hold session ids, provider request ids, account usage and full requests.
- **Recorded calls, second copies, Linux outputs, raw output of the counterfactual study** (R3, R5, R6, L2, M6: 331,600 files, 13.2 GB). Not secret, but large, and the tables above are made from them.
- **Programs and Qt libraries** (R8: 46 files, 240 MB). Binary releases are on hold by your decision; Qt needs its own notices.
- **Driver scripts** (R13: 23 files). Your rule. The list names them by hash only.
- **Song library, MIDI lanes, production songs, regenerated corpora, gate logs, song versions of the step list** (R14 to R16, M7). Not evidence for the papers, or holding full answers. Some songs are kept back for a listening test.
- **Other people's work.** No PDF or full text, whatever its licence. No file of the Lakh or GigaMIDI sets and no table with one line per file: totals only. The genre totals rest partly on sources for non-commercial research.
- **Your listening notes and song ranking.** Not opened.
- **Reading notes with short quotations** (A5: 365 files). Public already; not needed to repeat a result.

## What is missing

- **`scan_controls.py`** (sum f6c5d58d), named for the loss count, was not found. The folder has only `a_controls.py`. Someone has to show that this one alone gives the count.
- **`Fixed timing limits.csv`** (sum 56fe4361) was not found. It carries 34 of 193 and 179 of 193.
- **Four parts of the sent industrial prompts** in Table 2a are on no file under their own sum (found earlier, `mgchart-paper-numbers.md`). The sent prompts themselves are there.
- **About 20 notes and tables in a closed folder** are named by the MGChart paper. I may not open them, so ten sources in the number table stay "open". Three are data tables a reader would want: sent provenance, twist flags, crossing denominators.
- **Commit 870bf129b1**, the code of one corpus-score run, is on this computer but not on GitHub.
- **The inputs of X8** are lost (deviation 23). Its result tables remain.
- **No recorded sum** for 2,212 of the 21,023 files, almost all of them MGChart texts. Sums must be made when the package is packed. Another 429 have only their Git id.
- **No licence chosen** for the MGChart files. The licence page of 9 December read only the provider's commercial terms, but the 400 charts came from the subscription account. The consumer terms (read today, in force since 8 October 2025) also give the outputs to the user; they forbid using them to train competing models.

## Where it could go

| Place | Limits on its own help page | Fit |
|---|---|---|
| Zenodo | 50 GB and 100 files per record; up to 200 GB on request; a DOI for each version; files fixed after publication; own deletion within 30 days ([files](https://help.zenodo.org/docs/deposit/manage-files/), [records](https://help.zenodo.org/docs/deposit/about-records/), [deletion](https://help.zenodo.org/docs/deposit/manage-records/)) | Best. Pack each group as one zip with a list of sums |
| Figshare | Free account: 20 GB in all, 20 GB per file ([page](https://info.figshare.com/user-guide/file-size-limits-and-storage/)) | Would fit; its rules on identifiers were not read |
| Software Heritage | No size limit stated; mainly source code; an identifier made from the content ([questions](https://www.softwareheritage.org/software-heritage-faq/)) | Good for the public source code, beside Zenodo |

## How it was checked, and what was not

- **Search for private data:** a small program looked for login names, local paths, e-mail addresses, session and request ids, key fields, key-shaped text and usage fields. It found all of these in a planted file. **No e-mail address and no key-shaped text was found** in any file it read.
- **Every file of both packages was searched.** Songs were searched as raw bytes. Of the large private groups only samples of about 400 files were read, and databases and zip files not at all.
- **Not checked:** whether each recorded sum still fits its file; whether the scripts run on another computer. No person or agent read the files one by one; a search does not find what it was not told to look for.
- Programs, group sums (`groups.txt`) and search results are beside the full list.
