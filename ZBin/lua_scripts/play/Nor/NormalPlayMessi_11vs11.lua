local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local staticDefPos  = {
    CGeoPoint:new_local(-2000,3000),
    CGeoPoint:new_local(-2000,2000),
    CGeoPoint:new_local(-2000,-3000),
    CGeoPoint:new_local(-2000,-2000),
}

-- --大巴防守开关
-- local BUSDEFENSE = 0

local state = messi:nextState()
local attackerAmount = defenceSquence:attackerAmount()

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

function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel()
        end

        return messi:passVel()
    end
    return vel
end

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

function getOurNum()
    return vision:getValidNum()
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

local function Update()
    state = messi:nextState()
    attackerAmount = defenceSquence:attackerAmount()
    if attackerAmount < 0 then 
        attackerAmount = 0
    end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-param.pitchLength/2, -param.pitchWidth/2 + 100),state..attackerAmount,0, 255255000, 200)
    local leader = leaderNum()
    local receiver = receiverNum()

    gRoleNum["Leader"] = leader
    gRoleNum["Receiver"] = receiver

    if state == "Pass" then 
        if getOurNum() > 3 then 
            if leader ~= receiver and player.valid(receiver) then
                gRoleNum["Leader"] = leader
                gRoleNum["Receiver"] = receiver
            else
                gRoleNum["Leader"] = leader
            end      
        end
        return "Normal"  
    elseif state == "GetBall"then 
        if getOurNum() > 3 then
            gRoleNum["Leader"] = leader
            return 
        end
        return "Normal"         
    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

function ourBallJumpCondTest()
    local leader = leaderNum()
    local receiver = receiverNum()
    local state = messi:nextState()
    if state == "fix" then
        gRoleNum["Leader"] = leader
        return "testFix"
    end
    if leader ~= receiver and player.valid(receiver) then
        gRoleNum["Leader"] = leader
        gRoleNum["Receiver"] = receiver
        return "test4"
    else
        gRoleNum["Leader"] = leader
        return "test3"
    end
end

function leaderTask (t, w, p, f)
    return function()
        if state == "fix" then
            return task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss)
        end
        if state == "GetBall" then
            return task.zmarking("Zero",_,getAttackerNum(0))
        end
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

function receiverTask (p,d)
    return function ()
    -- print("_ is :" , _)
        if state == "GetBall" and attackerAmount > 3 then
            return task.zsupport()
        end
        if (getOurNum() <= 6 and messi:nextState() == "GetBall") or defenceSquence:attackerAmount() > 4 then 
           return task.zmarking("Fifth",_,getAttackerNum(5))
        end

        return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
    end
end

function getStaticDefPos(num)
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

function aTask()
    return function()
        if state == "Pass" then
            return task.zdrag(pos.getOtherPos(1))
        else
            if attackerAmount <= 3 then 
                return task.zsupport()
            else 
                return task.zmarking("Fourth",_,getAttackerNum(4))
            end
        end
    end
end

function bTask()
    return function()
        if state == "Pass" then 
            return task.zdrag(pos.getOtherPos(2))
        else
            if attackerAmount <= 2 then 
                return task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS)
            else
                return task.zmarking("Third",_,getAttackerNum(3))
            end
        end
    end
end

function cTask()
    return function()
        if state == "Pass" then
            if attackerAmount <= 2 then 
                return task.zdrag(pos.getOtherPos(3))
            else 
                return task.zmarking("Second",_,getAttackerNum(2))
            end
        else
            if attackerAmount <= 1 then
                return task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS)
            else
                return task.zmarking("Second",_,getAttackerNum(2))
            end
        end
    end
end

function dTask()
    return function()
        if state == "Pass" then
            if attackerAmount <= 1 then 
                return task.zdrag(pos.getOtherPos(4))
            else 
                return task.zmarking("First",_,getAttackerNum(1))
            end
        else
            if attackerAmount == 0 then
                return task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS)
            else
                return task.zmarking("First",_,getAttackerNum(1))
            end
        end
    end
