# Data model: MG-1569

**ListeningNote** (blob `mg.listening.note/1`, event `listening.note`): id (first event id), version (1..n), task, pairA (record hash or "" for the base), candidate (record hash, side B), revision (the candidate's stored revision), fromBar/toBar (optional, 1-based inclusive, from <= to), text (1-2000 bytes, `validatePersonText` with lines allowed), at.
**Links** (read): requests = MG-505 requests whose `listeningNote` is the id, oldest first; answers = their `child` when set, else the request's state; preferences = MG-504 records whose `listeningNote` is the id.
Rules: only the person writes; an edit is a new version with the same id; links follow the id, not the version.
