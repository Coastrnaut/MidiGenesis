# MG-1133 planted study briefs

Original text written for the tests (no copied songs or artist names). Schema `mg.fullsong.brief/1`. The tests compute
each file's sha256 at run time; the values below are for reference (files have no trailing newline).

| file | purpose | sha256 |
|---|---|---|
| prompt-only.json | prompt only (reference song, other seed) | 65fe59e122561185d5b27b7b5bdd858958223b02026d8f47bd5589cda674649c |
| a-minor-96.json | key A:minor, tempo 96, title | eaa4d09973df9c965231d03d54aa249eebeca48517bbf9f45367d1e6184e3933 |
| ladder-160x7.json | ladder rung 1: reference form | c138d68a56894aa03baa6efedd5bd81c9ac1cacae2daef81365f462a8dd57184 |
| ladder-3x64.json | ladder rung 2: intro:64,main:64,outro:64 | 0338797b73129ef3f43219e85fe36910284af80571d6ee6e0e94ac14fab4eb32 |
| ladder-4tracks.json | ladder rung 3: drums, bass, piano, lead | 4eb2e1bc9b6bf5880856dc6d9b75165fb51a4192fa0eba796da8860acc6bafc9 |
| escape.json | quotes, backslash, tab, newline, non-ASCII in the prompt | e8d4bd5a7946d0d15cc15da9bf0728d42fb3ce3ab26360a36fc578db9c84a14a |
