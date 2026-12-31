# How to check it

    ctest --preset agent-ninja-release -R "^(test_prompt_history_panel|test_prompt_history_sqlite)$"

By hand, offline: write a request with an unusual word, press **Plan song**, save the plan, open the **History** tab and press **Delete words**. The question and the line below the list name the places; the saved plan still
holds the word.
