# Quickstart: MG-4046

Build `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "^(test_verb_reply_kept|test_proof_e_gui)"
```

Every AI is a stand-in; nothing is sent, and no window of the system opens.

Planted faults, taken back afterwards:

1. The location is left out of the message: `briefReplyIsNamed` fails.
2. The path is shown without a look at the file: `savedReplyThatIsGone` fails.
3. A reply without a file is passed over in silence: `unsavedBriefReply` fails.

The results go to `evidence/results.md`.
