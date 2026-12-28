# Quickstart

Build as usual, then:

```bash
ctest --preset windows-msvc-release -R "^test_mg5266_waiting_edit_proposals$" --output-on-failure
```

Expected: passed. To see the fault, build `20479b7e12` plus the test file with `-fsanitize=address` (Clang or GCC) and run the
same test: it stops with "heap-use-after-free" and names `MainWindow::generateFromExtension` or `DevelopIdeaPanel::answerMotif`.
The kept red run is `red-20479b7e12.txt`.
