-- Passes and steps of the tune in a second of the mission, for run.sh.
-- $TB_60 set: the Next is changed to 60 Hz before the program starts.
local ready = dofile(os.getenv('TB_HERE') .. '/start.lua')
local io_space = manager.machine.devices[':maincpu'].spaces['io']
local changed, from, last, passes, frames, was
return function(t)
    if os.getenv('TB_60') and not changed and t.now > 10 then
        changed = true
        local keep = io_space:read_u8(0x243B)
        io_space:write_u8(0x243B, 5)
        io_space:write_u8(0x253B, io_space:read_u8(0x253B) | 4)
        io_space:write_u8(0x243B, keep)
    end
    if not ready(t) then return end
    local p, f = t.get('passes'), t.get('frames')
    if not from then
        from, passes, frames = t.now, 0, 0
    else
        passes = passes + ((p - was[1]) & 0xFF)
        frames = frames + ((f - was[2]) & 0xFF)
    end
    was = { p, f }
    if not last and t.now - from > 10 then
        last = true
        t.log(string.format('SPEED %.2f passes and %.2f frames a second', passes / (t.now - from), frames / (t.now - from)))
    end
end
