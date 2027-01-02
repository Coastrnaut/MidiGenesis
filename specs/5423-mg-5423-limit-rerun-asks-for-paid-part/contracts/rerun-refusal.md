# Contract: refusal of a rerun with a paid part (MG-5423)

## Refusal

- Exit code 2, error code `factory.rerun_paid_part`, the usual one-line JSON on the error output.
- After N answers: "cell 2 was stopped by the weekly usage limit after 1 answer had come. That answer is already paid for (or counted against your allowance). Nothing was sent
  now." With more: "after 3 answers had come. Those answers are already paid for (or counted against your allowance)."
- Before "Nothing was sent now.", only when text was kept: "Their text is incomplete: reply-1.txt, reply-3.txt in cells/002/attempt-1." (one answer: "Its text is incomplete: ...")
- Not known: "cell 2 was stopped by the weekly usage limit, and it can't be read whether an answer had come before. A part of this song may already have been paid for (or counted
  against your allowance). Nothing was sent now. Check the account first."
- The command adds: "To send the song again and pay again, add --pay-again." (the sentence of MG-1373).
- The studio shows the message without that sentence and reads the folder again; the next press of **Rerun this cell** asks its question.

## Order of the refusals

As in MG-4409; `factory.rerun_paid_part` stands where `factory.rerun_uncertain` stands. A song gets one of the two, never both.

## Dry run

The line of MG-4409: "cell N may already have been paid for: the real start needs --pay-again".

## Event line

`<time>	paid_part_accepted	<cell>	<stopped try>	<state of that try>	attempt <new try>`
