# Quickstart: MG-3816

Build `mg_studio_tests` through the build token, then:

```text
ctest --preset agent-ninja-release -R "^(backlog\.cap_0614\.ac05_|test_recovery_approved_take$|test_studio_recovery$)"
```

Expected: after a crash the question names the approved take, the exact counts since then and every changed note; without
an approval, or without a change, it says so; the choices are unchanged.

## Fail check (2026-12-21)

src/gui/mainwindow.cpp without the sentence in the question: `test_recovery_approved_take` fails in `questionNamesTakeAndNotes` ("text.contains(sentence)").
The same tests pass with the code restored.
