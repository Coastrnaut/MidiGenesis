# Research: MG-1620

- Decision: refuse whole, no trimming. Rationale: the ledger says refused; trimming would silently lose hidden-track choices. Alternative:
  drop the oldest hidden tracks (rejected: a silent change).
- Decision: one message function in the Qt-free shell module. Rationale: the text becomes testable without Qt and both studio paths share
  it. Alternative: test through the GUI only (rejected: GUI tests belong to the studio window slot and are slower).
