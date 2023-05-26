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

--后场解围
local KICK_OUT = 0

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
        if attackerAmount > 5 then
            attackerAmount = 5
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
        elseif KICK_OUT == 1 and player.posX(leaderNum()) < - param.pitchLength / 2 + param.penaltyDepth + 500 then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-5000,2500),"Clearance!!!")
            if player.posY(leaderNum()) > 0 then
                return task.zget(CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 500, - param.penaltyWidth / 2 - 500),_,5400, flag.kick + flag.chip)
            else
                return task.zget(CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 500, param.penaltyWidth / 2 + 500),_,5400, flag.kick + flag.chip)
            end
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,d)
    return function ()
        if (getOurNum() <= 6 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        elseif KICK_OUT == 1 and player.posX(leaderNum()) < - param.pitchLength / 2 + param.penaltyDepth + 500 then
            if player.posY(leaderNum()) > 0 then
                return task.goCmuRush(CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 500, - param.penaltyWidth / 2 - 500),player.toBallDir,_,DSS)
            else
                return task.goCmuRush(CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 500, param.penaltyWidth / 2 + 500),player.toBallDir,_,DSS)
            end
        end
        return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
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

["initState"] = {
    switch = function ()
        return ourBallJumpCond()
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

["Pass0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zdrag(pos.getOtherPos(5)),
    b        = task.zdrag(pos.getOtherPos(4)),
    c        = task.zdrag(pos.getOtherPos(3)),
    d        = task.zdrag(pos.getOtherPos(2)),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(fgh)[L][R][abcde]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[fgh][abcde]"
        else 
            return "{L}[fgh][R][abcde]"
        end
    end,
},

["Pass1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zdrag(pos.getOtherPos(5)),
    b        = task.zdrag(pos.getOtherPos(4)),
    c        = task.zdrag(pos.getOtherPos(3)),
    d        = task.zdrag(pos.getOtherPos(2)),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(fgh)[L][R][abcde]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[fgh][abcde]"
        else 
            return "{L}[fgh][R][abcde]"
        end
    end,
},

["Pass2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zdrag(pos.getOtherPos(4)),
    c        = task.zdrag(pos.getOtherPos(3)),
    d        = task.zdrag(pos.getOtherPos(2)),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(fgh)[L][R][a][bcde]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[fgh][a][bcde]"
        else 
            return "{L}[fgh][a][R][bcde]"
        end
    end,
},

["Pass3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zdrag(pos.getOtherPos(2)),
    d        = task.zdrag(pos.getOtherPos(1)),
    e        = task.zsupport(),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(fgh)[L][R][ab][cde]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[fgh][ab][cde]"
        else 
            return "{L}[fgh][R][ab][cde]"
        end
    end,
},

["Pass4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zmarking("Second",_,getAttackerNum(2)),
    d        = task.zdrag(pos.getOtherPos(1)),
    e        = task.zback(4,4),
    f        = task.zback(4,3),
    g        = task.zback(4,2),
    h        = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(efgh)[L][R][abc][d]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[efgh][abc][d]"
        else 
            return "{L}[efgh][R][abc][d]"
        end
    end,
},

["Pass5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zmarking("Second",_,getAttackerNum(2)),
    d        = task.zmarking("Third",_,getAttackerNum(3)),
    e        = task.zback(4,4),
    f        = task.zback(4,3),
    g        = task.zback(4,2),
    h        = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if getOurNum() <= 3 then
            return "(efgh)[L][R][abcd]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[efgh][abcd]"
        else 
            return "{L}[efgh][R][abcd]"
        end
    end,
},

["GetBall0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    b        = task.zsupport(),
    c        = task.zdrag(pos.getOtherPos(3)),
    d        = task.zdrag(pos.getOtherPos(2)),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(fgh)[R][a][b][cde]"
},

["GetBall1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    c        = task.zsupport(),
    d        = task.zdrag(pos.getOtherPos(2)),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(fgh)[R][a][b][c][de]"
},

["GetBall2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    d        = task.zsupport(),
    e        = task.zdrag(pos.getOtherPos(1)),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(fgh)[R][ab][c][d][e]"
},

["GetBall3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zmarking("Second",_,getAttackerNum(2)),
    d        = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    e        = task.zsupport(),
    f        = task.zback(3,3),
    g        = task.zback(3,2),
    h        = task.zback(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(fgh)[abc][d][e][R]"
},

["GetBall4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zsupport(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zmarking("Second",_,getAttackerNum(2)),
    d        = task.zmarking("Third",_,getAttackerNum(3)),
    e        = task.zback(4,4),
    f        = task.zback(4,3),
    g        = task.zback(4,2),
    h        = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(efgh)[abcd][R]"
},

["GetBall5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zsupport(),
    a        = task.zmarking("Zero",_,getAttackerNum(0)),
    b        = task.zmarking("First",_,getAttackerNum(1)),
    c        = task.zmarking("Second",_,getAttackerNum(2)),
    d        = task.zmarking("Third",_,getAttackerNum(3)),
    e        = task.zback(4,4),
    f        = task.zback(4,3),
    g        = task.zback(4,2),
    h        = task.zback(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(efgh)[abcd][R]"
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
    -- Center   = task.zback(1, 1),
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
    a        = task.continue(),
    b        = task.continue(),
    c        = task.continue(),
    d        = task.continue(),
    e        = task.continue(),
    f        = task.continue(),
    g        = task.continue(),
    h        = task.continue(),
    Goalie   = task.continue(),
    match    = "{L}[R][abcdefgh]"
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    a        = task.zmarking("First",_,getAttackerNum(1)),
    b        = task.zmarking("Second",_,getAttackerNum(2)),
    c        = task.zback(6,6),
    d        = task.zback(6,5),
    e        = task.zback(6,4),
    f        = task.zback(6,3),
    g        = task.zback(6,2),
    h        = task.zback(6,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[cdefgh][Rab]"
},

name = "NormalPlayMessi_11vs11",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}