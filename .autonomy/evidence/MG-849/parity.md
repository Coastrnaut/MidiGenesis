# MG-849 (R6-273) parity record

Revision of the parity run: `97ad50c8c` (branch feat/mg-849-checks-user-guides, before the switch commit). Old: the four
Python scripts run with `python -I`; new: `mg_repo_check <subcommand>` built in the slot's Release tree.
Runner: a throw-away `out/mg849/parity_run.py` in the slot (not committed), sha256 `3f593cfe5991a6ade54c02a627c62cf02ab403910a81e10edac92b759914d0d1`.

Method:
- current tree: old and new run on the same checkout;
- guide-facts planted: `mg_repo_check guide-facts --plant DIR` wrote 45 planted guide texts; each was byte-compared
  with the old `mutations()` output, then checked by the old `check_guide` and by `guide-facts --text FILE`;
- guide-audit-facts planted: `--plant DIR` wrote 12 planted roots; each was compared with the inputs the old
  self-test passed to `check()` (captured), then checked by both with `--root`;
- audit-fields: current tree, self-test and 4 planted roots (`--plant`), both with `--root`;
- song-album-guide: the live catalogue collected once by tests/repo_check/r6-273/song_album_driver.cmake (new) and by
  the old script itself (old); 11 planted guides (`--plant`) byte-compared with the old `MUTATIONS`, then checked
  by both with `--guide`.
- verdict: exit code, defect lines (every output line other than the summary line) sorted and hashed; the full
  output lines must also be equal. The mg_repo_check framework's own `<check> self-test: OK (N cases)` line is not
  part of the old output and is left out. Repository paths are shown as `<root>`.

Planted inputs identical to the old mutations: {"guide-facts": "45/45", "guide-audit-facts": "12/12 (captured 12)", "song-album-guide": "11/11"}.

