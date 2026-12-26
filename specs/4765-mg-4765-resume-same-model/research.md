# Research: MG-4765

## R1. Where the model belongs: the run's record, not the request

- **Decision**: the model's name goes into the resume record. `SessionConfig::model` stays empty and the request's digest unchanged.
- **Rationale**: the ledger entry proposed to set the session's model, so that it becomes part of each loop's identity
  (`loopRequestDigest` holds `request.model`). A loop whose digest differs is not refused by the composer: `durableRoleLoopRunner`
  starts the next generation of it. So after a change of model every role that had finished would be asked again and paid again,
  without a question. The same would happen to every run that was interrupted before this feature, even with the same model.
  A comparison for the whole run, before anything is sent, gives what ruling 285 asks for without that cost.
- **Alternatives considered**: the model in the digest with a list of allowed earlier digests: more code in the core for the same
  result. Refusing another model outright: the ruling says the person is asked.

## R2. Which model does a request really use?

- **Decision**: the name at the time the connection is built is the run's model.
- **Rationale**: read in the source. Claude: `ClaudeProvider` takes the name of its configuration, never that of the request.
  Local: `sendOnce` takes the request's name when there is one, else that of its configuration; the session sends none. The
  configuration is fixed when the chain is built, and a run keeps its chain to the end. So one name per run part is exact.

## R3. A local model had no name in the session

- **Decision**: `ProviderAccess::model`, filled by the window's supplier; the consent request's model is the fallback.
- **Rationale**: the supplier filled only the consent request, and only when consent is needed. For a loopback model without that
  the session wrote "unreported". Filling the whole consent request instead would switch on another check (MG-1291 asks about a new
  recipient when the request names a destination), a change this feature doesn't want.
- **Effect outside Resume**: the version history and the line about a changed role model (MG-4558) name the local model too.

## R4. No AI at Resume

- **Decision**: a run that uses AI is not resumed without one.
- **Rationale**: today the run then goes on offline and its roles are finished by the offline engines. That is neither what the
  person started nor what "Resume" says, and it uses up the interrupted run. A new start offline is one click away.

## R5. Order with the other questions

- **Decision**: model, pay again (MG-4749), lost answers (MG-611), consent, imported song.
- **Rationale**: "send this turn again" and "may be paid again" only make sense for a known model; consent is asked by the start
  itself and names the same model.
