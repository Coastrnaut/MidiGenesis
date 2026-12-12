# Data model: MG-1247

- Manifest `licences`: object, key = output path (same keys as `outputs`), value = class string.
- Licence class: `code_mit` | `model_output` | `soundfont_render`, each with a terms sentence.
- Check report `licences`: object, output path to class (or `null` when missing).
- Defect: `{code: licence_missing|licence_unknown|licence_extra|licence_readme, detail: "<file or class>: <why>"}`.
