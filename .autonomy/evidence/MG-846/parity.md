# MG-846 (R6-270) parity record

Run on branch feat/mg-846-checks-ux-glossary at 72b866eaceedc37f53ceaa108e6bce2fcf00ce12 (before the switch commit), with `parity_run.py` beside this
file. Old: the Python check (`python -I scripts/<file>`); new: `mg_repo_check <subcommand> --root DIR`. Planted trees
were created under the slot's gitignored `out/mg846/parity/` by the old harnesses' own mutation code (no user profile
folder). Defect lines (lines starting `ERROR`, `FAIL` or `task_success_check: FAIL`) are compared sorted;
unreadable-input lines keep only their prefix up to the first `: ` (Python exception texts are not reproduced).

Result: 98 of 98 cases with equal verdicts. Render byte parity on a mutated catalogue: equal (sha256/16 ('c45c35da74a1c9dc', 'c45c35da74a1c9dc')).

## ux-glossary (replaces scripts/ux_glossary_check.py, tests/scripts/test_ux_glossary_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| avoided_word_in_definition | 1 | 1 | 1 | 1 | yes |
| avoided_word_in_discovery_path | 1 | 1 | 1 | 1 | yes |
| avoided_word_in_label_table | 1 | 1 | 1 | 1 | yes |
| avoided_word_in_quoted_label | 1 | 1 | 1 | 1 | yes |
| baseline_passes | 0 | 0 | 0 | 0 | yes |
| definition_too_long | 1 | 1 | 1 | 1 | yes |
| mapping_without_glossary_label | 1 | 1 | 1 | 1 | yes |
| missing_field | 1 | 1 | 1 | 1 | yes |
| missing_term | 1 | 1 | 7 | 7 | yes |
| relationship_missing_term | 1 | 1 | 15 | 15 | yes |
| today_line_and_code_span_exempt | 0 | 0 | 0 | 0 | yes |
| too_few_workflows | 1 | 1 | 1 | 1 | yes |
| unknown_related | 1 | 1 | 1 | 1 | yes |
| unreadable | 2 | 2 | 1 | 1 | yes |
| workflow_avoided_word | 1 | 1 | 2 | 2 | yes |
| workflow_unknown_bold | 1 | 1 | 1 | 1 | yes |

### ux-glossary / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`

### ux-glossary / avoided_word_in_definition

Old defect lines:
```text
ERROR jargon Draft: definition uses avoided word 'suggestion' (use 'Proposal')
```
New defect lines:
```text
ERROR jargon Draft: definition uses avoided word 'suggestion' (use 'Proposal')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / avoided_word_in_discovery_path

Old defect lines:
```text
ERROR label capability-map.md:194: avoided word 'jobs' in label "Jobs list; Header task status > open task list; View menu > Tasks" (use 'Task')
```
New defect lines:
```text
ERROR label capability-map.md:194: avoided word 'jobs' in label "Jobs list; Header task status > open task list; View menu > Tasks" (use 'Task')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / avoided_word_in_label_table

Old defect lines:
```text
ERROR label information-architecture.md:33: avoided word 'syncing' in label "Saved, Syncing, Not saved, Save failed (MG-313 labels)" (use 'Saving')
```
New defect lines:
```text
ERROR label information-architecture.md:33: avoided word 'syncing' in label "Saved, Syncing, Not saved, Save failed (MG-313 labels)" (use 'Saving')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / avoided_word_in_quoted_label

Old defect lines:
```text
ERROR label information-architecture.md:147: avoided word 'suggestion' in label "Accept suggestion" (use 'Proposal')
```
New defect lines:
```text
ERROR label information-architecture.md:147: avoided word 'suggestion' in label "Accept suggestion" (use 'Proposal')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / baseline_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`

### ux-glossary / definition_too_long

Old defect lines:
```text
ERROR length Song: definition has 75 words (max 40)
```
New defect lines:
```text
ERROR length Song: definition has 75 words (max 40)
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / mapping_without_glossary_label

Old defect lines:
```text
ERROR mapping glossary.md:182: 'Widget' contains no glossary label (or '(unchanged)')
```
New defect lines:
```text
ERROR mapping glossary.md:182: 'Widget' contains no glossary label (or '(unchanged)')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / missing_field

Old defect lines:
```text
ERROR term Role: missing field 'Not'
```
New defect lines:
```text
ERROR term Role: missing field 'Not'
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / missing_term

