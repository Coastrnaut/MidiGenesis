# Evidence Checklist: MG-2959

**Purpose**: are the requirements written so that the named proof can decide them? An independent reader ticks the boxes.
**Created**: 2027-01-02
**Feature**: [spec.md](../spec.md)

- [ ] CHK001 Are both guards required, the link closure and the include check? [Completeness, Spec FR-001, FR-004]
- [ ] CHK002 Is "complete" bounded by a list of the ways a link can be made? [Clarity, Spec Assumptions]
- [ ] CHK003 Is a fixture separate from the product required, with a clean case beside the forbidden ones? [Measurability, Spec FR-003]
- [ ] CHK004 Does the spec demand the expected chain in the message, so that another failure does not count? [Edge Case, Spec FR-002]
- [ ] CHK005 Is each requirement tied to a test that has its own line in the gate's log? [Traceability, Plan table]
