# Quickstart: MG-4379

Needs a Release build of this branch. No network, no provider, no key; the settings are files in temporary folders and registry keys under
`HKEY_CURRENT_USER\Software\MidiGenesisTests` that are removed again.

1. **Red on the old code.** On fd41692173 with this branch's `tests/` folder, but without `tests/gui/test_mg4379_damaged_settings_file.cpp` (it needs the new
   functions; its 11 registered cases do not count there): `ctest -R "^backlog\.mg_4379\."`. Expected: every case marked
   "(red before)" in the test files fails and the others pass. A marked case that passes is taken out of the spec and named to the lead.
2. **Green on the branch.** The same command, and `ctest -R "critique_local"` for the command line.
3. **Neighbours.** The tests of netpolicy, studio preferences, provider studio, Claude connect, Claude Code offline and local only, unchosen
   mode, compose limits, batch, start screen and shell parity.
4. **Plants.** Each planted fault of [tasks.md](tasks.md) makes the named case fail; save the log.
5. **By eye (optional).** With a scratch settings file: start the studio, damage the file (`network]` for `[network]`), start again: the message
   names the copy; Models and Provider studio show their notes; the button takes the second one away.
