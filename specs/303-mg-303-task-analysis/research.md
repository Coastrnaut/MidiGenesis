# Research: MG-303 Task analysis

## R1 Method
- Decision: hierarchical task analysis as described in S303. Each journey states a goal and is broken into ordered steps. "Plans" capture the differences between novices and experienced users. The resulting diagrams are then evaluated for step count and failure points.
- Rationale: it fits a baseline before redesign and needs no participants.
- Alternatives: GOMS/KLM timing was rejected because it needs measured operator times, which we do not have. Cognitive walkthrough is partly absorbed into the failure-point column.
- Limitation (S303): analyst simulation is not observation of users. The document says so explicitly.

## R2 Source of truth for references
- Decision: the committed MG-302 inventory, which is kept honest by `ux.inventory_drift`.

## R3 Notation
- Decision: Mermaid `flowchart TD`, because GitHub renders it and its node ids can be parsed. Node ids `N*`, `E*` and `F*` mirror the table ids; `C*` marks context nodes.

## R4 Targets
- Decision: use the AutoCreator section 7 targets: first song <=3 primary actions after setup, resume <=2, restore <=3, active track switch and audition/reject <=1.
