-- play.lua: a probe for pinesy-harness. It reads the program's variables through
-- the link map and presses keys when the program is ready for them.
--
-- $TB_MAP    the link map
-- $TB_STEPS  a Lua file that returns a function(t) for each frame. t has:
--            t.now, t.get(name[, offset]), t.set(name, value[, offset]),
--            t.word(name[, offset]), t.keys("Z ENTER"), t.log(text), t.ram(page, offset)
-- $TB_LOG    where t.log writes
local symbols = {}
for line in io.lines(os.getenv('TB_MAP')) do
    local name, at = line:match('^(%S+)%s+=%s+%$(%x+)')
    if name then symbols[name] = tonumber(at, 16) end
end
local ram = emu.item(manager.machine.devices[':ram'].items['0/m_pointer'])
local bank5 = manager.machine.memory.shares[':bram_bank5']
local out = io.open(os.getenv('TB_LOG'), 'w')
local rows = {}
local names = {
    { 'CAPS', 'Z', 'X', 'C', 'V' }, { 'A', 'S', 'D', 'F', 'G' }, { 'Q', 'W', 'E', 'R', 'T' },
    { '1', '2', '3', '4', '5' }, { '0', '9', '8', '7', '6' }, { 'P', 'O', 'I', 'U', 'Y' },
    { 'ENTER', 'L', 'K', 'J', 'H' }, { 'SPACE', 'SYMBOL', 'M', 'N', 'B' }
}
local where = {}
for r, list in ipairs(names) do
    for b, name in ipairs(list) do where[name] = { r, 1 << (b - 1) } end
end
local t = { now = 0 }
-- Main memory at 0x4000 is page 10, at 0x8000 page 4, at 0xC000 the page in the name.
local function place(a)
    local page = a >> 16
    a = a & 0xFFFF
    if a >= 0xC000 then return page + ((a >> 13) & 1), a & 0x1FFF end
    if a >= 0x8000 then return 4 + ((a >> 13) & 1), a & 0x1FFF end
    return 10 + ((a >> 13) & 1), a & 0x1FFF
end
function t.ram(page, offset)
    if page == 10 or page == 11 then return bank5:read_u8((page - 10) * 0x2000 + offset) end
    return ram:read(0x40000 + page * 0x2000 + offset)
end
function t.at(name)
    local a = symbols['_' .. name]
    if not a then error('no ' .. name .. ' in the map') end
    return a
end
function t.get(name, offset)
    local page, o = place(t.at(name) + (offset or 0))
    return t.ram(page, o)
end
function t.set(name, value, offset)
    local page, o = place(t.at(name) + (offset or 0))
    ram:write(0x40000 + page * 0x2000 + o, value)
end
function t.word(name, offset)
    return t.get(name, offset) + 256 * t.get(name, (offset or 0) + 1)
end
function t.log(s) out:write(string.format('%.2f %s\n', t.now, s)) out:flush() end
local held = {}
function t.keys(list)
    held = {}
    for k in (list or ''):gmatch('%S+') do held[#held + 1] = where[k] end
end
-- The program reads the keys from port 0xFE, and the tap gives it ours.
local io_space = manager.machine.devices[':maincpu'].spaces['io']
tap = io_space:install_read_tap(0, 0xFFFF, 'keys', function(offset, data, mask)
    if offset & 0xFF ~= 0xFE or #held == 0 then return end
    local v = data
    for _, k in ipairs(held) do
        if (offset >> (7 + k[1])) & 1 == 0 then v = v & ~k[2] end
    end
    return v
end)
local step = dofile(os.getenv('TB_STEPS'))
sub = emu.add_machine_frame_notifier(function()
    t.now = manager.machine.time:as_double()
    local ok, err = pcall(step, t)
    if not ok then t.log('ERROR ' .. tostring(err)) step = function() end end
end)
t.log('probe ready')
