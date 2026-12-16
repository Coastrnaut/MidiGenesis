"""Read-only measurements of matching, supplied short PCM windows. No rendering."""
from array import array
import sys
import json
import math
from pathlib import Path
import shutil
import subprocess
import wave

from review_evidence import safe, require


def db(x):
    return 20*math.log10(max(1e-9,x))


def window(binding, midi_hash, start, seconds, remaining, digest_cache, band=False, focus=None):
    require(binding["midi_sha256"] == midi_hash, "wrong MIDI for WAV")
    path = safe(binding["wav"]).resolve()
    require(path.suffix.lower()==".wav" and path.is_file(), "expected supplied WAV")
    if path not in digest_cache:
        remaining()
        import hashlib
        h = hashlib.sha256()
        with path.open("rb") as stream:
            while block := stream.read(1 << 20):
                remaining()
                h.update(block)
        digest_cache[path] = h.hexdigest()
    require(binding["sha256"] == digest_cache[path], "stale WAV")
    offset = start - binding["origin"]
    require(0 <= offset and .5 <= seconds <= 12, "window outside 0.5..12 seconds")
    with wave.open(str(path), "rb") as f:
        rate = f.getframerate()
        width = f.getsampwidth()
        require(f.getnchannels()==2 and width in (2,3,4) and 8000 <= rate <= 96000,
                "use stereo 16, 24 or 32-bit integer PCM at 8..96 kHz")
        f.setpos(round(offset*rate))
        count = round(seconds*rate)
        raw = f.readframes(count)
        require(len(raw)==count*2*width, "short WAV")
    exe = shutil.which("ffmpeg")
    require(exe, "FFmpeg unavailable")
    cmd = [exe,"-hide_banner","-nostats","-f",f"s{8*width}le","-ar",str(rate),"-ac","2","-i","pipe:0",
           "-af","loudnorm=print_format=json","-f","null","-"]
    if band:
        require(rate > 8000, "masking band requires sample rate above 8 kHz")
        cmd = cmd[:cmd.index("-af")] + ["-af","highpass=f=1000,lowpass=f=4000","-f","f32le","pipe:1"]
    result = subprocess.run(cmd, input=raw, capture_output=True, timeout=remaining())
    if band:
        samples = array("f",result.stdout)
        require(not result.returncode and len(samples) == 2*count, "stem filter failed")
        frame = round(rate*.05)*2
        return [db(math.sqrt(sum(v*v for v in samples[i:i+frame])/frame))
                for i in range(0,len(samples)-frame+1,frame)]
    log = result.stderr.decode("utf8","replace")
    require(result.returncode==0 and "input_i" in log, "FFmpeg could not measure window")
    levels = json.loads(log[log.rfind("{"):log.rfind("}")+1])
    loud = float(levels["input_i"])
    require(math.isfinite(loud), "no measurable loudness")
    # Sign-extend packed 24-bit PCM by shifting into the high bytes of int32.
    if width==3:
        padded=bytearray(count*8)
        for byte in range(3):
            padded[byte+1::4]=raw[byte::3]
        raw=padded
    x = array("h" if width==2 else "i",raw)
    if sys.byteorder!="little":
        x.byteswap()
    scale = 1 << (8*x.itemsize-1)
    high = scale-(256 if width==3 else 1)
    power = sum(v*v for v in x)
    require(power>0,"silent input")
    isolated=None
    if focus:
        u,v = (round((tick-start)*rate)*2 for tick in focus)
        require(0<=u<v<=len(x), "event outside aligned phrase")
        isolated = db(math.sqrt(sum(k*k for k in x[u:v])/(v-u))/scale)
    mono = sum((a+b)**2 for a,b in zip(x[::2], x[1::2]))/2
    step = 2*round(rate*.01)
    frames = [db(math.sqrt(sum(v*v for v in x[i:i+step])/len(x[i:i+step]))/scale)
              for i in range(0,len(x),step)]
    remaining()
    return dict(lufs=loud,true_peak_dbtp=float(levels["input_tp"]),peak_dbfs=db(max(map(abs,x))/scale),
                pcm_bits=width*8, isolated_rms_dbfs=isolated,
                rail_samples=sum(v in (-scale,high) for v in x), mono_loss_db=-db(math.sqrt(mono/power)),
                max_rise_db=max(b-a for a,b in zip(frames,frames[1:])), frames=frames, rate=rate)