Old defect lines:
```text
ERROR related Accepted: 'Branch' is not a glossary term
ERROR related Draft: 'Branch' is not a glossary term
ERROR related Session: 'Branch' is not a glossary term
ERROR related Song: 'Branch' is not a glossary term
ERROR related Version: 'Branch' is not a glossary term
ERROR term Branch: not defined in '## Terms'
ERROR workflow Workflow 5: Work offline: bold 'Branch' is not a glossary term
```
New defect lines:
```text
ERROR related Accepted: 'Branch' is not a glossary term
ERROR related Draft: 'Branch' is not a glossary term
ERROR related Session: 'Branch' is not a glossary term
ERROR related Song: 'Branch' is not a glossary term
ERROR related Version: 'Branch' is not a glossary term
ERROR term Branch: not defined in '## Terms'
ERROR workflow Workflow 5: Work offline: bold 'Branch' is not a glossary term
```
Old last line: `glossary: 16/17 terms, 6 workflows, 19 files scanned, 7 defects`  
New last line: `glossary: 16/17 terms, 6 workflows, 19 files scanned, 7 defects`

### ux-glossary / relationship_missing_term

Old defect lines:
```text
ERROR term Accepted: not mentioned in '## Relationships'
ERROR term Alternative: not mentioned in '## Relationships'
ERROR term Branch: not mentioned in '## Relationships'
ERROR term Candidate: not mentioned in '## Relationships'
ERROR term Draft: not mentioned in '## Relationships'
ERROR term Not saved: not mentioned in '## Relationships'
ERROR term Proposal: not mentioned in '## Relationships'
ERROR term Provider: not mentioned in '## Relationships'
ERROR term Revision: not mentioned in '## Relationships'
ERROR term Role: not mentioned in '## Relationships'
ERROR term Save failed: not mentioned in '## Relationships'
ERROR term Saved: not mentioned in '## Relationships'
ERROR term Saving: not mentioned in '## Relationships'
ERROR term Session: not mentioned in '## Relationships'
ERROR term Task: not mentioned in '## Relationships'
```
New defect lines:
```text
ERROR term Accepted: not mentioned in '## Relationships'
ERROR term Alternative: not mentioned in '## Relationships'
ERROR term Branch: not mentioned in '## Relationships'
ERROR term Candidate: not mentioned in '## Relationships'
ERROR term Draft: not mentioned in '## Relationships'
ERROR term Not saved: not mentioned in '## Relationships'
ERROR term Proposal: not mentioned in '## Relationships'
ERROR term Provider: not mentioned in '## Relationships'
ERROR term Revision: not mentioned in '## Relationships'
ERROR term Role: not mentioned in '## Relationships'
ERROR term Save failed: not mentioned in '## Relationships'
ERROR term Saved: not mentioned in '## Relationships'
ERROR term Saving: not mentioned in '## Relationships'
ERROR term Session: not mentioned in '## Relationships'
ERROR term Task: not mentioned in '## Relationships'
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 15 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 15 defects`

### ux-glossary / today_line_and_code_span_exempt

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects`

### ux-glossary / too_few_workflows

Old defect lines:
```text
ERROR workflow glossary: 5 workflows, at least 6 required
```
New defect lines:
```text
ERROR workflow glossary: 5 workflows, at least 6 required
```
Old last line: `glossary: 17/17 terms, 5 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 5 workflows, 19 files scanned, 1 defects`

### ux-glossary / unknown_related

Old defect lines:
```text
ERROR related Session: 'Mixer' is not a glossary term
```
New defect lines:
```text
ERROR related Session: 'Mixer' is not a glossary term
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

### ux-glossary / unreadable

Old defect lines:
```text
ERROR cannot read glossary
```
New defect lines:
```text
ERROR cannot read glossary
```
Old last line: `ERROR cannot read glossary: [Errno 2] No such file or directory: 'C:\\GIT\\MidiGenesis\\.claude\\worktrees\\slot-8\\out\\mg846\\parity\\mg310_014\\docs\\lab\\engineering\\rounds\\round3\\ux\\glossary.md'`  
New last line: `ERROR cannot read glossary: C:/GIT/MidiGenesis/.claude/worktrees/slot-8/out/mg846/parity/mg310_014/docs/lab/engineering/rounds/round3/ux/glossary.md`

### ux-glossary / workflow_avoided_word

Old defect lines:
```text
ERROR workflow Workflow 1: First song (newcomer): avoided word 'agent' (use 'Role')
ERROR workflow Workflow 1: First song (newcomer): avoided word 'patch' (use 'Proposal')
```
New defect lines:
```text
ERROR workflow Workflow 1: First song (newcomer): avoided word 'agent' (use 'Role')
ERROR workflow Workflow 1: First song (newcomer): avoided word 'patch' (use 'Proposal')
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 2 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 2 defects`

### ux-glossary / workflow_unknown_bold

