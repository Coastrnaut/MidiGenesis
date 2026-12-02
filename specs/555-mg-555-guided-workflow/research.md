# Research: MG-555 Guided workflow

Reused sources (no new source needed): S680 (Horvitz, principles of mixed-initiative interfaces: let the person
direct and correct, consider the costs of acting without confirmation) and S310 (Amershi et al., guidelines for
human-AI interaction: efficient invocation, dismissal and correction; remember recent interactions).

- Decision: the guided journey checks that nothing reaches main without the person's approval and that rejection
  leaves main untouched (S680, S310 G8 "support efficient dismissal").
- Decision: decisions must survive a close and reopen (S310 G12 "remember recent interactions"); read back from the
  database rather than from the screen.
- Decision: agent work is a scripted mock clearly labelled, because no offline executor runs guided tasks in the
  studio on this build; the user side uses the real Approvals tab.
