# Contract: tempo and the stale rule (MG-4156)

Applies to whole-song proposals accepted with `studio proposals accept ID --base REVISION [--merge-stale] [--dry-run]` and
listed by `studio proposals check`. Extends MG-2169 (specs/2169-.../contracts/merge-stale.md) without editing it.

1. A tempo change of the song since the proposal's version is never a change around the proposal. With `--merge-stale`
   such a proposal is merged (`stale_check.status` `passed`) and the song keeps its tempo.
2. When the proposal and the song both changed the tempo, to different values: exit 7, `ws.merge.conflicts`, message
   `the song and the proposal both changed the tempo (the song <A> bpm, the proposal <B> bpm); to keep the song's tempo, accept the proposal on the newest version of the song; to take the proposal's, set the song to that tempo first and accept again;
   review the current song; nothing was changed`; one refusal event; the proposal stays staged; nothing else stored.
   `studio proposals check` lists it as `conflict` with the same code.
3. A metre change around the proposal: exit 7, `ws.proposal.context_stale`, the message names `meter` and its bars and
   never the tempo.
4. Without `--merge-stale`, when the merge's common version is not the head: the accept behaves as before, and the answer
   has `stale_check` {`status`: `skipped`, `proposal_base`, `head`, `note`}. Without a moved head: no `stale_check`.
5. Exit codes and every other message are unchanged.