Old defect lines:
```text
ERROR workflow Workflow 2: Revise the chorus (experienced): bold 'mixer' is not a glossary term
```
New defect lines:
```text
ERROR workflow Workflow 2: Revise the chorus (experienced): bold 'mixer' is not a glossary term
```
Old last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`  
New last line: `glossary: 17/17 terms, 6 workflows, 19 files scanned, 1 defects`

## ux-trust (replaces scripts/ux_trust_check.py, tests/scripts/test_ux_trust_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| action_without_verb | 1 | 1 | 1 | 1 | yes |
| auto_resend | 1 | 1 | 1 | 1 | yes |
| baseline_passes | 0 | 0 | 0 | 0 | yes |
| blame | 1 | 1 | 1 | 1 | yes |
| deletion_promise | 1 | 1 | 1 | 1 | yes |
| done_claim_on_uncertain | 1 | 1 | 1 | 1 | yes |
| free_claim_remote | 1 | 1 | 1 | 1 | yes |
| glossary_avoided_word | 1 | 1 | 1 | 1 | yes |
| listen_claim | 1 | 1 | 1 | 1 | yes |
| local_privacy_promise | 1 | 1 | 1 | 1 | yes |
| missing_label | 1 | 1 | 1 | 1 | yes |
| missing_part | 1 | 1 | 1 | 1 | yes |
| missing_required_message | 1 | 1 | 1 | 1 | yes |
| money_without_estimate | 1 | 1 | 1 | 1 | yes |
| money_without_reported_usage | 1 | 1 | 1 | 1 | yes |
| no_actions | 1 | 1 | 1 | 1 | yes |
| no_auto_resend_is_fine | 0 | 0 | 0 | 0 | yes |
| not_saved_is_not_a_claim | 0 | 0 | 0 | 0 | yes |
| offline_contact_claim | 1 | 1 | 1 | 1 | yes |
| saved_claim_without_commit | 1 | 1 | 1 | 1 | yes |
| secret_shapes | 1 | 1 | 2 | 2 | yes |
| stale_render | 1 | 1 | 1 | 1 | yes |
| too_many_actions | 1 | 1 | 1 | 1 | yes |
| user_path | 1 | 1 | 1 | 1 | yes |
| render_mutated_catalogue | 0 | 0 | 0 | 0 | yes |
| check_after_render | 0 | 0 | 0 | 0 | yes |

### ux-trust / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

### ux-trust / action_without_verb

Old defect lines:
```text
ERROR actions provider-timeout: action 'OK' must start with a verb
```
New defect lines:
```text
ERROR actions provider-timeout: action 'OK' must start with a verb
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / auto_resend

Old defect lines:
```text
ERROR resend provider-unreachable: 'We will retry automatically in a minute.' promises an automatic resend
```
New defect lines:
```text
ERROR resend provider-unreachable: 'We will retry automatically in a minute.' promises an automatic resend
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / baseline_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

### ux-trust / blame

Old defect lines:
```text
ERROR blame invalid-response: 'You made an error in the brief.' blames the user
```
New defect lines:
```text
ERROR blame invalid-response: 'You made an error in the brief.' blames the user
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / deletion_promise

Old defect lines:
```text
ERROR deletion-claim consent-declined: 'The provider deleted your data.' promises provider deletion
```
New defect lines:
```text
ERROR deletion-claim consent-declined: 'The provider deleted your data.' promises provider deletion
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / done_claim_on_uncertain

Old defect lines:
```text
ERROR done-claim uncertain-dispatch: 'The bass task completed.' claims completion but state.task is 'uncertain'
```
New defect lines:
```text
ERROR done-claim uncertain-dispatch: 'The bass task completed.' claims completion but state.task is 'uncertain'
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / free_claim_remote

Old defect lines:
```text
ERROR free-claim provider-timeout: 'Retrying is free.' promises no cost while a provider may be used
```
New defect lines:
```text
ERROR free-claim provider-timeout: 'Retrying is free.' promises no cost while a provider may be used
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / glossary_avoided_word

Old defect lines:
```text
ERROR glossary stale-proposal: avoided word 'suggestion' in 'The suggestion is out of date' (use 'Proposal')
```
New defect lines:
```text
ERROR glossary stale-proposal: avoided word 'suggestion' in 'The suggestion is out of date' (use 'Proposal')
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / listen_claim

Old defect lines:
```text
ERROR listen-claim candidate-failed-checks: 'The role listened to the chorus.' claims listening; the software does not listen
```
New defect lines:
```text
ERROR listen-claim candidate-failed-checks: 'The role listened to the chorus.' claims listening; the software does not listen
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / local_privacy_promise

Old defect lines:
```text
ERROR local-claim local-endpoint-warning: 'Your data never leaves this computer.' promises data stays local; a local server may forward it
```
New defect lines:
```text
ERROR local-claim local-endpoint-warning: 'Your data never leaves this computer.' promises data stays local; a local server may forward it
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / missing_label

Old defect lines:
```text
ERROR coverage Cost unknown: required cost label missing
```
New defect lines:
```text
ERROR coverage Cost unknown: required cost label missing
```
Old last line: `trust language: 17 labels, 20 messages, 1 defects`  
New last line: `trust language: 17 labels, 20 messages, 1 defects`

### ux-trust / missing_part