| Check | Case | Old exit | New exit | Old defects | New defects | Digest (old = new) | Equal |
|---|---|---|---|---|---|---|---|
| guide-facts | current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-facts | current-tree-privacy-security | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-facts | current-tree-developer-architecture | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-facts | self-test | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-facts | planted-ai-composer-01-section | 1 | 1 | 1 | 1 | 38bef486084b9eff | yes |
| guide-facts | planted-ai-composer-02-file | 1 | 1 | 2 | 2 | 94da03e9b96f81ef | yes |
| guide-facts | planted-ai-composer-03-symbol | 1 | 1 | 1 | 1 | cdd065f61d478112 | yes |
| guide-facts | planted-ai-composer-04-test | 1 | 1 | 1 | 1 | 63f0745c266b3887 | yes |
| guide-facts | planted-ai-composer-05-code | 1 | 1 | 1 | 1 | 8c8135413e2dbf46 | yes |
| guide-facts | planted-ai-composer-06-required-code | 1 | 1 | 1 | 1 | 8c3cba17b9982c26 | yes |
| guide-facts | planted-ai-composer-07-path | 1 | 1 | 1 | 1 | cdd0b2d1b7fe248b | yes |
| guide-facts | planted-ai-composer-08-link | 1 | 1 | 1 | 1 | 7600845626a3c5c8 | yes |
| guide-facts | planted-ai-composer-09-adr | 1 | 1 | 1 | 1 | dc39fc2a7ce58f66 | yes |
| guide-facts | planted-ai-composer-10-claim | 1 | 1 | 1 | 1 | 8a26149622d52ec3 | yes |
| guide-facts | planted-ai-composer-11-secret | 1 | 1 | 1 | 1 | 72d4ffe01ef19aa3 | yes |
| guide-facts | planted-ai-composer-12-wording | 1 | 1 | 1 | 1 | 7353b2ec5045a438 | yes |
| guide-facts | planted-privacy-security-01-section | 1 | 1 | 1 | 1 | 883ff8a0905c58c0 | yes |
| guide-facts | planted-privacy-security-02-file | 1 | 1 | 2 | 2 | bac1ace24bdee992 | yes |
| guide-facts | planted-privacy-security-03-symbol | 1 | 1 | 1 | 1 | 502e478fbe1d79ae | yes |
| guide-facts | planted-privacy-security-04-test | 1 | 1 | 1 | 1 | e5e2fa7103e4bca7 | yes |
| guide-facts | planted-privacy-security-05-code | 1 | 1 | 1 | 1 | 6f4e734a84577b67 | yes |
| guide-facts | planted-privacy-security-06-required-code | 1 | 1 | 1 | 1 | e1d1a73f0b9ebd0a | yes |
| guide-facts | planted-privacy-security-07-path | 1 | 1 | 1 | 1 | 08c7021618e28c1e | yes |
| guide-facts | planted-privacy-security-08-link | 1 | 1 | 1 | 1 | 1a85b69595ca1893 | yes |
| guide-facts | planted-privacy-security-09-adr | 1 | 1 | 1 | 1 | e20a4d87d473da5c | yes |
| guide-facts | planted-privacy-security-10-claim | 1 | 1 | 1 | 1 | 9952b77e7877030e | yes |
| guide-facts | planted-privacy-security-11-secret | 1 | 1 | 1 | 1 | 615ba6d0cf529c2b | yes |
| guide-facts | planted-privacy-security-12-wording | 1 | 1 | 1 | 1 | b6d62c3a58045290 | yes |
| guide-facts | planted-privacy-security-13-threat | 1 | 1 | 2 | 2 | 1fe82404042fc927 | yes |
| guide-facts | planted-privacy-security-14-threat | 1 | 1 | 1 | 1 | 6555860d82eed5a5 | yes |
| guide-facts | planted-privacy-security-15-threat | 1 | 1 | 1 | 1 | b00b39354d82f8ae | yes |
| guide-facts | planted-privacy-security-16-retention | 1 | 1 | 1 | 1 | 64d6264edf03e41a | yes |
| guide-facts | planted-developer-architecture-01-section | 1 | 1 | 1 | 1 | ecf073572c7e6483 | yes |
| guide-facts | planted-developer-architecture-02-file | 1 | 1 | 2 | 2 | 93810d86971f1064 | yes |
| guide-facts | planted-developer-architecture-03-symbol | 1 | 1 | 1 | 1 | ceb46dc5b2b5a0c5 | yes |
| guide-facts | planted-developer-architecture-04-test | 1 | 1 | 1 | 1 | 31ad1af56e34dcb3 | yes |
| guide-facts | planted-developer-architecture-05-code | 1 | 1 | 1 | 1 | ed72eba7244f6ecd | yes |
| guide-facts | planted-developer-architecture-06-required-code | 1 | 1 | 1 | 1 | cc91c54bcb699b6f | yes |
| guide-facts | planted-developer-architecture-07-path | 1 | 1 | 1 | 1 | 1bd64cb23f269f7a | yes |
| guide-facts | planted-developer-architecture-08-link | 1 | 1 | 1 | 1 | c07cf88d7357e827 | yes |
| guide-facts | planted-developer-architecture-09-adr | 1 | 1 | 1 | 1 | 3b6e786de7e85b13 | yes |
| guide-facts | planted-developer-architecture-10-claim | 1 | 1 | 1 | 1 | 7803bdd47e7600ee | yes |
| guide-facts | planted-developer-architecture-11-secret | 1 | 1 | 1 | 1 | 108acca66645ca68 | yes |
| guide-facts | planted-developer-architecture-12-wording | 1 | 1 | 1 | 1 | 1345e3c4147a2d8c | yes |
| guide-facts | planted-developer-architecture-13-dependency | 1 | 1 | 1 | 1 | 89450871c7d06647 | yes |
| guide-facts | planted-developer-architecture-14-dependency | 1 | 1 | 2 | 2 | b3129b571b0a253f | yes |
| guide-facts | planted-developer-architecture-15-dependency | 1 | 1 | 1 | 1 | abc2967c8835a7d9 | yes |
| guide-facts | planted-developer-architecture-16-dependency | 1 | 1 | 1 | 1 | 5f2f4a7f0f2b1c45 | yes |
| guide-facts | planted-developer-architecture-17-adr-index | 1 | 1 | 1 | 1 | a0974404c62bbe03 | yes |
| guide-audit-facts | current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-audit-facts | self-test | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| guide-audit-facts | planted-01-uncited_run_record | 1 | 1 | 1 | 1 | 2b43b3fc232ed8b3 | yes |
| guide-audit-facts | planted-02-old_per-song_estimate | 1 | 1 | 1 | 1 | 2b20a5c05fd69b1c | yes |
| guide-audit-facts | planted-03-recorded_cost_above_the_guide_figure | 1 | 1 | 1 | 1 | 27f04366ad18ceda | yes |
| guide-audit-facts | planted-04-missing_run_record | 1 | 1 | 1 | 1 | cd037f3c5789196e | yes |
| guide-audit-facts | planted-05-no_real_run_sentence | 1 | 1 | 1 | 1 | b9c51aa8439658c3 | yes |
| guide-audit-facts | planted-06-no_Budget_section | 1 | 1 | 3 | 3 | 56c92f6094a8c30d | yes |
| guide-audit-facts | planted-07-cannot_recover_text | 1 | 1 | 1 | 1 | 91039dfc998f911b | yes |
| guide-audit-facts | planted-08-missing_workspace_recovery_link | 1 | 1 | 1 | 1 | 4eac283f9ac47b45 | yes |
| guide-audit-facts | planted-09-missing_After_a_crash_heading | 1 | 1 | 1 | 1 | 5b1512b80eefce84 | yes |
| guide-audit-facts | planted-10-uncited_recovery_test | 1 | 1 | 1 | 1 | 7d5469f001c85c13 | yes |
| guide-audit-facts | planted-11-missing_recovery_test_source | 1 | 1 | 1 | 1 | 11e8d5553998b4d6 | yes |
| guide-audit-facts | planted-12-prompt_not_in_code | 1 | 1 | 1 | 1 | 2d686d9d81663ef6 | yes |
| audit-fields | current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| audit-fields | self-test | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| audit-fields | planted-01-documented_list_lacks_a_field | 1 | 1 | 1 | 1 | f82ff7b7271f6702 | yes |
| audit-fields | planted-02-documented_extra_field | 1 | 1 | 1 | 1 | edd3c343cd5355b8 | yes |
| audit-fields | planted-03-missing_row | 1 | 1 | 1 | 1 | 8f52b6b19263b706 | yes |
| audit-fields | planted-04-missing_source | 1 | 1 | 1 | 1 | 6f32f3dd96ffbff2 | yes |
| song-album-guide | current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| song-album-guide | self-test | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | yes |
| song-album-guide | planted-01-UNKNOWN-COMMAND | 1 | 1 | 1 | 1 | 09f3bdbb14ad7f3c | yes |
| song-album-guide | planted-02-UNKNOWN-OPTION | 1 | 1 | 1 | 1 | 34aba533dd2e6a8e | yes |
| song-album-guide | planted-03-UNKNOWN-TOOL | 1 | 1 | 1 | 1 | 371016372cf1c9f0 | yes |
| song-album-guide | planted-04-UNKNOWN-METRIC | 1 | 1 | 1 | 1 | 45f0d16300165576 | yes |
| song-album-guide | planted-05-UNKNOWN-PRESET | 1 | 1 | 1 | 1 | f70b9b80165b0918 | yes |
| song-album-guide | planted-06-STEP-NO-COMMAND | 1 | 1 | 1 | 1 | 7af14954cd10e638 | yes |
| song-album-guide | planted-07-POLICY-MISSING | 1 | 1 | 1 | 1 | c879a3b9102f9b4b | yes |
| song-album-guide | planted-08-QUALITY-CLAIM | 1 | 1 | 1 | 1 | daf53b430bf8bc86 | yes |
| song-album-guide | planted-09-PENDING-OUTSIDE | 1 | 1 | 1 | 1 | 5df397396b3b516f | yes |
| song-album-guide | planted-10-GENERATED-STALE | 1 | 1 | 1 | 1 | 2231cdc64b7b3cd0 | yes |
| song-album-guide | planted-11-GENERATED-MISSING | 1 | 1 | 1 | 1 | 367710d4e33ff523 | yes |

