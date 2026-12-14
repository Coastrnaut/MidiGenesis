# Data model: MG-3576

**VariationBrowser state**: candidates (unchanged), `baseToken` (revision token when the list was set).

**Adoption** (`edit::ScopedProposal`): base, base token, result (base + changed tracks' notes), scope {changed track ids ascending, [0, last onset + 1)}.

States: fresh list -> (song edited) stale list; use on fresh -> one version by the person; use on stale -> refused, list kept.
