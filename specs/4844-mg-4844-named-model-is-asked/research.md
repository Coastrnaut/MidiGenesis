# Research: MG-4844

1. **Where to compare** — Decision: in the window at the press, and in the connection before its consent question. Rationale: the window can show the new
   name; the connection is the last step that every action passes. Alternatives: only the connection (the action would already be recorded for the old
   model, and an imported song's question would name it); a modal window (the person listens to the song while the window is open).
2. **What to compare** — Decision: the model id and the provider profile id. Rationale: the profile id is made from the provider, address and
   model settings (`profileFromSettings`), so another address counts too. Alternative: the model id alone misses a change of the server.
3. **The one-time cloud offer** — Decision: compare the stored settings (`peek`), not the route of this request. Rationale: an accepted offer changes the
   route of one request, not the settings, and its own question named the recipient. Alternative: comparing the route would break MG-1291.
4. **Settings changed by another window or program** — Decision: when the connection finds a difference it binds the actions anew before it refuses.
   Rationale: the window then finds the new model in the same press and shows it.
5. **The Write panel** — Decision: compare the name of the AI that the panel shows now with the one the request was prepared for, at Send. Rationale: the
   API route refuses after its own settings change (MG-4106) but not when the person chooses Claude Code beside it. Alternative: always comparing the
   objects would replace the texts of MG-4106 without need.