Total: 82 cases, 82 equal.

## Full output lines (old = new)

### guide-facts current-tree

```text
guide facts ai-composer: OK (53 facts, 18 codes, 11 links, 88 paths)
```

### guide-facts current-tree-privacy-security

```text
guide facts privacy-security: OK (38 facts, 10 codes, 9 links, 77 paths)
```

### guide-facts current-tree-developer-architecture

```text
guide facts developer-architecture: OK (35 facts, 5 codes, 17 links, 61 paths)
```

### guide-facts self-test

```text
guide facts selftest: all 45 defects detected
```

### guide-facts planted-ai-composer-01-section

```text
ERROR docs/guides/ai-composer.md:0 section: missing heading '## Local or cloud'
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-02-file

```text
ERROR docs/guides/ai-composer.md:278 file: 'src/does_not_exist_mg575.cpp' does not exist
ERROR docs/guides/ai-composer.md:278 path: 'src/does_not_exist_mg575.cpp' does not exist
guide facts ai-composer: 2 defects
```

### guide-facts planted-ai-composer-03-symbol

```text
ERROR docs/guides/ai-composer.md:278 symbol: 'noSuchSymbolMg575' not found in include/midigenesis/ai/consent_policy.h
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-04-test

```text
ERROR docs/guides/ai-composer.md:278 test: 'core.no_such_test_mg575' is not a registered test or file::function
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-05-code

```text
ERROR docs/guides/ai-composer.md:278 code: 'no.such_code_mg575' is not a string literal in src/ or include/
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-06-required-code