Old defect lines:
```text
ERROR parts provider-timeout: 'notSaved' is empty (what happened, what is safe, what is not saved, what to do)
```
New defect lines:
```text
ERROR parts provider-timeout: 'notSaved' is empty (what happened, what is safe, what is not saved, what to do)
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / missing_required_message

Old defect lines:
```text
ERROR coverage export-failed: required message missing
```
New defect lines:
```text
ERROR coverage export-failed: required message missing
```
Old last line: `trust language: 18 labels, 19 messages, 1 defects`  
New last line: `trust language: 18 labels, 19 messages, 1 defects`

### ux-trust / money_without_estimate

Old defect lines:
```text
ERROR cost-claim budget-reached: 'This session used $1.20.' states money without reported usage labelled as an estimate
```
New defect lines:
```text
ERROR cost-claim budget-reached: 'This session used $1.20.' states money without reported usage labelled as an estimate
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / money_without_reported_usage

Old defect lines:
```text
ERROR cost-claim uncertain-dispatch: 'This request cost $0.12.' states money without reported usage labelled as an estimate
```
New defect lines:
```text
ERROR cost-claim uncertain-dispatch: 'This request cost $0.12.' states money without reported usage labelled as an estimate
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / no_actions

Old defect lines:
```text
ERROR actions provider-timeout: 0 actions, 1 to 3 required
```
New defect lines:
```text
ERROR actions provider-timeout: 0 actions, 1 to 3 required
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / no_auto_resend_is_fine

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

### ux-trust / not_saved_is_not_a_claim

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

### ux-trust / offline_contact_claim

Old defect lines:
```text
ERROR offline-claim offline-mode: 'The request was sent to Claude.' describes a provider as contacted in offline state
```
New defect lines:
```text
ERROR offline-claim offline-mode: 'The request was sent to Claude.' describes a provider as contacted in offline state
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / saved_claim_without_commit

Old defect lines:
```text
ERROR saved-claim save-failed-disk-full: 'All changes saved.' claims saved but state.save is 'failed'
```
New defect lines:
```text
ERROR saved-claim save-failed-disk-full: 'All changes saved.' claims saved but state.save is 'failed'
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / secret_shapes

Old defect lines:
```text
ERROR secret auth-failed: 'Key sk-ant-fake-key-abcdef was rejected for name@example.com.' contains key-shaped text, an e-mail address or a user-profile path
ERROR secret auth-failed: 'Key sk-ant-fake-key-abcdef was rejected for name@example.com.' contains key-shaped text, an e-mail address or a user-profile path
```
New defect lines:
```text
ERROR secret auth-failed: 'Key sk-ant-fake-key-abcdef was rejected for name@example.com.' contains key-shaped text, an e-mail address or a user-profile path
ERROR secret auth-failed: 'Key sk-ant-fake-key-abcdef was rejected for name@example.com.' contains key-shaped text, an e-mail address or a user-profile path
```
Old last line: `trust language: 18 labels, 20 messages, 2 defects`  
New last line: `trust language: 18 labels, 20 messages, 2 defects`

### ux-trust / stale_render

Old defect lines:
```text
ERROR stale trust-language.md: rendered messages differ from messages.json (run render)
```
New defect lines:
```text
ERROR stale trust-language.md: rendered messages differ from messages.json (run render)
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / too_many_actions

Old defect lines:
```text
ERROR actions provider-timeout: 4 actions, 1 to 3 required
```
New defect lines:
```text
ERROR actions provider-timeout: 4 actions, 1 to 3 required
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / user_path

Old defect lines:
```text
ERROR secret export-failed: 'Could not write %USERPROFILE%\song.mid.' contains key-shaped text, an e-mail address or a user-profile path
```
New defect lines:
```text
ERROR secret export-failed: 'Could not write %USERPROFILE%\song.mid.' contains key-shaped text, an e-mail address or a user-profile path
```
Old last line: `trust language: 18 labels, 20 messages, 1 defects`  
New last line: `trust language: 18 labels, 20 messages, 1 defects`

### ux-trust / render_mutated_catalogue

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

### ux-trust / check_after_render

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `trust language: 18 labels, 20 messages, 0 defects`  
New last line: `trust language: 18 labels, 20 messages, 0 defects`

## task-analysis (replaces scripts/task_analysis_check.py, tests/scripts/test_task_analysis_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| addressed_by_out_of_range | 1 | 1 | 2 | 2 | yes |
| diagram_missing_node | 1 | 1 | 2 | 2 | yes |
| extra_diagram_node | 1 | 1 | 2 | 2 | yes |
| invalid_method | 1 | 1 | 2 | 2 | yes |
| invalid_who | 1 | 1 | 2 | 2 | yes |
| journey_missing | 1 | 1 | 3 | 3 | yes |
| novices_must_be_affected_somewhere | 1 | 1 | 2 | 2 | yes |
| step_ids_not_consecutive | 1 | 1 | 3 | 3 | yes |
| step_without_reference | 1 | 1 | 2 | 2 | yes |
| summary_mismatch | 1 | 1 | 2 | 2 | yes |
| unknown_reference | 1 | 1 | 2 | 2 | yes |
| verdict_inconsistent | 1 | 1 | 2 | 2 | yes |

