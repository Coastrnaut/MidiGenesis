# How to check it

By program, from the slot root after a build (no provider):

    ctest --preset agent-ninja-release -R "^(backlog\.mg_5220\..*|backlog\.mg_4387\..*)$"

By hand:

1. A song with an AI session on a draft branch. Type a plan on that branch, wait 10 seconds, go to main.
2. Let the session store a result. End the studio in the task manager.
3. Open the song, go to the draft branch: the plan is in the editor.
4. Apply a plan, change a note, close, open: the line under the editor doesn't say "draft".
