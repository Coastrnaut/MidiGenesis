# Quickstart: validate C14-R3

From `C:/GIT/MidiGenesis`:
1. `python -I -c "import json;r=json.load(open('docs/lab/paper/evidence/literature/C14.json',encoding='utf-8'))['reasons'][2];print(r['id'],len(r['links']),[l.get('merged_from') for l in r['links']],r.get('no_direct_search'))"`
   → `C14-R3 6`, two `scout-eval` entries, and a one-line `no_direct_search` unless a direct link was added.
2. For each merged link: `revision` 3, `music_domain` false; `sha256sum docs/pdf/<cache_file>` equals `cache_sha256`.
3. `python -I -c "import json;L=[json.loads(x) for x in open('docs/lab/paper/evidence/literature/search-log-C14.jsonl',encoding='utf-8')];q=[x for x in L if 'RP-092' in json.dumps(x)];print(len(q),sorted({x['source'] for x in q}))"`
   → >= 6 queries and >= 2 sources.
4. `argument_note` has <= 4 sentences and mentions the author overlap, the measure dependence and X7's scope.
