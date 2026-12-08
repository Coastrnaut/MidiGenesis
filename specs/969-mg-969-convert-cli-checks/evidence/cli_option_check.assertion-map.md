old: tests/scripts/cli_option_check.py assertions: 80 new: tests/scripts/cli_option_check.cpp
guard: old=if(Python3_EXECUTABLE) (tests/cli/CMakeLists.txt, legacy names) and if(Python3_EXECUTABLE) inside the Qt block (tests/workspace_cli.cmake, ws names) new=none (legacy) and the Qt block only (ws)

Counting rule (research R6): one site per `check(` call (9: lines 45, 47, 49, 51, 52 in `refused`, 57 in `ok`, 124,
126, 160), plus each planted list entry and each direct `refused(...)` / `ok(...)` call (71): the 17 legacy
needs-value entries, the 3 direct and 15 listed legacy unknown cases, the 5 legacy `ok` calls, the 2 direct and 12
listed ws needs-value cases, the 14 ws unknown entries and the 3 ws `ok` calls. Each entry keeps its arguments, needle
and hint and carries its own id in the new table (a failed check of that case also records the case id). The four
CTest names run the same program with the same mode arguments (`legacy|ws needs-value|unknown`). Subject: the option
tables of the real `midigenesis` and `midigenesis_ws` (processes only, run in WORK_DIR with a 300 s timeout per call);
file hashes use the test-only sha256.

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 45 | "'%s' exits 2 (got %d; stdout %r; stderr %r)" | exit | OPT-001 | exact |
| 47 | "'%s' names the option: %r not in output %r" | named | OPT-002 | exact |
| 49 | "'%s' suggests %s: output %r" (when a hint is given) | hint | OPT-003 | exact |
| 51 | "'%s' wrote nothing (changed: ...)" (every file under WORK_DIR hashed before and after) | nothing | OPT-004 | equivalent |
| 52 | "'%s' left no file named 'true'" | nothing | OPT-005 | exact |
| 57 | "%s: '%s' exits 0 (got %d; stderr %r)" | ok | OPT-006 | exact |
| 64 | ok: fixture song (generate --preset progressive_trance --seed 3) | ok | OPT-LOK-0 | exact |
| 67 | needs-value entry ["generate", "--preset", "progressive_trance", "--out"] -> option --out needs a value | named | OPT-LNV-01 | exact |
| 68 | needs-value entry ["generate", "--out", str(work / "x.mid"), "--title"] -> option --title needs a value | named | OPT-LNV-02 | exact |
| 69 | needs-value entry ["generate", "--title", "--out", str(work / "x.mid")] -> option --title needs a value | named | OPT-LNV-03 | exact |
| 70 | needs-value entry ["generate", "--seed", "--out", str(work / "x.mid")] -> option --seed needs a value | named | OPT-LNV-04 | exact |
| 71 | needs-value entry ["analyze", proj, "--weights"] -> option --weights needs a value | named | OPT-LNV-05 | exact |
| 72 | needs-value entry ["render", proj, "--out"] -> option --out needs a value | named | OPT-LNV-06 | exact |
| 73 | needs-value entry ["export", proj, "--dir", str(work / "b"), "--name"] -> option --name needs a value | named | OPT-LNV-07 | exact |
| 74 | needs-value entry ["export", proj, "--dir"] -> option --dir needs a value | named | OPT-LNV-08 | exact |
| 75 | needs-value entry ["av", proj, "--dir", str(work / "av"), "--fps"] -> option --fps needs a value | named | OPT-LNV-09 | exact |
| 76 | needs-value entry ["midi-export", proj, "--dir"] -> option --dir needs a value | named | OPT-LNV-10 | exact |
| 77 | needs-value entry ["batch", "cfg.json", "--dir"] -> option --dir needs a value | named | OPT-LNV-11 | exact |
| 78 | needs-value entry ["campaign", "--resume"] -> option --resume needs a value | named | OPT-LNV-12 | exact |
| 79 | needs-value entry ["campaign", "c.json", "--dir", str(work / "c"), "--max-jobs"] -> option --max-jobs needs a value | named | OPT-LNV-13 | exact |
| 80 | needs-value entry ["aliases", "--resolve"] -> option --resolve needs a value | named | OPT-LNV-14 | exact |
| 81 | needs-value entry ["strategies", "--search"] -> option --search needs a value | named | OPT-LNV-15 | exact |
| 82 | needs-value entry ["preview", "melody.motif_sequence", "--seed"] -> option --seed needs a value | named | OPT-LNV-16 | exact |
| 83 | needs-value entry ["pipeline", "p.json", "--project"] -> option --project needs a value | named | OPT-LNV-17 | exact |
| 87 | refused: generate ... --tempoo 200 -> "unknown option --tempoo for generate", hint --tempo | hint | OPT-LUN-01 | exact |
| 89 | refused: generate ... --sed 7 -> "unknown option --sed", hint --seed | hint | OPT-LUN-02 | exact |
| 91 | refused: generate ... --strict true -> "generate takes no file argument" | named | OPT-LUN-03 | exact |
| 94 | unknown entry ["catalog", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-LUN-04 | exact |
| 95 | unknown entry ["presets", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-LUN-05 | exact |
| 96 | unknown entry ["validate", song, "--bogus"] -> unknown option --bogus, hint None | hint | OPT-LUN-06 | exact |
| 97 | unknown entry ["analyze", proj, "--weight", "pop"] -> unknown option --weight, hint "--weights" | hint | OPT-LUN-07 | exact |
| 98 | unknown entry ["render", proj, "--outt", str(work / "r.wav")] -> unknown option --outt, hint "--out" | hint | OPT-LUN-08 | exact |
| 99 | unknown entry ["export", proj, "--dir", str(work / "b"), "--no-audo"] -> unknown option --no-audo, hint "--no-audio" | hint | OPT-LUN-09 | exact |
| 100 | unknown entry ["av", proj, "--dir", str(work / "av"), "--fsp", "30"] -> unknown option --fsp, hint "--fps" | hint | OPT-LUN-10 | exact |
| 101 | unknown entry ["midi-export", proj, "--dir", str(work / "m"), "--exclude-mute"] -> unknown option --exclude-mute, hint "--exclude-muted" | hint | OPT-LUN-11 | exact |
| 102 | unknown entry ["batch", "cfg.json", "--dir", str(work / "b"), "--bogus"] -> unknown option --bogus, hint None | hint | OPT-LUN-12 | exact |
| 103 | unknown entry ["campaign", "c.json", "--dir", str(work / "c"), "--max-job", "2"] -> unknown option --max-job, hint "--max-jobs" | hint | OPT-LUN-13 | exact |
| 104 | unknown entry ["reproduce", "g.json", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-LUN-14 | exact |
| 105 | unknown entry ["aliases", "--reslove", "pop"] -> unknown option --reslove, hint "--resolve" | hint | OPT-LUN-15 | exact |
| 106 | unknown entry ["strategies", "--serch", "arp"] -> unknown option --serch, hint "--search" | hint | OPT-LUN-16 | exact |
| 107 | unknown entry ["preview", "melody.motif_sequence", "--bar", "4"] -> unknown option --bar, hint "--bars" | hint | OPT-LUN-17 | exact |
| 108 | unknown entry ["pipeline", "p.json", "--jsn"] -> unknown option --jsn, hint "--json" | hint | OPT-LUN-18 | exact |
| 112 | ok: flag before the file | ok | OPT-LOK-1 | exact |
| 113 | ok: flag after the file | ok | OPT-LOK-2 | exact |
| 114 | ok: aliases --resolve | ok | OPT-LOK-3 | exact |
| 115 | ok: strategies flag and value | ok | OPT-LOK-4 | exact |
| 120 | ok: fixture workspace (create w1 --title) | ok | OPT-WOK-0 | exact |
| 123 | refused: create w2 --title -> option --title needs a value | named | OPT-WNV-01 | exact |
| 124 | "create without a title value made no directory" | nothing | OPT-007 | exact |
| 125 | refused: create w3 --title --json -> option --title needs a value | named | OPT-WNV-02 | exact |
| 126 | "create --title --json made no directory" | nothing | OPT-008 | exact |
| 128 | needs-value entry ["export", w, "--out"] -> option --out needs a value | named | OPT-WNV-03 | exact |
| 129 | needs-value entry ["export", w, "--out", str(work / "e.mid"), "--branch"] -> option --branch needs a value | named | OPT-WNV-04 | exact |
| 130 | needs-value entry ["history", w, "--limit"] -> option --limit needs a value | named | OPT-WNV-05 | exact |
| 131 | needs-value entry ["health", w, "--min-free-mb"] -> option --min-free-mb needs a value | named | OPT-WNV-06 | exact |
| 132 | needs-value entry ["import", "x.mid", "--into"] -> option --into needs a value | named | OPT-WNV-07 | exact |
| 133 | needs-value entry ["command", w, "--request"] -> option --request needs a value | named | OPT-WNV-08 | exact |
| 134 | needs-value entry ["compose", w, "--seed"] -> option --seed needs a value | named | OPT-WNV-09 | exact |
| 135 | needs-value entry ["merge", w, "--from", "a", "--into"] -> option --into needs a value | named | OPT-WNV-10 | exact |
| 136 | needs-value entry ["promote", w, "--candidate"] -> option --candidate needs a value | named | OPT-WNV-11 | exact |
| 137 | needs-value entry ["library", "list", "--index"] -> option --index needs a value | named | OPT-WNV-12 | exact |
| 138 | needs-value entry ["album", "set", w, "--file"] -> option --file needs a value | named | OPT-WNV-13 | exact |
| 139 | needs-value entry ["album", "export", w, "--out"] -> option --out needs a value | named | OPT-WNV-14 | exact |
| 144 | unknown entry ["info", w, "--bogus"] -> unknown option --bogus, hint None | hint | OPT-WUN-01 | exact |
| 145 | unknown entry ["info", w, "--json", "--bogus", "1"] -> unknown option --bogus, hint None | hint | OPT-WUN-02 | exact |
| 146 | unknown entry ["export", w, "--out", str(work / "e.mid"), "--brach", "idea"] -> unknown option --brach, hint "--branch" | hint | OPT-WUN-03 | exact |
| 147 | unknown entry ["history", w, "--brach", "idea"] -> unknown option --brach, hint "--branch" | hint | OPT-WUN-04 | exact |
| 148 | unknown entry ["validate", w, "--bogus"] -> unknown option --bogus, hint None | hint | OPT-WUN-05 | exact |
| 149 | unknown entry ["health", w, "--min-free", "99999999"] -> unknown option --min-free, hint "--min-free-mb" | hint | OPT-WUN-06 | exact |
| 150 | unknown entry ["create", str(work / "w4"), "--title", "T", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-WUN-07 | exact |
| 151 | unknown entry ["import", "x.mid", "--into", str(work / "w5"), "--titel", "T"] -> unknown option --titel, hint "--title" | hint | OPT-WUN-08 | exact |
| 152 | unknown entry ["command", w, "--request", "r.json", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-WUN-09 | exact |
| 153 | unknown entry ["compose", w, "--tempoo", "120"] -> unknown option --tempoo, hint "--tempo" | hint | OPT-WUN-10 | exact |
| 154 | unknown entry ["merge", w, "--from", "a", "--into", "b", "--bogus"] -> unknown option --bogus, hint None | hint | OPT-WUN-11 | exact |
| 155 | unknown entry ["promote", w, "--candidate", "c", "--hash", "h", "--into", "b", "--aply"] -> unknown option --aply, hint "--apply" | hint | OPT-WUN-12 | exact |
| 156 | unknown entry ["library", "list", "--index", str(work / "lib.json"), "--recnt", "3"] -> unknown option --recnt, hint "--recent" | hint | OPT-WUN-13 | exact |
| 157 | unknown entry ["album", "show", w, "--colour"] -> unknown option --colour, hint None | hint | OPT-WUN-14 | exact |
| 160 | "refused create/import made no workspace" | nothing | OPT-009 | exact |
| 161 | ok: flag before the directory | ok | OPT-WOK-1 | exact |
| 162 | ok: history with its options | ok | OPT-WOK-2 | exact |

Equivalent row (OPT-004): the old check listed changed files as `relative path -> sha256` from Python's `Path.rglob`
and `hashlib`; the new program walks WORK_DIR with std::filesystem and hashes with the test-only sha256 (same keys:
paths relative to WORK_DIR with the platform separator). The changed-files diagnostic prints the first five of the
symmetric difference as `(path, hash)` pairs as before. Messages keep Python's `%r` quoting of stdout/stderr excerpts
(cut at 200/300 bytes rather than characters). Old guard per name: cli.option_needs_value and cli.unknown_option were
behind `Python3_EXECUTABLE`; workspace.cli_option_needs_value and workspace.cli_option_unknown were behind the Qt
block and `Python3_EXECUTABLE`; only the Python part goes.
