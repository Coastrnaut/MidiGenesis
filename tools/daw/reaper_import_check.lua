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
--   MG_REAPER_STARTED optional: file written first thing ("started <REAPER version>"), the start heartbeat
--   MG_REAPER_LOAD_TIMEOUT optional, seconds (default 60): after each import the script checks once per reaper.defer tick, reading
--                     the active project (EnumProjects(-1)), until it holds at least the file's tracks with channel
--                     events (read from the SMF itself), every item has a readable MIDI take, it has notes, and this has
--                     stayed unchanged for 0.3 s; past the timeout the report says load_timeout: true. Each report records
--                     load_wait_seconds, expected_tracks_from_file and the project's identity (name, pointer, counts).
--   MG_REAPER_IMPORT  optional import mechanism (MG-1156, recorded in each report as import_mechanism with the rule):
--                     "auto" (default): insert for a file with at most one track of channel events, open otherwise;
--                     "insert": reaper.InsertMedia(file, 1), Insert > Media file; a multitrack file makes REAPER ask its
--                     MIDI File Import question unless the settings answer it;
--                     "open": reaper.Main_openProject("noprompt:" .. file), File > Open of the MIDI file as a project
--                     (REAPER expands its tracks and reads its tempo map and markers without the import question;
--                     "noprompt:" only stops the save-changes question for the previous scratch project). Nothing is
--                     ever saved, so the opened file is only read.
--   MG_REAPER_EDIT    optional (MG-1090 roundtrip): a folder. After the first job's report (the "before" report) the
--                     script makes one deterministic edit in REAPER: note 0 of the first track with notes, notes sorted
--                     by (start, pitch, end, velocity, channel), pitch +1 (-1 at 127), with MIDI_SetNote and MIDI_Sort.
--                     It writes <folder>/edit.txt (the edit as TRACK:0:pitch:+1), <folder>/after.json (the report of
--                     what REAPER holds after the edit) and <folder>/edited.mid: a Standard MIDI File (format 1, 960
--                     ticks per quarter note) written by this script from REAPER's own take events (MIDI_GetAllEvts),
--                     tempo/time signature markers and project markers, because REAPER's Export project MIDI needs its
--                     dialog. Export method in the report: "scripted: MIDI_GetAllEvts to SMF".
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

