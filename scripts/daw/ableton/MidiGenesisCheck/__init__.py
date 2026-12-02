# MG-295 / MG-104 / MG-526: Ableton Live import check (MIDI Remote Script, Python, control-surface API).
#
# Ableton documents the control-surface (MIDI Remote Script) API and the Live Object Model only informally: the LOM
# reference for Max for Live describes the objects and properties used here, and Live's own bundled scripts show the
# Python side. Everything below sticks to properties that reference names.
#
# Staged by scripts/daw/run_ableton_import.ps1 (with config.json) into a user Remote Scripts folder; the MIDI files
# sit next to a scratch copy of Live's built-in default Set, which the runner opens, so they appear under the
# Browser's Current Project. When Live selects "MidiGenesisCheck" as a Control Surface, the script starts and, for
# every input file and every configured mode:
#   * creates a new MIDI track, selects it and loads the .mid with Live's browser (Application.browser.load_item),
#     exactly what double-clicking the file in Live's browser does;
#   * reads back through the Live Object Model what Live holds: tracks created, their names, clips (position,
#     markers, loop), every note (pitch, start, duration, velocity, mute), song tempo and time signature;
#   * deletes the tracks it created and restores tempo and time signature, so the next file starts clean.
# It writes one JSON report per input file into config["out_dir"], a log, and finally a done marker. It never saves
# the Live Set, never touches files outside out_dir, and makes no network connection.

import json
import os
import time

import Live
from _Framework.ControlSurface import ControlSurface

HERE = os.path.dirname(os.path.abspath(__file__))
SCRIPT_VERSION = 1


def _r6(x):
    try:
        return round(float(x), 6)
    except Exception:
        return None


def _get(obj, name, default=None):
    try:
        return getattr(obj, name)
    except Exception:
        return default


