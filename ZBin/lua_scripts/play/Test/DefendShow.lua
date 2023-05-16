local threeBack = true

local leaderNum = function ()
    return messi:leaderNum()
end

local receiverNum = function ()
    return messi:receiverNum()
end

function getPassPos()
    local rPos = function ()
        return messi:passPos()
    end
    return rPos
end

function goaliePassPos()
    local gPos = function ()
        return messi:goaliePassPos()
    end
    return gPos
end

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if messi:needChip() then
            f = f + flag.chip
        end
        if messi:needKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

local function ourBallJumpCond()
    local state = messi:nextState()

    if state == "Pass" then 
        gRoleNum["Leader"] = leaderNum()
        return "Passout"

    elseif state == "GetBall" then
        if threeBack then
            return "ThreeBack"
        else
            return state
        end

    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

function leaderTask (t, w, p, f)
    return function()
        return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
    end
end

gPlayTable.CreatePlay{

firstState = "GetBall",

["Passout"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(CGeoPoint:new_local(3000,0),_,3000,flag.kick + flag.chip),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(_,_, flag.kick+flag.chip),
    match    = "{L}[DFR]"
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zmarking("First",_,getAttackerNum(1)),
    Receiver = task.zmarking("Second",_,getAttackerNum(2)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "(DF)[LR]"
},

["ThreeBack"] = {
    switch = function()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zback(3,3),
    Defender = task.zback(3,2),
    Fronter  = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "(DFR)(L)"
},

["fix"] = {
    switch = function ()
        local nextState = ourBallJumpCond()
        if nextState ~= "fix" then
            return nextState
        end
    end,
    Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
    Receiver = receiverTask(),
    Defender = task.continue(),
    Fronter  = task.continue(),
    Goalie   = task.continue(),
    match    = "{L}[R][DF]"
},

name = "DefendShow",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}