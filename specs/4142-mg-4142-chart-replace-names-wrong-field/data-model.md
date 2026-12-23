# Data model: MG-4142

Entry shapes (mg.chart.replace/1):

| List | Required | Optional |
|------|----------|----------|
| `lanes[I]` | `lane` (string), `notes` (array) | `generated` |
| `scopes[I]` | `lane` (string), `section` (integer), `notes` (array) | `generated` |

Refusal: `{code: "chart.replace.field", message: "<position>: <what is wrong>; <what the entry holds>"}`, exit 5 at the CLI.
