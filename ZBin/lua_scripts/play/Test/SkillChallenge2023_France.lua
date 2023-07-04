local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)

local dist = 1500
local center = CGeoPoint:new_local(-dist,0)

local point = function(num)
    -- count on 5
    if num > 5 then
        num = num % 5 
    end
    return center + Utils.Polar2Vector(dist, Utils.Normalize((num-1)*2*math.pi/5))
end

local kicker = 1
local power = 2 * dist * math.sin(math.pi * 2 / 5) / 1.266 * 0.7
local fixTime = world:chipJumpTimePredict(power) * param.frameRate
local fixBuf = 0

local available = function(num)
    return function()
        return player.getOnCourtNum(num)
    end
end

local task = function(num)
    return function()
        if fixBuf > 0 then
            return task.goCmuRush(point(num),player.toBallDir,_,DSS)
        end
        if kicker == num then
            return task.zget(point(num + 2), _, cp.toTarget(point(num + 2), 0.8), flag.kick + flag.chip)
        else
            return task.goCmuRush(point(num),player.toBallDir,_,DSS)
        end
    end
end

local getKicker = function()
    kicker = kicker + 2
    if kicker > 5 then
        kicker = kicker % 5
    end
end

gPlayTable.CreatePlay{

firstState = "Pass",

["Pass"] = {
    switch = function ()
        if fixBuf > 0 then
            fixBuf = fixBuf - 1
        end
        if player.kickBall(player.getOnCourtNum(kicker)) then
            getKicker()
           fixBuf = fixTime
        end
    end,
    [available(1)] = task(1),
    [available(2)] = task(2),
    [available(3)] = task(3),
    [available(4)] = task(4),
    [available(5)] = task(5),
    match    = ""
},

name = "SkillChallenge2023_France",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}