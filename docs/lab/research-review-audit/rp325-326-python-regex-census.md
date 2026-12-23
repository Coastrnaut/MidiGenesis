# RP-325 and RP-326: research Python census and regex removal

Research, 2026-12-22 (EST), branch research-rp326 from a84030bc2b; `build_sources.py` was added on branch
research-rp326b from 44a0bae9ee. A regex is a compact text pattern that needs special
knowledge to read. The goal is that plain English and basic programming are enough to follow the research tools and pages.
This continues `rp-225/`, `rp-227/` and `lane-d/python-readability.md`.

## Result in words

There are 128 Python files under `docs/lab`, 34,352 lines in all. Only 8 are tools that are still used. Another 77 are
dated records: scripts that produced a finished study or plan and are not run again. 36 are frozen, because a
record cites their exact bytes or a rule protects them. 7 are unused: nothing outside the inventories names them.

Six of the 8 live tools used regex. Five were rewritten with plain text handling and give the same output. One
still used it, `integrate.py`; it was rewritten on 23 December and holds no pattern any more (last section).
The other two, `oa.py` and `test_integrate_redteam.py`, never did.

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
| replaced | 57 | 5 | live tools, rewritten here |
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
| `docs/lab/paper/tools/build_sources.py` | 28 | web prefixes, venue words and file names are plain lists; versions, arXiv numbers and bibliography fields are read by small named functions | `aec131278d3605e0e2e56424e035b0dc263a015d38bfd56343c5fe78d9d1f709` | `0885d02515335c96ef8ddc955723b180369a21197a4729a53aaf8b539a970155` |

`build_sources.py` grew from 880 to 1094 lines, because each pattern became a named function with a comment.
These hashes are of the files as Git stores them.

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

One known difference in the first four scripts, not seen in any real input: the old hash, date and arXiv-version checks accepted a line break
at the very end of the text, and the new ones do not.

### build_sources.py

Old and new versions each ran 39 times in their own copy of the real registers, with the date fixed and the network blocked.
Each hash covers the printed text, the exit code, every made-up request, and all six register files afterwards. The function rows
compare the old functions, or the old patterns copied word for word, with the new functions.

