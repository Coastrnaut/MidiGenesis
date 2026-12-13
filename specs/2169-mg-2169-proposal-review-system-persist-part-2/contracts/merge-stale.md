# Contract: `studio proposals accept ID --base VERSION --merge-stale`

| Situation | Answer | Stored |
|-----------|--------|--------|
| `--base` is not a version of main | 7 `ws.service.stale` | refusal event |
| nothing changed since the proposal was made | as without the option, `stale_check.status` `not_needed` | one version |
| changed elsewhere only | 0, `stale_check.status` `passed` | one version, history text ends with "merged onto a newer version" |
| same note or item changed | 7 `ws.merge.conflicts` | refusal event |
| changed item is locked | 7 `ws.merge.locked` | refusal event |
| surroundings changed | 7 `ws.proposal.context_stale`, names what and the bars | refusal event |
| new clash between parts | 7 `ws.proposal.semantic`, names the clash and the bar | refusal event |
| proposal already decided | 7 `studio.proposals.not_staged` | nothing |

With `--dry-run` nothing is stored. The two new-check refusals are reported the same way; a conflict is shown in the staged report,
as without the option.

`Status checkStaleCandidate(base, candidate, head, merged)`: pure. `base` is the version the candidate was made on, `merged` the
three-way result. Range: from the first to the last changed note; the whole song when the candidate changes anything but notes
or added tracks, and then every track counts as read. Song metadata, the seed and a track's engine name are not music and
do not count.
