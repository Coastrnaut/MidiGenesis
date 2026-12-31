# Contract: the account beside the AI, the question and the refusals

Words 621 to 625 of closeout/words-u5.md; they need the owner's yes.

1. Beside the AI: "Account: {name}." Without a readable account: "Account: can't be determined."
2. The question, Yes and No, No preset, Esc is No:
   "Another Claude account would pay. / Before: {name} / Now: {name} / Go on with the account of now? Nothing is sent before you choose Yes."
   The same name twice: "Now: {name}, with another key". An account that only the song knows of is named when an account of now fits, otherwise: "Before: the account that this plan was approved with" or "the
   account that this run went on with". No mark: "Before: not known".
3. After a No, or when the account changed while the question was open, or can't be determined now: "Nothing was started or sent: ..." with the
   reason. A paid answer or a run that exists is kept.
4. Refusal of a single request, code `ai.account_changed`: "another Claude account would pay than the one you agreed to; nothing was sent".
5. A run that met another account ends as cancelled and says so; it is resumable as any cancelled run.
