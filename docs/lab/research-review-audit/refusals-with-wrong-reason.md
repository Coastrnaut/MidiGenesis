# Refusals that name the wrong reason (group R83, 2026-12-23)

Status: plan, committed before any trial was run.

## Question

Where does the program refuse an input and give a reason that is not the real one? A person or an assistant that believes the
message then repairs the wrong thing. The known example: `studio theory check --notes FILE` answers "invalid or missing field: meter"
for a list whose metre is there and right; only 4/4 is read.

## Method (fixed before the results)

- **Source.** Read at main c5a5429958. The program is `MidiGenesis-tmp/studio-5a4c65af3e/bin`; `src` and `include` are equal in both commits.
- **Search.** The messages of the theory checkers, the MGL and chart readers, MIDI import, workspace import and the evaluation inputs. Looked for:
  one message with several causes; "invalid or missing", "could not", "unknown", "not found" for something that is there but not supported;
  advice that names an option, a command or a field that does not exist or does not help.
- **Trials.** About 30 inputs written by hand, one refusal each. Each is run twice. Beside each stands a repaired input: what the message asks for (does it help?)
  and what the code asks for (it must pass). Offline, own consent file, no window, a time limit for each call.
- **Three lists.**
  *Wrong reason*: the message states something untrue about the input, or its advice cannot work.
  *Right but no help*: what it says is true, but it does not say what to change, or several causes share the text.
  *Good*: the message is true and following it repairs the input.
- **Check of the method.** The known example must come out as *wrong reason*. A plain mistake (a bar number past the end) must come out as *good*.
- The verdict is a person's reading of the message against the code, not a count by a script.
