# Contract: refusal of an uncertain rerun (MG-4409)

## Command

```text
factory rerun --arm ARM.json --pool POOL.json --run DIR --cell N [--pay-again] ...
```

- `--pay-again` takes no value. With any other `factory` command: exit 2, `cli.usage`, "--pay-again belongs to factory rerun; nothing was sent".

## Refusal

- Exit code 2, error code `factory.rerun_uncertain`, the usual one-line JSON on the error output.
- Message of the runner: "the last send of cell N has no known end; the song may already have been paid for (or counted against your allowance). Nothing was sent now. Check the
  account first."
- The command adds: "To send the song once more, and maybe pay a second time, add --pay-again."
- The studio shows the runner's message without the sentence about the option and reads the folder again; the next press of **Rerun this cell** asks its question.

## Order of the refusals

arm, pool and plan checks; `factory.safety_stop_unknown` or `factory.safety_stop_unchanged`; `factory.rerun_uncertain`; then login folder, route, approval, lock, as today; `factory.reply_stored` and `factory.rerun_uncertain` once more after the
lock. A number that is not in the plan or has no try stays `factory.rerun`.

## Dry run

`factory rerun --cell N --dry-run` of an uncertain song prints what it prints today and one line: "cell N may already have been paid for: the real start needs --pay-again".

## Event line

`<time>	uncertain_accepted	<cell>	<uncertain try>	uncertain	attempt <new try>`
