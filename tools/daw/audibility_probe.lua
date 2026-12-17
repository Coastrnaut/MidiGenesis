-- MG-3608: REAPER audibility probe renders (ReaScript, Lua). Run by the Music session inside REAPER; the build, the
-- tests and the gates never need REAPER. One render per planned cell: a single note on one lane of the pinned template
-- project, with that cell's controller context, the title's mix settings and (for horns) the articulation keyswitch.
-- It writes the raw measurement (measurement.json beside probe.wav) and nothing else; `studio audibility receipt`
-- measures the WAV and writes the receipts. It never saves the template, never contacts the network and quits REAPER
-- when done.
--
-- Inputs:
--   MG_ROOT               the working root (for example C:/GIT/MidiGenesis-tmp/funk/music-work/cal), holding jobs.tsv
--                         written by `studio audibility plan`. Never build/funk-coordination.
--   MG_AUDIBILITY_PERMIT  sha256 of the operator permit; must equal the permit named on the first line of jobs.tsv.
--   MG_AUDIBILITY_REPEATS optional: renders per cell (default 1); repeats are probe-2.wav, probe-3.wav, ...
--   KIT_WAIT              optional: seconds to wait after opening the template for Kontakt to load (default 20).
--   MG_NO_QUIT            optional: "1" keeps REAPER open afterwards.
-- Lay-out per cell (project seconds): controller state at 0, keyswitch note at 0.75 s (0.05 s long), attack at
-- 1.0 s, note off at 1.0 + gate, CC11 curve points at 1.0 + t; render 0 .. 1.0 + max(gate, 0.4) + 0.3 s (at most 12 s; decision 138).
-- Lease: <root>/lease.lock while running (refused when present). Journal: <root>/journal.jsonl.

local R = (os.getenv("MG_ROOT") or ""):gsub("\\", "/"):gsub("/$", "")
-- This script's own path: `studio audibility receipt` hashes the file and pins it (probe_script_sha256).
local SCRIPT_PATH = ((debug.getinfo(1, "S").source or ""):gsub("^@", ""):gsub("\\", "/"))
local ATTACK, KS_AT, KS_LEN, TAIL, WMIN, MAXLEN = 1.0, 0.75, 0.05, 0.3, 0.4, 12.0

