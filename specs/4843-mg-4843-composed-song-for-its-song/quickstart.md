# Quickstart: MG-4843

Run: `ctest -R "^backlog\.mg_4843\."` and `ctest -R test_song_not_replaced`.

| Test | Shows |
|---|---|
| `another_folder` | the other folder gets no version; the kept song names the first one and can be used |
| `another_project` | the project file, its name and its unsaved state stay; Use asks first |
| `new_song` | the new song stays |
| `another_branch` | neither branch gets a version |
| `an_edit` | the edit stays |
| `unchanged_song` | placed as before, also after a save under a name |
| `classic_layout` | the status line and the menu entry |
| `same_song_opened_again` | away and back before the end: the text says that the song was opened again |
| `compose_ends_during_a_run` | the session goes on and sends its next request; the kept song can be used after it |

Planted fault: the comparison always says "same" (today's behaviour): all but `unchanged_song` turn red.