def masking(side, start, seconds, remaining, cache):
    levels = []
    for name in ("target_stem", "backing_stem"):
        stem = side[name]
        require(all(stem[k] == side[k] for k in ("kit","mix","origin","midi_sha256")), "unaligned stems")
        levels.append(window(stem,side["midi_sha256"],start,seconds,remaining,cache,band=True))
    require(len(levels[0]) == len(levels[1]), "different stem frame count")
    gaps = [b-a for a,b in zip(*levels) if a > -60]
    if not gaps:
        return {"status":"inconclusive: no active target frames"}
    return dict(band_hz=[1000,4000],window_ms=50,target_floor_dbfs=-60,
                active_frames=len(gaps),mean_backing_minus_target_db=sum(gaps)/len(gaps),
                backing_louder_fraction=sum(d>=0 for d in gaps)/len(gaps))


def assess(pairs, report, runner):
    output, cache = [], {}
    report["audio"] = output
    for pair in pairs:
        try:
            idx = pair["index"]
            require(type(idx) is int and 1<=idx<=len(report["results"]), "unavailable candidate")
            row = report["results"][idx-1]
            focus = None
            if "event" in pair:
                ref = pair["event"]
                found = [p for change in row["evidence"] for p in change["patch_evidence"]
                         if all(p[k]==ref[k] for k in ("lane","section","index")) and p["index"] is not None]
                require(len(found)==1, "unresolved changed event")
                focus = (found[0]["attack_seconds"],found[0]["isolated_until_seconds"])
                start = pair.get("start",max(0,focus[0]-.5))
                seconds = pair.get("seconds",focus[1]-start+.5)
            else:
                start,seconds = pair["start"],pair["seconds"]
            a, b = pair["before"], pair["after"]
            require(all(a[k] and a[k] == b[k] for k in ("kit","mix")), "different or missing render settings")
            measurements = []
            for side, expected in ((a,report["baseline"]), (b,row["scores"])):
                m = window(side,expected["midi_sha256"],start,seconds,runner.remaining,cache,focus=focus)
                frames = m.pop("frames")
                for key in ("rests", "attacks"):
                    m[key] = []
                    for lo,hi in pair.get(key,[]):
                        require(0<=lo<hi<=seconds, "cue outside comparison window")
                        frames_in = frames[int(lo*100):math.ceil(hi*100)]
                        m[key].append(max(frames_in))
                measurements.append(m)
            require(measurements[0]["rate"]==measurements[1]["rate"], "inconsistent sample rates")
            target = min(m["lufs"] for m in measurements)
            for m in measurements:
                gain = target-m["lufs"]
                m.update(match_gain_db=gain, matched_peak_dbfs=m["peak_dbfs"]+gain)
                if focus:
                    m["matched_isolated_rms_dbfs"]=m["isolated_rms_dbfs"]+gain
                for key in ("rests","attacks"):
                    m[key] = [v+gain for v in m[key]]
            x,y = measurements
            mask = "inconclusive without isolated aligned stems"
            if all("target_stem" in side and "backing_stem" in side for side in (a,b)):
                mask = {key:masking(side,start,seconds,runner.remaining,cache)
                        for key,side in (("before",a),("after",b))}
            flags = []
            if y["rail_samples"] or y["true_peak_dbtp"]>=0:
                flags.append("clipping risk")
            if y["mono_loss_db"]>x["mono_loss_db"]+3:
                flags.append("mono loss increased over 3 dB")
            if y["max_rise_db"]+6<x["max_rise_db"]:
                flags.append("largest 10 ms rise fell over 6 dB")
            if focus and y["matched_isolated_rms_dbfs"]<x["matched_isolated_rms_dbfs"]-6:
                flags.append("bounded interval fell over 6 dB")
            output.append(dict(index=idx,start=start,seconds=seconds,matched_lufs=target,before=x,after=y,
                               event_window=focus, flags=flags, status="measured",
                               possible_lost_attacks=[i+1 for i,(u,v) in enumerate(zip(x["attacks"],y["attacks"])) if u-v>12],
                               increased_rest_leakage=[i+1 for i,(u,v) in enumerate(zip(x["rests"],y["rests"])) if v-u>6],
                               masking=mask))
        except (ValueError, KeyError, TypeError, IndexError, OSError, EOFError, wave.Error, subprocess.TimeoutExpired) as error:
            output.append(dict(index=pair.get("index") if isinstance(pair,dict) else None,status="inconclusive", reason=str(error)))
