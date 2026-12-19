# Contract: `midigenesis_ws reference`

```
midigenesis_ws reference DIR [--branch B] [--json]
midigenesis_ws reference DIR --add --reference TEXT --licence TEXT --declared-by TEXT --url URL --date YYYY-MM-DD
                             --base TOKEN [--branch B] [--min-free-mb N] [--json]
```

- List: prints `N reference licence declaration(s) on BRANCH` then one line per declaration
  (`1. REFERENCE: LICENCE, declared by NAME on DATE, URL`); JSON `{"ok":true,"branch":..,"token":..,"declarations":[..]}`.
  Exit 0; an unreadable stored value exits 5 with `ws.licence.unreadable`.
- Add: one new version (author: the person); prints `recorded declaration N on BRANCH as version #SEQ` and the new
  token; JSON adds `revision`, `sequence`, `token`. A missing option or `--add` without `--base` is a usage error
  (exit 2); an invalid field `ws.licence.field` (exit 5); the 65th `ws.licence.full` (exit 5); a stale base
  `ws.service.stale` (exit 7). Nothing is stored on any refusal.
- Bundle manifest: `"referenceLicences": [ {reference, licence, declared_by, url, date}, ... ]` only when present.
