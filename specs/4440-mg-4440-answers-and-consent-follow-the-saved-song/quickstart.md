# How to check it

By program, from the slot root after a build (fake Claude Code and mock provider only):

    ctest --preset agent-ninja-release -R "^(backlog\.mg_4440\..*|test_stored_answers|test_saved_song_keeps_answers|core\.workspace_service_standalone|test_verb_reply_kept|test_simple_mode|test_verb_api_route_follows_limits|test_mg4146_ai_authorship|test_claude_cli_studio_route|private\.window\..*|private\.cli\.person)$"

By hand, with the fake program:

1. No song open. Create page, a sentence, Create. Allow Claude Code, send twice, apply the second song.
2. In the saved song: tab AI verbs, a change, Prepare, Send. The preview comes; the consent question doesn't.
3. **Stored answers of this song**: three rows. Read the first one. Open folder.
4. Close the song. Create again: the consent question comes.
5. In a song that was never sent, Edit > Private parts: "No earlier send of this song is recorded." In a song that an AI wrote before this feature: "The record of earlier sends can't be read."
