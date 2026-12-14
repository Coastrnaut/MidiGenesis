# Glossary

What this is: the one shared list of MidiGenesis project words and abbreviations, each with a short plain definition.
Docs either define an abbreviation the first time they use it or rely on this page. Owner: the engineering lead.
The check `mg_repo_check jargon` (test `docs.jargon_check`) keeps the listed docs and this page in step.

## X06

The final closeout step of the current plan: the point after which branches merge, historic spec folders may retire and
the plan's records are closed.

## T6

The research readiness verdict that the last evidence line of the experiments has ended, so engineering may move on.

## EBR

Evidence build record: the record of which build produced a piece of evidence, with its commit and binary digests.

## gate

A full build and test run on one pinned commit whose logs are recorded as evidence before features are marked passed.

## batch gate

One gate run that covers every feature merged since the last gate, recorded for all of them at once.

## slot

A persistent working folder with its own build tree where one agent builds and tests a group of features.

## build token

A permit that limits how many builds run at once on the machine; a build waits until a token is free.

## test token

A permit that limits how many test runs happen at once on the machine, like the build token for builds.

## ledger

The file `.autonomy/ledger.json` that lists every feature with its state, checks and evidence.

## MGL

MidiGenesis Language: the plain text format for songs, tracks, chords and notes that the tools read and write.

## MCP

Model Context Protocol: the standard way an assistant program calls the musical tools of MidiGenesis.

## Spec Kit

The specification workflow used for every feature: specify, clarify, plan, checklist, tasks, analyze, implement and
converge, each writing files under `specs/`.

## MG

The prefix of engineering feature ids such as MG-1169; each id has one entry in the ledger and one spec folder.

## NE5