```text
ERROR docs/guides/ai-composer.md:0 required-code: 'budget.persistent_refused' must appear in the Code column
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-07-path

```text
ERROR docs/guides/ai-composer.md:332 path: 'src/no_such_dir_mg575/file.cpp' does not exist
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-08-link

```text
ERROR docs/guides/ai-composer.md:332 link: 'no-such-guide-mg575.md' does not resolve
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-09-adr

```text
ERROR docs/guides/ai-composer.md:332 adr: ADR 0999 has no file in docs/architecture/adr
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-10-claim

```text
ERROR docs/guides/ai-composer.md:332 claim: blanket claim 'fully private' not attributed to a provider
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-11-secret

```text
ERROR docs/guides/ai-composer.md:332 secret: e-mail address, user-profile path or key-shaped text
guide facts ai-composer: 1 defects
```

### guide-facts planted-ai-composer-12-wording

```text
ERROR docs/guides/ai-composer.md:332 wording: word excluded by the repository wording policy
guide facts ai-composer: 1 defects
```

### guide-facts planted-privacy-security-01-section

```text
ERROR docs/guides/privacy-security.md:0 section: missing heading '## Provider data flow'
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-02-file

```text
ERROR docs/guides/privacy-security.md:219 file: 'src/does_not_exist_mg575.cpp' does not exist
ERROR docs/guides/privacy-security.md:219 path: 'src/does_not_exist_mg575.cpp' does not exist
guide facts privacy-security: 2 defects
```

### guide-facts planted-privacy-security-03-symbol

```text
ERROR docs/guides/privacy-security.md:219 symbol: 'noSuchSymbolMg575' not found in include/midigenesis/qt/provider_factory.h
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-04-test

```text
ERROR docs/guides/privacy-security.md:219 test: 'core.no_such_test_mg575' is not a registered test or file::function
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-05-code

