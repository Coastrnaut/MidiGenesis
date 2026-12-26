# Research

Read in the source at 322ae6cafd. Nothing was run.

## D1: one function for an announcement

- **Decision**: `announce(widget, level, text)` beside the alert center, which uses it too. When the widget isn't visible, the window in use
  is the source.
- **Rationale**: the AI panel, the send window and the batch window can be windows of their own; the status bar isn't in them.
- **Alternatives considered**: posting through the alert center. Each window would need a way to it, and it drops a text that repeats.

## D2: once per result

- **Decision**: a window announces after its result is complete, with the status line as it then stands.
- **Rationale**: some results write the status several times; announcing in the status setter would speak each step.
- **Alternatives considered**: announcing every status line. "Sending once to ..." and progress would interrupt all the time.

## D3: refusals of the composer session

- **Decision**: the session has one function for a refusal. It sets the status and raises a counter; the alert center announces when the
  counter has grown. The list of first words stays for failures that aren't refusals.
- **Rationale**: the counter tells a second refusal with the same words from a mere refresh, and new wording can't be forgotten.
- **Alternatives considered**: three more first words. A note in front of the text hides them again.

## D4: the cost limit in the status bar

- **Decision**: the transport of the AI panel for the Claude API tells the studio's connection when the spending journal refused a request
  for lack of room (`journal.over_pot`, `journal.over_global`). The connection sets the state that exists for this.
- **Rationale**: limits of the provider chain arrive as failures already and set the state. This way refuses before the chain is asked, so
  nothing arrived.
- **Alternatives considered**: reading the panel's status text. It would tie the state to words.

## D5: Alt+R

- **Decision**: the written panel keys change in the candidate decisions, the task queue and the generator browser. Underlined letters
  change where the button approves, releases, resumes or starts: Run page, batch window, run controls, energy curve.
- **Rationale**: a person who learned "Alt+R rejects" must not approve or repeat paid work with it. Refresh and field labels do no harm.
- **Alternatives considered**: another key for Reject in the inbox, which is the panel people use most.

## D6: "stored" after a failure

- **Decision**: the action window says whether a candidate was stored; the studio posts its sentence only then.
