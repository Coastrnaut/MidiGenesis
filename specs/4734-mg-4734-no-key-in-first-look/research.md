# Research: MG-4734

- **Decision**: a look has either no picked server (no key) or exactly one. **Rationale**: one rule in one place; a forgotten key source in
  a caller can't leak. **Alternatives**: removing the key source from the first look only in the callers (a new caller could bring it back);
  dropping keys from detection entirely (protected servers could not be used without typing model and limits).
- **Decision**: the pick is the button of the detected model on the AI settings page. **Rationale**: it exists, sits next to the sentence, and
  its press already means "this one". **Alternatives**: a new button (needs new words from the owner).
- **Decision**: with two servers that need a key, one is named by the rule in the spec. **Rationale**: a list is a new control; two protected
  servers on one computer are rare.
- **Decision**: the sentence is `detectStateText(TokenRequired)` followed by the address in brackets. **Rationale**: existing words only.
- Source for the 401 behaviour: LM Studio server settings, register S419 and S1040 (MG-589).
