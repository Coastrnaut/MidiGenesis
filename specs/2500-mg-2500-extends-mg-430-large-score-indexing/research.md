# Research: MG-2500

- Decision: measure through a shared mg_core function used by the bench and the test. Rationale: the test need not run a
  whole bench; the report and the test measure the same thing. Alternative: parse a bench report in the test (slow).
- Decision: notes1m (MG-543 catalogue). Rationale: "huge score"; the existing one-shot check already uses it.
- Decision: timing bounds only when optimised, loose (250 ms), as MG-430's clarification set. Rationale: CTest must not
  flake on a loaded gate host.
