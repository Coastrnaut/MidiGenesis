# Feature Specification: No studio option is dropped

**Feature Branch**: `feat/b1000-export-2`

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3548: a studio command refuses every option it does not know, naming it and the nearest known one, and every option of its parameter list reaches the command.

Why: `studio album sequence --profile-file` was accepted and ignored, so the album was ordered without the person's own profile and nothing said so. The same held for options of `bench run`,
`audit export`, `stats` and others, for misspelled options, and for options beside a request file.

## Clarifications

### Session 2026-12-12

Answered with documented, reversible defaults (no owner question needed).

- Q: Which options count as program options? → A: those that the program itself reads for every command: json, dry-run, help, allow-lock-override, project, input, score, clock, seed, base-revision, request, params. Beside a request also the options that decide how a song file is opened (spec, mgl, engine-mode, engine-family, humanize, groove); not base-revision and params, which a request holds itself.
- Q: May an option have another name than its parameter? → A: only the two that exist: `--declaration FILE` for declaration_file and a repeated `--compile-seed` for compile_seeds. Otherwise the name is the parameter's with '-' for '_'.
- Q: What is "close"? → A: the same rule as in the other commands: at most two letters different, or a third of a long name, or the beginning of a known name.
- Q: Which error code? → A: the one of a wrong parameter (`studio.usage.params`, exit 2), because scripts already read it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - What I type has an effect (Priority: P1)

A musician gives an option that the command's help lists. The command receives it.

**Why this priority**: a result that silently ignores a setting is wrong without looking wrong.

**Independent Test**: for every command, every parameter that the help lists is accepted as an option.

**Acceptance Scenarios**:

1. **Given** an order profile file, **When** `studio album sequence --profile-file FILE` runs, **Then** the order follows that profile.
2. **Given** `studio bench run --iterations 3 --warmup 0`, **When** it runs, **Then** the report shows 3 iterations and no warm-up.
3. **Given** a list parameter, **When** its option is given twice or with a JSON list, **Then** the command receives both values.

### User Story 2 - A wrong option is refused (Priority: P1)

A musician mistypes an option or gives one that belongs to another command. Nothing runs, and the message names the option and the one that was probably meant.

**Why this priority**: otherwise the command does something else than asked.

**Independent Test**: one misspelled option for a command that writes; nothing is written.

**Acceptance Scenarios**:

1. **Given** `studio snapshot --brnch idea`, **When** it runs, **Then** it is refused with the usage exit code, the message names `--brnch` and proposes `--branch`, and no file is written.
2. **Given** a request file and `--branch idea` beside it, **When** the command runs, **Then** it is refused and the message says that the setting belongs in the request.
3. **Given** `--branch main` and `--params '{"branch": "idea"}'`, **When** the command runs, **Then** it is refused and the message names both; with the same value twice it runs (FR-006).
4. **Given** `--api-key=VALUE`, **When** the command runs, **Then** it is refused, the message names `--api-key`, and VALUE appears nowhere in the output (FR-007).

### Edge Cases

- An option that means the program, not the command (`--json`, `--project`, `--input`, `--clock`, `--seed` and so on): accepted for every command, as before.
- A yes/no parameter given as an option: the option alone means yes; `true` or `false` after it is read as the value.
- `studio do`: its `--params` belong to the workspace command, so they are not compared with the options (FR-006).
- An option for a single value that is given more than once: the last one counts, as in the other commands. Only list parameters collect values.
- A value that does not fit the parameter's type: refused by the existing parameter check, which names the parameter.
- `--clock`, `--seed` and `--score` are accepted by every command, also by one on which they have no effect.
- A command with an incomplete catalog entry: no check, because there is no list to check against; the catalog check names such entries already.
- A request file for a command that takes `--input` as its own file: `--input` beside the request is refused, not ignored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every parameter in a studio command's parameter list, except the positional words, MUST be accepted as an option of that command and MUST reach it.
- **FR-002**: An option that is neither a program option nor in the command's parameter list MUST be refused before anything opens or runs, with the usage exit code and the existing parameter error code.
- **FR-003**: The refusal MUST name the option and the command, and the nearest known option when one is close.
- **FR-004**: Beside a request file only program options MUST be accepted; every other option MUST be refused with the hint that it belongs in the request.
- **FR-006**: When an option and `--params` name the same parameter with different values, the command MUST be refused with a message that names both; equal values are accepted. This holds for the older options too: no documented or registered command line gives the same parameter twice.
- **FR-007**: A refusal, also one of the `mgl` and `judge` commands, MUST show only the name of an option: of `--name=VALUE` nothing after `=` appears, because it may be a key, and the message says to write `--name VALUE`.
- **FR-005**: Every command line that the help, the guides, the tests and the experiment scripts show MUST keep its meaning.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of the commands and their listed parameters, the option is accepted or refused only because of its value.
- **SC-002**: 0 documented examples change their exit code.

## Assumptions

- The parameter list of a command, shown by `--help --json`, is the truth about its options.