end

function eTask()
    return function()
        if state == "Pass" then
            if attackerAmount <= 1 then 
                return task.zdrag(pos.getOtherPos(5))
            else 
                return task.zback(4,4)
            end
        else
            return task.zback(4,4)
        end
    end
end

function fTask()
    return function()
        if state == "Pass" then
            return task.zback(3,1)
        else
            return task.zback(4,1)
        end
    end
end

function gTask()
    return function()
        if state == "Pass" then
            return task.zback(3,2)
        else
            return task.zback(4,2)
        end
    end
end

function hTask()
    return function()
        if state == "Pass" then
            return task.zback(3,3)
        else
            return task.zback(4,3)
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
    a        = task.stop(),
    b        = task.stop(),
    c        = task.stop(),
    d        = task.stop(),
    e        = task.stop(),
    f        = task.stop(),
    g        = task.stop(),
    h        = task.stop(),   
    Goalie   = task.stop(),
    match    = "[LRabcdefgh]"
},
["test3"] = {
    switch = function ()
        return ourBallJumpCondTest()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(), 
    Center   = task.zdrag(pos.getOtherPos(2)),
    Goalie   = task.zgoalie(),
    match    = "{L}[R][C]"
},
["test4"] = {
    switch = function ()
        return ourBallJumpCondTest()
    end,
    Leader   = leaderTask(),--task.zattack(pos.getPassPos(), _, getPassVel(), getFlag()),
    Receiver = receiverTask(), --task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS),
    Center   = task.zdrag(pos.getOtherPos(2)),
    Goalie   = task.zgoalie(),
    match    = "{LR}[C]"
},
["testFix"] = {
    switch = function ()
        local nextState = ourBallJumpCondTest()
        if nextState ~= "testFix" then
            return nextState
        end
    end,
    Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(2)),
    Goalie   = task.zgoalie(),
    match    = "{L}[R][C]"
},
["initState"] = {
    switch = function ()
        return "Normal"
    end,
    Leader   = task.zget(),
    Reciever = task.zdrag(pos.getOtherPos(5)),
    a        = task.zdrag(pos.getOtherPos(4)),
    b        = task.zdrag(pos.getOtherPos(3)),
    c        = task.zdrag(pos.getOtherPos(2)),
    d        = task.zdrag(pos.getOtherPos(1)),
    e        = task.zdrag(pos.getOtherPos(0)),
    f        = task.zback(3,1),
    g        = task.zback(3,2),
    h        = task.zback(3,3),
    Goalie   = task.zgoalie(),
    match    = "[L][R][abcdefgh]"
},

["Normal"] = {
    switch = function ()
        return Update()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = aTask(),
    b        = bTask(),
    c        = cTask(),
    d        = dTask(),
    e        = eTask(),
    f        = fTask(),
    g        = gTask(),
    h        = hTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if state == "Pass" then 
            if getOurNum() <= 3 then
                return "(fgh)[L][R][abcde]"
            elseif leader ~= receiver and player.valid(receiver) then 
                return  "{LR}[fgh][abcde]"
            else 
                return "{L}[fgh][R][abcde]"
            end
        elseif state == "GetBall" or state == "fix" then
            if getOurNum() <= 3 then
                return "(efgh)[L][R][abcd]"
            else 
                return "{L}[efgh][R][abcd]"
            end
        end
        
    end,
},

["fix"] = {
    switch = function ()
        local nextState = Update()
        if nextState ~= "fix" then
            return nextState
        end
    end,
    Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
    Receiver = receiverTask(),  
    a        = aTask(),
    b        = bTask(),
    c        = cTask(),
    d        = dTask(),
    e        = eTask(),
    f        = fTask(),
    g        = gTask(),
    h        = hTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[R](abcdefgh)"
},

name = "NormalPlayMessi_11vs11",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}