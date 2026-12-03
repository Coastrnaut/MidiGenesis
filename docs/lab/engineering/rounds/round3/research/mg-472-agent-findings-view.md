# MG-472 Agent findings view: research notes

Round 3 research note. Two new sources (S850, S851) and two registered sources (S310, S744) inform MG-472; all are
recorded in docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S850 | Google PAIR, People + AI Guidebook: Explainability + Trust | Manage influence on user decisions; Help users calibrate their trust | Show confidence only when it informs decisions; categorical levels need defined cut-offs; admit data gaps. | Severity only as recorded, as words with fixed cut-offs; "severity not recorded" otherwise. | Numeric only (rejected); derived severity (rejected: invented). | `core.agent_findings` levels; panel severity words |
| S851 | Visual Studio Code docs: Errors & warnings | Errors & warnings | Problems shown at their location, listed in one panel, stepped through by keyboard. | One findings list, each entry a jump target activated by keyboard or pointer. | Text locations only (rejected). | `core.agent_findings` target oracle; panel Enter and double-click |
| S744 | Fowler, Event Sourcing | How it Works | State is rebuilt from stored events, not recomputed. | Persist critic reports as append-only records so severity survives restart; the view reads records only. | Recompute on view (rejected: the song may have changed). | `core.agent_findings` (records equal view) |
| S310 | Amershi et al., Guidelines for Human-AI Interaction | G11 make clear why the system did what it did | Explanations help people judge AI output. | Each finding shows explanation, location and metric caveats. | Findings without caveats (rejected). | `core.agent_findings` caveats |

Decisions without an external source:

- Three durable sources only: critic findings records (new), rationale findings (MG-455) and critique round citations
  (MG-374). Specialist findings that were never stored are not shown.
- Caveats are the metric registry's own fields (direction, kind, advisory range, unknown conditions) plus the MG-374
  measurement basis sentence; stated findings carry "Stated by the result itself; not a measurement and not the
  model's reasoning."
- Targets are resolved on the head of the session's branch; a cited note that is gone is listed as missing.

Limitations:

- Nothing in the session runner records critic reports automatically yet (seam for the lead); fixtures record them.
- No real provider result was inspected; fixtures are scripted mocks, labelled as such.
- No screen-reader session or human walkthrough was performed.