-- MG-1156: tracks of a Standard MIDI File that hold channel events (what REAPER makes a track of), read from the file
-- itself so the load wait never trusts REAPER's own count. nil when the file is not an SMF.
local function smf_channel_tracks(path)
  local f = io.open(path, 'rb')
  if not f then return nil end
  local d = f:read('a')
  f:close()
  if d:sub(1, 4) ~= 'MThd' or #d < 14 then return nil end
  local function varlen(p)
    local v = 0
    repeat
      local b = d:byte(p) or 0
      p = p + 1
      v = (v << 7) | (b & 0x7F)
    until b < 0x80 or p > #d
    return v, p
  end
  local pos, n = 9 + string.unpack('>I4', d, 5), 0
  while pos + 7 <= #d do
    local id, len = d:sub(pos, pos + 3), string.unpack('>I4', d, pos + 4)
    local p, e, rs, chan = pos + 8, math.min(pos + 7 + len, #d), 0, false
    if id == 'MTrk' then
      while p <= e do
        local _
        _, p = varlen(p)
        local st = d:byte(p)
        if not st then break end
        if st >= 0x80 then p = p + 1 else st = rs end
        if st == 0xFF then
          local l
          l, p = varlen(p + 1)
          p = p + l
        elseif st == 0xF0 or st == 0xF7 then
          local l
          l, p = varlen(p)
          p = p + l
        elseif st >= 0x80 then
          chan, rs = true, st
          local hi = st & 0xF0
          p = p + ((hi == 0xC0 or hi == 0xD0) and 1 or 2)
        else
          break
        end
      end
      if chan then n = n + 1 end
    end
    pos = pos + 8 + len
  end
  return n
end

-- What the active project holds now: track count, item count, MIDI notes in active takes, and whether every item has a
-- MIDI take whose events can be read (its source is loaded).
local function load_state()
  local proj, projfn = reaper.EnumProjects(-1)
  local tracks, items, notes, ready = reaper.CountTracks(proj), reaper.CountMediaItems(proj), 0, true
  for i = 0, items - 1 do
    local take = reaper.GetActiveTake(reaper.GetMediaItem(proj, i))
    if not take or not reaper.TakeIsMIDI(take) then
      ready = false
    else
      local ok, n = reaper.MIDI_CountEvts(take)
      if ok then notes = notes + n else ready = false end
    end
  end
  return { proj = proj, projfn = projfn or '', tracks = tracks, items = items, notes = notes, ready = ready }
end

local LOAD_TIMEOUT = tonumber(os.getenv('MG_REAPER_LOAD_TIMEOUT') or '') or 60
local SETTLE = 0.3  -- seconds the loaded state must stay unchanged

-- Import mechanism per job (MG_REAPER_IMPORT): insert, open, or auto (default): Insert > Media for a file with at most
-- one track of channel events (run 3: imported at once), File > Open for a multitrack file (no import question).
local function choose_mechanism(j)
  local m = os.getenv('MG_REAPER_IMPORT') or ''
  if m == 'insert' or m == 'open' then
    j.mechanism, j.mechanism_rule = m, 'fixed ' .. m
  else
    j.mechanism = (j.expected_tracks or 2) <= 1 and 'insert' or 'open'
    j.mechanism_rule = 'auto: ' .. tostring(j.expected_tracks) .. ' track(s) with channel events -> ' .. j.mechanism
  end
end

local function finish_import(j, st)
  local rep = project_report(j.midi)
  rep.insert_media_return = j.insert_return
  rep.import_mechanism = j.mechanism
  rep.import_mechanism_rule = j.mechanism_rule
  rep.load_ticks = j.ticks
  rep.import_seconds = r6(reaper.time_precise() - j.t0)
  rep.load_wait_seconds = r6(reaper.time_precise() - j.t0)
  rep.load_timeout = j.load_timeout or false
  rep.expected_tracks_from_file = j.expected_tracks
  rep.project = { name = st.projfn:match('[^\\/]*$'), pointer = tostring(st.proj), tracks = st.tracks, items = st.items,
                  notes = st.notes, sources_ready = st.ready }
  rep.method = (j.mechanism == 'open' and 'reaper.Main_openProject("noprompt:" .. file): the MIDI file opened as a project'
                                       or 'reaper.InsertMedia(file, 1) into an emptied project, edit cursor at 0') ..
               ', then one load check per reaper.defer tick until it is loaded'
  if j.sha and j.sha ~= '' then rep.input_sha256 = j.sha end
  local run = os.getenv('MG_REAPER_RUN')
  if run and run ~= '' then  -- MG-1156: which run, and whether this REAPER uses the run's own settings folder (no paths)
    local function plain(p) return ((p or ''):gsub('\\', '/'):gsub('/+$', ''):lower()) end
    local own = plain(reaper.GetResourcePath()) == plain(os.getenv('MG_REAPER_CONFIG_DIR'))
    rep.instance = { run = run, settings = own and 'sandbox' or 'other' }
  end
  if reaper.get_config_var_string then  -- MG-1156: the MIDI import answers REAPER used
    local ok, v = reaper.get_config_var_string('midiimport')
    if ok then rep.midiimport_config = v end
  end
  write_file(j.out, encode(rep) .. '\n')
  return rep
end

-- ---------- MG-1090: one scripted edit, the after report and an SMF of what REAPER holds ----------
local function vlq(n)
  local bytes = { n & 0x7F }
  n = n >> 7
  while n > 0 do table.insert(bytes, 1, (n & 0x7F) | 0x80); n = n >> 7 end
  return string.char(table.unpack(bytes))
end

local function smf_track(events)  -- events: { tick, order, bytes }, written in (tick, order) order
  table.sort(events, function(a, b) if a[1] ~= b[1] then return a[1] < b[1] end return a[2] < b[2] end)
  local parts, last = {}, 0
  for _, e in ipairs(events) do
    parts[#parts + 1] = vlq(e[1] - last) .. e[3]
    last = e[1]
  end
  parts[#parts + 1] = vlq(0) .. '\255\47\0'
  local body = table.concat(parts)
  return 'MTrk' .. string.pack('>I4', #body) .. body
end

local function meta(typ, data) return '\255' .. string.char(typ) .. vlq(#data) .. data end

local function export_smf(path)
  local PPQ = 960
  local function tick(qn) return math.floor(qn * PPQ + 0.5) end
  local chunks = {}
  local cond, ord = {}, 0
  for i = 0, reaper.CountTempoTimeSigMarkers(0) - 1 do
    local ok, timepos, _, _, bpm, num, den = reaper.GetTempoTimeSigMarker(0, i)
    if ok then
      local t = tick(reaper.TimeMap2_timeToQN(0, timepos))
      local us = math.floor(60000000 / bpm + 0.5)
      ord = ord + 1
      cond[#cond + 1] = { t, ord, meta(0x51, string.char((us >> 16) & 0xFF, (us >> 8) & 0xFF, us & 0xFF)) }
      if num and num > 0 then
        local pow = 0
        while pow < 8 and (1 << pow) < den do pow = pow + 1 end
        ord = ord + 1
        cond[#cond + 1] = { t, ord, meta(0x58, string.char(num, pow, 24, 8)) }
      end
    end
  end
  local _, nm, nr = reaper.CountProjectMarkers(0)
  for i = 0, nm + nr - 1 do
    local ok, isrgn, pos, _, name = reaper.EnumProjectMarkers3(0, i)
    if ok and ok > 0 and not isrgn then
      ord = ord + 1
      cond[#cond + 1] = { tick(reaper.TimeMap2_timeToQN(0, pos)), ord, meta(0x06, name) }
    end
  end
  chunks[#chunks + 1] = smf_track(cond)
  for t = 0, reaper.CountTracks(0) - 1 do
    local tr = reaper.GetTrack(0, t)
    local _, name = reaper.GetSetMediaTrackInfo_String(tr, 'P_NAME', '', false)
    local evs, o = { { 0, 0, meta(0x03, name) } }, 0
    for it = 0, reaper.CountTrackMediaItems(tr) - 1 do
      local take = reaper.GetActiveTake(reaper.GetTrackMediaItem(tr, it))
      if take and reaper.TakeIsMIDI(take) then
        local ok, buf = reaper.MIDI_GetAllEvts(take, '')
        local pos, ppq = 1, 0
        local raw = {}
        while ok and pos + 8 <= #buf do
          local offs, flags, len = string.unpack('<i4Bi4', buf, pos)
          pos = pos + 9
          local msg = buf:sub(pos, pos + len - 1)
          pos = pos + len
          ppq = ppq + offs
          raw[#raw + 1] = { ppq, flags, msg }
        end
        for i, r in ipairs(raw) do
          local msg, st = r[3], r[3]:byte(1) or 0
          local t = tick(reaper.MIDI_GetProjQNFromPPQPos(take, r[1]))
          local last = i == #raw
          if last and #msg == 3 and (st & 0xF0) == 0xB0 and msg:byte(2) == 123 then
            -- REAPER's end-of-item all-notes-off marker: not a recorded event
          elseif st == 0xFF then
            local typ = msg:byte(2) or 0
            if typ ~= 0x0F then o = o + 1; evs[#evs + 1] = { t, o, meta(typ, msg:sub(3)) } end  -- 0x0F: REAPER notation
          elseif st == 0xF0 then
            o = o + 1; evs[#evs + 1] = { t, o, '\240' .. vlq(#msg - 1) .. msg:sub(2) }
          elseif st >= 0x80 and (r[2] & 2) == 0 then  -- flags & 2: muted event, left out as REAPER plays it
            o = o + 1; evs[#evs + 1] = { t, o, msg }
          end
        end
      end
    end
    chunks[#chunks + 1] = smf_track(evs)
  end
  write_file(path, 'MThd' .. string.pack('>I4I2I2I2', 6, 1, #chunks, PPQ) .. table.concat(chunks))
end

local function edit_and_export(dir, midi, sha)
  for t = 0, reaper.CountTracks(0) - 1 do
    local tr = reaper.GetTrack(0, t)
    local _, name = reaper.GetSetMediaTrackInfo_String(tr, 'P_NAME', '', false)
    for it = 0, reaper.CountTrackMediaItems(tr) - 1 do
      local take = reaper.GetActiveTake(reaper.GetTrackMediaItem(tr, it))
      if take and reaper.TakeIsMIDI(take) then
        local _, notecnt = reaper.MIDI_CountEvts(take)
        local list = {}
        for i = 0, notecnt - 1 do
          local ok, _, _, sp, ep, ch, pitch, vel = reaper.MIDI_GetNote(take, i)
          if ok then list[#list + 1] = { i = i, sp = sp, ep = ep, ch = ch, pitch = pitch, vel = vel } end
        end
        if #list > 0 then
          table.sort(list, function(a, b)
            if a.sp ~= b.sp then return a.sp < b.sp end
            if a.pitch ~= b.pitch then return a.pitch < b.pitch end
            if a.ep ~= b.ep then return a.ep < b.ep end
            if a.vel ~= b.vel then return a.vel < b.vel end
            return a.ch < b.ch
          end)
          local n = list[1]
          local delta = n.pitch < 127 and 1 or -1
          reaper.MIDI_SetNote(take, n.i, nil, nil, nil, nil, nil, n.pitch + delta, nil, true)
          reaper.MIDI_Sort(take)
          local edit = name .. ':0:pitch:' .. (delta > 0 and '+1' or '-1')
          write_file(dir .. '/edit.txt', edit .. '\n')
          local after = project_report(midi)
          after.method = 'scripted edit ' .. edit .. ' after the import'
          after.export_method = 'scripted: MIDI_GetAllEvts to SMF'
          if sha and sha ~= '' then after.input_sha256 = sha end
          write_file(dir .. '/after.json', encode(after) .. '\n')
          export_smf(dir .. '/edited.mid')
          return
        end
      end
    end
  end
  error('no track with notes to edit')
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

-- Start heartbeat (MG-1156): written before anything else, so a failed run shows whether the script ran at all.
local started = os.getenv('MG_REAPER_STARTED')
if started and started ~= '' then write_file(started, 'started ' .. reaper.GetAppVersion() .. '\n') end

local jobs = os.getenv('MG_REAPER_JOBS')
local done = os.getenv('MG_REAPER_DONE')
local count, errors = 0, {}
local edit_dir = os.getenv('MG_REAPER_EDIT')
local queue = {}
if jobs then
  for line in io.lines(jobs) do
    local midi, out = line:match('^([^\t]+)\t([^\t\r]+)')
    local sha = line:match('^[^\t]+\t[^\t\r]+\t(%x+)')
    if midi then queue[#queue + 1] = { midi = midi, out = out, sha = sha } end
  end
end

local function quit_reaper()
  local dir = done:match('^(.*)[\\/][^\\/]+$')
  if dir then
    local empty = dir .. '/reaper-empty-scratch.rpp'
    write_file(empty, '<REAPER_PROJECT 0.1 "" 0\n>\n')
    reaper.Main_openProject('noprompt:' .. empty)
  end
  reaper.Main_OnCommand(40004, 0)  -- File: Quit REAPER
end

local function finish_all()
  local render = os.getenv('MG_REAPER_RENDER')
  if render and render ~= '' then
    local midi, wav = render:match('^([^\t]+)\t([^\t\r]+)')
    if midi then
      local ok, err = pcall(render_one, midi, wav)
      if not ok then errors[#errors + 1] = 'render ' .. midi .. ': ' .. tostring(err) end
    end
  end
  pcall(clear_project)
  if done then write_file(done, 'done ' .. count .. '\n' .. table.concat(errors, '\n') .. '\n') end
  if done and os.getenv('MG_REAPER_NO_QUIT') ~= '1' then pcall(quit_reaper) end
end

-- MG-1156: one job at a time, driven by reaper.defer so REAPER can finish loading an opened file between polls (run 4
-- read the project 0.011 s after Main_openProject and found it empty).
local idx = 0
local next_job

local function job_done(j, st)
  local ok, err = pcall(finish_import, j, st)
  if ok then count = count + 1 else errors[#errors + 1] = j.midi .. ': ' .. tostring(err) end
  if j.load_timeout then errors[#errors + 1] = j.midi .. ': load_timeout after ' .. LOAD_TIMEOUT .. ' s' end
  if ok and edit_dir and edit_dir ~= '' and not j.load_timeout then
    local eok, eerr = pcall(edit_and_export, edit_dir, j.midi, j.sha)
    if not eok then errors[#errors + 1] = 'edit ' .. j.midi .. ': ' .. tostring(eerr) end
  end
  edit_dir = nil  -- one edit per run, on the first job
  reaper.defer(next_job)
end

-- One bounded step per reaper.defer tick (lead, 2026-12-16: REAPER must get control back between steps to load a
-- project): clear the project, then import (open or insert), then one load check per tick, the wait measured with
-- reaper.time_precise across ticks. No step loops waiting for REAPER.
local function step(j)
  j.ticks = (j.ticks or 0) + 1
  local ok, err = pcall(function()
    local now = reaper.time_precise()
    if j.phase == 'clear' then
      clear_project()  -- the previous file's tracks go first, so a loaded state can only come from this file
      j.phase = 'import'
    elseif j.phase == 'import' then
      j.t0 = now
      if j.mechanism == 'open' then
        reaper.Main_openProject('noprompt:' .. j.midi)
      else
        j.insert_return = reaper.InsertMedia(j.midi, 1)  -- 1 = add new track
      end
      j.phase = 'wait'
    else
      local st = load_state()
      local want = j.expected_tracks or 1
      local loaded = st.ready and st.tracks >= want and st.items >= want and (want == 0 or st.notes > 0)
      local key = st.tracks .. '/' .. st.items .. '/' .. st.notes .. '/' .. tostring(st.proj)
      if key ~= j.last_key then j.last_key, j.since = key, now end
      if loaded and now - j.since >= SETTLE then
        j.phase, j.state = 'done', st
      elseif now - j.t0 >= LOAD_TIMEOUT then
        j.phase, j.state, j.load_timeout = 'done', st, true
      end
    end
  end)
  if not ok then
    errors[#errors + 1] = j.midi .. ': ' .. tostring(err)
    reaper.defer(next_job)
  elseif j.phase == 'done' then
    job_done(j, j.state)
  else
    reaper.defer(function() step(j) end)
  end
end

next_job = function()
  idx = idx + 1
  local j = queue[idx]
  if not j then
    finish_all()
    return
  end
  local ok, n = pcall(smf_channel_tracks, j.midi)
  j.expected_tracks = ok and n or nil
  choose_mechanism(j)
  j.phase = 'clear'
  reaper.defer(function() step(j) end)
end

-- The main script only schedules the first step and returns, so REAPER runs its own loop between every step.
reaper.defer(next_job)
