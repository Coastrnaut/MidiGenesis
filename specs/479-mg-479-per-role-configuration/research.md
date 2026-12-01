# Research: MG-479 Per-role configuration

## No global default override surprise

- Decision: a role configuration changes only that role in this song; the per-user default, other roles and existing
  tasks stay as they are until the person applies the configuration to a session, and the preview says so.
- Rationale: S864 (Nielsen, The Power of Defaults): people mostly keep defaults, so defaults must be chosen carefully
  and changes to them carry weight; S311 (reused; HAX G17 provide global controls, G18 notify users about changes).
- Alternatives: writing the per-user routing table (rejected: changes every song); applying immediately to all tasks
  (rejected: surprise reassignment of work in progress).

## Consent

- Decision: reuse the MG-486 rule; the person's confirmation is required for every save and apply that would let a role
  send music to a provider needing consent.

## Model choice

- Decision: a model is chosen by choosing a provider profile (one exact provider and model, MG-483).
- Alternative: a free model field (rejected: a profile id is derived from its model; a different model is a different
  profile).

## Storage

- Decision: append-only `role.config` events per role; no migration; profile references only.
