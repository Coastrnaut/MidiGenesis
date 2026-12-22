# RP-325 and RP-326: research Python census and regex removal

Research, 2026-12-22 (EST), branch research-rp326 from a84030bc2b. A regex is a compact text pattern that needs special
knowledge to read. The goal is that plain English and basic programming are enough to follow the research tools and pages.
This continues `rp-225/`, `rp-227/` and `lane-d/python-readability.md`.

## Result in words

There are 128 Python files under `docs/lab`, 34,352 lines in all. Only 8 are tools that are still used. Another 77 are
dated records: scripts that produced a finished study or plan and are not run again. 36 are frozen, because a
record cites their exact bytes or a rule protects them. 7 are unused: nothing outside the inventories names them.

Six of the 8 live tools used regex. Four were rewritten with plain text handling and give the same output. Two
still use it: `build_sources.py` and `integrate.py`. The other two, `oa.py` and `test_integrate_redteam.py`, never did.

No live research page asks its reader to type or read a regex. The pages that contain one are dated records, audit packets,
a finished plan's generated prompts, or pages engineering owns.

## Files

| File | What it is |
|---|---|
| [rp325-python-census.tsv](rp325-python-census.tsv) | one row per Python file: lines, purpose, who names it, class, reason, and whether its present sha256 is cited |
| [rp326-regex-sites.tsv](rp326-regex-sites.tsv) | one row per regex call or typed pattern: file, line, kind, disposition, reason; the patterns themselves are not copied |

Line counts and line numbers describe the files before the rewrite (commit a84030bc2b).

## Python files by class

| Class | Files | Lines | Meaning |
|---|---:|---:|---|
| live tool | 8 | 3,254 | the seven scripts of `paper/tools` and the shared song keeper `keep_songs.py` |
| dated record | 77 | 22,903 | finished studies, plans and checks |
| frozen | 36 | 7,779 | the 14 files of `paper/exp` (protected by rule) and 22 whose sha256 a record cites |
| unused | 7 | 416 | the ledger-split scripts under `idea-inventory/rp-split`; kept, since no script is deleted here |

"Unused" means that no tracked page or script outside the inventories names the file. Someone may still run it by hand.

## Regex calls in Python: 470 calls in 41 files

| Disposition | Calls | Files | Reason |
|---|---:|---:|---|
| replaced | 29 | 4 | live tools, rewritten here |
| replace, not done | 28 | 1 | `paper/tools/build_sources.py`: other agents may be using it, so the task excluded it |
| replace, not done | 19 | 1 | `paper/tools/integrate.py`: `scripts/experiments/citations.py` loads its counting rule, so the edit needs engineering's agreement |
| keep | 158 | 10 | engineering's scripts in `eng-support/tools` |
| keep | 140 | 12 | dated records, not run again |
| keep | 77 | 9 | frozen files |
| keep | 19 | 4 | unused one-off scripts |

## Regex in pages: 611 lines in 38 files

| Disposition | Lines | Files | Reason |
|---|---:|---:|---|
| keep | 294 | 4 | audit packets under `idea-inventory`, which quote other pages |
| keep | 243 | 1 | `round6/prompts.md`, generated prompts of a finished plan, cited by hash |
| keep | 57 | 19 | pages engineering owns (`macos.md`, `eng-support`, `catalog`, `reference`, `process`) |
| keep | 17 | 14 | dated review records |
| replace | 0 | 0 | none found in a live research page |

The most common one, the command that runs the governance and docs checks, is also in the research section of `CLAUDE.md`.
That file was not edited. A named test preset from engineering would remove the need to type the pattern.

## The rewrite

