-- Plays as record.lua does, and now and then writes what the hardware has: the
-- sprites and their patterns, the palettes, and Layer 2 with the room's pages.
-- memory.py compares them. The state is that at the end of a pass. With $TB_DARK
-- both characters lose their items, and so their light, for room 25 of mission 1.
local record = dofile(os.getenv('TB_HERE') .. '/record.lua')
local devices, memory = manager.machine.devices, manager.machine.memory
local attr, pattern = memory.shares[':sprites:attr_ram'], memory.shares[':sprites:pattern_ram']
local pens = manager.machine.palettes[':palette']
local EVERY = tonumber(os.getenv('TB_EVERY') or '20')
local began, count = false, 0
local function hex(n, f)
    local s = {}
    for i = 0, n - 1 do s[i + 1] = string.format('%02x', f(i)) end
    return table.concat(s)
end
local function look(t)
    count = count + 1
    if os.getenv('TB_DARK') then
        for w = 0, 23, 23 do
            t.set('who', 0, w + 15)
            t.set('who', 0, w + 16)
            t.set('who', 0xBF, w + 17)
        end
    end
    if count % EVERY ~= 0 then return end
    local m = t.get('mission_number')
    local THING = tonumber(os.getenv('TB_THING') or '5')
    t.log(string.format('LOOK %d %d %d %d %d', m, t.get('room'), t.get('m1', tonumber(os.getenv('TB_DEPTH1'))),
        t.get('m2', tonumber(os.getenv('TB_DEPTH2'))), t.get('m1', tonumber(os.getenv('TB_LIT')))))
    t.log('THINGS ' .. hex(6 * THING, function(i) return t.get('things', i) end))
    t.log('OBJECTS ' .. hex(25, function(i) return t.get('objects', i) end))
    t.log('SPRITES ' .. hex(128 * 5, function(i) return attr:read_u8((i // 5) * 8 + i % 5) end))
    t.log('PATTERNS ' .. hex(28 * 256, function(i) return pattern:read_u8(i) end))
    t.log('PENS ' .. hex(3 * 768, function(i)
        local c = pens:pen_color(0x400 + i // 3)
        return (c >> (16 - 8 * (i % 3))) & 0xFF
    end))
    t.log('LAYER ' .. hex(104 * 256, function(i) local a = 88 * 256 + i return t.ram(18 + (a >> 13), a & 0x1FFF) end))
    t.log('ROOM ' .. hex(104 * 256, function(i) return t.ram(73 + (i >> 13), i & 0x1FFF) end))
end
return function(t)
    record(t)
    if began or t.get('passes') == 0 or t.now < 20 then return end
    began = true
    local a = t.at('passes') & 0xFFFF
    look_tap = devices[':maincpu'].spaces['program']:install_write_tap(a, a, 'look', function()
        local ok, err = pcall(look, t)
        if not ok then t.log('ERROR ' .. tostring(err)) look_tap:remove() end
    end)
end
