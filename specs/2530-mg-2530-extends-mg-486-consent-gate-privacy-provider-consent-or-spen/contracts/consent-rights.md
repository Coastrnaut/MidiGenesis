# Contract: rights statement in a provider consent grant (MG-2530)

Store `mg.consent.store/1`, provider grant, new optional key (after the existing keys):

    "rights": "send-rights-v1"

- Written only when the person confirmed rights for imported material while granting; absent otherwise (files without
  it are byte-identical to the predecessor).
- Unknown or older values do not cover imported material.
- Gate refusal for imported material without a covering grant: failure kind `consent_required`, code
  `consent.rights_required`, message "you have not confirmed you may send this imported material to <destination>;
  nothing was sent".
