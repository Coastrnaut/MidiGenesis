# MG-486 Consent gate: research notes

Round 3 research note. The source is registered in docs/lab/engineering/research/sources.json and source-register.md (S435). It was
read live on 2026-11-30 as a read-only page fetch, and its claims are paraphrased. The MG-171 consent research
(specs/171-*/research.md) remains the basis for consent before any contact.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S435 | ICO, How should we obtain, record and manage consent? | Granular and specific consent; recording; withdrawing; refreshing | Consent must be specific to each purpose. It cannot be assumed from silence or defaults, and it should be recorded. Withdrawing it must be as easy as giving it, and processing stops promptly. Refreshing consent means asking again. | One rule for every provider path, including status checks and model listing. Revocation permanently closes the affected chain. Resuming never grants, widens or restores consent. The loopback exemption is a visible setting, not a hidden special case. | Exempt status checks (rejected: they still contact the destination); let a re-grant reopen running chains (rejected: work could resume after a revoke without notice); always require loopback consent (rejected for now: changes the MG-171 default without an owner decision). | `test_consent_gate`: all entry points 0 connections, model listing, revoke then re-grant, restart, policy round trip; `test_consent_policy` rule table. |

Limitations: S435 is UK regulator guidance on processing personal data. Here it is a design reference only, and no
legal compliance claim is made. The loopback default stays "exempt" (MG-171). Local servers can still forward data
elsewhere, and the "require" setting is the user's way to guard against that. MidiGenesis cannot inspect what a local
server does.
