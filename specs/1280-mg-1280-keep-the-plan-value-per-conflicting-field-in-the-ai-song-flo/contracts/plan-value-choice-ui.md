# Contract: plan value choices in the AI song flow (MG-1280)

1. At review with N >= 1 conflicts: N checkboxes, unchecked, object names `planValueChoice_<field>`, text
   "Use the plan's <field> (plan <p>, brief <b>)", accessible name the same text. With no conflict: none shown.
2. Approve: ticked fields take the plan value, unticked conflicting fields keep the brief value, regardless of the Plan
   editor's value for that field; decisions recorded in the adoption record; status line names the decisions.
3. New proposal, reset, adoption: choices removed.
4. Offline: no provider contact added; tests use a scripted mock provider.
