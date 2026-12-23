# Contract: keeping an AI verb reply (MG-4133)

- Store: `candidate.unchanged` "this candidate changes nothing in the song; nothing was changed" only for a result equal
  to its base except the id counter (MG-4132 contract).
- Panel, kept: preview note "Kept as candidate <id12> (changes: <kinds>)"; Apply follows the preview's rules.
- Panel, not kept: preview kept with "Not kept (<code>): <reason>"; Apply off; Cancel on; status "The result could not be
  kept (<code>): <reason>. The song is unchanged; nothing is sent again."; outcome "refused" with the code.
