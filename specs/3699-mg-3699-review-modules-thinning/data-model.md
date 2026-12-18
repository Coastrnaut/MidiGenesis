# Data model: MG-3699

- **Request**: one review-serve line `{"op": "review.<name>", ...arguments}`; arguments as in the contract.
- **Answer**: `{"text": JSON}` | `{"raises": "ValueError"|"TypeError"|"ZeroDivisionError", "message"}` |
  `{"raises": "KeyError", "key"}` | `{"error", "kind": "value"}` for a malformed request or unknown op.
- **Planted case**: `{"helper", "name", "args"}` in the test; the fixture maps the case name to the old answer text, or
  to `{"raises", "message"|"key"}`.
- **Fixture**: `{"base_revision", "cases": {name: answer}}`.
