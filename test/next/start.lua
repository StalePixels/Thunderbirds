-- Starts mission $TB_MISSION, or 3, as a player does: title, picture, controls,
-- password and wheel. It returns a function that is true when the mission plays.
local m = tonumber(os.getenv('TB_MISSION') or '3')
local WORD = 0xE7A9         -- the password in the mission's program, 8 letters
local spelled = m == 1
local list = {}
local function key(k, wait) list[#list + 1] = { k, 6 } list[#list + 1] = { '', wait or 12 } end
key(tostring(m), 150)
key('ENTER', 40)
key('ENTER', 40)
local n, left, began = 1, 0, false
local wheel, tired = 0, 0
local function step(t)
    if wheel == 3 then return true end
    if t.now < 14 then return end
    if not began then
        if t.get('tune_ready') ~= 1 then return end
        began = true
        t.log('title')
        left = 60
    end
    if left > 0 then left = left - 1 return end
    if n <= #list then
        -- The mission is loaded when its last sound effect is made.
        if n == 3 and t.word('effect_at', 26) == 0 then left = 10 return end
        if n == 3 and not spelled then
            spelled = true
            for i = WORD, WORD + 7 do key(string.char(t.ram(45 + (i >> 13), i & 0x1FFF)), 10) end
        end
        t.keys(list[n][1])
        left = list[n][2]
        n = n + 1
        if n > #list then t.log('wheel') wheel = 1 left = 110 end
        return
    end
    if t.get('passes') > 0 then         -- the mission runs: no key from here on
        t.keys('')
        wheel = 3
        t.log('play')
        return true
    end
    if wheel == 1 then
        -- ENTER takes the item in front, then the wheel turns on.
        t.keys('ENTER')
        left = 5
        wheel = 2
        return
    elseif wheel == 2 then
        t.keys('')
        left = 4
        wheel = 4
        return
    elseif wheel == 4 then
        t.keys('X')             -- to the next place
        left = 4
        wheel = 5
        return
    elseif wheel == 5 then
        t.keys('')
        left = 16
        wheel = 1
        tired = tired + 1
        if tired > 60 then error('the wheel does not end') end
        return
    end
    return wheel == 3
end
-- For a mission that starts again: from the wheel on.
function wheel_again()
    n, wheel, left, tired = #list + 1, 1, 60, 0
    return step
end
return step
