# Contract: proposeFolderName (MG-1615)

- Input: any title text. Output: a folder name meeting data-model.md.
- For titles of at most 128 bytes the output equals the pre-MG-1615 output.
- Callers: the quick start (quickstart.cpp:270, quick_start_wizard.cpp) and the AI new-song window (ai_new_song_window.cpp:104).
