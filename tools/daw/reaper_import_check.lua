-- MG-104 / MG-295 / MG-526: REAPER import check (ReaScript, Lua).
--
-- Run by cmake/owner/reaper_import.cmake (MG-865) as `reaper.exe -nosplash -new <this script>`. It reads a job list,
-- imports each Standard MIDI File into an empty project with REAPER's own Insert Media path (InsertMedia, the API
-- behind Insert > Media file) and writes one JSON report per file describing what REAPER actually holds afterwards.
-- It never edits the MIDI files, never saves a project and never contacts the network. After the done marker it quits
-- REAPER itself: it first replaces the modified scratch project by an empty one written beside the done marker
-- (Main_openProject with the "noprompt:" prefix, so REAPER asks nothing and saves nothing), then runs action 40004
-- (File: Quit REAPER). If REAPER still does not exit, the runner's timeout stops it.
--
-- Inputs (environment variables, set by the runner):
--   MG_REAPER_JOBS    text file, one job per line: <input .mid path> TAB <output .json path> [TAB <input sha256>]
--                     (MG-1156: the optional sha256 is copied into the report as input_sha256 for the sandbox receipt)
--   MG_REAPER_DONE    file written (with "done <n>") after the last report
--   MG_REAPER_RENDER  optional: <input .mid path> TAB <output .wav path>; renders that file once through ReaSynth
--   MG_REAPER_NO_QUIT optional: "1" keeps REAPER open after the run (manual inspection)
--
-- Positions are reported in project quarter notes (QN) as REAPER computes them, plus seconds; the comparison script
-- (`mg_repo_check daw-reaper-reports`, MG-862) converts the file's own ticks to QN with the independent SMF reader.
-- Report schema 2 (MG-1088): each MIDI take also lists every note (note_list: channel, pitch, velocity, start/end in
-- take PPQ and project QN, muted; repeated identical notes kept) and every control event (event_list: kind, channel,
-- number for CC and poly aftertouch, value with pitch bend centred at 0, ppq, qn); the comparer checks them one by one.

local function json_escape(s)
  s = tostring(s)
  s = s:gsub('\\', '\\\\'):gsub('"', '\\"'):gsub('\n', '\\n'):gsub('\r', '\\r'):gsub('\t', '\\t')
  s = s:gsub('[\0-\31]', function(c) return string.format('\\u%04x', c:byte()) end)
  return s
end

local ARRAY = {}
local function arr(t) t = t or {}; setmetatable(t, ARRAY); return t end