| Script | Regex calls removed | What replaced them | Script sha256 before | Script sha256 after |
|---|---:|---|---|---|
| `docs/lab/keep_songs.py` | 2 | file-name clean-up is one short loop, `safe_name` | `ca231d04aac6c5e4bae89b0ef216e0c1bf1361aec24f7553ce8e611d8df5f55f` | `42a45fb24e82caee5bd67aebec825c629b8b66923688a6e91a3b518f2b4a0eac` |
| `docs/lab/paper/tools/downloads.py` | 2 | the same loop for PDF names; white space in a key file is dropped by splitting and joining | `0ab8a268e330393ad56cdca5e1ddaaf85a1cb7c0903a6c4daa636c846778bb4c` | `1e94617d370980b76af209950a24adf722ddc19bf70193f1e4cf1e00d4e7dae3` |
| `docs/lab/paper/tools/citation_health.py` | 4 | known DOI and arXiv prefixes are listed and removed by "starts with"; titles are reduced to letters, digits and single spaces | `21b484bda8619e93cc118d5d43d9e97318b4d56244f935ca08bf83b2705df9d8` | `3817210ecd2f5e61f377681686b5093f46124a20891cc8baf829420a744b8e4d` |
| `docs/lab/paper/tools/reread_audit.py` | 21 | hash, date, year, whole-word and citation checks are small named functions, one rule each | `a073b54158311d1d4616d9bc052495dccbc530f30cad43aa9aac91ecbacf1c5c` | `b9e720caabbd61ef4118fdafb00338803e84dd75092208d41265f42c2acc1a3b` |

## Proof of the same output

The old and new versions ran in one Python session on the same inputs, with the clock fixed. Each hash covers everything
the script printed or wrote. "Inputs" are generated texts (seed 326) with near misses: accents, other scripts' digits, brackets
left open, longer names and longer numbers.

| Check | sha256, old version | sha256, new version |
|---|---|---|
| keep_songs: 60 songs kept, every file and index.csv | `18f82839092b2fd9ea109b79aec0e2a10349656fcda371d1e61fa091fe44acc3` | `18f82839092b2fd9ea109b79aec0e2a10349656fcda371d1e61fa091fe44acc3` |
| keep_songs: safe_name 50000 inputs | `8c7d5b255ec05291d4b3d4172ac8d155d4e5b19efa301de94d5e109330fd88a3` | `8c7d5b255ec05291d4b3d4172ac8d155d4e5b19efa301de94d5e109330fd88a3` |
| downloads --dry-run, 693 works: printed lines and report | `3918e1b10f069b95899e390772d32deee4d5886889c39f3d5e789cce8326f5ce` | `3918e1b10f069b95899e390772d32deee4d5886889c39f3d5e789cce8326f5ce` |
| downloads --verify, 693 works: printed lines and report | `2c5eda27e47c16837637cf1480a4f17025ebf556fbf58ed670938ea43973ed7c` | `2c5eda27e47c16837637cf1480a4f17025ebf556fbf58ed670938ea43973ed7c` |
| downloads: target_name 50000 inputs | `64885f3f5ab6a34c40ceff0077992f724b3237e6d9981f2c38d881addc2ba3f1` | `64885f3f5ab6a34c40ceff0077992f724b3237e6d9981f2c38d881addc2ba3f1` |
| downloads: made-up key file 1, header built (nothing sent) | `096c1daa1a880c850751407beda0dbf6143d1a768e6984cb5d119539de5aa3dd` | `096c1daa1a880c850751407beda0dbf6143d1a768e6984cb5d119539de5aa3dd` |
| downloads: made-up key file 2, header built (nothing sent) | `21a8a5c0e9e3846eb34c9d056ab9dc1def29869bdbc4afa7e2f9fd86b432426d` | `21a8a5c0e9e3846eb34c9d056ab9dc1def29869bdbc4afa7e2f9fd86b432426d` |
| downloads: made-up key file 3, header built (nothing sent) | `5769050f04224585c06ba34e313c3d8e989212137f3715abcd82d557c2ecdf66` | `5769050f04224585c06ba34e313c3d8e989212137f3715abcd82d557c2ecdf66` |
| citation_health --no-network, 693 works: printed lines, .json and .md | `d31c44977c3fca7545bb12b204aacb2bd8fd7aa9731719ebb2766643b9b10b15` | `d31c44977c3fca7545bb12b204aacb2bd8fd7aa9731719ebb2766643b9b10b15` |
| citation_health: norm_doi 102772 inputs | `8c44294e9d2ec95e6e52c09c5033628a3ebdf570847d3a7debde692664a3f767` | `8c44294e9d2ec95e6e52c09c5033628a3ebdf570847d3a7debde692664a3f767` |
| citation_health: norm_arxiv 102772 inputs | `8ccff15c2ce1b2330763d31ab5aa3810c8ccd07d6a6184a976480d7506ac3570` | `8ccff15c2ce1b2330763d31ab5aa3810c8ccd07d6a6184a976480d7506ac3570` |
| citation_health: norm_title 102772 inputs | `5c781a2f8d467f57cfc9b0b5498f44e6646af623ca79b88a576311d67ce82910` | `5c781a2f8d467f57cfc9b0b5498f44e6646af623ca79b88a576311d67ce82910` |
| citation_health: surname 102772 inputs | `9bd70a287d4d91e4b2701b9e23f3f62c7325522f6d1635bc20fa8d9777a63fbc` | `9bd70a287d4d91e4b2701b9e23f3f62c7325522f6d1635bc20fa8d9777a63fbc` |
| reread_audit: 48 command lines (all sub-commands, all 20 claims both ways) | `ae48f505f29f5438cf367cdb3c9c18be11aad4e3794a67b3d505ed5f3b3554a4` | `ae48f505f29f5438cf367cdb3c9c18be11aad4e3794a67b3d505ed5f3b3554a4` |
| reread_audit check on 20 damaged audit files 891 lines | `e505cd291a7c2dbff1cc370deba65b2dc683c99d10e759503dc7c6468b1c39ff` | `e505cd291a7c2dbff1cc370deba65b2dc683c99d10e759503dc7c6468b1c39ff` |
| reread_audit pin-check with a bad pin | `85fd9a387515e27b13b2b4ea9a36663d43baf25c9e18b6ecfc0d177fba21ea00` | `85fd9a387515e27b13b2b4ea9a36663d43baf25c9e18b6ecfc0d177fba21ea00` |
| reread_audit pin-check with a bad pin | `bedf00da3019dfbb4d091bfbd4464b2b1080c86d3d710b7bb6295ebdbf51e132` | `bedf00da3019dfbb4d091bfbd4464b2b1080c86d3d710b7bb6295ebdbf51e132` |
| reread_audit: find_mentions 150000 inputs | `68950ae52ecc67a08f0e6d8f3576816b50ccea80d5aa537aec5cbc1efdbf8fa3` | `68950ae52ecc67a08f0e6d8f3576816b50ccea80d5aa537aec5cbc1efdbf8fa3` |
| reread_audit: match_lines 100000 inputs | `72c0a655c9dd4c81aad65f33976eb56584e57b6b661fc42eaabe1de800956bd6` | `72c0a655c9dd4c81aad65f33976eb56584e57b6b661fc42eaabe1de800956bd6` |
| reread_audit: reference_entry 100000 inputs | `1e9c541a2277fc1b63b7b5c645cadd1636615242f8d4d597a866f651fe6146fa` | `1e9c541a2277fc1b63b7b5c645cadd1636615242f8d4d597a866f651fe6146fa` |
| reread_audit: first_author_surname 50000 inputs | `4743141128b8399ee200521e2a4fe73cae58c42679ccc30c1161867c82d1611a` | `4743141128b8399ee200521e2a4fe73cae58c42679ccc30c1161867c82d1611a` |

