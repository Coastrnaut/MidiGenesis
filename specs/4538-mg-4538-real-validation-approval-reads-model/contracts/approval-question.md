# Contract: what the approval check asks

| Command | mode | provider | model | share |
|---|---|---|---|---|
| `production` | paid | claude | `--claude-model`, default `claude-opus-5-5` | `--share` |
| `connect` without `--claude no` | paid | claude | `--pin-model`, default `newest-opus` | `--share` |
| `connect --claude no` | local_model | local | as before | none |
| `resolve`, `--choice retry` (default) | as `resume` | as `resume` | as `resume` | as `resume` |
| `resolve --choice abandon` | none needed | | | |
| `provider_smoke` | paid | claude | `claude-opus-5-5` | `--share` |
| `provider_smoke --skip-claude` | local_model | local | the local model | none |
| other commands | as before | `--provider` | `--model` or the provider's default | as before |

Order in every command: usage errors (exit 2), then consent.denied (exit 3), then auth.* (exit 3), then the share, the run lock and the key.

`production --resolve ID --choice abandon`: no approval and no consent is asked; a given record is not looked at. Give it
without `--share`: with a share, disagreeing spend records stop it first. Exit 0 when the decision is
recorded, 3 when the work folder has no campaign or the request cannot be given up.

`provider_smoke`: record command `provider-smoke`, cap at least 0.50 USD (`auth.cap_too_low`), exit 3 before the key file is read. A used
record is refused with `auth.already_used` (file `<authorization_id>.used` in the used-approvals folder), a missing folder
with `auth.used_folder`.

`--mock yes --backend cli` with a program that lacks the stand-in mark: `real.cli_program`, exit 2, nothing started.

Unknown option for the command: `real.unknown_option`, exit 2, nothing written.

An option whose value is another option's name: `real.missing_value`, exit 2. A wrong word or an unreadable number: usage text, exit 2.

A practice run on a real run's folder or checkpoint, or the other way round: `real.practice_mixed`, exit 2, nothing written.

`aisong` in a work folder with another run's song project: `real.work_folder_used`, exit 2, nothing deleted.

## Every command

`authz` is tests/qt/test_real_validation_authz.cpp; "every command" is its test everyCommandAsksAndNoDryRunSends.

| Command | Needs an approval | What a practice run does | Proof |
|---|---|---|---|
| `fullsong` | yes; not for `--variant offline`, which has no provider | `--dry-run yes` prices each window, writes dry-run.json and stops; `--mock yes` uses scripted answers | every command; authz dryrunFullsongSendsNothing |
| `bench` | yes | the same two | every command; authz dryrunBenchAndAisongSendNothing |
| `aisong` | yes | the same two | every command; authz dryrunBenchAndAisongSendNothing |
| `production` | yes; not to give up a held request | `--dry-run yes` writes preflight.json and stops; `--mock yes` uses scripted answers | every command; test_real_song_production |
| `connect` | yes, also with `--claude no` | `--dry-run` is refused; `--mock yes` uses invented Claude answers, but asks the local address for its model list (127.0.0.1:1234 when none is given); `--local no` leaves that out | every command; authz unreadOptionsCannotSwitchTheCheckOff |
| `resume` | yes | none: `--dry-run` and `--mock` are refused | every command; authz unreadOptionsCannotSwitchTheCheckOff |
| `resolve` | yes for retry, no for abandon; sends nothing itself | none: both are refused | every command; authz resolveAsksByItsChoice |
| any of these with `--preflight yes` | no | opens the key ledger (and writes the opening balance when it is missing), reads the active key from the Windows store to see that it loads, shows its last four characters, and stops before any request; with `--mock yes` an invented key | test_real_validation_connect |
| `spend-total`, `gen-census`, `gen-replay`, `fullsong-summary`, `dry-compare` | no: they contact nobody | - | authz sharedOptionsPerCommand |
| `tool-bridge` | no: it serves one local pipe | - | test_real_validation_cli |
| `provider_smoke` (own program) | yes, one start per record; `--skip-claude` needs a record for the local model | none | test_provider_smoke |

## Who may start these programs (ruling 372)

- A program built before this change stays forbidden for good.
- With a program built from main after this change, only the runs that send nothing are free: `--dry-run yes`, `--mock yes`, `--preflight yes`.
- With `--mock yes` give an invented key file, never the real one: the named file is read.
- `--preflight yes` without `--mock yes` sends nothing but reads the real key (see the table).
- A paid run needs the owner's approval and a record for exactly that run.
