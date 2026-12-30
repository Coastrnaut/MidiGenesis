# Data model: MG-5327

Nothing is stored. The judged name has the option it was given with, its path, and one of three results:

| Result | When |
|---|---|
| allowed | none of the two below, also when there is no such file, or when it can't be read |
| ending of a song file | the name ends in `.mgproj`, `.mgl` or `.mgchart`, any case |
| holds a project | an existing regular file (or a link to one) whose first line begins with `{` and names `midigenesis.project` within 512 bytes |