### task-analysis / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `OK: 6 journeys, 64 steps, 23 failure points, all references resolve to the MG-302 inventory`  
New last line: `OK: 6 journeys, 64 steps, 23 failure points, all references resolve to the MG-302 inventory`

### task-analysis / addressed_by_out_of_range

Old defect lines:
```text
ERROR J1 F1: addressed by must list Round 3 features MG-302..MG-581
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 F1: addressed by must list Round 3 features MG-302..MG-581
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / diagram_missing_node

Old defect lines:
```text
ERROR J1 N1: missing from diagram
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 N1: missing from diagram
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / extra_diagram_node

Old defect lines:
```text
ERROR J1 N99: diagram node without a table row
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 N99: diagram node without a table row
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / invalid_method

Old defect lines:
```text
ERROR J1 E1: method 'telepathy' not in ['button', 'dialog', 'menu', 'selection', 'shortcut', 'typing', 'view']
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 E1: method 'telepathy' not in ['button', 'dialog', 'menu', 'selection', 'shortcut', 'typing', 'view']
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / invalid_who

Old defect lines:
```text
ERROR J1 F1: who 'everyone' not in ['both', 'experienced', 'novice']
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 F1: who 'everyone' not in ['both', 'experienced', 'novice']
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / journey_missing

Old defect lines:
```text
ERROR J6: journey '## J6 Export' missing
ERROR summary J6: stated [3, 2, 2, 2, 3] but tables give [None, None, None, None, None]
FAIL: 2 problem(s)
```
New defect lines:
```text
ERROR J6: journey '## J6 Export' missing
ERROR summary J6: stated [3, 2, 2, 2, 3] but tables give [None, None, None, None, None]
FAIL: 2 problem(s)
```
Old last line: `FAIL: 2 problem(s)`  
New last line: `FAIL: 2 problem(s)`

### task-analysis / novices_must_be_affected_somewhere

Old defect lines:
```text
ERROR global: no failure point affects novice users
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR global: no failure point affects novice users
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / step_ids_not_consecutive

Old defect lines:
```text
ERROR J1 N2: diagram node without a table row
ERROR J1 N9: step ids must be consecutive N1..N11 (expected N2)
FAIL: 2 problem(s)
```
New defect lines:
```text
ERROR J1 N2: diagram node without a table row
ERROR J1 N9: step ids must be consecutive N1..N11 (expected N2)
FAIL: 2 problem(s)
```
Old last line: `FAIL: 2 problem(s)`  
New last line: `FAIL: 2 problem(s)`

### task-analysis / step_without_reference

Old defect lines:
```text
ERROR J1 N1: step has no inventory reference
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 N1: step has no inventory reference
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / summary_mismatch

Old defect lines:
```text
ERROR summary J1: stated [99, 6, 6, 5, 5] but tables give [11, 6, 6, 5, 5]
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR summary J1: stated [99, 6, 6, 5, 5] but tables give [11, 6, 6, 5, 5]
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / unknown_reference

