# Research: MG-2579

- Decision: name the server by the profile's canonical origin. Rationale: it is what the person accepted from the
  detection offer, it is already validated free of paths and secrets, and asking the server would be a new connection.
  Alternative: the provider's reported base URL (rejected: not part of the provider interface; would differ per
  provider class).
- Decision: keep `responseModel` exactly as the answer's `model`. Rationale: already the behaviour; the test pins it,
  including the empty case, and catches a fill-from-request regression.
- Decision: one program, two CTest names. Rationale: one fixture; the two acceptance ids stay separately reportable.
- Existing proof cited for ledger AC-2: tests/qt/test_local_detect.cpp (an unloaded model is not offered; the
  OpenAI-compatible list yields context 0 = unknown), CTest of that file.
