# MG-370 Pause and resume: research notes

Round 3 research note for pause and resume. One new source (S684) and one registered source (S680) inform MG-370.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S684 | Garcia-Molina and Salem, Sagas (SIGMOD 1987) | Abstract, sections 1-2 (pages 249-250) | A long-lived transaction can be written as a sequence of sub-transactions that commit individually; the system guarantees either all of them complete or a partial execution is amended - it is not silently repeated. | Tasks are the committed sub-steps of a session; pausing waits for the running step to commit, and resuming continues forward from the committed state without re-running completed steps. | Abort running steps on pause (rejected: loses work and leaves unknown charges). | `test_pause_resume` resume keeps histories; `core.pause_resume` |
| S680 | Horvitz, Principles of Mixed-Initiative User Interfaces (CHI 1999) | Critical factor 6 | Users need efficient direct invocation and termination of automated services. | Pause takes effect immediately for new work (no starts, pending jobs cancelled). | Pause only between stages (rejected: too coarse). | `test_pause_resume` start refusal |

Decisions without an external source:

- Unknown and incomplete requests are never resent by resume; they stay MG-341 decisions (autocreator.md section 6:
  explicit retry authorization, no hidden duplicate charges).
- Only pages 1-2 of S684 were read; compensation and save-point recovery details later in the paper are not relied on.

Limitations:

- Automated tests with scripted fixtures; the GUI Resume dialog is a later feature.