```text
ERROR docs/guides/privacy-security.md:219 code: 'no.such_code_mg575' is not a string literal in src/ or include/
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-06-required-code

```text
ERROR docs/guides/privacy-security.md:0 required-code: 'privacy.raw_media' must appear in the Code column
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-07-path

```text
ERROR docs/guides/privacy-security.md:258 path: 'src/no_such_dir_mg575/file.cpp' does not exist
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-08-link

```text
ERROR docs/guides/privacy-security.md:258 link: 'no-such-guide-mg575.md' does not resolve
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-09-adr

```text
ERROR docs/guides/privacy-security.md:258 adr: ADR 0999 has no file in docs/architecture/adr
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-10-claim

```text
ERROR docs/guides/privacy-security.md:258 claim: blanket claim 'fully private' not attributed to a provider
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-11-secret

```text
ERROR docs/guides/privacy-security.md:258 secret: e-mail address, user-profile path or key-shaped text
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-12-wording

```text
ERROR docs/guides/privacy-security.md:258 wording: word excluded by the repository wording policy
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-13-threat

```text
ERROR docs/guides/privacy-security.md:186 threat: T99 is not in docs/lab/engineering/security/threat-register.json
ERROR docs/guides/privacy-security.md:0 threat: register threat T26 has no row in the threat table
guide facts privacy-security: 2 defects
```

### guide-facts planted-privacy-security-14-threat

```text
ERROR docs/guides/privacy-security.md:187 threat: core.not_a_register_test_mg576 is not a register test of T27
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-15-threat

```text
ERROR docs/guides/privacy-security.md:0 threat: register threat T28 has no row in the threat table
guide facts privacy-security: 1 defects
```

### guide-facts planted-privacy-security-16-retention

```text
ERROR docs/guides/privacy-security.md:258 retention: retention promise 'permanently deleted' without a qualifier
guide facts privacy-security: 1 defects
```

### guide-facts planted-developer-architecture-01-section

```text
ERROR docs/guides/developer-architecture.md:0 section: missing heading '## Layers'
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-02-file

```text
ERROR docs/guides/developer-architecture.md:182 file: 'src/does_not_exist_mg575.cpp' does not exist
ERROR docs/guides/developer-architecture.md:182 path: 'src/does_not_exist_mg575.cpp' does not exist
guide facts developer-architecture: 2 defects
```

### guide-facts planted-developer-architecture-03-symbol

```text
ERROR docs/guides/developer-architecture.md:182 symbol: 'noSuchSymbolMg575' not found in include/midigenesis/workspace/service.h
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-04-test

```text
ERROR docs/guides/developer-architecture.md:182 test: 'core.no_such_test_mg575' is not a registered test or file::function
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-05-code

```text
ERROR docs/guides/developer-architecture.md:182 code: 'no.such_code_mg575' is not a string literal in src/ or include/
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-06-required-code

```text
ERROR docs/guides/developer-architecture.md:0 required-code: 'ws.service.stale' must appear in the Code column
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-07-path

```text
ERROR docs/guides/developer-architecture.md:218 path: 'src/no_such_dir_mg575/file.cpp' does not exist
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-08-link

```text
ERROR docs/guides/developer-architecture.md:218 link: 'no-such-guide-mg575.md' does not resolve
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-09-adr

```text
ERROR docs/guides/developer-architecture.md:218 adr: ADR 0999 has no file in docs/architecture/adr
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-10-claim

```text
ERROR docs/guides/developer-architecture.md:218 claim: blanket claim 'fully private' not attributed to a provider
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-11-secret

```text
ERROR docs/guides/developer-architecture.md:218 secret: e-mail address, user-profile path or key-shaped text
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-12-wording

```text
ERROR docs/guides/developer-architecture.md:218 wording: word excluded by the repository wording policy
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-13-dependency

