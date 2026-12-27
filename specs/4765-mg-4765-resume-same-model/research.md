# Research: MG-4765

## R1. Where the model belongs: the run's record, not the request

- **Decision**: the model's name goes into the resume record. `SessionConfig::model` stays empty. The request's digest leaves the
  model's name out, but it changes with the output limit, the output schema and the tools (R6).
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
- **Added 2026-12-26**: the question of FR-013 comes after consent, because only the built connection says what the model can do. What
  the person decided about lost answers is stored after it (FR-014).

## R6. Which stored answers can still be used

- **Decision**: run the session once as a look, with a stand-in for the model that has the same abilities and sends nothing, and with
  records that are read only. A role whose recorded loop has another digest is one that would be asked again.
- **Rationale**: read in the source: the digest of a request depends on the tools, the output limit, the schema and the prompt, which
  are built inside each role. A second place that predicts them would drift. The look uses the same code as the run.
- **Limit**: a role that comes only after a decision made while the run goes on is not reached. The same rule asks there, before the
  role's new request (FR-013's edge case).
- **Alternatives considered**: comparing the settings of the run with those of now: it can't say which roles are meant and would ask
  when nothing changes. Asking at each role while the run goes on, without a look: the person would be asked in pieces.

- **Added after the third reading**: a request without a stored answer counts too, unless the provider refused it. The call limit was read from each generation
  alone, so every change of settings gave a role new calls; the counted requests of the earlier generations are now taken off (ruling 392).

## R7. When does a model give no answer?

- **Decision**: every failure except the person's stop, an answer that can't be used (malformed, refused by the model, cut off) and a
  text that is too long to send.
- **Rationale**: those exceptions are about the content; the other roles can still be answered. All others mean that the next role
  would fail the same way, and an offline result would take the place of what the person resumed.
- **Charge**: a 4xx answer of the provider is a refusal without work, so the request may be sent again at the next Resume. A timeout or
  a broken connection leaves the turn without an answer, which is MG-611's known case: the person decides.

- **Changed by ruling 412**: a request that the person stopped gives no answer either; see R9.

## R9. Ruling 412: settings back to the first ones, the run's limit, and a first part without an answer

- **Finding**: the runner began at a role's first request and stopped at the one that fits, so a later one (other settings) was never read: its calls didn't count, its
  Abandon didn't hold and its answer was paid for again. A run limit took the model from a role before its stored answers were looked at. A loop that had ended
  with a timeout in the first part was replayed as a failure, and the offline engine took the role's place without a word.
- **Decision**: (a) all generations are read first; a finished one that fits is used as it is; otherwise the question comes just before the first new request, so
  stored turns are replayed without it. (b) The run's limit travels with the role as the number of requests that may still leave. When less is left than at the first
  request, the role is asked in the recorded way (tools, output limit), because the stored answer fits only that request. (c) A failure without an answer keeps the loop's
  status and is reported beside it; only Resume lists it, so a first run that finished isn't "interrupted" by it. (d) The coordinator keeps the role and the failure.
- **Recorded in addition**: the output limit of a role's first request, in `toolloop.started`. Records without it are taken to have the limit of now.
- **Alternatives considered**: marking such loops as open for every reader: finished first runs would then be offered for Resume. Asking for every role up front, also
  when only stored answers are needed: a question about nothing that costs money.
- **Limit**: when the person lowers the run's output limit below what a role recorded, and the record is from an older version, the request differs and the question of
  FR-013 comes.

## R10. Who drops a connection while a run could still use it?

- **Finding**: `chooseProvider()` drops the connection of the run before, and a run holds a plain pointer to it. Three refusals came after that call and left the run before
  in place: consent refused, "Cancel" at the question about asking again, and refused settings ("Cannot start: ..."). When the plan of that run waited, its next request
  used an object that was gone. The studio crashed.
- **Decision**: Resume is refused before anything else while a run waits, and a start checks its settings before `chooseProvider()`. After that call a start that isn't a
  Resume has no way back: it ends the run before (`coordinator_.reset()`) and only then can be refused by the song's file.
- **Every place that drops or replaces the connection**:
  - `chooseProvider()`, called by `start()` only. Start of a plan or a brief, the offered plan, and the AI song flow: covered by the check before it. Resume: covered by the
    refusal. The consent and rights questions inside it are modal, so the waiting run can't be decided meanwhile.
  - `releaseRunProvider()` at the two later refusals of `start()`: both belong to Resume only, so no run waits.
  - Closing the studio: the run is cancelled and waited for first; a session that ends sends nothing.
  - AI settings changed, a key removed, consent withdrawn, another model chosen: nothing is dropped. The run keeps its own object, which looks at the key, the consent and
    the network settings before each request and refuses by itself.
  - Another song or branch opened: nothing is dropped; the run is paused or stopped, and a waiting plan stays with its branch.
  - Cancel: the run is recorded as cancelled and can't go on; its connection stays until the next start.
- **Alternatives considered**: letting each run own its connection: the right shape in the long run, but a change to every start in the core, and Resume would still have replaced the
  waiting run's id, plan and record. Cancelling the waiting run at Resume: loses a paid plan without a word.
- **What the session records about the run**: a start and Resume set the settings, the run's number and the model's names before they can be refused. The number of calls also decides
  between two texts ("this run has no calls left" or the limit of output tokens), and an approved change names the session's model when its answer has no name of its own.
  When a start is refused and the run before is still there, these values are put back in one place.

## R8. Whose work is a change?

- **Decision**: the name and the kind of provider are stored with each answer and go with the change to its approval.
- **Rationale**: the run's present model was used for all changes of the run. After a change of model that made A's work B's.