local function encode(v, indent)
  indent = indent or ''
  local t = type(v)
  if t == 'nil' then return 'null' end
  if t == 'boolean' then return v and 'true' or 'false' end
  if t == 'number' then
    if v ~= v or v == math.huge or v == -math.huge then return 'null' end
    if math.type and math.type(v) == 'integer' then return tostring(v) end
    if v == math.floor(v) and math.abs(v) < 1e15 then return string.format('%d', v) end
    local s = string.format('%.9f', v):gsub('0+$', '')
    s = s:gsub('%.$', '.0')
    return s
  end
  if t == 'string' then return '"' .. json_escape(v) .. '"' end
  local inner = indent .. '  '
  if getmetatable(v) == ARRAY then
    if #v == 0 then return '[]' end
    local parts = {}
    for i = 1, #v do parts[#parts + 1] = inner .. encode(v[i], inner) end
    return '[\n' .. table.concat(parts, ',\n') .. '\n' .. indent .. ']'
  end
  local keys = {}
  for k in pairs(v) do keys[#keys + 1] = tostring(k) end
  table.sort(keys)
  if #keys == 0 then return '{}' end
  local parts = {}
  for _, k in ipairs(keys) do parts[#parts + 1] = inner .. '"' .. json_escape(k) .. '": ' .. encode(v[k], inner) end
  return '{\n' .. table.concat(parts, ',\n') .. '\n' .. indent .. '}'
end

local function write_file(path, text)
  local f = assert(io.open(path, 'wb'))
  f:write(text)
  f:close()
end

local function r6(x) return math.floor(x * 1e6 + 0.5) / 1e6 end

local function clear_project()
  for i = reaper.CountTracks(0) - 1, 0, -1 do reaper.DeleteTrack(reaper.GetTrack(0, i)) end
  for i = reaper.CountTempoTimeSigMarkers(0) - 1, 0, -1 do reaper.DeleteTempoTimeSigMarker(0, i) end
  local _, nm, nr = reaper.CountProjectMarkers(0)
  for i = nm + nr - 1, 0, -1 do reaper.DeleteProjectMarkerByIndex(0, i) end
  reaper.SetCurrentBPM(0, 120, false)
  reaper.SetEditCurPos(0, false, false)
end

local CHANMSG = { [0x80] = 'note_off', [0x90] = 'note_on', [0xA0] = 'poly_aftertouch', [0xB0] = 'cc',
                  [0xC0] = 'program', [0xD0] = 'channel_pressure', [0xE0] = 'pitch_bend' }

local function take_report(take)
  local rep = {}
  local _, notecnt, cccnt, textcnt = reaper.MIDI_CountEvts(take)
  local n, pmin, pmax, first, last, chans = 0, nil, nil, nil, nil, {}
  local notes = arr()  -- MG-1088 schema 2: every note, repeated identical notes kept
  for i = 0, notecnt - 1 do
    local ok, _, muted, sp, ep, ch, pitch, vel = reaper.MIDI_GetNote(take, i)
    if ok then
      notes[#notes + 1] = { channel = ch, pitch = pitch, velocity = vel, start_ppq = sp, end_ppq = ep, muted = muted,
                            start_qn = r6(reaper.MIDI_GetProjQNFromPPQPos(take, sp)),
                            end_qn = r6(reaper.MIDI_GetProjQNFromPPQPos(take, ep)) }
      n = n + 1
      pmin = (pmin == nil or pitch < pmin) and pitch or pmin
      pmax = (pmax == nil or pitch > pmax) and pitch or pmax
      local sq = reaper.MIDI_GetProjQNFromPPQPos(take, sp)
      local eq = reaper.MIDI_GetProjQNFromPPQPos(take, ep)
      if first == nil or sq < first then first = sq end
      if last == nil or eq > last then last = eq end
      chans[ch + 1] = true
    end
  end
  local chlist = arr()
  for c = 1, 16 do if chans[c] then chlist[#chlist + 1] = c - 1 end end
  rep.notes = n
  rep.pitch_min = pmin
  rep.pitch_max = pmax
  rep.first_note_qn = first and r6(first) or nil
  rep.last_note_end_qn = last and r6(last) or nil
  rep.first_note_sec = first and r6(reaper.TimeMap2_QNToTime(0, first)) or nil
  rep.last_note_end_sec = last and r6(reaper.TimeMap2_QNToTime(0, last)) or nil
  rep.note_channels = chlist
  local programs, cclanes, other = arr(), {}, {}
  local events = arr()  -- MG-1088 schema 2: every control event with channel, time and decoded value
  for i = 0, cccnt - 1 do
    local ok, _, _, ppq, chanmsg, ch, m2, m3 = reaper.MIDI_GetCC(take, i)
    if ok then
      local qn = r6(reaper.MIDI_GetProjQNFromPPQPos(take, ppq))
      local ev = { kind = CHANMSG[chanmsg] or string.format('0x%02X', chanmsg), channel = ch, ppq = ppq, qn = qn }
      if chanmsg == 0xB0 then ev.number = m2; ev.value = m3
      elseif chanmsg == 0xA0 then ev.number = m2; ev.value = m3        -- poly aftertouch: key, pressure
      elseif chanmsg == 0xE0 then ev.value = m3 * 128 + m2 - 8192      -- pitch bend: LSB m2, MSB m3, centred at 0
      else ev.value = m2 end                                           -- program, channel pressure
      events[#events + 1] = ev
      if chanmsg == 0xC0 then
        programs[#programs + 1] = { qn = qn, channel = ch, program = m2 }
      elseif chanmsg == 0xB0 then
        local key = tostring(m2)
        local lane = cclanes[key] or { cc = m2, count = 0, first_qn = qn, last_qn = qn, first_value = m3, last_value = m3 }
        lane.count = lane.count + 1
        if qn < lane.first_qn then lane.first_qn = qn; lane.first_value = m3 end
        if qn >= lane.last_qn then lane.last_qn = qn; lane.last_value = m3 end
        cclanes[key] = lane
      else
        local name = CHANMSG[chanmsg] or string.format('0x%02X', chanmsg)
        local o = other[name] or { count = 0, first_qn = qn, last_qn = qn }
        o.count = o.count + 1
        if qn < o.first_qn then o.first_qn = qn end
        if qn > o.last_qn then o.last_qn = qn end
        other[name] = o
      end
    end
  end
  local lanes = arr()
  local lkeys = {}
  for k in pairs(cclanes) do lkeys[#lkeys + 1] = tonumber(k) end
  table.sort(lkeys)
  for _, k in ipairs(lkeys) do lanes[#lanes + 1] = cclanes[tostring(k)] end
  rep.program_changes = programs
  rep.cc_lanes = lanes
  rep.other_channel_events = other
  local texts = {}
  for i = 0, textcnt - 1 do
    local ok, _, _, _, typ = reaper.MIDI_GetTextSysexEvt(take, i)
    if ok then local k = tostring(typ); texts[k] = (texts[k] or 0) + 1 end
  end
  rep.text_sysex_by_type = texts
  local korder = { cc = 1, program = 2, pitch_bend = 3, channel_pressure = 4, poly_aftertouch = 5 }
  table.sort(notes, function(a, b)
    if a.start_ppq ~= b.start_ppq then return a.start_ppq < b.start_ppq end
    if a.channel ~= b.channel then return a.channel < b.channel end
    if a.pitch ~= b.pitch then return a.pitch < b.pitch end
    if a.end_ppq ~= b.end_ppq then return a.end_ppq < b.end_ppq end
    return a.velocity < b.velocity
  end)
  table.sort(events, function(a, b)
    if a.ppq ~= b.ppq then return a.ppq < b.ppq end
    local ka, kb = korder[a.kind] or 9, korder[b.kind] or 9
    if ka ~= kb then return ka < kb end
    if a.channel ~= b.channel then return a.channel < b.channel end
    if (a.number or -1) ~= (b.number or -1) then return (a.number or -1) < (b.number or -1) end
    return a.value < b.value
  end)
  rep.note_list = notes
  rep.event_list = events
  return rep
end

local function project_report(path)
  local rep = { input = path:match('[^\\/]+$'), reaper_version = reaper.GetAppVersion(), schema_version = 2 }
  local tm = arr()
  for i = 0, reaper.CountTempoTimeSigMarkers(0) - 1 do
    local ok, timepos, measurepos, beatpos, bpm, num, den, linear = reaper.GetTempoTimeSigMarker(0, i)
    if ok then
      tm[#tm + 1] = { index = i, sec = r6(timepos), qn = r6(reaper.TimeMap2_timeToQN(0, timepos)), measure = measurepos,
                      beat = r6(beatpos), bpm = r6(bpm), timesig_num = num, timesig_den = den, linear = linear }
    end
  end
  rep.tempo_timesig_markers = tm
  local markers = arr()
  local _, nm, nr = reaper.CountProjectMarkers(0)
  for i = 0, nm + nr - 1 do
    local ok, isrgn, pos, rgnend, name = reaper.EnumProjectMarkers3(0, i)
    if ok and ok > 0 then
      markers[#markers + 1] = { region = isrgn, sec = r6(pos), qn = r6(reaper.TimeMap2_timeToQN(0, pos)), name = name }
    end
  end
  rep.project_markers = markers
  local tracks = arr()
  for t = 0, reaper.CountTracks(0) - 1 do
    local tr = reaper.GetTrack(0, t)
    local _, name = reaper.GetSetMediaTrackInfo_String(tr, 'P_NAME', '', false)
    local trep = { index = t, name = name, items = arr() }
    for it = 0, reaper.CountTrackMediaItems(tr) - 1 do
      local item = reaper.GetTrackMediaItem(tr, it)
      local pos = reaper.GetMediaItemInfo_Value(item, 'D_POSITION')
      local len = reaper.GetMediaItemInfo_Value(item, 'D_LENGTH')
      local take = reaper.GetActiveTake(item)
      local irep = { position_sec = r6(pos), length_sec = r6(len), position_qn = r6(reaper.TimeMap2_timeToQN(0, pos)),
                     end_qn = r6(reaper.TimeMap2_timeToQN(0, pos + len)), takes = reaper.CountTakes(item) }
      if take then
        local _, tname = reaper.GetSetMediaItemTakeInfo_String(take, 'P_NAME', '', false)
        irep.take_name = tname
        irep.is_midi = reaper.TakeIsMIDI(take)
        if irep.is_midi then irep.midi = take_report(take) end
      end
      trep.items[#trep.items + 1] = irep
    end
    tracks[#tracks + 1] = trep
  end
  rep.tracks = tracks
  rep.track_count = #tracks
  return rep
end

local function import_one(midi, out, sha)
  clear_project()
  local t0 = reaper.time_precise()
  local rv = reaper.InsertMedia(midi, 1)  -- 1 = add new track (multi-track files expand per the import dialog)
  local rep = project_report(midi)
  rep.insert_media_return = rv
  rep.import_seconds = r6(reaper.time_precise() - t0)
  rep.method = 'reaper.InsertMedia(file, 1) into an empty project, edit cursor at 0'
  if sha and sha ~= '' then rep.input_sha256 = sha end
  write_file(out, encode(rep) .. '\n')
end

local function render_one(midi, wav)
  clear_project()
  reaper.InsertMedia(midi, 1)
  local synth = 0
  for t = 0, reaper.CountTracks(0) - 1 do
    if reaper.TrackFX_AddByName(reaper.GetTrack(0, t), 'ReaSynth', false, -1) >= 0 then synth = synth + 1 end
  end
  local dir, file = wav:match('^(.*)[\\/]([^\\/]+)%.wav$')
  reaper.GetSetProjectInfo_String(0, 'RENDER_FILE', dir, true)
  reaper.GetSetProjectInfo_String(0, 'RENDER_PATTERN', file, true)
  reaper.GetSetProjectInfo_String(0, 'RENDER_FORMAT', 'evaw', true)  -- WAV (default 24-bit PCM settings)
  reaper.GetSetProjectInfo(0, 'RENDER_SETTINGS', 0, true)             -- master mix
  reaper.GetSetProjectInfo(0, 'RENDER_BOUNDSFLAG', 1, true)           -- entire project
  reaper.GetSetProjectInfo(0, 'RENDER_SRATE', 44100, true)
  reaper.GetSetProjectInfo(0, 'RENDER_CHANNELS', 2, true)
  reaper.Main_OnCommand(42230, 0)  -- File: Render project, using the most recent render settings, auto-close render dialog
  write_file(wav .. '.json', encode({ input = midi:match('[^\\/]+$'), reasynth_tracks = synth,
                                       tracks = reaper.CountTracks(0), reaper_version = reaper.GetAppVersion() }) .. '\n')
end

local jobs = os.getenv('MG_REAPER_JOBS')
local done = os.getenv('MG_REAPER_DONE')
local count, errors = 0, {}
if jobs then
  for line in io.lines(jobs) do
    local midi, out = line:match('^([^\t]+)\t([^\t\r]+)')
    local sha = line:match('^[^\t]+\t[^\t\r]+\t(%x+)')
    if midi then
      local ok, err = pcall(import_one, midi, out, sha)
      if ok then count = count + 1 else errors[#errors + 1] = midi .. ': ' .. tostring(err) end
    end
  end
end
local render = os.getenv('MG_REAPER_RENDER')
if render and render ~= '' then
  local midi, wav = render:match('^([^\t]+)\t([^\t\r]+)')
  if midi then
    local ok, err = pcall(render_one, midi, wav)
    if not ok then errors[#errors + 1] = 'render ' .. midi .. ': ' .. tostring(err) end
  end
end
clear_project()
if done then write_file(done, 'done ' .. count .. '\n' .. table.concat(errors, '\n') .. '\n') end

local function quit_reaper()
  local dir = done:match('^(.*)[\\/][^\\/]+$')
  if dir then
    local empty = dir .. '/reaper-empty-scratch.rpp'
    write_file(empty, '<REAPER_PROJECT 0.1 "" 0\n>\n')
    reaper.Main_openProject('noprompt:' .. empty)
  end
  reaper.Main_OnCommand(40004, 0)  -- File: Quit REAPER
end
if done and os.getenv('MG_REAPER_NO_QUIT') ~= '1' then pcall(quit_reaper) end