| Check | sha256, old version | sha256, new version |
|---|---|---|
| --check-duplicates, real registers | `4f442c17f30a7445aa75d284c5ee92b7d0302a63d0775b09cc849f72b440ca6a` | `4f442c17f30a7445aa75d284c5ee92b7d0302a63d0775b09cc849f72b440ca6a` |
| --check-duplicates --jsonl, real registers and a made-up list | `de75cf1cd92575b2162dff2f003f6fd5688abf5d7ce73bb6b3c6c5a7d017eaba` | `de75cf1cd92575b2162dff2f003f6fd5688abf5d7ce73bb6b3c6c5a7d017eaba` |
| --offline without a PDF folder (stops with setup steps) | `051acfd2105c6d71b20e56acc3ac7d8065993c581df993353510ccdeeae64697` | `051acfd2105c6d71b20e56acc3ac7d8065993c581df993353510ccdeeae64697` |
| --help | `203d03051a2e27fbf3bc6098cfcc1c40b0e12fd8e9eac240bbc23314627056c1` | `203d03051a2e27fbf3bc6098cfcc1c40b0e12fd8e9eac240bbc23314627056c1` |
| --offline, real file names and recorded hashes | `5ff38416d227a41a46acb9445fd33b9bcda21c9c24e933b9b76ceb7362681ebb` | `5ff38416d227a41a46acb9445fd33b9bcda21c9c24e933b9b76ceb7362681ebb` |
| --offline, real file names, wrong hashes | `098833c73c592563dbe7001349bcf8da3f887fb1e13b649689477934155bc42e` | `098833c73c592563dbe7001349bcf8da3f887fb1e13b649689477934155bc42e` |
| --offline, empty PDF folder | `b1d62aafdb831db4c577daa9c26791222d28dfbd3033569031e397ff1271db6e` | `b1d62aafdb831db4c577daa9c26791222d28dfbd3033569031e397ff1271db6e` |
| --offline, arXiv file names with versions in 11 shapes | `236f7786d8b8aefab094f5e05a8e89e4d9cb9e8f522b2ea8dc2153347acbefe0` | `236f7786d8b8aefab094f5e05a8e89e4d9cb9e8f522b2ea8dc2153347acbefe0` |
| --offline, copies that are not PDFs | `4377c6eb9ab943d882af59da940ca6f322b7cfc2931a917a411da8d899fcfb50` | `4377c6eb9ab943d882af59da940ca6f322b7cfc2931a917a411da8d899fcfb50` |
| --offline, files only in the fallback cache | `fde5fa38a102aca2f195a6e78563bcc40d5b94d8e4499fc9671b0122f4c8c635` | `fde5fa38a102aca2f195a6e78563bcc40d5b94d8e4499fc9671b0122f4c8c635` |
| --offline --check-arxiv | `2e5da542255c961339c45760fbf8838fd803c671646e4b8e588739ad7a22bc48` | `2e5da542255c961339c45760fbf8838fd803c671646e4b8e588739ad7a22bc48` |
| --offline --refresh | `5ff38416d227a41a46acb9445fd33b9bcda21c9c24e933b9b76ceb7362681ebb` | `5ff38416d227a41a46acb9445fd33b9bcda21c9c24e933b9b76ceb7362681ebb` |
| --refresh, made-up replies | `991fb3d4c101b96573e4c68da6b01229e3067f961f93cf39b202f2043e33808c` | `991fb3d4c101b96573e4c68da6b01229e3067f961f93cf39b202f2043e33808c` |
| --check-arxiv, made-up replies | `ec048076824f227e16f22513ccaf68654e16f3849ec0dcbc29ffd80bad1c2223` | `ec048076824f227e16f22513ccaf68654e16f3849ec0dcbc29ffd80bad1c2223` |
| --refresh --check-arxiv, damaged registers, made-up replies | `bf0a37ebbf7b10b9d47bbba2f97339e7665ba2052a60b894711655fe9842c33a` | `bf0a37ebbf7b10b9d47bbba2f97339e7665ba2052a60b894711655fe9842c33a` |
| --offline on 12 sets of damaged registers (hash of the 12 hashes) | `4ed8d723c364fd991ff510c8108cd0972c72a87764343e5a0f7bc47a453097bf` | `4ed8d723c364fd991ff510c8108cd0972c72a87764343e5a0f7bc47a453097bf` |
| --check-duplicates on the same 12 sets (hash of the 12 hashes) | `5f5bbdb83d4824a7b3a967f6233d3f95677ff84a499093d2e1e23abe9c5562b5` | `5f5bbdb83d4824a7b3a967f6233d3f95677ff84a499093d2e1e23abe9c5562b5` |
| first_url: 100702 inputs, 47098 with a result | `6e2acd755beed52ae957e6d280415fca5a5647e62dcb338bd45b9298e16ba9ba` | `6e2acd755beed52ae957e6d280415fca5a5647e62dcb338bd45b9298e16ba9ba` |
| norm_doi: 100704 inputs, 96325 with a result | `377ba303f1b65e4fa391cc8da89bc2f73cbb6dd06b95e9ae6e0a199438ef1c52` | `377ba303f1b65e4fa391cc8da89bc2f73cbb6dd06b95e9ae6e0a199438ef1c52` |
| norm_arxiv: 100711 inputs, 93758 with a result | `45673ae76231f5cd9b8a1f2d2cee91b882a38e5a0d84d0bd7f9ff9ccb5e0386a` | `45673ae76231f5cd9b8a1f2d2cee91b882a38e5a0d84d0bd7f9ff9ccb5e0386a` |
| norm_title: 100700 inputs, 94179 with a result | `16e4d37a8e275f4928542c8a58f7cc3938152d0b6b49f47d2e7da207d3b10c5e` | `16e4d37a8e275f4928542c8a58f7cc3938152d0b6b49f47d2e7da207d3b10c5e` |
| identities: 100006 inputs, 100006 with a result | `eec334853fb65d66d6f16fa00f04713664440732dd46eea646d61235893524e4` | `eec334853fb65d66d6f16fa00f04713664440732dd46eea646d61235893524e4` |
| is_arxiv_file_name: 100716 inputs, 1214 with a result | `2badb883d9aecec3c31376f7a3e722a96166baaab0a9f5189adf8a0937e8b096` | `2badb883d9aecec3c31376f7a3e722a96166baaab0a9f5189adf8a0937e8b096` |
| acl_paper: 100016 inputs, 6947 with a result | `b2cab4d83fbf941f3cfd10eeca758f290a14a7bec38b1f56bbaffd6178588a40` | `b2cab4d83fbf941f3cfd10eeca758f290a14a7bec38b1f56bbaffd6178588a40` |
| version_in_header: 100015 inputs, 19581 with a result | `1c3dc19d18c2366d2330a257028e52fba870b7ae5a4b49376d0f88053499f90d` | `1c3dc19d18c2366d2330a257028e52fba870b7ae5a4b49376d0f88053499f90d` |
| version in file name: 100021 inputs, 3592 with a result | `fd3e77e50587c902b1e5cb208029e036abbafc5c590a3319c4bb8a7feda6e132` | `fd3e77e50587c902b1e5cb208029e036abbafc5c590a3319c4bb8a7feda6e132` |
| version in note: 100021 inputs, 29049 with a result | `23c564e884fadbf2bd56ac5003ab0177efc1ac359626d084e4c3678641fff2b2` | `23c564e884fadbf2bd56ac5003ab0177efc1ac359626d084e4c3678641fff2b2` |
| arxiv_ids: 100033 inputs, 28307 with a result | `29918bd4a9fc93bf9f88d0af6142a3eb5ca795fdd93c5820d072e3cb830f54d0` | `29918bd4a9fc93bf9f88d0af6142a3eb5ca795fdd93c5820d072e3cb830f54d0` |
| doi list: 100033 inputs, 18572 with a result | `c43429f280f40183e96daccde74a1eb3de3de3c37b277f49fca097c357f0cd08` | `c43429f280f40183e96daccde74a1eb3de3de3c37b277f49fca097c357f0cd08` |
| text_in_stars: 100033 inputs, 50357 with a result | `cd62eabc6eb6661f4d081b110a75c032d0c059717ab416c8f6a9ba0063af2ee4` | `cd62eabc6eb6661f4d081b110a75c032d0c059717ab416c8f6a9ba0063af2ee4` |
| without_added_notes: 100011 inputs, 98056 with a result | `368a7647ffdb27442d581333ad1ddc09b3ac38c226101cd6acb47c39d7d1e8bd` | `368a7647ffdb27442d581333ad1ddc09b3ac38c226101cd6acb47c39d7d1e8bd` |
| bib url ids: 100010 inputs, 12091 with a result | `e8ef8452afd291a9822c82c91b3cba836c3e2202a29c8f185f4f148b354b0c4e` | `e8ef8452afd291a9822c82c91b3cba836c3e2202a29c8f185f4f148b354b0c4e` |
| cache path: 100008 inputs, 35644 with a result | `d07966beb87d6a69b9d848aaf6dd5a0f37210c21c49a616242aa3dfa8d735778` | `d07966beb87d6a69b9d848aaf6dd5a0f37210c21c49a616242aa3dfa8d735778` |
| downloads name: 100702 inputs, 89625 with a result | `d0f5aa712595ea3a40e3eac13427ce6e23da239cd756ff2cec815f21d0933066` | `d0f5aa712595ea3a40e3eac13427ce6e23da239cd756ff2cec815f21d0933066` |
| venue_type: 100726 inputs, 100726 with a result | `874abe63a89d77f4cccdaafa9c964a09fc2ce035df77c324d1a5950cc368efba` | `874abe63a89d77f4cccdaafa9c964a09fc2ce035df77c324d1a5950cc368efba` |
| load_bib: 41019 inputs, 20675 with a result | `c6bc2e10b18d4ab22016f957b0cd439a5780ff919e7aec5c116d2a2b46de9fb6` | `c6bc2e10b18d4ab22016f957b0cd439a5780ff919e7aec5c116d2a2b46de9fb6` |
| Net.key: 100007 inputs, 91874 with a result | `7ea7c47e3b3b24dc8b7552287d60a8705b42fdeabe9f36ab4183c2fe2c0dfe80` | `7ea7c47e3b3b24dc8b7552287d60a8705b42fdeabe9f36ab4183c2fe2c0dfe80` |
| load_compared: 3001 inputs, 3001 with a result | `ef9bfdfbfab71c70009561d5d8487acb15d03c127c9c9eab3bdce474a6d83433` | `ef9bfdfbfab71c70009561d5d8487acb15d03c127c9c9eab3bdce474a6d83433` |

