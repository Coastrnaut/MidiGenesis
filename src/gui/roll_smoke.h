#pragma once
// MG-2329 --smoke-roll: proves that the piano roll draws in software. Opens the Edit page on a small built-in song held in
// memory, waits for a drawn frame and prints one line:
//   piano roll: software (OpenGL turned off at start), frames 1, contexts 0
// Returns 0 when the roll drew in software at least once within `timeoutMs`, else 1. It saves nothing and opens no song folder.
namespace mg::gui {

class MainWindow;

int runRollSmoke(MainWindow* window, int timeoutMs = 5000);

}  // namespace mg::gui
