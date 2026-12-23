# Contract: the Claude Code settings with two programs (MG-4321)

## What the person reads

| Case | Text |
|---|---|
| The page stored a value over another window's | `Claude Code settings saved. The pause limit was 60% (set in another window); it is now 80%.` One such sentence for each replaced value |
| Model, effort or proof run changed after the preview | `cli.settings.changed: the model for Claude Code is now "<model>", but the preview shows "<model>"; nothing was sent. Prepare the send again` (the effort and the proof run in the same way) |
| The file does not read | `cli.settings.unreadable: the Claude Code settings in <file> cannot be read, so your limits and your consent are not known; nothing was started and the file was left as it is` |
| The file is held | `cli.settings.busy: another MidiGenesis is using the Claude Code settings; nothing was started. Try again` |
| A change cannot be stored | today's text of `cli.settings.write`, with the file's name |
| A withdrawal cannot be stored | `The consent is withdrawn in this window, but it could not be stored (<reason>). Another window may still send. Press "Withdraw" again` (the label of the page's button is used) |
| Turning off cannot be stored | `Claude Code is off in this window, but this could not be stored (<reason>). Another window may still use it` |
| Limit, cap, consent, turned off, usage hold | today's texts |

The consent question keeps its words. The texts that Claude Code receives keep theirs.

## What other programs may rely on

- `cli-route.json` keeps the form `mg.studio_cli_route/1`. It is replaced as a whole and never half written.
- Who changes it holds `cli-route.lock` in the same folder from reading to storing, for a moment only and never while Claude Code is asked or runs.
- `personal_calls_started` never goes down. `settings_log` is only added to.

## Guide (`docs/guides/ai-composer.md`, "Two windows or programs")

One sentence is added: "The same holds for Claude Code: its limits, your consent and the call count are read again before every preview and every start, so what you withdraw or lower in one window holds in the other from its next send on."
