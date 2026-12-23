# Contract: stop finish (MG-2519)

```text
StopFinish decideStopFinish(const StopFinishInput& in);
Json stopFinishToJson(const StopFinish& d);                 // {source, reason, finish_offline, announcement, offer}
Json compareFinishVariants(const Composition& remote, const Composition& offline);
```

real_validation production: new option `--finish-offline yes` (other values: usage error, exit 2). Summary `song.source`,
`song.announcement` as decided; `song.offer` only when the offer applies. Nothing is sent after the first before-send point
when the option is given.
