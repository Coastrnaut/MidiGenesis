# MG-847 (R6-271) parity record: old Python check vs new mg_repo_check subcommand

Both tools ran on the same inputs: the current tree and every planted case (written by the subcommands' `--plant`
options under the slot's gitignored out/mg847-parity/, so the Python script and the subcommand read the same files).
A verdict is the exit code plus the sorted defect lines (lines starting with the prefixes of the check: `ERROR`, the
summary or self-test lines). Digest = first 16 hex digits of sha256 over the sorted lines joined with LF.
Paths of planted roots are the slot's own (no user home path); any home path would be redacted to %USERPROFILE%.
Result: 50 of 50 cases identical.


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

## owner-walkthrough

| Case | Old exit | New exit | Old defects | New defects | Old digest | New digest | Same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 1 | 1 | 3d71cf380b798dcb | 3d71cf380b798dcb | yes |
| self-test | 0 | 0 | 1 | 1 | 91266d4834cb32a2 | 91266d4834cb32a2 | yes |
| bad_item_id | 1 | 1 | 2 | 2 | a85829984648d4c4 | a85829984648d4c4 | yes |
| claim | 1 | 1 | 1 | 1 | 3c1f2890ded0291a | 3c1f2890ded0291a | yes |
| clean_copy | 0 | 0 | 1 | 1 | 3d71cf380b798dcb | 3d71cf380b798dcb | yes |
| email | 1 | 1 | 1 | 1 | 7c85b0448dc5c6da | 7c85b0448dc5c6da | yes |
| feedback_bad_date | 1 | 1 | 1 | 1 | ba5b416c6e718288 | ba5b416c6e718288 | yes |
| feedback_without_source | 1 | 1 | 1 | 1 | f885594ce4ff7cba | f885594ce4ff7cba | yes |
| guide_link | 1 | 1 | 1 | 1 | 4263b48b740c50e8 | 4263b48b740c50e8 | yes |
| marker | 1 | 1 | 1 | 1 | 1f24981e13e2220d | 1f24981e13e2220d | yes |
| missing_item | 1 | 1 | 1 | 1 | 60bc53a5a6d3a38e | 60bc53a5a6d3a38e | yes |
| missing_reference | 1 | 1 | 1 | 1 | cfdbf1c4775d2f72 | cfdbf1c4775d2f72 | yes |
| missing_section | 1 | 1 | 1 | 1 | f43e1164e8c7f488 | f43e1164e8c7f488 | yes |
| no_feedback_statement | 1 | 1 | 1 | 1 | 8b170b66763ced9f | 8b170b66763ced9f | yes |
| performed_without_record | 1 | 1 | 1 | 1 | 48882e9ec04288bc | 48882e9ec04288bc | yes |
| profile_path | 1 | 1 | 1 | 1 | b43716f381e11fa0 | b43716f381e11fa0 | yes |
| status_not_pending | 1 | 1 | 1 | 1 | 417a23d60481b475 | 417a23d60481b475 | yes |
| time_estimate | 1 | 1 | 1 | 1 | c294e8e4996c3e28 | c294e8e4996c3e28 | yes |
| extra-duplicate_id | 1 | 1 | 2 | 2 | bcdbdf2ac051e02f | bcdbdf2ac051e02f | yes |
| extra-feedback_record_missing | 1 | 1 | 3 | 3 | c5fa78e5ebdef68d | c5fa78e5ebdef68d | yes |
| extra-feedback_valid | 0 | 0 | 1 | 1 | 31ddbf2a54230c3d | 31ddbf2a54230c3d | yes |
| extra-missing_doc | 2 | 2 | 1 | 1 | cdb19084d168b4d7 | cdb19084d168b4d7 | yes |
| extra-negated_claims | 0 | 0 | 1 | 1 | 3d71cf380b798dcb | 3d71cf380b798dcb | yes |
| extra-short_row | 1 | 1 | 2 | 2 | 91153f3641178c26 | 91153f3641178c26 | yes |
| extra-two_claims_one_sentence | 1 | 1 | 3 | 3 | 61467acce4d5359d | 61467acce4d5359d | yes |

Defect lines per case (identical for old and new unless marked):

- current-tree:
  - `owner_walkthrough_check: OK (18 items, 0 feedback entries)`
- self-test:
  - `owner_walkthrough_check self-test: OK (15 planted defects detected)`
- bad_item_id:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part A - Personal audition: invalid or duplicate item ID 'XX2' (expected AU<n>)`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part A - Personal audition: item AU2 missing`
- claim:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: unsupported claim 'Users found the checklist easy.'`
- clean_copy:
  - `owner_walkthrough_check: OK (18 items, 0 feedback entries)`
- email:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: e-mail address`
- feedback_bad_date:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback: date 'yesterday' is not YYYY-MM-DD`
- feedback_without_source:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback: source 'chat' must be records/<file> or 'owner message YYYY-MM-DD'`
- guide_link:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part D must link to docs/lab/owner/owner-validation.md`
- marker:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: evidence status marker sentence missing`
- missing_item:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part D - Hardware and installation: item HW3 missing`
- missing_reference:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: item US1: reference missing or not found (C:/GIT/MidiGenesis/.claude/worktrees/slot-3/out/mg847-parity/owner/missing_reference/docs/lab/engineering/rounds/round3/evaluation/no-such-file.md)`
- missing_section:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: missing section '## Record form'`
- no_feedback_statement:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback: state that no feedback has been given, or list dated entries`
- performed_without_record:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: item AU1: record AU1-2027-01-01.md does not exist`
- profile_path:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: user-profile path`
- status_not_pending:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: item AC2: status must be pending, not performed (reason) or performed (see records/<file>)`
- time_estimate:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part A - Personal audition: time estimate line missing`
- extra-duplicate_id:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part C - Accessibility: invalid or duplicate item ID 'AC1' (expected AC<n>)`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part C - Accessibility: item AC3 missing`
- extra-feedback_record_missing:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback row needs Date, Source, Owner's words: 2027-01-03 | x`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback: record nope.md does not exist`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: owner feedback: the owner's words are empty`
- extra-feedback_valid:
  - `owner_walkthrough_check: OK (18 items, 2 feedback entries)`
- extra-missing_doc:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: unreadable ([Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-3\\out\\mg847-parity\\owner-extra\\missing_doc\\docs\\lab\\engineering\\rounds\\round3\\evaluation\\owner-walkthrough.md')`
- extra-negated_claims:
  - `owner_walkthrough_check: OK (18 items, 0 feedback entries)`
- extra-short_row:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part B - Usability walkthrough: item US2 missing`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: Part B - Usability walkthrough: row needs 5 cells (ID, Do, Write down, Reference, Status): US2 | only | three`
- extra-two_claims_one_sentence:
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: unsupported claim 'Our users said it sounds professional and users rated it.'`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: unsupported claim 'Our users said it sounds professional and users rated it.'`
  - `ERROR docs/lab/engineering/rounds/round3/evaluation/owner-walkthrough.md: unsupported claim 'Our users said it sounds professional and users rated it.'`