- No call was kept, and no difference was found. Unlike the four scripts above, a line break at the end is treated exactly as before.
- The PDF folders held small stand-in files under the real names, and the file hash was read from the stand-in. The real PDFs
  were not hashed again.
- The replies of OpenAlex and arXiv were made up inside the test. No request left the machine, so real replies were not tested.
- Four of the 12 damaged sets also damage the comparison table. Such a run can stop early with the same error in both versions,
  so that table was checked alone on 3,000 more damaged copies (`load_compared`).
- arXiv ids that contain non-English letters were not tested in version notes; no real id has them.

## What engineering depends on in integrate.py

`scripts/experiments/citations.py` loads the whole file by its path and uses exactly three names: `countable`, `norm_key` and
`review_order`. It stops if one is missing. So the path, these three names, their arguments and their results must stay the same, and
the file must still load by itself, with only the standard library and without running anything. The tests
`governance.r6_citations_*` and `evidence.r8_sources_equivalence` use the same three names through `citations.py`, and
`tools/evidence/sources/rule-v1.json` holds a copy of the rule as data, which must keep giving the same answer. Of the 19 regex calls,
only one is inside these names: line 27, in `review_order`. The other 18 serve the red-team views and the bibliography keys, which
engineering does not use. Any edit, even a comment, changes the file's sha256, which `citations.py` writes into its report as
`rule_sha256`; no test we found fixes that value. Within research, `build_sources.py` also uses `load_reviews`, `countable` and
`norm_key`, and `test_integrate_redteam.py` uses `link_problems`, `shared_authors` and `redteam_side`.