Old defect lines:
```text
ERROR J1 N2: unknown reference action:actionInvented
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR J1 N2: unknown reference action:actionInvented
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

### task-analysis / verdict_inconsistent

Old defect lines:
```text
ERROR targets 'First song in at most 3 primary actions after setup (compose only)': verdict 'not met' should be 'met'
FAIL: 1 problem(s)
```
New defect lines:
```text
ERROR targets 'First song in at most 3 primary actions after setup (compose only)': verdict 'not met' should be 'met'
FAIL: 1 problem(s)
```
Old last line: `FAIL: 1 problem(s)`  
New last line: `FAIL: 1 problem(s)`

## keyboard-journey (replaces scripts/keyboard_journey_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| unmodified | 0 | 0 | 0 | 0 | yes |
| missing_section | 1 | 1 | 1 | 1 | yes |
| marker | 1 | 1 | 1 | 1 | yes |
| catalogue_gap | 1 | 1 | 1 | 1 | yes |
| bad_journey_ref | 1 | 1 | 1 | 1 | yes |
| result_class | 1 | 1 | 1 | 1 | yes |
| pointer_events | 1 | 1 | 1 | 1 | yes |
| register_step | 1 | 1 | 1 | 1 | yes |
| register_owner | 1 | 1 | 1 | 1 | yes |
| register_status | 1 | 1 | 1 | 1 | yes |
| owner_pending | 1 | 1 | 1 | 1 | yes |
| owner_record_missing | 1 | 1 | 1 | 1 | yes |
| owner_class | 1 | 1 | 1 | 1 | yes |
| evidence_label | 1 | 1 | 1 | 1 | yes |
| claim | 1 | 1 | 1 | 1 | yes |
| email | 1 | 1 | 1 | 1 | yes |
| profile_path | 1 | 1 | 1 | 1 | yes |
| self-test | 0 | 0 | 0 | 0 | yes |

### keyboard-journey / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `keyboard_journey_check: OK (21 steps, 8 register rows, 10 owner checks)`  
New last line: `keyboard_journey_check: OK (21 steps, 8 register rows, 10 owner checks)`

### keyboard-journey / unmodified

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `keyboard_journey_check: OK (21 steps, 8 register rows, 10 owner checks)`  
New last line: `keyboard_journey_check: OK (21 steps, 8 register rows, 10 owner checks)`

### keyboard-journey / missing_section

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: missing section '## Limitations'
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: missing section '## Limitations'
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: missing section '## Limitations'`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: missing section '## Limitations'`

### keyboard-journey / marker

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: evidence status marker sentence missing
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: evidence status marker sentence missing
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: evidence status marker sentence missing`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: evidence status marker sentence missing`

### keyboard-journey / catalogue_gap

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step catalogue must list exactly KJ-01..KJ-21 in order (found KJ-01, KJ-02, KJ-03, KJ-04, KJ-05, KJ-06, KJ-07, KJ-08, KJ-09, KJ-10, KJ-11, KJ-12, KJ-13, KJ-14, KJ-15, KJ-16, KJ-17, KJ-18, KJ-19, KJ-20)
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step catalogue must list exactly KJ-01..KJ-21 in order (found KJ-01, KJ-02, KJ-03, KJ-04, KJ-05, KJ-06, KJ-07, KJ-08, KJ-09, KJ-10, KJ-11, KJ-12, KJ-13, KJ-14, KJ-15, KJ-16, KJ-17, KJ-18, KJ-19, KJ-20)
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step catalogue must list exactly KJ-01..KJ-21 in order (found KJ-01, KJ-02, KJ-03, KJ-04, KJ-05, KJ-06, KJ-07, KJ-08, KJ-09, KJ-10, KJ-11, KJ-12, KJ-13, KJ-14, KJ-15, KJ-16, KJ-17, KJ-18, KJ-19, KJ-20)`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step catalogue must list exactly KJ-01..KJ-21 in order (found KJ-01, KJ-02, KJ-03, KJ-04, KJ-05, KJ-06, KJ-07, KJ-08, KJ-09, KJ-10, KJ-11, KJ-12, KJ-13, KJ-14, KJ-15, KJ-16, KJ-17, KJ-18, KJ-19, KJ-20)`

### keyboard-journey / bad_journey_ref

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step KJ-05: journey reference must be one of ['NR2', 'NR5', 'W1', 'W3']
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step KJ-05: journey reference must be one of ['NR2', 'NR5', 'W1', 'W3']
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step KJ-05: journey reference must be one of ['NR2', 'NR5', 'W1', 'W3']`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: step KJ-05: journey reference must be one of ['NR2', 'NR5', 'W1', 'W3']`

### keyboard-journey / result_class

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result classic: evidence class must be 'automated' (found 'owner-walkthrough')
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result classic: evidence class must be 'automated' (found 'owner-walkthrough')
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result classic: evidence class must be 'automated' (found 'owner-walkthrough')`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result classic: evidence class must be 'automated' (found 'owner-walkthrough')`

### keyboard-journey / pointer_events

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result studio2: pointer events must be 0 (found '3')
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result studio2: pointer events must be 0 (found '3')
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result studio2: pointer events must be 0 (found '3')`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated result studio2: pointer events must be 0 (found '3')`

### keyboard-journey / register_step

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: step 'KJ-907' is not in the catalogue
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: step 'KJ-907' is not in the catalogue
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: step 'KJ-907' is not in the catalogue`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: step 'KJ-907' is not in the catalogue`

### keyboard-journey / register_owner

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: owner feature must be MG-NNN (found 'none')
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: owner feature must be MG-NNN (found 'none')
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: owner feature must be MG-NNN (found 'none')`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: owner feature must be MG-NNN (found 'none')`

### keyboard-journey / register_status

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: status must be open or closed (found 'fixed')
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: status must be open or closed (found 'fixed')
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: status must be open or closed (found 'fixed')`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: failure register KJ-F1: status must be open or closed (found 'fixed')`

### keyboard-journey / owner_pending

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check NR3: status must be pending, not performed (reason) or performed (see records/<file>)
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check NR3: status must be pending, not performed (reason) or performed (see records/<file>)
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check NR3: status must be pending, not performed (reason) or performed (see records/<file>)`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check NR3: status must be pending, not performed (reason) or performed (see records/<file>)`

### keyboard-journey / owner_record_missing

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check HC1: record HC1-2027-01-01.md does not exist
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check HC1: record HC1-2027-01-01.md does not exist
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check HC1: record HC1-2027-01-01.md does not exist`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check HC1: record HC1-2027-01-01.md does not exist`

### keyboard-journey / owner_class

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check KB1: evidence class must be owner-walkthrough
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check KB1: evidence class must be owner-walkthrough
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check KB1: evidence class must be owner-walkthrough`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: owner check KB1: evidence class must be owner-walkthrough`

### keyboard-journey / evidence_label

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated evidence row 'test_accessibility_gate`: no keyboard traps, Space on buttons, names, cues, contrast (MG-541)' must be labelled automated
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated evidence row 'test_accessibility_gate`: no keyboard traps, Space on buttons, names, cues, contrast (MG-541)' must be labelled automated
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated evidence row 'test_accessibility_gate`: no keyboard traps, Space on buttons, names, cues, contrast (MG-541)' must be labelled automated`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: automated evidence row 'test_accessibility_gate`: no keyboard traps, Space on buttons, names, cues, contrast (MG-541)' must be labelled automated`

