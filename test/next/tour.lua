-- Shows rooms: $TB_ROOMS is a list "ROOM:X ROOM:X ...". The character that waits
-- goes there and the player changes to it, 2.5 seconds for each. $TB_SET is a
-- list "NAME+OFFSET=VALUE" that is written before each room.
local ready = dofile(os.getenv('TB_HERE') .. '/start.lua')
local WHO = 23
local list, n, at = {}, 0, 0
for r, x in (os.getenv('TB_ROOMS') or ''):gmatch('(%d+):(%d+)') do list[#list + 1] = { tonumber(r), tonumber(x) } end
return function(t)
    if not ready(t) or t.now < at then return end
    n = n + 1
    at = t.now + 2.5
    if not list[n] then t.keys('') return end
    local cold = t.word('cold') == (t.at('who') & 0xFFFF) and 0 or 1
    for name, o, v in (os.getenv('TB_SET') or ''):gmatch('([%w_]+)%+(%d+)=(%d+)') do t.set(name, tonumber(v), tonumber(o)) end
    t.set('who', list[n][1], cold * WHO + 10)
    t.set('who', list[n][2], cold * WHO + 4)
    t.set('who', 0x60, cold * WHO + 5)
    t.set('who', 1, cold * WHO + 2)
    t.set('who', 0xBF, cold * WHO + 17)
    t.log('ROOM ' .. list[n][1])
    release = t.now + 0.3
    t.keys('SPACE')
    stop = emu.add_machine_frame_notifier(function() if release and t.now > release then t.keys('') release = nil end end)
end