## What remains

1. `integrate.py`: done on 23 December, see the last section. The names and results engineering depends on did not change.
2. The named preset for the governance and docs checks (engineering), then the wording in `CLAUDE.md`.
3. The `docs/pdf` fallback in `citations.py` that RP-325 names: gone on main (MG-3453, commit a9999e5edf), checked on 23 December.

## How it was counted

Files come from Git's list, leaving out sealed, owner and coordination paths. Regex calls are found by reading the Python
syntax: direct calls, and calls on a pattern saved under a simple name. A pattern kept in a table is counted where it
is made, not where it is used. Page lines are found by search, so an unusual pattern may be missed. Pages under
`docs/lab/engineering` were not searched, and only Markdown pages were. No build, CTest or governance check was run.

## integrate.py, 23 December 2026: the plan, written before the first edit

`docs/lab/paper/tools/integrate.py` (714 lines) is the last live tool that is hard to read. It is to be split into short
functions with one job each. It must do exactly the same as before. This section was committed before the script was touched.

**Where the runs happen.** Each version runs on its own copy of the files it reads, under
`C:/GIT/MidiGenesis-tmp/research-r/runs111/`, never on the real files. Names that contain a closed word are left out of the copy.

**What is compared.** The exit code, all printed text, and every file in the copy after the run, byte for byte, line ends included.
When a run stops with a Python error, the last line of the error is compared, because line numbers must differ.

