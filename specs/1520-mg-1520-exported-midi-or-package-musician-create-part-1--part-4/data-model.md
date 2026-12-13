# Data model: midi-export creates its folder

| Item | Rule |
|---|---|
| Missing folders | every part of `--dir` that does not exist when the writing starts |
| Made folders | the missing ones that this export made; removed on failure if empty |
