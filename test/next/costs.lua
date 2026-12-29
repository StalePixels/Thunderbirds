-- Where the time of a pass goes: from the write to `passes` to the first writes
-- of the view that mark its parts. It plays as record.lua does.
local record = dofile(os.getenv('TB_HERE') .. '/record.lua')
local began, start, sum, n, worst = false, nil, 0, 0, 0
local list = {}
return function(t)
    record(t)
    if began or t.get('passes') == 0 or t.now < 20 then return end
    began = true
    local a = t.at('passes') & 0xFFFF
    local cpu = manager.machine.devices[':maincpu']
    start_tap = cpu.spaces['program']:install_write_tap(a, a, 'start', function() start = manager.machine.time:as_double() end)
    -- the far call from the rules to the view maps bank 17 in MMU6
    pic_tap = cpu.spaces['io']:install_write_tap(0x303B, 0x303B, 'first', function(o, v)
        if v ~= 4 or not start then return end
        local ms = (manager.machine.time:as_double() - start) * 1000
        start = nil
        list[#list + 1] = ms
        if #list % 300 == 0 then
            table.sort(list)
            t.log(string.format('COST from the start of a pass to its first picture, ms: half %.1f, 90%% %.1f, 99%% %.1f, most %.1f',
                list[#list // 2], list[#list * 9 // 10], list[#list * 99 // 100], list[#list]))
        end
    end)
end
