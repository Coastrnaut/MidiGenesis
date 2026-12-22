# Contract: key-ring connect

- `ProviderSettings::keyRingLabel` non-empty: the connect key comes only from the key-ring vault under that label
  (`makeKeyRingCredentialSource`); the key-file loader is never called; key-file accounts are not loaded.
- Label set but the vault has no key: refused before any request, `connect.ring_key_missing`, naming the label only.
  No fallback to the key file, the Credential Manager key or another label.
- Label that fails `validateKeyLabel`: refused before any request, `connect.ring_label_invalid` (the label is not
  echoed; only its length). Same no-fallback rule.
- Label empty or missing: today's precedence (explicit selection > first key-file account > Credential Manager).
- `keySourceName(KeySource::KeyRing)` = "key-ring". Records name the label and model ids only.
