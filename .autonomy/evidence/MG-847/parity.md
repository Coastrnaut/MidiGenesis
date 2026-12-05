# MG-847 (R6-271) parity record: old Python check vs new mg_repo_check subcommand

Both tools ran on the same inputs: the current tree and every planted case (written by the subcommands' `--plant`
options under the slot's gitignored out/mg847-parity/, so the Python script and the subcommand read the same files).
A verdict is the exit code plus the sorted defect lines (lines starting with the prefixes of the check: `ERROR`, the
summary or self-test lines). Digest = first 16 hex digits of sha256 over the sorted lines joined with LF.
Paths of planted roots are the slot's own (no user home path); any home path would be redacted to %USERPROFILE%.
Result: 77 of 77 cases identical.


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

## screenshot-inventory

| Case | Old exit | New exit | Old defects | New defects | Old digest | New digest | Same |
|---|---|---|---|---|---|---|---|
| current-tree | 0 | 0 | 3 | 3 | 43ff7c907405b674 | 43ff7c907405b674 | yes |
| current-tree-mg302 | 0 | 0 | 2 | 2 | 08e8d71ced1706d1 | 08e8d71ced1706d1 | yes |
| self-test | 0 | 0 | 13 | 13 | 98de54109c9f6e6f | 98de54109c9f6e6f | yes |
| planted-valid_manifest | 0 | 0 | 2 | 2 | 765b0082527fa1ff | 765b0082527fa1ff | yes |
| planted-hash_mismatch | 1 | 1 | 3 | 3 | 97f9d1eaf517c011 | 97f9d1eaf517c011 | yes |
| planted-missing_reason | 1 | 1 | 3 | 3 | 63c0bf872577141b | 63c0bf872577141b | yes |
| planted-absolute_path | 1 | 1 | 3 | 3 | b95395feb776162b | b95395feb776162b | yes |
| planted-owner_review_not_pending | 1 | 1 | 3 | 3 | 5360815a4186bb2c | 5360815a4186bb2c | yes |
| planted-missing_Round_4_surface | 1 | 1 | 4 | 4 | 50f8b42cacd6fcb3 | 50f8b42cacd6fcb3 | yes |
| planted-missing_theme | 1 | 1 | 3 | 3 | 5d79fd126c590951 | 5d79fd126c590951 | yes |
| planted-uncommitted_PNG_present | 1 | 1 | 3 | 3 | e4a1d9ad63cf81c5 | e4a1d9ad63cf81c5 | yes |
| planted-budget_exceeded | 0 | 0 | 2 | 2 | 765b0082527fa1ff | 765b0082527fa1ff | yes |
| planted-dry-run_entry_in_a_manifest | 1 | 1 | 3 | 3 | 361b68a5c86c05b5 | 361b68a5c86c05b5 | yes |
| planted-wrong_feature_flag | 1 | 1 | 5 | 5 | e59f609eba55b7ce | e59f609eba55b7ce | yes |
| planted-missing_manifest | 1 | 1 | 2 | 2 | eb99a3be2f581ddd | eb99a3be2f581ddd | yes |
| plan-check-plan | 1 | 1 | 87 | 87 | be28d85eb0ac9a00 | be28d85eb0ac9a00 | yes |
| plan-check-plan-missing | 1 | 1 | 88 | 88 | 171f11192f2d527b | 171f11192f2d527b | yes |
| plan-check-plan-image | 1 | 1 | 88 | 88 | 0377bedd054a9f1f | 0377bedd054a9f1f | yes |
| plan-check-no-plan | 1 | 1 | 1 | 1 | 752ca52ed2945594 | 752ca52ed2945594 | yes |
| build-refuses-raw-dry | 1 | 1 | 1 | 1 | 64db15f472cee8af | 64db15f472cee8af | yes |
| build-refuses-raw-bad | 1 | 1 | 1 | 1 | 5d6955c995ef7e4e | 5d6955c995ef7e4e | yes |
| plan-check-real-dry-run | 0 | 0 | 1 | 1 | f9b0e739e794096a | f9b0e739e794096a | yes |
| plan-run-ctest-ux.screenshot_inventory_plan | 0 | 0 | 1 | 1 | f9b0e739e794096a | f9b0e739e794096a | yes |

Manifest build on the same synthetic raw capture (manifest.json bytes compared with LF newlines, file lists and PNG hashes):

| Build | Old line | New line | Old manifest sha256 | New manifest sha256 | Same |
|---|---|---|---|---|---|
| MG-609 | built MG-609 manifest: shots=60 committed=60 inventory=0/73 round4=5/138 | built MG-609 manifest: shots=60 committed=60 inventory=0/73 round4=5/138 | a6eb1cb0f9a1d464fa812cf62108b337bfdf458dfb653382466b87502bd0d05b | a6eb1cb0f9a1d464fa812cf62108b337bfdf458dfb653382466b87502bd0d05b | yes |
| MG-302 | built MG-302 manifest: shots=60 committed=60 inventory=0/73 | built MG-302 manifest: shots=60 committed=60 inventory=0/73 | 3a5fc944e3a049c4ebd96057ec26aca5d5583065ab519b9fb1c10eebd1169ce0 | 3a5fc944e3a049c4ebd96057ec26aca5d5583065ab519b9fb1c10eebd1169ce0 | yes |
| MG-609-b2000 | built MG-609 manifest: shots=60 committed=13 inventory=0/73 round4=5/138 | built MG-609 manifest: shots=60 committed=13 inventory=0/73 round4=5/138 | 7c24971a0d73ef5692e8e14221e37c508bc500bf84ae22d3ca8da1ce7d9a4be3 | 7c24971a0d73ef5692e8e14221e37c508bc500bf84ae22d3ca8da1ce7d9a4be3 | yes |
| MG-302-b1500 | built MG-302 manifest: shots=60 committed=9 inventory=0/73 | built MG-302 manifest: shots=60 committed=9 inventory=0/73 | 22e20cbae5e2614f39088dd106ab02fa5fe3bd38cd4ebe64351baf2fdb78baee | 22e20cbae5e2614f39088dd106ab02fa5fe3bd38cd4ebe64351baf2fdb78baee | yes |

Defect lines per case (identical for old and new unless marked):

- current-tree:
  - `MG-302 manifest OK shots=139 committed=133 inventory=45/73 captured, rest with reasons`
  - `MG-609 manifest OK shots=289 committed=135 inventory=45/73 captured round4=107/138 captured, surfaces=18/18, rest with reasons`
  - `screenshot_inventory: OK (MG-302 ok, MG-609 ok)`
- current-tree-mg302:
  - `MG-302 manifest OK shots=139 committed=133 inventory=45/73 captured, rest with reasons`
  - `screenshot_inventory: OK (MG-302 ok)`
- self-test:
  - `built MG-609 manifest: shots=60 committed=60 inventory=0/73 round4=5/138`
  - `defect absolute path: detected ['manifest contains an absolute or user-profile path']`
  - `defect budget exceeded: detected ['committed PNGs exceed the 10 byte budget']`
  - `defect dry-run entry in a manifest: detected ['shot classic-window-window-dark-1.png is a dry-run plan entry, not a capture']`
  - `defect hash mismatch: detected ['hash or size mismatch: classic-window-window-dark-1.png']`
  - `defect missing Round 4 surface: detected ['Round 4 surface local_offer has no shot']`
  - `defect missing reason: detected ['page:start not captured and no reason recorded']`
  - `defect missing theme: detected ["Round 4 surface command_palette lacks themes ['dark']"]`
  - `defect owner review not pending: detected ['human visual review must stay owner-pending (MG-609)']`
  - `defect plan missing surface: detected ['Round 4 surface guided_tour not planned']`
  - `defect plan wrote an image: detected ['the dry-run wrote an image']`
  - `defect uncommitted PNG present: detected ['PNG files not listed as committed in the manifest']`
  - `screenshot_inventory selftest: all 11 defects detected`
- planted-valid_manifest:
  - `MG-609 manifest OK shots=60 committed=60 inventory=0/73 captured round4=5/138 captured, surfaces=18/18, rest with reasons`
  - `screenshot_inventory: OK (MG-609 ok)`
- planted-hash_mismatch:
  - `ERROR MG-609: hash or size mismatch: classic-window-window-dark-1.png`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-missing_reason:
  - `ERROR MG-609: page:start not captured and no reason recorded`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-absolute_path:
  - `ERROR MG-609: manifest contains an absolute or user-profile path`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-owner_review_not_pending:
  - `ERROR MG-609: human visual review must stay owner-pending (MG-609)`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-missing_Round_4_surface:
  - `ERROR MG-609: Round 4 surface local_offer has no shot`
  - `ERROR MG-609: round4_surfaces entry for local_offer does not match the shots`
  - `MG-609 manifest FAIL (2 problems)`
  - `screenshot_inventory: FAIL`
- planted-missing_theme:
  - `ERROR MG-609: Round 4 surface command_palette lacks themes ['dark']`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-uncommitted_PNG_present:
  - `ERROR MG-609: PNG files not listed as committed in the manifest`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-budget_exceeded:
  - `MG-609 manifest OK shots=60 committed=60 inventory=0/73 captured round4=5/138 captured, surfaces=18/18, rest with reasons`
  - `screenshot_inventory: OK (MG-609 ok)`
- planted-dry-run_entry_in_a_manifest:
  - `ERROR MG-609: shot classic-window-window-dark-1.png is a dry-run plan entry, not a capture`
  - `MG-609 manifest FAIL (1 problems)`
  - `screenshot_inventory: FAIL`
- planted-wrong_feature_flag:
  - `ERROR MG-302: README lacks 'mg-431'`
  - `ERROR MG-302: human visual review must stay owner-pending (MG-431)`
  - `ERROR MG-302: manifest feature is MG-609, expected MG-302`
  - `MG-302 manifest FAIL (3 problems)`
  - `screenshot_inventory: FAIL`
- planted-missing_manifest:
  - `ERROR no MG-609 manifest`
  - `screenshot_inventory: FAIL`
- plan-check-plan:
  - `ERROR Panels groups not planned: ['ai_roles', 'ai_setup', 'arrange_sound', 'create_ai', 'edit', 'review_compare', 'song_files', 'status']`
  - `ERROR Settings section advanced not planned`
  - `ERROR Settings section ai not planned`
  - `ERROR Settings section appearance not planned`
  - `ERROR Settings section audio_midi not planned`
  - `ERROR Settings section keyboard not planned`
  - `ERROR catalogue item not planned and without a reason: dock:dockAiActivity`
  - `ERROR catalogue item not planned and without a reason: dock:dockChords`
  - `ERROR catalogue item not planned and without a reason: dock:dockCompare`
  - `ERROR catalogue item not planned and without a reason: dock:dockComposer`
  - `ERROR catalogue item not planned and without a reason: dock:dockEnergyCurve`
  - `ERROR catalogue item not planned and without a reason: dock:dockEvaluation`
  - `ERROR catalogue item not planned and without a reason: dock:dockGenerators`
  - `ERROR catalogue item not planned and without a reason: dock:dockHarmonyLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockInspector`
  - `ERROR catalogue item not planned and without a reason: dock:dockJobs`
  - `ERROR catalogue item not planned and without a reason: dock:dockLibrary`
  - `ERROR catalogue item not planned and without a reason: dock:dockMgl`
  - `ERROR catalogue item not planned and without a reason: dock:dockMotifLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockNotifications`
  - `ERROR catalogue item not planned and without a reason: dock:dockProviders`
  - `ERROR catalogue item not planned and without a reason: dock:dockQuality`
  - `ERROR catalogue item not planned and without a reason: dock:dockRoles`
  - `ERROR catalogue item not planned and without a reason: dock:dockSectionEdit`
  - `ERROR catalogue item not planned and without a reason: dock:dockTrackManager`
  - `ERROR catalogue item not planned and without a reason: dock:dockTracks`
  - `ERROR catalogue item not planned and without a reason: dock:dockVariations`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentBrowserDock`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentPreviewDock`
  - `ERROR catalogue item not planned and without a reason: dock:trackMixerDock`
  - `ERROR catalogue item not planned and without a reason: page:start`
  - `ERROR catalogue item not planned and without a reason: panel:AgentOverlayPanel`
  - `ERROR catalogue item not planned and without a reason: panel:ArrangementTemplatePanel`
  - `ERROR catalogue item not planned and without a reason: panel:RegionLockPanel`
  - `ERROR catalogue item not planned and without a reason: panel:TimelineComparePanel`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ab`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/browser`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/diff`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/metrics`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/notes`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/preferences`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ranking`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/revision`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/side_by_side`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/ai_song`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/approvals`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/brief`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/correction`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/cost_tokens`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/history`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/next_step`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/offline_fallback`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_card`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_editor`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/proposal`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/regions`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_controls`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_policy`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/session`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/templates`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/variants`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/workbench`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/providerStudio`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/setup`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/cards`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/catalog`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/conflicts`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/coverage`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/filters`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/findings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/handoffs`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/progress`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/queue`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/results`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/settings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/stages`
  - `ERROR guided tour step 1 not planned`
  - `ERROR guided tour step 2 not planned`
  - `ERROR guided tour step 3 not planned`
  - `ERROR guided tour step 4 not planned`
  - `ERROR guided tour step 5 not planned`
  - `ERROR guided tour step 6 not planned`
  - `ERROR guided tour step 7 not planned`
  - `ERROR no Review section planned`
  - `ERROR no page planned at level professional`
  - `ERROR no page planned at level simple`
  - `screenshot plan: FAIL (86 problems)`
- plan-check-plan-missing:
  - `ERROR Panels groups not planned: ['ai_roles', 'ai_setup', 'arrange_sound', 'create_ai', 'edit', 'review_compare', 'song_files', 'status']`
  - `ERROR Round 4 surface guided_tour not planned`
  - `ERROR Settings section advanced not planned`
  - `ERROR Settings section ai not planned`
  - `ERROR Settings section appearance not planned`
  - `ERROR Settings section audio_midi not planned`
  - `ERROR Settings section keyboard not planned`
  - `ERROR catalogue item not planned and without a reason: dock:dockAiActivity`
  - `ERROR catalogue item not planned and without a reason: dock:dockChords`
  - `ERROR catalogue item not planned and without a reason: dock:dockCompare`
  - `ERROR catalogue item not planned and without a reason: dock:dockComposer`
  - `ERROR catalogue item not planned and without a reason: dock:dockEnergyCurve`
  - `ERROR catalogue item not planned and without a reason: dock:dockEvaluation`
  - `ERROR catalogue item not planned and without a reason: dock:dockGenerators`
  - `ERROR catalogue item not planned and without a reason: dock:dockHarmonyLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockInspector`
  - `ERROR catalogue item not planned and without a reason: dock:dockJobs`
  - `ERROR catalogue item not planned and without a reason: dock:dockLibrary`
  - `ERROR catalogue item not planned and without a reason: dock:dockMgl`
  - `ERROR catalogue item not planned and without a reason: dock:dockMotifLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockNotifications`
  - `ERROR catalogue item not planned and without a reason: dock:dockProviders`
  - `ERROR catalogue item not planned and without a reason: dock:dockQuality`
  - `ERROR catalogue item not planned and without a reason: dock:dockRoles`
  - `ERROR catalogue item not planned and without a reason: dock:dockSectionEdit`
  - `ERROR catalogue item not planned and without a reason: dock:dockTrackManager`
  - `ERROR catalogue item not planned and without a reason: dock:dockTracks`
  - `ERROR catalogue item not planned and without a reason: dock:dockVariations`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentBrowserDock`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentPreviewDock`
  - `ERROR catalogue item not planned and without a reason: dock:trackMixerDock`
  - `ERROR catalogue item not planned and without a reason: page:start`
  - `ERROR catalogue item not planned and without a reason: panel:AgentOverlayPanel`
  - `ERROR catalogue item not planned and without a reason: panel:ArrangementTemplatePanel`
  - `ERROR catalogue item not planned and without a reason: panel:RegionLockPanel`
  - `ERROR catalogue item not planned and without a reason: panel:TimelineComparePanel`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ab`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/browser`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/diff`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/metrics`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/notes`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/preferences`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ranking`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/revision`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/side_by_side`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/ai_song`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/approvals`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/brief`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/correction`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/cost_tokens`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/history`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/next_step`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/offline_fallback`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_card`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_editor`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/proposal`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/regions`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_controls`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_policy`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/session`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/templates`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/variants`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/workbench`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/providerStudio`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/setup`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/cards`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/catalog`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/conflicts`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/coverage`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/filters`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/findings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/handoffs`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/progress`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/queue`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/results`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/settings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/stages`
  - `ERROR guided tour step 1 not planned`
  - `ERROR guided tour step 2 not planned`
  - `ERROR guided tour step 3 not planned`
  - `ERROR guided tour step 4 not planned`
  - `ERROR guided tour step 5 not planned`
  - `ERROR guided tour step 6 not planned`
  - `ERROR guided tour step 7 not planned`
  - `ERROR no Review section planned`
  - `ERROR no page planned at level professional`
  - `ERROR no page planned at level simple`
  - `screenshot plan: FAIL (87 problems)`
- plan-check-plan-image:
  - `ERROR Panels groups not planned: ['ai_roles', 'ai_setup', 'arrange_sound', 'create_ai', 'edit', 'review_compare', 'song_files', 'status']`
  - `ERROR Settings section advanced not planned`
  - `ERROR Settings section ai not planned`
  - `ERROR Settings section appearance not planned`
  - `ERROR Settings section audio_midi not planned`
  - `ERROR Settings section keyboard not planned`
  - `ERROR catalogue item not planned and without a reason: dock:dockAiActivity`
  - `ERROR catalogue item not planned and without a reason: dock:dockChords`
  - `ERROR catalogue item not planned and without a reason: dock:dockCompare`
  - `ERROR catalogue item not planned and without a reason: dock:dockComposer`
  - `ERROR catalogue item not planned and without a reason: dock:dockEnergyCurve`
  - `ERROR catalogue item not planned and without a reason: dock:dockEvaluation`
  - `ERROR catalogue item not planned and without a reason: dock:dockGenerators`
  - `ERROR catalogue item not planned and without a reason: dock:dockHarmonyLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockInspector`
  - `ERROR catalogue item not planned and without a reason: dock:dockJobs`
  - `ERROR catalogue item not planned and without a reason: dock:dockLibrary`
  - `ERROR catalogue item not planned and without a reason: dock:dockMgl`
  - `ERROR catalogue item not planned and without a reason: dock:dockMotifLane`
  - `ERROR catalogue item not planned and without a reason: dock:dockNotifications`
  - `ERROR catalogue item not planned and without a reason: dock:dockProviders`
  - `ERROR catalogue item not planned and without a reason: dock:dockQuality`
  - `ERROR catalogue item not planned and without a reason: dock:dockRoles`
  - `ERROR catalogue item not planned and without a reason: dock:dockSectionEdit`
  - `ERROR catalogue item not planned and without a reason: dock:dockTrackManager`
  - `ERROR catalogue item not planned and without a reason: dock:dockTracks`
  - `ERROR catalogue item not planned and without a reason: dock:dockVariations`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentBrowserDock`
  - `ERROR catalogue item not planned and without a reason: dock:instrumentPreviewDock`
  - `ERROR catalogue item not planned and without a reason: dock:trackMixerDock`
  - `ERROR catalogue item not planned and without a reason: page:start`
  - `ERROR catalogue item not planned and without a reason: panel:AgentOverlayPanel`
  - `ERROR catalogue item not planned and without a reason: panel:ArrangementTemplatePanel`
  - `ERROR catalogue item not planned and without a reason: panel:RegionLockPanel`
  - `ERROR catalogue item not planned and without a reason: panel:TimelineComparePanel`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ab`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/browser`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/diff`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/metrics`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/notes`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/preferences`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/ranking`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/revision`
  - `ERROR catalogue item not planned and without a reason: tab:dockCompare/side_by_side`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/ai_song`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/approvals`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/brief`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/correction`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/cost_tokens`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/history`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/next_step`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/offline_fallback`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_card`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/plan_editor`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/proposal`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/regions`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_controls`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/run_policy`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/session`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/templates`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/variants`
  - `ERROR catalogue item not planned and without a reason: tab:dockComposer/workbench`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/providerStudio`
  - `ERROR catalogue item not planned and without a reason: tab:dockProviders/setup`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/cards`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/catalog`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/conflicts`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/coverage`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/filters`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/findings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/handoffs`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/progress`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/queue`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/results`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/settings`
  - `ERROR catalogue item not planned and without a reason: tab:dockRoles/stages`
  - `ERROR guided tour step 1 not planned`
  - `ERROR guided tour step 2 not planned`
  - `ERROR guided tour step 3 not planned`
  - `ERROR guided tour step 4 not planned`
  - `ERROR guided tour step 5 not planned`
  - `ERROR guided tour step 6 not planned`
  - `ERROR guided tour step 7 not planned`
  - `ERROR no Review section planned`
  - `ERROR no page planned at level professional`
  - `ERROR no page planned at level simple`
  - `ERROR the dry-run wrote an image`
  - `screenshot plan: FAIL (87 problems)`
- plan-check-no-plan:
  - `screenshot plan: FAIL no plan file plan.json`
- build-refuses-raw-dry:
  - `a dry-run plan is not a capture; refusing to build a manifest from it`
- build-refuses-raw-bad:
  - `hash/size mismatch for round4-r4-dialog-ai_activity-light-49.png`
- plan-check-real-dry-run:
  - `screenshot plan: OK surfaces=18/18 planned=152 catalogue=78/138`
- plan-run-ctest-ux.screenshot_inventory_plan:
  - `screenshot plan: OK surfaces=18/18 planned=152 catalogue=78/138`

Note on `plan-run-ctest-ux.screenshot_inventory_plan`: old = the output line of `ux.screenshot_inventory_plan` run
through ctest with the Python registration before switch 3; new = the same test run through ctest with
tests/repo_check/r6-271/screenshot_driver.cmake (MODE=plan-run, offscreen, timeout) after switch 3 (tool exit=0).