### keyboard-journey / claim

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: unsupported claim 'Narrator verified every step of this journey.'
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: unsupported claim 'Narrator verified every step of this journey.'
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: unsupported claim 'Narrator verified every step of this journey.'`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: unsupported claim 'Narrator verified every step of this journey.'`

### keyboard-journey / email

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: e-mail address
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: e-mail address
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: e-mail address`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: e-mail address`

### keyboard-journey / profile_path

Old defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: user-profile path
```
New defect lines:
```text
ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: user-profile path
```
Old last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: user-profile path`  
New last line: `ERROR docs/lab/engineering/rounds/round3/evaluation/keyboard-journey.md: user-profile path`

### keyboard-journey / self-test

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `keyboard_journey_check self-test: OK (16 planted defects detected)`  
New last line: `keyboard-journey self-test: OK (18 cases)`

## task-success (replaces scripts/task_success_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| record_MG-553 | 0 | 0 | 0 | 0 | yes |
| record_MG-554 | 0 | 0 | 0 | 0 | yes |
| record_MG-555 | 0 | 0 | 0 | 0 | yes |
| record_MG-556 | 0 | 0 | 0 | 0 | yes |
| record_MG-557 | 0 | 0 | 0 | 0 | yes |
| record_MG-606 | 0 | 0 | 0 | 0 | yes |
| selftest_dir | 0 | 0 | 0 | 0 | yes |
| valid_require | 0 | 0 | 0 | 0 | yes |
| valid_record | 0 | 0 | 0 | 0 | yes |
| task_success_accept_gap | 1 | 1 | 1 | 1 | yes |
| task_success_accept_notmet | 1 | 1 | 1 | 1 | yes |
| task_success_claim | 1 | 1 | 1 | 1 | yes |
| task_success_gap_owner | 1 | 1 | 1 | 1 | yes |
| task_success_missing | 1 | 1 | 1 | 1 | yes |
| task_success_nolabel | 1 | 1 | 1 | 1 | yes |
| task_success_outcome | 1 | 1 | 1 | 1 | yes |
| task_success_path | 1 | 1 | 1 | 1 | yes |
| task_success_record_debug | 1 | 1 | 1 | 1 | yes |
| task_success_stats | 1 | 1 | 1 | 1 | yes |
| task_success_timing | 1 | 1 | 1 | 1 | yes |
| task_success_unstable | 1 | 1 | 1 | 1 | yes |

### task-success / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=6 runs=3`  
New last line: `task_success_check: OK journeys=6 runs=3`

### task-success / record_MG-553

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=2 runs=3`  
New last line: `task_success_check: OK journeys=2 runs=3`

### task-success / record_MG-554

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=1 runs=3`  
New last line: `task_success_check: OK journeys=1 runs=3`

### task-success / record_MG-555

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=1 runs=3`  
New last line: `task_success_check: OK journeys=1 runs=3`

### task-success / record_MG-556

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=1 runs=3`  
New last line: `task_success_check: OK journeys=1 runs=3`

### task-success / record_MG-557

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=1 runs=3`  
New last line: `task_success_check: OK journeys=1 runs=3`

### task-success / record_MG-606

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=8 runs=3`  
New last line: `task_success_check: OK journeys=8 runs=3`

### task-success / selftest_dir

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: selftest OK cases=14`  
New last line: `task_success_check: selftest OK cases=14`

### task-success / valid_require

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=2 runs=3`  
New last line: `task_success_check: OK journeys=2 runs=3`

### task-success / valid_record

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `task_success_check: OK journeys=2 runs=3`  
New last line: `task_success_check: OK journeys=2 runs=3`

### task-success / task_success_accept_gap

Old defect lines:
```text
task_success_check: FAIL edit: acceptance workspace_before_compose is a gap but the run has no gap step
```
New defect lines:
```text
task_success_check: FAIL edit: acceptance workspace_before_compose is a gap but the run has no gap step
```
Old last line: `task_success_check: FAIL edit: acceptance workspace_before_compose is a gap but the run has no gap step`  
New last line: `task_success_check: FAIL edit: acceptance workspace_before_compose is a gap but the run has no gap step`

