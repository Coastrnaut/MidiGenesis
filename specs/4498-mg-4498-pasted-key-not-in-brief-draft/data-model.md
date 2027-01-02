# Data model

Nothing new is stored. States of the panel's draft: *kept* (no key-like text; handed to the checkpoint at each change) and *held* (key-like text; the last kept draft stays). A change decides the state each time.

The settings value `quickstart/draft` has the same two states: *kept* and *held*. A value that holds key-like text when the window reads it is written again with the mark in place of the key. The schema of the value is unchanged.
