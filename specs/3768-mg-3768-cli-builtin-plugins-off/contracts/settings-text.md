# Contract: the CLI child's --settings value (MG-3768)

Every headless Claude Code child started by the CLI backend gets exactly this argument pair (one line, no spaces):

```text
--settings {"disableAllHooks":true,"enabledPlugins":{"cc-plugin-agents-md@builtin":false,"cc-plugin-plugin-authoring@builtin":false,"cc-plugin-privacy@builtin":false,"cc-plugin-flag@builtin":false,"cc-plugin-flag-gate@builtin":false,"cc-plugin-verbs@builtin":false}}
```

- The value replaces `{"disableAllHooks":true}` of MG-1206 (specs/1206-mg-1206-cli-invoker/contracts/command-line.md); every
  other argument and its position are unchanged.
- Recorded flags: the studio provider's `isolation.flags` entry and real_validation's cell `isolation.flags` entry read
  `--settings <value>`; real_validation's tool-loop extra arguments carry the value.
- Behaviour change of the CLI arm (recorded for research): cells recorded before this change carry the old value and, on
  Claude Code 2.1.332 and 2.1.353, loaded built-in plugins and were voided by rule "plugins". Cells after it carry the new
  value. A newer CLI version may add built-in plugins; until the list gains their names such cells are still voided.
- Unchanged: the void rule "plugins" (any plugin in the init event voids the cell); the transmitted text and its bytes; the
  usage reader's `/usage` arguments (MG-3662).
- Never: writing a Claude Code settings file; running `claude plugin ...`.
