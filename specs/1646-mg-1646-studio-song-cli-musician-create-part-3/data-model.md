# Data model

- **Repeatable option**: (command, option name). Sources: an option table's `repeatable` set; the front-door list in
  `midigenesis`; the studio catalogue (parameter of type `array`, and `compile-seed` where the row has `compile_seeds`).
- **Refusal**: exit 2; text `option --NAME was given more than once for COMMAND; give it once (only options documented as
  repeatable may repeat)`; studio code `studio.usage.repeated_option` inside the usual error envelope.