```text
ERROR docs/guides/developer-architecture.md:0 dependency: rule 'core-no-network' of docs/architecture/dependency-rules.json has no row
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-14-dependency

```text
ERROR docs/guides/developer-architecture.md:123 dependency: 'no-such-rule-mg577' is not a rule in docs/architecture/dependency-rules.json
ERROR docs/guides/developer-architecture.md:0 dependency: rule 'core-no-qt' of docs/architecture/dependency-rules.json has no row
guide facts developer-architecture: 2 defects
```

### guide-facts planted-developer-architecture-15-dependency

```text
ERROR docs/guides/developer-architecture.md:123 dependency: 'core-no-qt' belongs to ADR 0001, not 'ADR 0005'
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-16-dependency

```text
ERROR docs/guides/developer-architecture.md:123 dependency: 'core-no-qt' is a include rule, not 'construct'
guide facts developer-architecture: 1 defects
```

### guide-facts planted-developer-architecture-17-adr-index

```text
ERROR docs/guides/developer-architecture.md:0 adr-index: docs/architecture/adr/0004-provider-transport-in-service-layer.md is not linked from the ADR index
guide facts developer-architecture: 1 defects
```

### guide-audit-facts current-tree

```text
guide audit facts: 17 checks, 0 defects
```

### guide-audit-facts self-test

```text
guide audit facts selftest: all 12 defects detected
```

### guide-audit-facts planted-01-uncited_run_record

```text
F8-02 docs/guides/song-and-album.md Budget section does not cite .autonomy/evidence/MG-642/real-song/summary.json
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-02-old_per-song_estimate

```text
F8-02 docs/guides/song-and-album.md per-song figure 0.25 USD is below the recorded 0.93228 USD
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-03-recorded_cost_above_the_guide_figure

```text
F8-02 docs/guides/song-and-album.md per-song figure 0.93228 USD is below the recorded 1000.0 USD
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-04-missing_run_record

```text
F8-02 .autonomy/evidence/MG-642/real-song/summary.json recorded real song run missing or unreadable
guide audit facts: 16 checks, 1 defects
```

### guide-audit-facts planted-05-no_real_run_sentence

```text
F8-02 docs/guides/song-and-album.md outdated statement: 'No real full-song run has been recorded'
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-06-no_Budget_section

```text
F8-02 docs/guides/song-and-album.md no '## Budget' section
F8-02 docs/guides/song-and-album.md Budget section does not cite .autonomy/evidence/MG-642/real-song/summary.json
F8-02 docs/guides/song-and-album.md Budget section has no '- one song' line
guide audit facts: 16 checks, 3 defects
```

### guide-audit-facts planted-07-cannot_recover_text

```text
F8-03 docs/guides/troubleshooting.md outdated statement: 'does not offer the *Recover* prompt'
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-08-missing_workspace_recovery_link

```text
F8-03 docs/guides/troubleshooting.md no link to workspace-format.md#after-a-crash
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-09-missing_After_a_crash_heading

```text
F8-03 docs/guides/workspace-format.md no 'After a crash' heading
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-10-uncited_recovery_test

```text
F8-03 docs/guides/troubleshooting.md does not cite test_studio_recovery
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-11-missing_recovery_test_source

```text
F8-03 tests/gui/test_studio_recovery.cpp cited test source missing
guide audit facts: 17 checks, 1 defects
```

### guide-audit-facts planted-12-prompt_not_in_code

```text
F8-03 docs/guides/troubleshooting.md quoted prompt 'Recover song' is not in src/gui/mainwindow.cpp
guide audit facts: 17 checks, 1 defects
```

### audit-fields current-tree

```text
audit_fields_doc_check: OK
```

### audit-fields self-test

```text
audit_fields_doc_check: self-test OK
```

### audit-fields planted-01-documented_list_lacks_a_field

```text
ERROR kAuditRecordFields: documented list lacks ['seq']
audit_fields_doc_check: 1 finding(s)
```

### audit-fields planted-02-documented_extra_field

```text
ERROR kAuditRecordFields: documented list has fields the code does not write ['planted_field_mg849']
audit_fields_doc_check: 1 finding(s)
```

