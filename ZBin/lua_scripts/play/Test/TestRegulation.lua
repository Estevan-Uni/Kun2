local PLACE_POS = CGeoPoint:new_local(2000,-800)
local TURN_DIR = -math.pi
local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() * 0.96 --1.1
        end
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 0.85
        end
        return messinew:getPassVel() * 0.9 --
    end
    return vel
end

local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "fetchBall",
["fetchBall"] = {
    switch = function()
        if bufcnt(ball.toPointDist(PLACE_POS) < 500, 10) then
            return "turn"
        end
    end,
    Leader = task.fetchBall(PLACE_POS, _, true),
    match = "[L]"
},
["turn"] = {
    switch = function()
        if bufcnt(player.toTargetDist("Leader") < 50, 20 ,300) then
            return "kick"
        end
    end,
    Leader = task.goCmuRush(PLACE_POS, TURN_DIR, _, flag.dribbling),
    match = "[L]"
},
["kick"] = {
    switch = function()
        if bufcnt(player.kickBall("Leader"), 1 ,300) then
            return "fetchBall"
        end
    end,
    Leader = task.zget(CGeoPoint:new_local(6000, 700), _, getPassVel(), flag.kick),
    match = "[L]"
},

name = "TestRegulation",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}
