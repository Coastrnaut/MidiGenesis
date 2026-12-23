# Research: recovery counts a record without its line break

Read in the code of 9562ff2ffb on 2026-12-22.

## D1: Where the record is lost

- **Finding**: `src/core/project.cpp:303` computes the check sum only when a line break or the end of the file follows the song. 75a9a7c130 (MG-3913)
  added this to save time; before it the check sum was always computed.
- **Decision**: drop the condition.

## D2: What bounds the work

- **Finding**: without any condition, n false headers that each claim the rest of the file cost n check sums over the file. The condition of MG-3913
  does not prevent this either: the end of the file is one of the two places it allows.
- **Finding**: a song is written without line breaks (`Json::dump()` without indentation; a line break in a text becomes `\n` in two characters), and
  this has been so since the first commit of this file (e452217092).
- **Decision**: the song must end at or before the next line break. A header ends with a line break too, so each line break belongs to one header at
  most, and each line is checked once.
- **Not chosen**: a limit on the number of check sums. It would leave a whole record out in some file.

## D3: Several header texts on one line

- **Finding**: today every one of them looks for the line break again, so a long line with many of them costs the square of its length.
- **Decision**: a header text is a header only when its line break comes before the next header text.

## D4: Where the search goes on

- **Decision**: at the end of the song. The next header may start there (the lost line break). One character further would miss it.
- **Decision**: only place and length of the newest record are kept until the end; the song is copied once.

## D5: How a person gets there

- The question at the start of the studio (`MainWindow::checkRecovery`), and `import --journal` of the workspace command line. Both use this function.
