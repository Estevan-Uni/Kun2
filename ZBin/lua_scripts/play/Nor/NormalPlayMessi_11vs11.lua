-- zak write for tech challenge 2022, have room for improvement
local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local staticDefPos  = {
    CGeoPoint:new_local(-3500,3000),
    CGeoPoint:new_local(-3500,2000),
    CGeoPoint:new_local(-3500,-3000),
    CGeoPoint:new_local(-3500,-2000),
}

--大巴防守开关
local BUSDEFENSE = 0

--使用helper的开关
local USE_HELPER = 0

local state = messi:nextState()
local attackerAmount = defenceSquence:attackerAmount()

local leaderNum = function ()
    return messi:leaderNum()
end
local receiverNum = function ()
    return messi:receiverNum()
end

local function getPassPos()
    local rPos = function ()
        return messi:passPos()
    end
    return rPos
end

local function goaliePassPos()
    local gPos = function ()
        return messi:goaliePassPos()
    end
    return gPos
end

local function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 0.9
        end

        return messi:passVel()
    end
    return vel
end

local function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local function getOurNum()
    return vision:getValidNum()
end

local function getFlag()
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
    local attackerAmount = defenceSquence:attackerAmount()
    if attackerAmount < 0 then 
        attackerAmount = 0
    end

    if BUSDEFENSE == 1 then
        gRoleNum["Leader"] = leaderNum() 
        return "BusDefense"
    end

    if getOurNum() == 5 then
        gRoleNum["Leader"] = leaderNum() 
        return "6car"
    end
    if getOurNum() == 4 then
        gRoleNum["Leader"] = leaderNum() 
        return "5car"
    end
    if getOurNum() == 3 then
        gRoleNum["Leader"] = leaderNum() 
        return "4car"
    end

    if getOurNum() == 2 then
        gRoleNum["Leader"] = leaderNum()
        return "3cardefend"
    end
    if getOurNum() == 1 then 
        gRoleNum["Leader"] = leaderNum()
        return "2cardefend"
    end

    if state == "Pass" then 
        if attackerAmount > 4 then
            attackerAmount = 4
        end
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        -- print("valid:", receiver, player.valid(receiver))
        if getOurNum() > 5 then 
            if leader ~= receiver and player.valid(receiver) then
                gRoleNum["Leader"] = leader
                gRoleNum["Receiver"] = receiver
                
            else
                gRoleNum["Leader"] = leader
            end
        end
        return "Pass"..attackerAmount

    elseif state == "GetBall" then
        if attackerAmount > 5 then 
            attackerAmount = 5
        end

        if getOurNum() > 5 then 
            gRoleNum["Leader"] = leaderNum()
        end
        return state..attackerAmount
    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

local function leaderTask (t, w, p, f)
    return function()
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,F)
    return function ()
        if (getOurNum() <= 6 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        elseif messi:nextState() == "GetBall" and USE_HELPER == 1 then
            return task.zhelper()
        else
            return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
        end
    end
end

local function getStaticDefPos(num)
    return function()
        if ball.posY() < 0 then
            if num==0 then
                return staticDefPos[1]
            elseif num==1 then
                return staticDefPos[4]
            end
        else
            if num==0 then
                return staticDefPos[2]
            elseif num==1 then
                return staticDefPos[3]
            end
        end
    end
end

gPlayTable.CreatePlay{
firstState = "initState",
["stop"] = {
    switch = function ()

    end,
    Leader   = task.stop(),
    Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Breaker  = task.stop(),
    Fronter  = task.stop(),
    Center   = task.stop(),
    Tier     = task.stop(),
    Middle   = task.stop(),
    Defender = task.stop(),   
    Goalie   = task.stop(),
    match    = "[LRASBFCTMD]"
},

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = task.zget(),
    Reciever = task.zdrag(pos.getOtherPos(6)),
    Assister = task.zdrag(pos.getOtherPos(5)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,1),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,3),
    Goalie   = task.zgoalie(),
    match    = "[L][R][ASBFCTMD]"
},

["Pass0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(5)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(TMD)[L][R][ASBFC]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[TMD][ASBFC]"
        else 
            return "{L}[TMD][R][ASBFC]"
        end
    end,
},

["Pass1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(5)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(TMD)[L][R][ASBFC]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[TMD][ASBFC]"
        else 
            return "{L}[TMD][R][ASBFC]"
        end
    end,
},

["Pass2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(TMD)[L][R][A][SBFC]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[TMD][A][SBFC]"
        else 
            return "{L}[TMD][A][R][SBFC]"
        end
    end,
},

["Pass3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Fronter  = task.zdrag(pos.getOtherPos(1)),
    Center   = task.zback(4,4),
    Tier     = task.zback(4,3),
    Middle   = task.zback(4,2),
    Defender = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(CTMD)[L][R][AS][BF]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[CTMD][AS][BF]"
        else 
            return "{L}[CTMD][R][AS][BF]"
        end
    end,
},

["Pass4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.zdrag(pos.getOtherPos(1)),
    Center   = task.zback(4,4),
    Tier     = task.zback(4,3),
    Middle   = task.zback(4,2),
    Defender = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(CTMD)[L][R][ASB][F]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[CTMD][ASB][F]"
        else 
            return "{L}[CTMD][R][ASB][F]"
        end
    end,
},

["GetBall0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Special  = task.zsupport(),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[TMD][R][A][S][BFC]"
},

["GetBall1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Breaker  = task.zsupport(),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[TMD][R][A][S][B][FC]"
},

["GetBall2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Fronter  = task.zsupport(),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = task.zback(3,3),
    Middle   = task.zback(3,2),
    Defender = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[TMD][R][AS][B][F][C]"
},

["GetBall3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Center   = task.zback(4,4),
    Tier     = task.zback(4,3),
    Middle   = task.zback(4,2),
    Defender = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CTMD][ASB][F][R]"
},

["GetBall4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zsupport(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
    Center   = task.zback(4,4),
    Tier     = task.zback(4,3),
    Middle   = task.zback(4,2),
    Defender = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CTMD][ASBF][R]"
},

["GetBall5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Fourth",_,getAttackerNum(4)),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
    Center   = task.zback(4,4),
    Tier     = task.zback(4,3),
    Middle   = task.zback(4,2),
    Defender = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CTMD][ASBFR]"
},

["2cardefend"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L]" 
},

["3cardefend"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L][R]" 
},

["4car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zsupport(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(C)[R]" 
},

["5car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zback(2,1),
    Defender = task.zback(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(CD)[R]" 
},

["6car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zback(2,1),
    Defender = task.zback(2,2),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(CD)[A][R]" 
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
    Assister = task.continue(),
    Special  = task.continue(),
    Breaker  = task.continue(),
    Fronter  = task.continue(),
    Center   = task.continue(),
    Tier     = task.continue(),
    Middle   = task.continue(),
    Defender = task.continue(),
    Goalie   = task.continue(),
    match    = "{L}[R][ASBFCTMD]"
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("First",_,getAttackerNum(1)),
    Special  = task.zmarking("Second",_,getAttackerNum(2)),
    Breaker  = task.zback(6,6),
    Fronter  = task.zback(6,5),
    Center   = task.zback(6,4),
    Tier     = task.zback(6,3),
    Middle   = task.zback(6,2),
    Defender = task.zback(6,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[BFCTMD][RAS]"
},

name = "NormalPlayMessi_11vs11",
applicable ={
    exp = "A",
    A = true
},
attribute = "attack",
timeout = 99999
}