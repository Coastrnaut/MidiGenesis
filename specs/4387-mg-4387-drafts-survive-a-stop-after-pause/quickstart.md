# How to check it

By program, from the slot root after a build (no provider):

    ctest --preset agent-ninja-release -R "^(backlog\.mg_4387\..*|backlog\.mg4405\..*|.*pause_resume.*|.*session_controls.*|.*save_and_close.*|.*checkpoint.*|.*mg4350.*)$"

By hand:

1. A song with a brief and a chosen provider and an AI session (offline). Run controls: Start, Pause.
2. End the studio in the task manager. Open the song: brief and provider are there.
3. Pause, show another branch, come back: brief and provider are there.
4. The same with Pause, a changed note, "Save and close" and Cancel at the closing question.
5. A song that an older version paused and that was then stopped in the task manager: the text is there.
