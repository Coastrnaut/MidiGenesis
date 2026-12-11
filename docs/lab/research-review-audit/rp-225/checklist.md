# RP-225 readability checklist (one copy per changed script)

Answer each check yes or no by reading the script. A changed script passes when every answer is yes.

1. **Header.** Does the file start with a comment or docstring saying, in plain English, what it does, what it reads,
   what it writes and the exact command to run it (with `python -I`)?
2. **Plain names.** Do variables and functions have whole-word names (for example `song_count`, not `sc` or `n2`),
   except loop counters and well-known names such as `i` and `path`?
3. **Short functions.** Is every function at most 50 lines long?
4. **Few decisions per function.** Does every function have fewer than 15 decision points (if, loop, try, with,
   except, each extra and/or operand, inline if-else, comprehension clause)?
5. **No clever one-liners.** Is every line readable on its own: no nested comprehensions, no chained inline if-else,
   no lambda doing real work?
6. **No unexplained regex.** Is the regular-expression module unused, or does each use have a comment saying in words
   what it matches, with one example that matches and one that does not? (Replacing it is RP-227's job.)
7. **Comments say why.** Do comments explain intent and rules (what the numbers mean, why a case is skipped), not
   repeat the code?
8. **Standard library only.** Are all imports from Python's standard library or from the same folder?
9. **Runs isolated.** Does the script run with `python -I` from any folder, with paths given as arguments?
10. **Same output.** On its fixture or planted input, are the outputs (files and printed text) byte-identical before
    and after the change?
