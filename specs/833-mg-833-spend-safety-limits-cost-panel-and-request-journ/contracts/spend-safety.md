# Contract: spend safety on the studio AI paths (MG-833)

1. Composer session chain and AI song flow chain carry the budget layer with the Provider Studio limits (stricter of
   each with derived limits) and the price row; rate-limit retries 0. A request over a limit is refused before the
   adapter is called (existing budget failure codes).
2. With a song workspace attached, both chains carry `persistent_budget` bound to the window's budget period; every
   attempt is reserved and marked dispatched before the adapter is called and settled after it.
3. A ledger write failure before sending refuses the request with `budget.persistent_unavailable` ("nothing was
   sent"). A settle failure leaves the attempt dispatched.
4. Attaching a writable song workspace marks every reserved or dispatched attempt of the studio's `studio ...` periods
   uncertain (charged at its reservation); other periods (request-journal intents) are untouched. Nothing is sent or
   resent.
5. `askProvider` sets the request role to the provenance role when the request has none; the ledger row records it.
6. The composer session does not start provider work while saving fails; status names the save failure.
7. The Cost and tokens panel shows every recorded attempt; with none it says no AI budget or request is recorded (never
   "Nothing has been spent").
8. No new failure codes or exit codes.
