-- The ends of mission $TB_MISSION: won, lost, no time. It writes the state just
-- before each, waits for the message, presses fire, and goes through the wheel
-- again. Then CAPS SHIFT and SPACE lead to the title, and another mission loads.
local ready = dofile(os.getenv('TB_HERE') .. '/start.lua')
local m = tonumber(os.getenv('TB_MISSION') or '3')
local WHO = 23
local RO, WON = 134, 136        -- reactor_off and won in m2_t
local function item(t, w, k, v) t.set('who', v, w * WHO + 15 + k) end
local ends = {
    { 'won', function(t)
        if m == 1 then t.set('m1', 255, 27) t.set('m1', 255, 28)
        elseif m == 2 then t.set('m2', 255, RO) t.set('m2', 255, WON)
        elseif m == 3 then item(t, 0, 0, 8)
        else t.set('m4', 255, 2) item(t, 0, 0, 9) end
    end },
    { 'lost', function(t) t.set('who', 0, 0 * WHO + 17) t.set('who', 0, 2) t.set('who', 0, WHO + 17) t.set('who', 0, WHO + 2) end },
    { 'time', function(t) t.set('time_left', 0) end },
}
local n, state, at, said = 1, 'play', 0, ''
return function(t)
    if state == 'play' then
        if not ready(t) then return end
        if at == 0 then at = t.now + 1 return end
        if t.now < at then return end
        ends[n][2](t)
        t.log('END ' .. ends[n][1])
        state, at, said = 'message', t.now + 4, ''
    elseif state == 'message' then
        if t.now < at then return end
        t.log('MESSAGE ' .. t.get('line_number') .. ' passes ' .. t.get('passes'))
        t.keys('ENTER')
        at = t.now + 0.3
        state = 'fire'
        tries = 0
    elseif state == 'fire' then
        if t.now < at then return end
        t.keys('')
        if t.get('message_on') == 0 or tries > 8 then
            t.log('AFTER FIRE items ' .. t.get('who', 15) .. ' ' .. t.get('who', 16) .. ' tries ' .. tries)
            n = n + 1
            if ends[n] then
                t.set('passes', 0)
                ready = wheel_again()
                state, at = 'play', 0
            else
                state, at = 'leave', t.now + 1
            end
        else
            tries = tries + 1
            t.log('MESSAGE ' .. t.get('line_number'))
            t.keys('ENTER')
            at = t.now + 0.3
        end
    elseif state == 'leave' then
        if t.now < at then return end
        t.keys('CAPS SPACE')
        t.log('LEAVE')
        state, at = 'up', t.now + 0.5
    elseif state == 'up' then
        if t.now < at then return end
        t.keys('')
        state, at = 'title', t.now + 7
    elseif state == 'title' then
        if t.now < at then return end
        t.keys(tostring(m % 4 + 1))
        state, at = 'next', t.now + 4
    elseif state == 'next' then
        if t.now < at then return end
        t.keys('')
        t.log('NOW MISSION ' .. t.get('mission_number'))
        state = 'end'
    end
end