The independent endpoint check of the experiment results (written NE5'), a separate program built only from the
independent oracle sources.

## ABI

Application binary interface: how compiled code passes data and calls functions, which must match between libraries.

## ADR

Architecture decision record: a short dated page that states one design decision and why it was taken.

## AI

Artificial intelligence; in MidiGenesis, a language model that plans or edits songs through the musical tools.

## API

Application programming interface: the set of calls one program offers to another, such as the Claude web service.

## ASCII

The basic 128-character text encoding (English letters, digits and punctuation).

## AST

Abstract syntax tree: the parsed structure of a plan or program before it is checked or compiled.

## BOM

Byte order mark: optional bytes at the start of a text file that mark its encoding.

## BPM

Beats per minute: the tempo of a piece.

## BSD

A family of permissive open-source licences, named after the Berkeley Software Distribution.

## CC

Control change: a MIDI message that sets a controller such as volume or sustain.

## CI

Continuous integration: the automatic build and test runs on every push to the shared repository. In statistics
tables, CI means confidence interval instead.

## CLI

Command-line interface: a program you run by typing commands in a terminal.

## CPU

Central processing unit: the main processor of a computer.

## CRLF

Carriage return and line feed: the two-character line ending used by Windows text files.

## CSV

Comma-separated values: a plain text table with one row per line.

## DAW

Digital audio workstation: a music production program such as REAPER, Ableton Live or Logic.

## DLL

Dynamic-link library: a Windows file of compiled code that programs load at run time.

## DPI

Dots per inch: the pixel density of a screen or a screenshot.

## EBNF

Extended Backus-Naur form: a standard way to write down the grammar of a language.

## FDL

Free Documentation License: the GNU licence for documentation text.

## FL

Part of the product name FL Studio, a music production program.

## GCC

The GNU compiler collection: the standard C and C++ compiler on Linux.

## GL

Short for OpenGL, a standard interface for drawing graphics with the graphics card.

## GLEW

A small library that loads OpenGL functions on Windows.

## GM

General MIDI: the standard list of 128 instrument sounds that MIDI program numbers select.

## GNU

A free-software project whose tools and licences (such as the GPL) many programs use.

## GPL

General Public License: the GNU copyleft licence.

## GPU

Graphics processing unit: the graphics card, used here only for the optional accelerated piano roll.

## GUI

Graphical user interface: the windows and buttons of the desktop app.

## HCI

Human-computer interaction: the study of how people use software.

## HEAD

In Git, the commit that is checked out now.

## HTTP

Hypertext transfer protocol: the web's request format; MidiGenesis allows it only to a local server on this computer.

## HTTPS

Encrypted HTTP: the only form MidiGenesis uses to reach a remote model provider.

## IP

Internet protocol; an IP address names a computer on a network.

## ITU

International Telecommunication Union: the standards body whose recommendation BS.1770 says how loudness is measured.

## JSON

JavaScript Object Notation: a plain text data format of objects, lists, strings and numbers.

## LF

Line feed: the one-character line ending used by Linux and macOS text files and by the repository.

## LGPL

Lesser General Public License: a GNU licence that allows linking from programs under other licences.

## LLM

Large language model, such as Claude or Qwen.

## LM

Language model, as in LM Studio: a program that runs a language model on this computer.

## LU

Loudness unit: the step of the loudness scale of BS.1770. A difference of 1 LU is a difference of 1 decibel.

## MIDI

Musical Instrument Digital Interface: the standard for notes and controls sent between music programs and devices.

## MIT

The permissive open-source licence of MidiGenesis, named after the Massachusetts Institute of Technology.

## MSVC

Microsoft Visual C++: the compiler used for the Windows builds.

## PCG32

A small, fast random number generator used to make seeded results repeatable.

## PCRE2

A regular-expression library that Qt ships inside its own runtime files.

## PDF

Portable Document Format: a fixed-layout document file.

## PPQ

Pulses per quarter note: the time resolution of a MIDI file.

## REAPER

A music production program (a DAW) whose import script the owner checks by hand.

## RPC

Remote procedure call: a request to run a function in another program; MCP uses JSON messages for this.

## SBOM

Software bill of materials: the list of every third-party component a release ships, with versions and licences.

## SDK

Software development kit: libraries and tools for building programs on a platform.

## SDL3

Version 3 of the Simple DirectMedia Layer library, shipped inside the FluidSynth Windows download.

## SHA

Secure hash algorithm; SHA-256 digests (written sha256) identify files by their exact bytes.

## SMF

Standard MIDI File: the usual file format for MIDI music, with the extension .mid.

## SSE

Server-sent events: the streaming format a web service uses to send a reply in parts.

## SVG

Scalable vector graphics: an image format made of shapes instead of pixels.

## TCP

Transmission control protocol: the connection type most network traffic uses.

## TLS

Transport layer security: the encryption used by HTTPS.

## UDP

User datagram protocol: a connectionless network message type.

## URI

Uniform resource identifier: a name for a resource, such as a web address.

## URL

Uniform resource locator: a web address.

## USD

United States dollars, the currency of model provider costs.

## UX

User experience: how the app feels and works for the person using it.

## VC

Visual C++, Microsoft's C++ compiler; the VC++ runtime is the set of its library files a program needs.

## VM

Virtual machine: a computer simulated inside another one, used for clean-machine install checks.

## W3C

The World Wide Web Consortium, which publishes web standards such as PROV.

## PROV

The W3C standard for describing where data came from and how it was made.

## WAV

The usual uncompressed audio file format.

## WSL

Windows Subsystem for Linux: a way to run Linux programs on Windows.

## XKB

The X keyboard extension: Linux keyboard layout support that Qt needs at build time.

## ZIP

A common compressed archive file format.

## ANOVA

Analysis of variance: a statistical test that compares the means of several groups.

## AS

The Albrecht-Shanahan key profile: a table of how typical each pitch is in a key, used to guess a passage's key.

## AUC

Area under the curve: a score from 0.5 (chance) to 1 (perfect) of how well a measure separates two groups.

## BH

The Benjamini-Hochberg adjustment of p-values when many tests are run at once.

## HC

Half cadence: a phrase ending on the dominant chord.

## HL

The Hodges-Lehmann estimate: the median of paired differences, a robust size of an effect.

## IAC

Imperfect authentic cadence: a dominant-to-tonic ending without the strongest voicing.

## ICC

Intraclass correlation: how much repeated measurements of the same item agree.

## ITT

Intention to treat: every planned unit counts in the analysis, including failed or refused ones.

## KK

The Krumhansl-Kessler key profile: the classic table of how typical each pitch is in a major or minor key.

## MDE

Minimum detectable effect: the smallest effect a study of a given size can reliably find.

## MTMM

Multitrait-multimethod matrix: correlations that show whether different measures of the same quality agree.

## PAC

Perfect authentic cadence: a dominant-to-tonic ending with the tonic in the top voice.

## RT

Red team: an independent reviewer who tries to find faults in a claim, a check or its expected values.

## SD

Standard deviation: how spread out a set of numbers is.

## SE

Standard error: the expected spread of an estimate from sample to sample.

## TOST

Two one-sided tests: a statistical test that two results are equal within a stated margin.

## AABA

A song form of four sections where the third (B, the bridge) contrasts with the others (A).

## APT

The package installer of Debian and Ubuntu Linux.