- `reread_audit.py` ran every sub-command on the real audit files, including `cites` for all 20 claims both ways, and
  again on 20 damaged copies. Its own self-test passes.
- `downloads.py` ran `--dry-run` and `--verify` on the real source list with small stand-in PDFs.
- `citation_health.py` ran `--no-network` on the real source list with a made-up index cache, because the original cache is gone.
- Nothing was sent over the network, and no real key file was read. The download and lookup steps were therefore not run;
  their code did not change apart from the key-file clean-up, checked with three made-up keys.

One known difference, not seen in any real input: the old hash, date and arXiv-version checks accepted a line break
at the very end of the text, and the new ones do not.

## What remains

1. `build_sources.py` (28 calls), when no other agent uses it.
2. `integrate.py` (19 calls), after engineering agrees, because `citations.py` reads it.
3. The named preset for the governance and docs checks (engineering), then the wording in `CLAUDE.md`.
4. The `docs/pdf` fallback in `citations.py` that RP-325 names is engineering's (MG-3453); not checked here.

## How it was counted

Files come from Git's list, leaving out sealed, owner and coordination paths. Regex calls are found by reading the Python
syntax: direct calls, and calls on a pattern saved under a simple name. A pattern kept in a table is counted where it
is made, not where it is used. Page lines are found by search, so an unusual pattern may be missed. Pages under
`docs/lab/engineering` were not searched, and only Markdown pages were. No build, CTest or governance check was run.
