-- Starts a mission, then walks to and fro. It logs where the character is.
local ready = dofile(os.getenv('TB_HERE') .. '/start.lua')
return function(t)
    if not ready(t) then return end
    if t.now % 1 < 0.02 then
        t.log(string.format('room %d passes %d x %d y %d state %d mission %d time %d', t.get('room'), t.get('passes'),
            t.get('who', 4), t.get('who', 5), t.get('who', 2), t.get('mission_number'), t.get('time_left')))
    end
    local s = math.floor(t.now) % 6
    t.keys(s < 4 and 'X' or s == 4 and 'Z' or '')
end
