# Research: the brief part says where it saved a reply that was not used

Read in the code of this branch on 2026-12-22.

## D1: Where the path is lost

- **Finding**: both adapters fill `replyFile` in the result of a send. The dispatcher of the brief part hands only status and text to the core.
- **Decision**: the dispatcher notes `replyFile` in the panel as it passes the text on. The core stays as it is.
- **Alternatives**: a path in the core's result: it would be written into the record of the run, and with it a folder name of the person.

## D2: When the reply counts as not used

- **Decision**: after the core has judged the send: no brief, no kept result. The panel already has these four places for its message.

## D3: A stopped send of Claude Code

- **Finding**: MG-4067 saves a reply that was complete when the person stopped, but the adapter returns before it copies the path.
- **Decision**: copy the path first. The AI verbs panel ignores the path of a cancelled call, so nothing changes there.

## D4: A failed call without text in the result

- **Finding**: Claude Code can save a complete reply while its result has no text (a failure after the reply).
- **Decision**: a reply has arrived when there is text or a file.

## D5: "Never names a file that is not there"

- **Decision**: look for the file when the message is made, not only at the empty path. The button looks again when it is used.

## D6: Opening the folder

- **Decision**: the desktop service of Qt with the local path of the folder, as the record folder of the song factory. A test puts its own function there.
- **Not chosen**: selecting the file in the file manager needs a command of each system.
