# MG-847 (R6-271) parity record: old Python check vs new mg_repo_check subcommand

Both tools ran on the same inputs: the current tree and every planted case (written by the subcommands' `--plant`
options under the slot's gitignored out/mg847-parity/, so the Python script and the subcommand read the same files).
A verdict is the exit code plus the sorted defect lines (lines starting with the prefixes of the check: `ERROR`, the
summary or self-test lines). Digest = first 16 hex digits of sha256 over the sorted lines joined with LF.
Paths of planted roots are the slot's own (no user home path); any home path would be redacted to %USERPROFILE%.
Result: 25 of 25 cases identical.


## accessibility-review

| Case | Old exit | New exit | Old defects | New defects | Old digest | New digest | Same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| self-test | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| clean_copy | 0 | 0 | 0 | 0 | e3b0c44298fc1c14 | e3b0c44298fc1c14 | yes |
| compliance_claim | 1 | 1 | 1 | 1 | e7a37f76dda9b17f | e7a37f76dda9b17f | yes |
| e-mail_address | 1 | 1 | 1 | 1 | 193445b4a57d8ac9 | 193445b4a57d8ac9 | yes |
| empty_limitation_category | 1 | 1 | 1 | 1 | 426e63100293d91b | 426e63100293d91b | yes |
| forbidden_outcome_wording | 1 | 1 | 1 | 1 | 9dc6d5e634b94ac6 | 9dc6d5e634b94ac6 | yes |
| marker_missing | 1 | 1 | 1 | 1 | 9d5a1a24d2fd4cbe | 9d5a1a24d2fd4cbe | yes |
| narrator_verified_claim | 1 | 1 | 1 | 1 | fcf2840531af5b66 | fcf2840531af5b66 | yes |
| participant_without_consent | 1 | 1 | 1 | 1 | 4754ec36b13199b8 | 4754ec36b13199b8 | yes |
| performed_without_record | 1 | 1 | 1 | 1 | 1ce444f138c0dc03 | 1ce444f138c0dc03 | yes |
| profile_path | 1 | 1 | 1 | 1 | 55ce676f7dc63d44 | 55ce676f7dc63d44 | yes |
| record_missing_date | 1 | 1 | 1 | 1 | 01861bd82731f817 | 01861bd82731f817 | yes |
| record_missing_revision | 1 | 1 | 1 | 1 | f2f866711cc11f6a | f2f866711cc11f6a | yes |
| record_wrong_walkthrough | 1 | 1 | 1 | 1 | 1fc14be6b4b398e4 | 1fc14be6b4b398e4 | yes |
| script_field_missing | 1 | 1 | 1 | 1 | cecca40d09a75a7e | cecca40d09a75a7e | yes |
| script_missing | 1 | 1 | 1 | 1 | c435f855e559d2a4 | c435f855e559d2a4 | yes |
| status_not_allowed | 1 | 1 | 1 | 1 | 89215b7fa0e55f51 | 89215b7fa0e55f51 | yes |
| too_few_announcements | 1 | 1 | 2 | 2 | d7afc4930e12cd0a | d7afc4930e12cd0a | yes |
| extra-bad_record_status | 1 | 1 | 1 | 1 | 0705175c553f0bc5 | 0705175c553f0bc5 | yes |
| extra-bad_shell | 1 | 1 | 2 | 2 | 399c52674865c34d | 399c52674865c34d | yes |
| extra-exempt_claim | 0 | 0 | 1 | 1 | b5956b9f88f2f4e5 | b5956b9f88f2f4e5 | yes |
| extra-missing_doc | 2 | 2 | 1 | 1 | e9936fa118476be2 | e9936fa118476be2 | yes |
| extra-performed_valid | 0 | 0 | 1 | 1 | 5b3f9c694d89b99c | 5b3f9c694d89b99c | yes |
| extra-record_bad_name | 1 | 1 | 2 | 2 | 31c8210fcc639e6e | 31c8210fcc639e6e | yes |

Defect lines per case (identical for old and new unless marked):

- current-tree:
- self-test:
- clean_copy:
- compliance_claim:
  - `ERROR accessibility-review.md: unsupported claim (\bwcag(?:\s*2(?:\.\d)?)?[\s-]+(?:compliant|conformant|certified|compliance)\b): The studio is WCAG 2.2 compliant.`
- e-mail_address:
  - `ERROR accessibility-review.md: e-mail address`
- empty_limitation_category:
  - `ERROR accessibility-review.md: no remaining limitation of category design`
- forbidden_outcome_wording:
  - `ERROR accessibility-review.md: unsupported claim (users preferred): Users preferred the new page.`
- marker_missing:
  - `ERROR accessibility-review.md: evidence-status marker missing`
- narrator_verified_claim:
  - `ERROR accessibility-review.md: unsupported claim (\bnarrator[\s-]+(?:verified|confirmed|approved|tested)\b): Narrator verified every control.`
- participant_without_consent:
  - `ERROR NR1-2026-12-02.md: P<n> performer needs Consent record C<n>`
- performed_without_record:
  - `ERROR accessibility-review.md: NR1 is performed but NR1-2026-12-02.md does not exist`
- profile_path:
  - `ERROR accessibility-review.md: user-profile path`
- record_missing_date:
  - `ERROR NR1-2026-12-02.md: performed record needs Date YYYY-MM-DD equal to the file name`
- record_missing_revision:
  - `ERROR NR1-2026-12-02.md: performed record needs a hexadecimal Source revision`
- record_wrong_walkthrough:
  - `ERROR NR1-2026-12-02.md: Walkthrough 'NR2' differs from the file name`
- script_field_missing:
  - `ERROR accessibility-review.md: NR1 field **Expected:** missing`
- script_missing:
  - `ERROR accessibility-review.md: script HC3 missing`
- status_not_allowed:
  - `ERROR accessibility-review.md: NR1 status 'pass' not allowed`
- too_few_announcements:
  - `ERROR accessibility-review.md: 11 expected-announcement rows, minimum 20`
  - `ERROR accessibility-review.md: no expected announcement for NR1`
- extra-bad_record_status:
  - `ERROR HC2-2026-12-03.md: Status must be pending, performed or not performed (reason)`
- extra-bad_shell:
  - `ERROR accessibility-review.md: announcement row 'globalTransport': shell 'classic' not in ['both', 'studio2']`
  - `ERROR accessibility-review.md: announcement row 'workspaceTabs': shell 'classic' not in ['both', 'studio2']`
- extra-exempt_claim:
  - `accessibility review: OK (8 scripts, 21 expected announcements, 7 limitations, 0 records)`
- extra-missing_doc:
  - `ERROR cannot read docs\lab\engineering\rounds\round3\evaluation\accessibility-review.md: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg847-parity\\a11y-extra\\missing_doc\\docs\\lab\\engineering\\rounds\\round3\\evaluation\\accessibility-review.md'`
- extra-performed_valid:
  - `accessibility review: OK (8 scripts, 21 expected announcements, 7 limitations, 1 records)`
- extra-record_bad_name:
  - `ERROR NRx-notes.md: record name must be <NR|HC><n>-YYYY-MM-DD.md`
  - `ERROR NRx-notes.md: unsupported claim (users loved): Our users loved it.`

