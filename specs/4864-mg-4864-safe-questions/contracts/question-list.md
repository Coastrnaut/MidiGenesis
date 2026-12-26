# Contract: question boxes

1. A question that can send, spend, allow, delete or stop paid work presets the answer that does none of these. Escape and the close
   button give the same answer.
2. A question whose first answer keeps the person's work may preset that answer. Escape changes nothing.
3. A new question box in the program needs a row in the list of `test_safe_questions`; without it the test fails and names the file
   and the title.
4. Removing a Claude key in the keys window asks: "Remove key <label> and its stored secret? Its spend stays in the ledger." with
   "Remove the key" and "Keep the key" (preset). After "Keep the key" the status reads "Key <label> was not removed."
5. A held decision key in the approval inbox or the candidate decisions decides one item.
