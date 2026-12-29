-- Records a mission: the keys before each pass, and the state after it. Now and
-- then it puts the character that waits in another room, or in $TB_ROOM, and
-- changes to it.
local ready = dofile(os.getenv('TB_HERE') .. '/start.lua')
local rooms = { 69, 46, 38, 36 }
local WHO, THING = 23, tonumber(os.getenv('TB_THING') or '5')
local dice = 12345 + 777 * tonumber(os.getenv('TB_SEED') or '1')
local function roll(n)
    dice = (dice * 1103515245 + 12345) & 0x7FFFFFFF
    return (dice >> 16) % n
end
local count, held, what, began, playing, T = 0, 0, ''
local function sample(t) return string.format('%d %d', t.get('message_on') ~= 0 and 1 or 0, t.get('message_rest')) end
local function state(t)
    local s = {}
    local function put(v) s[#s + 1] = string.format('%02x', v) end
    for w = 0, 1 do
        for _, o in ipairs { 0, 1, 2, 3, 4, 5, 9, 10, 11, 12, 13, 15, 16, 17 } do put(t.get('who', w * WHO + o)) end
    end
    put(t.word('hot') == (t.at('who') & 0xFFFF) and 0 or 1)
    for _, n in ipairs { 'room', 'kind', 'time_left', 'time_hand' } do put(t.get(n)) end
    for i = 0, 3 do put(t.get('seed', i)) end
    for i = 0, 5 do
        local p = t.get('things', i * THING + 2)
        put(p)
        if p % 128 ~= 127 then put(t.get('things', i * THING)) put(t.get('things', i * THING + 1)) end
    end
    return table.concat(s, ' ')
end
local keys = { 'X', 'X', 'X', 'Z', 'Z', 'Z', 'K', 'K', 'O', 'O', 'ENTER', 'ENTER', '1', '2', 'H', '' }
-- The rules count `passes` first, so a write to it is the start of a pass: the
-- state is that after the pass before, and the keys are read.
local function pass(t)
    if began then
        t.log('STATE ' .. state(t))
    else
        began = true
        t.log(string.format('START %d %d %d %d %d', t.get('mission_number'), t.get('who', 15), t.get('who', 16),
            t.get('who', WHO + 15), t.get('who', WHO + 16)))
        t.log('SKIP ' .. t.get('passes'))
    end
    count = count + 1
    if count % 25 == 0 then
        local cold = t.word('cold') == (t.at('who') & 0xFFFF) and 0 or 1
        if t.get('who', cold * WHO + 1) == 0 then
            local r, x = roll(rooms[t.get('mission_number')]), 0x20 + roll(0xB0)
            r = tonumber(os.getenv('TB_ROOM')) or r
            if t.get('mission_number') == 3 and r == 8 then r = 9 end   -- its key is by the player's time
            t.set('who', r, cold * WHO + 10)
            t.set('who', x, cold * WHO + 4)
            t.set('who', 0x60, cold * WHO + 5)
            t.set('who', 1, cold * WHO + 2)
            t.set('who', 0, cold * WHO + 12)
            t.set('who', 0xBF, cold * WHO + 17)
            t.log(string.format('MOVE %d %d %d', cold, r, x))
            what, held = 'SPACE', 1
        end
    end
    t.log(string.format('PASS %d %d %d %d %d %s', t.get('keys_now'), t.get('key_change'), t.get('key_first'),
        t.get('key_second') ~= 0 and 1 or 0, t.get('key_say') ~= 0 and 1 or 0, sample(t)))
    if held > 0 then
        held = held - 1
    elseif what ~= 'SPACE' or count % 25 ~= 0 then
        held = roll(12)
        what = keys[1 + roll(#keys)]
    end
    t.keys(what)
end
return function(t)
    if not ready(t) then return end
    if playing then return end
    playing = true
    t.keys('')
    local a = t.at('passes') & 0xFFFF
    passes_tap = manager.machine.devices[':maincpu'].spaces['program']:install_write_tap(a, a, 'passes', function()
        local ok, err = pcall(pass, t)
        if not ok then t.log('ERROR ' .. tostring(err)) passes_tap:remove() end
    end)
end
