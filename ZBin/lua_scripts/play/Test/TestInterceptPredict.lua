-- 截球预测测试
-- 场景：一辆车固定位置踢球，另一辆车带水平偏差去截球
-- 目的：观察截球点预测是否准确

local KICK_POS = CGeoPoint:new_local(3000, 1800)   -- 踢球车拿球位置
local TARGET_POS = CGeoPoint:new_local(3000, -1800)  -- 理想传球线终点

local HORIZONTAL_OFFSET = 600   -- 接球车相对传球线的水平方向偏差(mm)
local VERTICAL_DISTANCE = 2200  -- 接球车相对传球线的垂直距离(mm)
local KICK_POWER = 2500         -- 踢球力度(mm/s)
local INTERCEPT_BUFFER = 98     -- InterTouch buffer
local USE_CHIP = false          -- 是否挑球

local KICK_FLAG = USE_CHIP and (flag.kick + flag.chip) or flag.kick
local RECEIVER_HOLD_FLAG = flag.dodge_ball + flag.allow_dss

local function getReceiverStandPos()
    return CGeoPoint:new_local(
        TARGET_POS:x() + HORIZONTAL_OFFSET,
        TARGET_POS:y() + VERTICAL_DISTANCE
    )
end

local function getPassDir()
    return (TARGET_POS - KICK_POS):dir()
end

local function getInterceptPoint()
    return function()
        return TARGET_POS
    end
end

local function getReceiverDir()
    return function()
        return (TARGET_POS - player.pos("Receiver")):dir()
    end
end

local function debugScene()
    local receiver_stand = getReceiverStandPos()
    debugEngine:gui_debug_line(KICK_POS, TARGET_POS, 3)
    debugEngine:gui_debug_x(KICK_POS, 2)
    debugEngine:gui_debug_x(TARGET_POS, 4)
    debugEngine:gui_debug_x(receiver_stand, 5)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 2600),
        string.format("kick power: %d", KICK_POWER), 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 2400),
        string.format("h offset: %d", HORIZONTAL_OFFSET), 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 2200),
        string.format("v dist: %d", VERTICAL_DISTANCE), 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 2000),
        string.format("receiver->target: %.1f", player.pos("Receiver"):dist(TARGET_POS)), 3)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 1800),
        string.format("ball vel: %.1f", ball.velMod()), 3)
end

gPlayTable.CreatePlay{

firstState = "place",

["place"] = {
    switch = function()
        debugScene()
        if bufcnt((ball.pos() - KICK_POS):mod() < 200 and player.toPointDist("Receiver", getReceiverStandPos()) < 150, 20) then
            return "kick"
        end
    end,
    Leader = task.fetchBall(KICK_POS, _, true),
    Receiver = task.goCmuRush(getReceiverStandPos, getReceiverDir(), _, RECEIVER_HOLD_FLAG),
    match = "{LR}"
},

["kick"] = {
    switch = function()
        debugScene()
        if player.kickBall("Leader") then
            return "intercept"
        end
    end,
    Leader = task.zget(TARGET_POS, _, KICK_POWER, KICK_FLAG),
    Receiver = task.goCmuRush(getReceiverStandPos, getReceiverDir(), _, RECEIVER_HOLD_FLAG),
    match = "{LR}"
},

["intercept"] = {
    switch = function()
        debugScene()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 1600),
            string.format("receiver dist to ball: %.1f", player.toBallDist("Receiver")), 3)
        if bufcnt(player.kickBall("Receiver") or player.toBallDist("Receiver") < 120, 5) then
            return "reset"
        end
        if bufcnt(ball.velMod() < 80, 15) then
            return "reset"
        end
    end,
    Leader = task.stop(),
    Receiver = task.InterTouch(getInterceptPoint(), false, KICK_POWER, INTERCEPT_BUFFER, USE_CHIP),
    match = "{LR}"
},

["reset"] = {
    switch = function()
        debugScene()
        if bufcnt((ball.pos() - KICK_POS):mod() < 200 and player.toPointDist("Receiver", getReceiverStandPos()) < 150, 20) then
            return "kick"
        end
    end,
    Leader = task.fetchBall(KICK_POS, _, true),
    Receiver = task.goCmuRush(getReceiverStandPos, getReceiverDir(), _, RECEIVER_HOLD_FLAG),
    match = "{LR}"
},

name = "TestInterceptPredict",
applicable = {
    exp = "a",
    a = true,
    b = true
},

attribute = "attack",
timeout = 99999
}
