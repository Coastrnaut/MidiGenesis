# Research: MG-3521


- **R1, what exists**: `generator.apply` changes bars of a part that is there; the track manager adds an empty part. Nothing writes a new one.
- **R2, why section by section?** The engines take a range of bars; energy and locks belong to sections.
- **R3, storing**: `ws::saveCandidate` keeps a candidate on a branch of its own, as the assistants do; `studio proposals` lists, accepts and rejects it. No second way of accepting is made.