**Normal runs.** (1) a build; (2) a build with `--accept-lost`; (3) `--check-papers` without a ledger name; (4) `--check-papers`
with one; (5) a second build on the result of the first.

**Changed inputs, one fault each unless stated.** Each group must reach its refusal or its part of a report.

| Group | Planted changes |
|---|---|
| Refusals | a review no longer supports a counted link, without and with `--accept-lost`; a reference typed into the bibliography page only; the same reference in the page for hand-written entries; `music_domain` that is not true or false |
| Files | a claim file is missing; the last register is missing; a review file is damaged; the hand-written bibliography is missing; an empty screening table; no screening tables at all; `--check-papers` with a ledger that does not exist |
| Link fields | no version; an arXiv copy that is not named; no source address; a wrong directness; a directness that the review contradicts; a proposed verdict that the review contradicts |
| Counting rule | identity, place, finding and full text, each failed alone; a link listed twice; a later link without a file hash; a review that is missing; one work under its arXiv number and its arXiv DOI |
| Contrary works | listed twice; wrong status; wrong directness; an own experiment; an entry that is not a record; lists of the wrong kind |
| Screening | a changed decision without its "supersedes" entry; a wrong "supersedes" entry; an evidence work called irrelevant, with the short and the long reason name |
| Red-team answers | every answer letter, joined letters, an unreadable letter, no letter, a letter inside a sentence, free text, a number, and lists or records in unknown places |
| Outline and register | a blocked reason; a reason with "same", changed and unchanged wording; a search record as text and as a record; a contrary work that only a reviewer found; two works with the same reference key; two works that share an author |
| Papers | an item called open that is done; an item called done that is open; the same inside a quoted line, a table row, a sentence over two lines, and after a "Merged from" heading |

A line-by-line trace of the old script on these inputs must show that every line and every jump between lines of the program was reached, or the
ones not reached are listed here with the reason.

**Functions.** Each function that loses a regular expression is also compared with its old form on at least 50,000 made-up texts.
The names that other scripts use (`countable`, `norm_key`, `review_order`, `load_reviews`) keep their arguments and results.

**Can the comparison fail?** At least three planted changes in the new script must each be reported as different: one lost reference, one
wrong count, one missing refusal.

## integrate.py, 23 December 2026: the result

The new script did exactly the same as the old one in all 144 runs. Exit code, printed text and every file were equal, byte for byte. 39 of
the runs ended with an exit code other than 0 (a refusal, a found problem or an error), as before.

| | Old | New |
|---|---:|---:|
| Lines | 714 | 921 |
| Functions | 27 | 75 |
| Longest function, lines | 217 | 54 |
| Text patterns (regular expressions) | 24 calls (19 on 22 December) | 10, each with a name and a few words that say what it finds |

It is longer because one function of 217 lines became many short ones with a name and a sentence each.

- **Reach.** The trace of the old script on these inputs reached 574 of its 577 lines. The three others cannot be reached by running the
  program: a second check for a damaged review file (the first reading has already stopped), and a note for a kind of value that JSON does not
  have. One jump cannot be reached either: a work that counts twice under one key, which the counting rule excludes.
- **Plan and practice.** The planned 20 changed inputs became 139; 14 of them were added after a first trace showed places that were not reached.
- **Functions.** 12 functions gave equal results on 50,000 to 300,000 made-up inputs each, 1,350,000 in all.
- **Names others use.** On the real reviews `load_reviews` gives the same 626 reviews in the same order and `countable` the same 413 yes
  answers. `citations.py`, run with the old and the new file, writes the same report except for the file's name and sha256.
- **Can it fail?** Five planted changes in the new script were all reported: one reference left out, one wrong count, the refusal for
  `music_domain` left out, the refusal for a lost link left out, and other line ends.