local function esc(s) s = tostring(s) return (s:gsub('\\', '\\\\'):gsub('"', '\\"'):gsub('[%c]', function(c) return string.format('\\u%04x', c:byte()) end)) end
local function enc(v)
  local t = type(v)
  if t == "nil" then return "null" elseif t == "boolean" then return v and "true" or "false"
  elseif t == "number" then if v ~= v or v == math.huge or v == -math.huge then return "null" end
    if math.type and math.type(v) == "integer" then return tostring(v) end return string.format("%.9g", v)
  elseif t == "string" then return '"' .. esc(v) .. '"' end
  if v[1] ~= nil or next(v) == nil and getmetatable(v) == "array" then local p = {} for i = 1, #v do p[i] = enc(v[i]) end return "[" .. table.concat(p, ",") .. "]" end
  local keys = {} for k in pairs(v) do keys[#keys + 1] = k end table.sort(keys)
  local p = {} for _, k in ipairs(keys) do p[#p + 1] = '"' .. esc(k) .. '":' .. enc(v[k]) end return "{" .. table.concat(p, ",") .. "}"
end
local function arr(t) return setmetatable(t or {}, {__metatable = "array"}) end
local function journal(stage, extra)
  local f = io.open(R .. "/journal.jsonl", "a") if not f then return end
  local line = extra or {} line.stage = stage line.when = os.time() f:write(enc(line), "\n") f:close()
end
local function exists(p) local f = io.open(p, "r") if f then f:close() return true end return false end
local function quit()
  if os.getenv("MG_NO_QUIT") == "1" then return end
  for i = reaper.CountTracks(0) - 1, 0, -1 do reaper.DeleteTrack(reaper.GetTrack(0, i)) end
  reaper.Main_SaveProjectEx(0, R .. "/work-empty.RPP", 0)      -- the template itself is never saved
  reaper.Main_OnCommand(40004, 0)
end
local function refuse(why)
  if R ~= "" then local f = io.open(R .. "/refused.txt", "w") if f then f:write(why, "\n") f:close() end journal("refused", {reason = why}) end
  reaper.ShowConsoleMsg("audibility_probe: refused: " .. why .. "\n")
end

-- ---------- start checks: root, lease, permit, jobs ----------
if R == "" then return refuse("MG_ROOT is not set") end
if R:find("funk%-coordination") then return refuse("MG_ROOT must not be inside build/funk-coordination") end
if exists(R .. "/lease.lock") then return refuse("lease.lock present: another render holds this root") end
local jobsFile = io.open(R .. "/jobs.tsv") if not jobsFile then return refuse("no jobs.tsv (run studio audibility plan)") end
local head = jobsFile:read("l")
local permit, template, kit = head:match("^permit\t(%x+)\ttemplate\t([^\t]+)\tkit\t([^\t]+)$")
if not permit or permit ~= os.getenv("MG_AUDIBILITY_PERMIT") then jobsFile:close() return refuse("MG_AUDIBILITY_PERMIT does not match the plan's permit") end
local jobs = {}
for l in jobsFile:lines() do
  local f = {} for x in (l .. "\t"):gmatch("([^\t]*)\t") do f[#f + 1] = x end
  if #f == 11 then
    local curve = {} if f[11] ~= "-" then for t, v in f[11]:gmatch("([%d%.]+):(%d+)") do curve[#curve + 1] = {tonumber(t), tonumber(v)} end end
    local opt = function(s) return s ~= "-" and tonumber(s) or nil end
    jobs[#jobs + 1] = {id = f[1], dir = f[2], track = f[3], trigger = tonumber(f[4]), velocity = tonumber(f[5]), gate = tonumber(f[6]),
      cc7 = opt(f[7]), cc11 = opt(f[8]), bend = opt(f[9]), keyswitch = opt(f[10]), curve = curve}
  end
end
jobsFile:close()
local lease = io.open(R .. "/lease.lock", "w") lease:write("audibility_probe ", os.time(), "\n") lease:close()
journal("start", {jobs = #jobs, permit = permit, template = template})

-- ---------- open the template ----------
reaper.Main_openProject("noprompt:" .. template)
local lane = {}
for i = 0, reaper.CountTracks(0) - 1 do local t = reaper.GetTrack(0, i) local _, n = reaper.GetTrackName(t) local k = n:match("^(%d%d) ") if k then lane[k] = t end end
local function strip(t) for f = reaper.TrackFX_GetCount(t) - 1, 0, -1 do local _, n = reaper.TrackFX_GetFXName(t, f, "") if n:find("mg_strip") or n:find("MidiGenesis strip") then return f end end return reaper.TrackFX_GetCount(t) - 1 end
local function tsv(path, pattern) local out = {} local f = io.open(path) if f then for l in f:lines() do local m = {l:match(pattern)} if #m > 0 then out[#out + 1] = m end end f:close() end return out end
local function setKontakt(t, name, value)
  for x = 0, reaper.TrackFX_GetCount(t) - 1 do local _, fn = reaper.TrackFX_GetFXName(t, x, "") if fn:find("Kontakt") then
    for p = 0, reaper.TrackFX_GetNumParams(t, x) - 1 do local _, nm = reaper.TrackFX_GetParamName(t, x, p, "") if nm == name then reaper.TrackFX_SetParamNormalized(t, x, p, value) return true end end end end
  return false
end
local function kset(problems)
  for _, m in ipairs(tsv(kit .. "/kset.tsv", "^(%d%d)\t([^\t]+)\t(%S+)")) do local t = lane[m[1]]
    if t and m[2] == "PLAYOFFSET" then reaper.SetMediaTrackInfo_Value(t, "I_PLAY_OFFSET_FLAG", 0) reaper.SetMediaTrackInfo_Value(t, "D_PLAY_OFFSET", tonumber(m[3]))
    elseif t and not setKontakt(t, m[2], tonumber(m[3])) then problems[#problems + 1] = "NO KSET " .. m[1] .. " " .. m[2] end end
end
local function wait(sec, go) local t = reaper.time_precise() local function w() if reaper.time_precise() - t < sec then reaper.defer(w) else go() end end w() end
local function num(k, v) reaper.GetSetProjectInfo(0, k, v, true) end
local function text(k, v) reaper.GetSetProjectInfo_String(0, k, v, true) end

local n = 0
local nextjob
local function finish()
  journal("done", {jobs = n - 1}) os.remove(R .. "/lease.lock")
  local f = io.open(R .. "/done.flag", "w") if f then f:close() end
  quit()
end

nextjob = function()
  n = n + 1 local j = jobs[n]
  if not j or exists(R .. "/stop-now") then return finish() end
  local problems = {}
  local k = j.track:match("^(%d%d) ")
  local t = k and lane[k]
  if not t then problems[#problems + 1] = "NO TRACK " .. j.track end
  for i = 0, reaper.CountTracks(0) - 1 do local tr = reaper.GetTrack(0, i) for f = 0, reaper.TrackFX_GetCount(tr) - 1 do local _, nm = reaper.TrackFX_GetFXName(tr, f, "") if reaper.TrackFX_GetOffline(tr, f) or nm == "" then problems[#problems + 1] = "OFFLINE " .. i .. " " .. nm end end end
  for _, tr in pairs(lane) do while reaper.CountTrackMediaItems(tr) > 0 do reaper.DeleteTrackMediaItem(tr, reaper.GetTrackMediaItem(tr, 0)) end end
  for i = reaper.CountTempoTimeSigMarkers(0) - 1, 0, -1 do reaper.DeleteTempoTimeSigMarker(0, i) end
  if reaper.CountTempoTimeSigMarkers(0) > 0 then problems[#problems + 1] = "TEMPO LEFT" end
  local window = math.max(j.gate, WMIN)  -- decision 138: attack + max(gate, 0.4 s)
  local stop = math.min(ATTACK + window + TAIL, MAXLEN)
  local emitted, timeError = nil, nil
  if t then
    local targets = {t} if k == "02" and lane["28"] then targets[2] = lane["28"] end      -- the snare plate copy, as the kit routes it
    for _, tr in ipairs(targets) do
      local item = reaper.CreateNewMIDIItemInProj(tr, 0, stop, false) reaper.SetMediaItemInfo_Value(item, "B_LOOPSRC", 0)
      local take = reaper.GetActiveTake(item)
      local ppq = function(s) return reaper.MIDI_GetPPQPosFromProjTime(take, s) end
      if j.cc7 then reaper.MIDI_InsertCC(take, false, false, ppq(0), 0xB0, 0, 7, j.cc7) end
      if j.cc11 then reaper.MIDI_InsertCC(take, false, false, ppq(0), 0xB0, 0, 11, j.cc11) end
      if j.bend then reaper.MIDI_InsertCC(take, false, false, ppq(0), 0xE0, 0, j.bend % 128, j.bend // 128) end
      for _, p in ipairs(j.curve) do reaper.MIDI_InsertCC(take, false, false, ppq(ATTACK + p[1]), 0xB0, 0, 11, p[2]) end
      if j.keyswitch then reaper.MIDI_InsertNote(take, false, false, ppq(KS_AT), ppq(KS_AT + KS_LEN), 0, j.keyswitch, 100, true) end
      reaper.MIDI_InsertNote(take, false, false, ppq(ATTACK), ppq(ATTACK + j.gate), 0, j.trigger, j.velocity, true)
      reaper.MIDI_Sort(take)
      if tr == t then
        local _, notes = reaper.MIDI_CountEvts(take)
        for i = 0, notes - 1 do local _, _, _, sp, _, _, pitch, vel = reaper.MIDI_GetNote(take, i)
          if pitch == j.trigger then emitted = {pitch, vel} timeError = reaper.MIDI_GetProjTimeFromPPQPos(take, sp) - ATTACK end end
      end
    end
    for kk, tr in pairs(lane) do reaper.SetMediaTrackInfo_Value(tr, "B_MUTE", (kk == k or kk == "39" or (k == "02" and kk == "28") or (k and k >= "02" and k <= "05" and kk == "01")) and 0 or 1) end
    for kk, tr in pairs(lane) do local on = (reaper.CountTrackMediaItems(tr) > 0 or (kk == "01" and k >= "02" and k <= "05")) and 1 or 0
      if reaper.GetMediaTrackInfo_Value(tr, "I_FXEN") ~= on then reaper.SetMediaTrackInfo_Value(tr, "I_FXEN", on) end end
  end
  -- Kit levels, then the title's gain, fxset and delay (as render.lua applies them), then kset twice 2 s apart.
  local base = {} for _, m in ipairs(tsv(kit .. "/levels.tsv", "(%d%d)\t(%S+)")) do base[m[1]] = tonumber(m[2]) end
  for kk, tr in pairs(lane) do if base[kk] then reaper.TrackFX_SetParam(tr, strip(tr), 3, base[kk]) end end
  kset(problems)
  for _, m in ipairs(tsv(j.dir .. "/fxset.tsv", "^(%d%d)\t([^\t]+)\t([^\t]+)\t(%S+)")) do local tr, done = lane[m[1]], false
    if tr then for x = 0, reaper.TrackFX_GetCount(tr) - 1 do local _, fn = reaper.TrackFX_GetFXName(tr, x, "") if fn:find(m[2], 1, true) then
      for p = 0, reaper.TrackFX_GetNumParams(tr, x) - 1 do local _, nm = reaper.TrackFX_GetParamName(tr, x, p, "") if nm == m[3] then reaper.TrackFX_SetParamNormalized(tr, x, p, tonumber(m[4])) done = true break end end end end end
    if not done then problems[#problems + 1] = "NO FXSET " .. table.concat(m, " ") end end
  for _, m in ipairs(tsv(j.dir .. "/gain.tsv", "(%d%d)\t(%S+)")) do local tr = lane[m[1]] if tr and base[m[1]] then reaper.TrackFX_SetParam(tr, strip(tr), 3, base[m[1]] + tonumber(m[2])) end end
  do local ms = 90 local df = io.open(j.dir .. "/delay.txt") if df then ms = tonumber(df:read("l")) or 90 df:close() end
    for i = 0, reaper.CountTracks(0) - 1 do local tr = reaper.GetTrack(0, i) local _, nm = reaper.GetSetMediaTrackInfo_String(tr, "P_NAME", "", false)
      if nm:sub(1, 9) == "bus delay" then for x = 0, reaper.TrackFX_GetCount(tr) - 1 do local _, fn = reaper.TrackFX_GetFXName(tr, x, "") if fn:find("ReaDelay") then
        local p = -1 for q = 0, reaper.TrackFX_GetNumParams(tr, x) - 1 do local _, pn = reaper.TrackFX_GetParamName(tr, x, q, "") if pn == "1: Length (time)" then p = q break end end
        if p < 0 then problems[#problems + 1] = "NO DELAY PARAMETER" else
          local function at(v) reaper.TrackFX_SetParamNormalized(tr, x, p, v) local _, s = reaper.TrackFX_GetFormattedParamValue(tr, x, p, "") return tonumber((s:gsub(",", ""):match("[-+]?%d+%.?%d*"))) end
          local lo, hi = 0, 1 for _ = 1, 30 do local m = (lo + hi) / 2 local g = at(m) if g == nil then break end if g < ms then lo = m else hi = m end end at((lo + hi) / 2) end end end end end end
  local repeats = math.max(1, math.floor(tonumber(os.getenv("MG_AUDIBILITY_REPEATS") or "1") or 1))
  wait(2, function()
    kset(problems)
    num("RENDER_SETTINGS", 0) num("RENDER_BOUNDSFLAG", 0) num("RENDER_STARTPOS", 0) num("RENDER_ENDPOS", stop)
    num("RENDER_SRATE", 44100) num("RENDER_CHANNELS", 2) num("RENDER_ADDTOPROJ", 0)
    text("RENDER_FILE", j.dir) text("RENDER_FORMAT", "ZXZhdyAAAA==")
    -- The exact session state that renders this cell: every plug-in parameter of every track (the receipt hashes it).
    local st = io.open(j.dir .. "/fx-state.tsv", "w")
    for i = 0, reaper.CountTracks(0) - 1 do local tr = reaper.GetTrack(0, i) local _, tn = reaper.GetTrackName(tr)
      st:write("track\t", tn, "\t", reaper.GetMediaTrackInfo_Value(tr, "B_MUTE"), "\t", reaper.GetMediaTrackInfo_Value(tr, "I_FXEN"), "\n")
      for x = 0, reaper.TrackFX_GetCount(tr) - 1 do local _, fn = reaper.TrackFX_GetFXName(tr, x, "")
        st:write("fx\t", tn, "\t", x, "\t", fn, "\t", tostring(reaper.TrackFX_GetEnabled(tr, x)), "\n")
        for p = 0, reaper.TrackFX_GetNumParams(tr, x) - 1 do st:write(string.format("p\t%d\t%d\t%.6f\n", x, p, reaper.TrackFX_GetParamNormalized(tr, x, p))) end end end
    st:close()
    local names = arr()
    for r = 1, repeats do local base = r == 1 and "probe" or ("probe-" .. r) os.remove(j.dir .. "/" .. base .. ".wav")
      text("RENDER_PATTERN", base) reaper.Main_OnCommand(42230, 0) names[#names + 1] = base .. ".wav"
      if not exists(j.dir .. "/" .. base .. ".wav") then problems[#problems + 1] = "RENDER MISSING " .. base end end
    local rest = arr() for i = 2, #names do rest[#rest + 1] = names[i] end
    local m = {schema = "mg.audibility.measurement/1", cell_id = j.id, wav = names[1], repeats = rest,
      render = {origin_s = 0, attack_s = ATTACK, end_s = stop, sample_rate = 44100, channels = 2, reaper_version = reaper.GetAppVersion(),
                permit_sha256 = permit, script_path = SCRIPT_PATH, keyswitch_at_s = j.keyswitch and KS_AT or nil},
      readback = {emitted_key = emitted and emitted[1] or nil, emitted_velocity = emitted and emitted[2] or nil,
                  time_error_s = timeError, problems = arr(problems)}}
    local f = io.open(j.dir .. "/measurement.json", "w") f:write(enc(m), "\n") f:close()
    journal("rendered", {cell = j.id, problems = #problems})
    nextjob()
  end)
end

wait(tonumber(os.getenv("KIT_WAIT") or "20") or 20, nextjob)
