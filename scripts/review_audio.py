"""Read-only measurements of matching, supplied short PCM windows. No rendering."""
from array import array
import json
import math
from pathlib import Path
import shutil
import subprocess
import wave

from review_evidence import safe, require


def db(x):
    return 20*math.log10(max(1e-9,x))


def window(binding, midi_hash, start, seconds, remaining, digest_cache, band=False):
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
        require(f.getnchannels()==2 and f.getsampwidth()==2 and 8000 <= rate <= 96000,
                "use stereo 16-bit PCM at 8..96 kHz")
        f.setpos(round(offset*rate))
        count = round(seconds*rate)
        raw = f.readframes(count)
        require(len(raw)==count*4, "short WAV")
    exe = shutil.which("ffmpeg")
    require(exe, "FFmpeg unavailable")
    cmd = [exe,"-hide_banner","-nostats","-f","s16le","-ar",str(rate),"-ac","2","-i","pipe:0",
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
    x = array("h",raw)
    power = sum(v*v for v in x)
    mono = sum((a+b)**2 for a,b in zip(x[::2], x[1::2]))/2
    step = 2*round(rate*.01)
    frames = [db(math.sqrt(sum(v*v for v in x[i:i+step])/len(x[i:i+step]))/32768)
              for i in range(0,len(x),step)]
    remaining()
    return dict(lufs=loud,true_peak_dbtp=float(levels["input_tp"]),peak_dbfs=db(max(map(abs,x))/32768),
                rail_samples=sum(v in (-32768,32767) for v in x), mono_loss_db=-db(math.sqrt(mono/power)),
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
            idx, start, seconds = pair["index"], pair["start"], pair["seconds"]
            require(type(idx) is int and 1<=idx<=len(report["results"]), "unavailable candidate")
            row = report["results"][idx-1]
            a, b = pair["before"], pair["after"]
            require(all(a[k] and a[k] == b[k] for k in ("kit","mix")), "different or missing render settings")
            measurements = []
            for side, expected in ((a,report["baseline"]), (b,row["scores"])):
                m = window(side,expected["midi_sha256"],start,seconds,runner.remaining,cache)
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
                for key in ("rests","attacks"):
                    m[key] = [v+gain for v in m[key]]
            x,y = measurements
            mask = "inconclusive without isolated aligned stems"
            if all("target_stem" in side and "backing_stem" in side for side in (a,b)):
                mask = {key:masking(side,start,seconds,runner.remaining,cache)
                        for key,side in (("before",a),("after",b))}
            output.append(dict(index=idx,start=start,seconds=seconds,matched_lufs=target,before=x,after=y,
                               possible_lost_attacks=[i+1 for i,(u,v) in enumerate(zip(x["attacks"],y["attacks"])) if u-v>12],
                               increased_rest_leakage=[i+1 for i,(u,v) in enumerate(zip(x["rests"],y["rests"])) if v-u>6],
                               masking=mask))
        except (ValueError, KeyError, TypeError, IndexError, OSError, EOFError, wave.Error, subprocess.TimeoutExpired) as error:
            output.append(dict(status="inconclusive", reason=str(error)))