- **Tracked pages.** A build with the new script in a copy leaves all pages of the paper folder as they are in Git.
- **Tests.** `test_integrate_redteam.py` and the `keys` group of `tests/r6/paper/citations/test_citations.py` pass.

The scripts, the list of runs with their hashes (`result-integrate_final.tsv`) and the function table (`functions-final.txt`) are in
`C:/GIT/MidiGenesis-tmp/research-r/runs111/`.

### Faults found in the old script, kept as they are

1. **26 of the 67 "missed by worker" notes of reviewers are left out of `counterarguments.md` without a word.** The script looks for their claim
   in the fields `claim` and `reason`. The files `review-C04-C05-C06-C11.json`, `review-C07-C08-C09-C20.json` and `review-C15-C16-C18-C19.json` use
   `claim_reason`. 21 of the 26 works are now in the claim's own list of contrary works, so a reader still sees them. Five are in neither the
   contrary works nor the links of their claim: arxiv:2401.00595 (C11-R1), arxiv:2305.15425 (C11-R3), an industry reply without an id (C11-R4),
   doi:10.1145/1071610.1071615 (C07-R1) and doi:10.1145/2812803 (C20-R1).
2. **At least 6 of 118 conference entries in `bibliography.bib` are journal articles.** The script looks for "chi" and "proc" anywhere in the
   name, so "Ma**chi**ne Learning", "**Proc**essing" and "Ma**chi**nes" count as conferences: Chen2024frugalgpt, Kapoor2025ai,
   Liang2023holistic, Ritchie2007some, Takahashi2026the, Yin2023deep.
3. **"Duplicate study within a reason (counted twice): 0" is a fixed text, not a count.** A work listed under its arXiv number and again under its
   arXiv DOI counts twice, and the line still says 0 (tried with a planted link: 393 counted instead of 392). No real reason has such a pair today.
4. **The refusal to drop a hand-typed reference comes too late.** `evidence-register.json` and `claim-evidence-matrix.csv` are already
   rewritten by then. After `--accept-lost` the next build no longer knows which links were lost.
5. **A quoted line at the very end of a paper, or directly before a "Merged from" heading, is read as if it were not quoted.** This can only
   give a false alarm.

### Is RP-325 complete?

| Part of the acceptance | State on 23 December |
|---|---|
| Census of all Python files | Met for 22 December (128 files). Since then 129 one-off scripts were added under `docs/lab/research-review-audit`; they are not in the table. |
| Rewrites prove the same output | Met: six live tools, this page. |
| A script is deleted only after an identical rerun of its C++ replacement | Not used: none of the 128 files was deleted. Deletions before the census were not checked. |
| Fallback in `citations.py` removed | Met on main: line 30 of `scripts/experiments/citations.py` names only `docs/lab/pdf`. The paper branch still has the old line until it takes over main. |

## Second reading and repairs (research lead, 23 December 2026)

- **The rewrite holds.** On the real records the new script leaves every page as it is in Git, and it reads well from top to bottom.
- **All five old faults are now repaired in a separate commit**, each with a planted case in `test_integrate_redteam.py` that the script before the repair fails, or a trial in a copy:
  1. `claim_reason` is read. The 26 lost notes are in `counterarguments.md`. A note that names no claim is listed in `validation-report.md` (0 today).
  2. The venue is compared in whole words. Six entries of `bibliography.bib` are now articles; no other entry changed.
  3. The number of duplicates is counted, and a work under its arXiv number and its arXiv DOI counts once. The count of links stays 392.
  4. Both refusals come before the first page is written (tried in a copy: no page changed).
  5. A quoted last line is left out like any other quoted line.
- **Three works were in no list of their claim until today**, not five: two of the five stood there under their DOI (`five-lost-works-1223.md`). All five are read or tried under RP-792; one is now cited.
- **RP-325 is met.** The 129 newer one-off scripts are kept as records of finished checks; the census stays dated 22 December.

