# Data model: Desktop-app operator walkthrough

- **Step**: heading `### Step N - <title>`; `desktop` (text of the `- Desktop app:` line), `terminal` (text of the
  `- Terminal:` line), `commands` (sh lines and `/r6-*` calls inside the step). Rule: both forms present.
- **Command**: `kind` (wrapper, runner, studio, skill, shell: `cd` or `claude`), `text`, `line`. Rule: resolves to an
  existing verb with accepted options, runner option, catalogued command or skill folder.
- **Finding**: `rule` (no_desktop, no_terminal, verb, option, program, skill, section, install, settings, flag),
  `where`, `text`.
