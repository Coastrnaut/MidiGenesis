# IDEA-4980 check (pin f91f77541; both files identical at origin/main ea5a4c24f)

Yes: the Studio 2.0 File menu is one QMenu.

- Construction: src/gui/mainwindow.cpp:710 `auto* file = menuBar()->addMenu(tr("&File"));` (the only `&File` addMenu in src/gui).
- MainWindow creates the shell with itself as window: src/gui/mainwindow.cpp:685 `shell_ = new StudioShell(this);`, src/gui/studio_shell.cpp:177 (`w_(window)`).
- The shell looks the menu up by title instead of building one: src/gui/studio_shell.cpp:145-149 `menuTitled` (first menu-bar menu whose title without `&` equals the text), used at 1411 `menuTitled(w_, "File")`; actions are added with `shellAction` (151-155, `menu->addAction`).
- Into that same QMenu: mainwindow.cpp:718 `Im&port MIDI...` and :754 `&Restore Backup as New Workspace...`; studio_shell.cpp:1423 `Sta&rt screen...` and :1429 `Com&pose with AI` (re-inserted before New song at 1426 and 1432).
- So Alt+F then P matches Import MIDI and Compose with AI, and Alt+F then R matches Restore Backup and Start screen.