## The last ten patterns of integrate.py, 23 December 2026, afternoon

The ten named patterns are now ten small functions with a sentence each, such as `ledger_items_in` and `sentences_of`. Knowledge of patterns
is no longer needed to read the script (811 lines, sha256 0928900c9bdecf71…).

| Check | Result |
|---|---|
| Old pattern against new function, 60,000 made-up texts for each of the ten (accents, other scripts' digits, odd blanks, near misses) | 0 differences |
| Three planted faults in the new functions | each found |
| Full build of the paper pages | no page changed |
| Status check of the three papers, with every item called done and then every item called open | same sentences as before |
| `test_integrate_redteam.py`; groups `keys` and `recount` of `test_citations.py` | pass |

One case differs on purpose and was left out of the comparison: a field name that ends in a line end. The old patterns accepted it, the new
functions do not. No record has such a name.

One script was still open then: `number_lineage.py`, which is newer than the first count. The next section closes it.

## number_lineage.py, 23 December 2026

`docs/lab/paper/tools/number_lineage.py` checks that the numbers in the MGChart paper still equal the files they came from. It and its table
`rp289-number-lineage.tsv` now hold no pattern. It was the last live research script with one.

**The table.** 84 of the 591 rows read their number with a pattern. They now use three helpers:

| Helper | What it gives | When it stops |
|---|---|---|
| `number('refused ', ' of 1000')` | the number between these two texts | unless exactly one place fits |
| `lines('-failed')` | all lines that hold this text | if there is none, because a wrong text would otherwise pass as a count of 0 |
| `cells('step \| silent_new')` | the rows of the table whose heading row begins so | unless one table fits |

**The place in the paper.** The script writes 0 for every whole number and one blank for every run of blanks and line ends, in the paper and in
the anchor text. Then it looks for the one in the other with a plain text search.

| Check | Result |
|---|---|
| Old against new expression, 84 rows | same value and same type of number in all 84 |
| Other columns, row order, line ends of the table | unchanged |
| Place and number found for all 591 rows, in the paper | the same |
| The same on 20 changed copies (1, 5 or 30 in 100 digits exchanged, lines joined and split) | the same; all 591 anchors are found in each copy |
| Printed output of the whole script | the same: 531 match, 7 known mismatches, 0 failures |
| Nine planted faults | each gives exactly one failure |

The planted faults are: a changed number in the paper, a changed source copy, a source in which the text stands twice, a wrong text, a text that
is too short, a wrong and a too short table heading, and a wrong text for `lines`, once where the right answer is 0.

**Texts that stand twice.** Three rows needed a longer text to be the only one. In two of them (table lines 357 and 591, the 48 titles above 90)
the old pattern fitted two places and silently took the first. That was the right one. In the third (line 157, +7.5 points) only the plain
text would have fitted twice.

**Where old and new differ.** On 20 more copies digits were also added, removed and wrongly grouped, as in 6.1,234 or 1,2345. There 208 of 35,460
comparisons differ. In most of them the new script says "not found" where the old one found something. This happens when a comma and three
digits stand directly behind a number, or in a wrongly written number. It never accepted a number that the old script would have refused,
so the difference can only give a false alarm. The present paper has no such place.

The scripts, the value list (`values-84.tsv`) and the outputs are in `C:/GIT/MidiGenesis-tmp/research-r/runs119/`.

## Second reading (research lead, 2026-12-23)

- I read the new helpers and ran the check: 531 match, 7 known mismatches, 0 failures.
- **The list was not complete.** I looked at all 257 research scripts again. 52 scripts written since the first count hold 223 more pattern calls. All
  are one-time scripts of a dated page and are not run again, so they stay as they were. They are in `rp326-regex-sites.tsv` now.
- **Total:** 82 calls replaced or rewritten, 1,228 kept with a reason, none left to replace. New one-time scripts no longer go into this repository.
- Not looked at: scripts under `docs/lab/engineering`, and names closed to research.
