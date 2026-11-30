# Research: MG-310 User mental model

## R1 Ground terms in familiar models (S384, S380)
- Decision: prefer words users already know from documents and DAWs (song, version, draft, undo), one label per concept, and explain new concepts (role, proposal, candidate) in one sentence each.
- Rationale: mental models come from other products and resist change (S384); match the users' language and keep consistency (S380 heuristics 2 and 4).
- Alternatives: technical terms from the storage design (revision token, branch head, attempt) as labels — rejected for the UI; "revision" kept because the header must show a durable revision, defined plainly.

## R2 AI material is explicitly not yet accepted (S327, S310)
- Decision: separate "candidate" (any generated result kept) from "proposal" (a candidate offered for your review, with compare/accept/reject) and "alternative" (a kept option you can audition), and "draft" (not yet accepted) from "accepted".
- Rationale: co-creation users benefit from multiple alternatives and steering, and can be overwhelmed by unscoped output (S327); human-AI guidelines require making clear what the system did and enabling correction (S310).

## R3 Today's labels (source at e637254)
- "Composer session", "Composer workbench", "Variations", "Make variations", "Jobs", "Models", "Provider studio", "Quality", "Evaluation", "Library", "MGL plan", "Generators", window title " *" dirty marker, status bar "Ready. Offline algorithmic engine; no network used.", recovery prompt "A recovery journal was found...". Mapping to Studio 2.0 labels is in the glossary; verify against the MG-302 inventory when merged.

## R4 Checker design
- Decision: Avoid fields are the single synonym source; scan label contexts only, to allow ordinary prose and quotations of today's labels.
- Alternatives: global ban of words in all prose (false positives in research notes and quotes); spell-checker dictionaries (not available offline).