### audit-fields planted-03-missing_row

```text
ERROR kWireResultFields: no row in the '## Recorded fields' tables of docs/guides/privacy-security.md
audit_fields_doc_check: 1 finding(s)
```

### audit-fields planted-04-missing_source

```text
ERROR missing source tests/tools/real_validation.h
audit_fields_doc_check: 1 finding(s)
```

### song-album-guide current-tree

```text
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 0 defects
```

### song-album-guide self-test

```text
song album guide selftest: all 11 defects detected
```

### song-album-guide planted-01-UNKNOWN-COMMAND

```text
UNKNOWN-COMMAND docs/guides/song-and-album.md:56 `midigenesis mgl lintify` is not in the live usage of midigenesis
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-02-UNKNOWN-OPTION

```text
UNKNOWN-OPTION docs/guides/song-and-album.md:183 --colour is not an option of `midigenesis_ws album show`
song album guide: 15 steps, 32 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-03-UNKNOWN-TOOL

```text
UNKNOWN-TOOL docs/guides/song-and-album.md:56 evaluate.vibes is not in the tools/list of midigenesis_mcp or midigenesis_ws_mcp
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-04-UNKNOWN-METRIC

```text
UNKNOWN-METRIC docs/guides/song-and-album.md:56 melody.sparkle_index is not in the live metric catalogue
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-05-UNKNOWN-PRESET

```text
UNKNOWN-PRESET docs/guides/song-and-album.md:56 preset no_such_genre is not in `midigenesis presets`
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-06-STEP-NO-COMMAND

```text
STEP-NO-COMMAND docs/guides/song-and-album.md:183 step 'Think about it' names no reachable command or MCP tool
song album guide: 16 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-07-POLICY-MISSING

```text
POLICY-MISSING docs/guides/song-and-album.md:1 required statement missing: 'never resent automatically'
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-08-QUALITY-CLAIM

```text
QUALITY-CLAIM docs/guides/song-and-album.md:56 musical-quality claim 'great-sounding'
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-09-PENDING-OUTSIDE

```text
PENDING-OUTSIDE docs/guides/song-and-album.md:56 MG-633 is pending; name it only under '## Not yet available'
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-10-GENERATED-STALE

```text
GENERATED-STALE docs/guides/song-and-album.md:273 reference block differs from the live catalogues; regenerate with --write
song album guide: 15 steps, 31 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

### song-album-guide planted-11-GENERATED-MISSING

```text
GENERATED-MISSING docs/guides/song-and-album.md:1 the guide needs one block between <!-- mg640:generated:start --> and <!-- mg640:generated:end -->
song album guide: 15 steps, 32 commands, 23 tools, 10 metrics, 1 presets checked; 1 defects
```

## Post-merge re-check (guide-facts after MG-848)

MG-848 changed the old `scripts/guide_facts_check.py` on main while this branch deleted it: the blanket phrase list is
now a private copy, used when the root holds `tools/repo_check/checks/provider_privacy.cpp` (the repository), with the
minimal five-phrase list otherwise. The merge keeps the deletion, and `guide-facts` follows the same rule (full list when
that file exists, else the same five phrases). Main's version of the script (`git show main:scripts/guide_facts_check.py`,
run with `python -I ... --root <root>`) and `mg_repo_check guide-facts` on the merged tree:

| Case | Old (main's script) | New |
|---|---|---|
| current-tree ai-composer | exit 0, `guide facts ai-composer: OK (53 facts, 18 codes, 11 links, 88 paths)` | same |
| current-tree privacy-security | exit 0, `guide facts privacy-security: OK (38 facts, 10 codes, 9 links, 77 paths)` | same |
| current-tree developer-architecture | exit 0, `guide facts developer-architecture: OK (35 facts, 5 codes, 17 links, 60 paths)` | same |
| self-test | `guide facts selftest: all 45 defects detected` | all 45 planted defects detected |
