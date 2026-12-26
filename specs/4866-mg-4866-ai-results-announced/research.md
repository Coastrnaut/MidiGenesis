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

- **Decision**: the session has one function for a refusal. It sets the status, keeps the refusal's own words and raises a counter; the alert
  center announces those words when the counter has grown. A refused AI change isn't counted: the existing announcement for AI changes says
  it with the role, now at once. The list of first words stays for failures that aren't refusals.
- **Rationale**: the counter tells a second refusal with the same words from a mere refresh, and new wording can't be forgotten. Counting an
  AI change as well would speak twice.
- **Alternatives considered**: three more first words. A note in front of the text hides them again.

## D4: the cost limit in the status bar

- **Decision**: the transport of the AI panel for the Claude API tells the studio's connection after each send whether the spending journal
  refused it for lack of room (`journal.over_pot`, `journal.over_global`) or let it go. The status bar holds one yes or no beside the
  connection's state and adds "; AI panel: cost limit reached" to its text. The connection takes it back at the place where it drops the
  panel's session: another limit, price, model, connection or song. A late message of a dropped session is ignored.
- **Rationale**: the bar shows the connection of the composer. The AI panel can use the Claude API while a local model is connected and
  works; "paused, working offline" would be false. The panel announces the limit already, so a second announcement would repeat it.
- **Alternatives considered**: the existing "budget stop" state (first version of this feature): false for the connected AI, and nothing
  ended it. Reading the panel's status text would tie the state to words.

## D5: Alt+R

- **Decision**: the written panel keys change in the candidate decisions, the task queue and the generator browser. Underlined letters
  change where the button approves, releases, resumes or starts: Run page, batch window, run controls, energy curve.
- **Rationale**: a person who learned "Alt+R rejects" must not approve or repeat paid work with it. Refresh and field labels do no harm.
- **Alternatives considered**: another key for Reject in the inbox, which is the panel people use most.

## D6: "stored" after a failure

- **Decision**: the action window says whether a candidate was stored; the studio posts its sentence only then.
- **Extended on 2026-12-26**: the window has to know as well that no answer was refused, left unstored or unlisted. If one was, its own
  sentence says so and interrupts, and the studio's sentence is left out.

## D7: a pilot without all of its songs, and Stop between two steps

- **Decision**: the batch window counts the pilot songs that have no reply, no held reply and no checked song. With at least one, it says how
  many didn't arrive instead of calling the pilot done. Stop while no step runs writes the stop and says it.
- **Rationale**: Release spends money. "The pilot is done" after 0 songs invites to it.
- **Alternatives considered**: refusing Release. The person may want to go on after a fault that is over.

## D8: another program is in front

- **Decision**: when no window of the studio is active, the first visible window speaks for a hidden source.
- **Rationale**: a batch takes long; the person works elsewhere meanwhile.
- **Alternatives considered**: a desktop notification. It is a new permission and another feature.
