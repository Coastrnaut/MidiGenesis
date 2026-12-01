# Data model: MG-541

In memory only (test output and the gate report).

- **Gate finding**: check (`trap` | `space` | `naming` | `cue` | `contrast` | `claim`), shell (`classic` | `studio2` |
  theme name), path (window/dock/page > objectName or class), severity (`critical` | `advisory`), detail.
- **Gate row** (report): check, shell, result (`pass` | `fail` | `pending` | `not performed (reason)`), evidence class
  (`automated` | `owner-walkthrough`), evidence (test name or MG-540 script).
