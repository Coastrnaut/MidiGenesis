# Contract: when a consent counts

One rule for MG-4365, MG-4353 and MG-4337, for every way on which something goes to an AI. Every reader of a consent uses it; none has a rule of its
own.

**A consent counts for a send only when all four are true:**

1. **It is there.** It is stored or remembered, and can be read.
2. **It is for today's question.** Its text is the text that the program shows today (MG-4374, MG-4437; done).
3. **It is for this recipient.** Same provider, address and model; for Claude Code same version and model; for the Claude API also the same account
   (MG-4337): for the AI verbs, and for "Always allow" and "this session" as the default until the owner answers.
4. **Nothing took it back.** No withdrawal that covers it came after it (MG-4365).

Whatever can't be decided counts as "no", and the person is asked.

## What a withdrawal covers

| Button or command | Covers | Provider consent, "always" and "session" | AI verbs, per song | Claude Code, per song | Song batch | Mock, replay |
|---|---|---|---|---|---|---|
| **Revoke consent** | one provider, address, model | the same three | Claude: the same model | - | over the API: the same model | - |
| **Withdraw consent** | Claude Code | - | - | all | over Claude Code: all | - |
| **Revoke all**, `studio consent withdraw` | everything | all | all | all | all | all |

The person's answers about rights to imported material are no consents and are never covered.

## Which feature brings what

| Feature | Brings |
|---|---|
| MG-4365, first | condition 4, the record of withdrawals, the check before each send, the command `studio consent withdraw` |
| MG-4353, second | the messages, stopping what runs, a new yes that works at once |
| MG-4337, third | the account in condition 3, for every way with the Claude API |

A later kind of consent (MG-4440, a new way to an AI) joins this table before it is built.
