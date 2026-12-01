# Contract: piano roll integration gate

Test executable `test_layered_roll_gate` (tests/gui glob), slots as in plan.md. Environment:
- `QT_QPA_PLATFORM=offscreen` (CTest): all slots except `nativeCapture` (skipped) must pass.
- `MIDIGENESIS_GATE_CAPTURE=<png path>` with the native platform plugin: `nativeCapture` writes the PNG and prints
  `MG-431 capture: <path> platform=<name> size=<w>x<h> host=<cpu>`.
Revision token format relied on: `w1-<sequence>-<hash>` (MG-327).