class MidiGenesisCheck(ControlSurface):
    def __init__(self, c_instance):
        ControlSurface.__init__(self, c_instance)
        self._cfg = {}
        self._out = None
        self._jobs = []
        self._job = None
        self._wait = 0
        self._browse_tries = 0
        self._items = {}
        self._report = {}
        self._baseline = None
        self._count = 0
        self._errors = []
        self._t0 = time.time()
        try:
            with open(os.path.join(HERE, "config.json"), "r", encoding="utf-8-sig") as f:  # PowerShell 5.1 writes a BOM
                self._cfg = json.load(f)
            self._out = self._cfg["out_dir"]
            if not os.path.isdir(os.path.join(self._out, "reports")):
                os.makedirs(os.path.join(self._out, "reports"))
        except Exception as e:  # without a config nothing runs
            self.log_message("MidiGenesisCheck: no usable config.json: %r" % (e,))
            return
        self._log("start script_version=%d live=%s" % (SCRIPT_VERSION, self._live_version()))
        self.schedule_message(10, self._find_items)

    # ------------------------------------------------------------ helpers
    def _live_version(self):
        app = Live.Application.get_application()
        try:
            return "%d.%d.%d" % (app.get_major_version(), app.get_minor_version(), app.get_bugfix_version())
        except Exception:
            return "unknown"

    def _log(self, msg):
        line = "%8.2f %s" % (time.time() - self._t0, msg)
        self.log_message("MidiGenesisCheck: " + msg)
        if self._out:
            with open(os.path.join(self._out, "ableton-script.log"), "a", encoding="utf-8") as f:
                f.write(line + "\n")

    def _write_json(self, path, data):
        tmp = path + ".tmp"
        with open(tmp, "w", encoding="utf-8") as f:
            json.dump(data, f, indent=2, sort_keys=True)
            f.write("\n")
        os.replace(tmp, path)

    # ------------------------------------------------------------ browser
    def _find_items(self):
        """Find the input folder in Live's browser (retries while Live indexes).

        config["browser_root"] names the Browser root: "current_project" (the folder of the scratch Live Set the
        runner opened) or "user_library"; config["browser_path"] the folder names below it."""
        browser = Live.Application.get_application().browser
        root = self._cfg.get("browser_root", "current_project")
        path = self._cfg.get("browser_path", [])
        node = getattr(browser, root)
        trail = []
        for part in path:
            kids = list(node.children)
            match = [k for k in kids if k.name == part]
            if not match:
                self._browse_tries += 1
                if self._browse_tries in (1, 10, 60) or self._browse_tries % 100 == 0:
                    self._log("browser: '%s' not under %s/%s yet; children=%s" %
                              (part, root, "/".join(trail), [k.name for k in kids][:40]))
                if self._browse_tries < int(self._cfg.get("browse_tries", 600)):
                    self.schedule_message(5, self._find_items)
                else:
                    self._finish("browser path not found: " + "/".join(path))
                return
            node = match[0]
            trail.append(part)
        kids = list(node.children)
        if self._browse_tries in (0, 10, 60):
            self._log("browser: %s/%s holds %d items: %s" % (root, "/".join(trail), len(kids), [k.name for k in kids][:8]))
        for k in kids:
            if k.name.lower().endswith(".mid") and _get(k, "is_loadable", True):
                self._items[k.name] = k
        wanted = self._cfg.get("files") or sorted(self._items)
        missing = [n for n in wanted if n not in self._items]
        if missing and self._browse_tries < int(self._cfg.get("browse_tries", 600)):
            self._browse_tries += 1
            self.schedule_message(5, self._find_items)
            return
        self._log("browser: %d .mid items found (%d wanted, missing %s)" % (len(self._items), len(wanted), missing))
        for n in missing:
            self._errors.append("not in browser: " + n)
        for n in wanted:  # file outer, mode inner: a file's report is complete before the next file starts
            if n in self._items:
                for mode in self._cfg.get("modes", ["session"]):
                    self._jobs.append((n, mode))
        self._next_job()

    # ------------------------------------------------------------ one import
    def _next_job(self):
        if self._job is not None:
            name, _mode = self._job
            if not self._jobs or self._jobs[0][0] != name:
                self._flush_report(name)
        if not self._jobs:
            self._finish(None)
            return
        self._job = self._jobs.pop(0)
        name, mode = self._job
        song = self.song()
        app = Live.Application.get_application()
        self._baseline = {"tracks": len(song.tracks), "tempo": song.tempo,
                          "num": song.signature_numerator, "den": song.signature_denominator}
        rec = {"mode": mode, "before": {"track_count": len(song.tracks), "tempo": _r6(song.tempo),
                                        "signature": [song.signature_numerator, song.signature_denominator]}}
        try:
            song.create_midi_track(-1)
            track = song.tracks[len(song.tracks) - 1]
            song.view.selected_track = track
            if mode == "session":
                app.view.show_view("Session")
                app.view.focus_view("Session")
                song.view.highlighted_clip_slot = track.clip_slots[0]
            else:
                app.view.show_view("Arranger")
                app.view.focus_view("Arranger")
                song.current_song_time = 0.0
            rec["target_track_index"] = len(song.tracks) - 1
            rec["load_started"] = _r6(time.time() - self._t0)
            app.browser.load_item(self._items[name])
            rec["load_item"] = "called"
        except Exception as e:
            rec["error"] = "load: %r" % (e,)
            self._log("%s [%s]: load failed %r" % (name, mode, e))
        self._report.setdefault(name, {"input": name, "modes": {}})["modes"][mode] = rec
        self._wait = 0
        self._last_sig = None
        self._stable = 0
        self.schedule_message(3, self._await_load)

    def _new_tracks(self):
        song = self.song()
        return list(song.tracks)[self._baseline["tracks"]:]

    def _await_load(self):
        """Poll until the created tracks hold a clip and stop changing, or give up after load_wait ticks."""
        name, mode = self._job
        tracks = self._new_tracks()
        found = [c for t in tracks for _, c in self._clips(t, mode)]
        clips = len(found)
        sig = (len(tracks), clips, tuple(_get(c, "length") for c in found))
        self._wait += 1
        self._stable = self._stable + 1 if (clips > 0 and sig == self._last_sig) else 0
        settled = self._stable >= 3
        self._last_sig = sig
        if settled or self._wait >= int(self._cfg.get("load_wait", 50)):
            rec = self._report[name]["modes"][mode]
            rec["wait_ticks"] = self._wait
            try:
                rec.update(self._read_back(mode))
            except Exception as e:
                rec["error"] = (rec.get("error", "") + " readback: %r" % (e,)).strip()
            self._log("%s [%s]: tracks=%s clips=%s notes=%s tempo=%s sig=%s" % (
                name, mode, len(rec.get("tracks", [])), clips, rec.get("note_total"),
                rec.get("after", {}).get("tempo"), rec.get("after", {}).get("signature")))
            self._cleanup()
            self.schedule_message(2, self._next_job)
        else:
            self.schedule_message(2, self._await_load)

    def _clips(self, track, mode):
        out = []
        if mode == "session":
            for i, slot in enumerate(_get(track, "clip_slots", []) or []):
                if _get(slot, "has_clip"):
                    out.append((i, slot.clip))
        else:
            for i, clip in enumerate(_get(track, "arrangement_clips", []) or []):
                out.append((i, clip))
        return out

    def _notes(self, clip):
        if hasattr(clip, "get_all_notes_extended"):
            raw = clip.get_all_notes_extended()
        else:
            raw = clip.get_notes_extended(0, 128, -16384.0, 1e7)
        notes = []
        for n in raw:
            notes.append([int(n.pitch), _r6(n.start_time), _r6(n.duration), _r6(n.velocity), bool(n.mute)])
        notes.sort()
        return notes

    def _read_back(self, mode):
        song = self.song()
        out = {"after": {"track_count": len(song.tracks), "tempo": _r6(song.tempo),
                         "signature": [song.signature_numerator, song.signature_denominator]}}
        tracks = []
        total = 0
        for ti, track in enumerate(self._new_tracks()):
            trep = {"index": self._baseline["tracks"] + ti, "name": track.name,
                    "has_midi_input": bool(_get(track, "has_midi_input", False)),
                    "devices": [d.name for d in (_get(track, "devices", []) or [])], "clips": []}
            for slot, clip in self._clips(track, mode):
                crep = {"slot": slot, "name": clip.name, "is_midi_clip": bool(clip.is_midi_clip)}
                for k in ("start_time", "end_time", "start_marker", "end_marker", "loop_start", "loop_end", "length"):
                    crep[k] = _r6(_get(clip, k))
                crep["looping"] = bool(_get(clip, "looping", False))
                crep["signature"] = [_get(clip, "signature_numerator"), _get(clip, "signature_denominator")]
                if clip.is_midi_clip:
                    crep["notes"] = self._notes(clip)
                    total += len(crep["notes"])
                trep["clips"].append(crep)
            tracks.append(trep)
        out["tracks"] = tracks
        out["note_total"] = total
        cues = []
        for c in (_get(song, "cue_points", []) or []):
            cues.append({"name": c.name, "time": _r6(c.time)})
        out["cue_points"] = cues
        # Tempo/meter changes inside the song: the LOM exposes song.tempo and the song signature only (no tempo map
        # or arrangement automation readout), so changes after the start stay unreadable from a script.
        out["tempo_map_readable"] = False
        return out

    def _cleanup(self):
        song = self.song()
        for i in range(len(song.tracks) - 1, self._baseline["tracks"] - 1, -1):
            try:
                song.delete_track(i)
            except Exception as e:
                self._errors.append("delete_track %d: %r" % (i, e))
        try:
            song.tempo = self._baseline["tempo"]
            song.signature_numerator = self._baseline["num"]
            song.signature_denominator = self._baseline["den"]
        except Exception as e:
            self._errors.append("restore tempo/signature: %r" % (e,))

    def _flush_report(self, name):
        rep = self._report.pop(name, None)
        if rep is None:
            return
        rep["live_version"] = self._live_version()
        rep["script_version"] = SCRIPT_VERSION
        rep["method"] = ("new MIDI track per mode; Application.browser.load_item(<Browser %s item>) on the selected "
                         "track; readback through the Live Object Model" % self._cfg.get("browser_root", "current_project"))
        stem = name[:-4] if name.lower().endswith(".mid") else name
        self._write_json(os.path.join(self._out, "reports", stem + ".json"), rep)
        self._count += 1

    def _finish(self, err):
        if err:
            self._errors.append(err)
        with open(os.path.join(self._out, "ableton-done.txt"), "w", encoding="utf-8") as f:
            f.write("done %d\n" % self._count)
            for e in self._errors:
                f.write(e + "\n")
        self._log("finished reports=%d errors=%d" % (self._count, len(self._errors)))

    def disconnect(self):
        self._jobs = []
        ControlSurface.disconnect(self)


def create_instance(c_instance):
    return MidiGenesisCheck(c_instance)
