-- The time between two pictures: a write of 4 to port 0x303B starts each one.
-- It plays as record.lua does, and logs how many frames each picture took, by
-- room, and the frames until the first picture of a new room.
local record = dofile(os.getenv('TB_HERE') .. '/record.lua')
local last, by, rooms, total, began, room, changed = nil, {}, {}, 0, false, -1, 0
local entered, most, worst = {}, 0, 0
return function(t)
    record(t)
    if began or t.get('passes') == 0 or t.now < 20 then return end
    began = true
    local frame = t.now
    pictures_tap = manager.machine.devices[':maincpu'].spaces['io']:install_write_tap(0x303B, 0x303B, 'pictures', function(o, v)
        if v ~= 4 then return end
        local now = manager.machine.time:as_double()
        local r = t.get('room')
        if r ~= room then
            if last then
                local n = math.floor((now - last) * 50 + 0.5)
                entered[#entered + 1] = n
                if n > most then most, worst = n, r end
            end
            room, last, changed = r, now, now
            return
        end
        if last then
            local n = math.floor((now - last) * 50 + 0.5)
            if n < 1 then n = 1 end
            by[n] = (by[n] or 0) + 1
            total = total + 1
            if n > 1 and now - changed > 0.2 then rooms[r] = (rooms[r] or 0) + 1 end
            if total % 1000 == 0 then
                local s = {}
                for k = 1, 12 do if by[k] then s[#s + 1] = k .. ':' .. by[k] end end
                local q = {}
                for k, v2 in pairs(rooms) do q[#q + 1] = k .. ':' .. v2 end
                t.log('SMOOTH frames:pictures ' .. table.concat(s, ' ') .. ' | late pictures by room ' .. table.concat(q, ' ')
                    .. ' | frames for each new room ' .. table.concat(entered, ' ') .. ', most in room ' .. worst)
            end
        end
        last = now
    end)
end
