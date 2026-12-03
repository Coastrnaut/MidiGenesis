# Quickstart: validate RP-052 (C04-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` after Phase B:

1. `python -I -c "import json;d=json.load(open('lit/C04.json',encoding='utf-8'));r=[x for x in d['reasons'] if x['id']=='C04-R3'][0];print(len(r['links']),sum(l.get('directness')=='direct' for l in r['links']),[l['work_key'] for l in r['links'] if l.get('revision')==3])"`
   → links >= 3, direct >= 1; the revision-3 list holds the verified scout-hci works (or screening rows explain drops).
2. Recomputed PDF hashes equal `cache_sha256`; each merged entry says the critic is read by a human (CriticGPT,
   Self-critiquing) or that evaluators were unaligned (EvalGen).
3. Note <= 4 sentences, names the contrary results, says no music critic study was found.
4. `git status --short` shows changes only in the 3 lit files and this spec directory.
5. `ctest --preset windows-msvc-release -R "^(governance|docs)\."` passes.