### task-success / task_success_accept_notmet

Old defect lines:
```text
task_success_check: FAIL edit: acceptance no_credentials not met in a run that did not fail
```
New defect lines:
```text
task_success_check: FAIL edit: acceptance no_credentials not met in a run that did not fail
```
Old last line: `task_success_check: FAIL edit: acceptance no_credentials not met in a run that did not fail`  
New last line: `task_success_check: FAIL edit: acceptance no_credentials not met in a run that did not fail`

### task-success / task_success_claim

Old defect lines:
```text
task_success_check: FAIL human-result claim 'participants'
```
New defect lines:
```text
task_success_check: FAIL human-result claim 'participants'
```
Old last line: `task_success_check: FAIL human-result claim 'participants'`  
New last line: `task_success_check: FAIL human-result claim 'participants'`

### task-success / task_success_gap_owner

Old defect lines:
```text
task_success_check: FAIL first_song: gap owner
```
New defect lines:
```text
task_success_check: FAIL first_song: gap owner
```
Old last line: `task_success_check: FAIL first_song: gap owner`  
New last line: `task_success_check: FAIL first_song: gap owner`

### task-success / task_success_missing

Old defect lines:
```text
task_success_check: FAIL missing journey no_such_journey
```
New defect lines:
```text
task_success_check: FAIL missing journey no_such_journey
```
Old last line: `task_success_check: FAIL missing journey no_such_journey`  
New last line: `task_success_check: FAIL missing journey no_such_journey`

### task-success / task_success_nolabel

Old defect lines:
```text
task_success_check: FAIL label
```
New defect lines:
```text
task_success_check: FAIL label
```
Old last line: `task_success_check: FAIL label`  
New last line: `task_success_check: FAIL label`

### task-success / task_success_outcome

Old defect lines:
```text
task_success_check: FAIL edit: run outcome completed != failed
```
New defect lines:
```text
task_success_check: FAIL edit: run outcome completed != failed
```
Old last line: `task_success_check: FAIL edit: run outcome completed != failed`  
New last line: `task_success_check: FAIL edit: run outcome completed != failed`

### task-success / task_success_path

Old defect lines:
```text
task_success_check: FAIL user-profile path
```
New defect lines:
```text
task_success_check: FAIL user-profile path
```
Old last line: `task_success_check: FAIL user-profile path`  
New last line: `task_success_check: FAIL user-profile path`

### task-success / task_success_record_debug

Old defect lines:
```text
task_success_check: FAIL record needs a timed Release report with >= 3 runs
```
New defect lines:
```text
task_success_check: FAIL record needs a timed Release report with >= 3 runs
```
Old last line: `task_success_check: FAIL record needs a timed Release report with >= 3 runs`  
New last line: `task_success_check: FAIL record needs a timed Release report with >= 3 runs`

### task-success / task_success_stats

Old defect lines:
```text
task_success_check: FAIL edit: step error rate
```
New defect lines:
```text
task_success_check: FAIL edit: step error rate
```
Old last line: `task_success_check: FAIL edit: step error rate`  
New last line: `task_success_check: FAIL edit: step error rate`

### task-success / task_success_timing

Old defect lines:
```text
task_success_check: FAIL host load
```
New defect lines:
```text
task_success_check: FAIL host load
```
Old last line: `task_success_check: FAIL host load`  
New last line: `task_success_check: FAIL host load`

### task-success / task_success_unstable

Old defect lines:
```text
task_success_check: FAIL edit: run totals
```
New defect lines:
```text
task_success_check: FAIL edit: run totals
```
Old last line: `task_success_check: FAIL edit: run totals`  
New last line: `task_success_check: FAIL edit: run totals`


## Post-switch current-tree runs (after commit c8cf93c08 and T017)

The Python originals are deleted in the switch commit c8cf93c08, so parity_run.py (which imports them) only replays on
a revision before that commit. After T017 the generated note of trust-language.md names `mg_repo_check ux-trust render`
(the only intended output change; the Python note was kept until the switch for byte parity). Current tree, Release build:

```text
$ mg_repo_check ux-glossary
glossary: 17/17 terms, 6 workflows, 19 files scanned, 0 defects
exit 0
$ mg_repo_check ux-trust check
trust language: 18 labels, 20 messages, 0 defects
exit 0
$ mg_repo_check task-analysis
OK: 6 journeys, 64 steps, 23 failure points, all references resolve to the MG-302 inventory
exit 0
$ mg_repo_check keyboard-journey
keyboard_journey_check: OK (21 steps, 8 register rows, 10 owner checks)
exit 0
$ mg_repo_check task-success .autonomy/evidence/MG-557/autonomous.json --record --require autonomous
task_success_check: OK journeys=1 runs=3
exit 0
$ mg_repo_check self-test
repo_check self-test: OK (302 cases)
exit 0
```
