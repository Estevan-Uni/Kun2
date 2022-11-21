local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local staticDefPos  = {
    CGeoPoint:new_local(-2000,3000),
    CGeoPoint:new_local(-2000,2000),
    CGeoPoint:new_local(-2000,-3000),
    CGeoPoint:new_local(-2000,-2000),
}
local invertPassPos = {
    CGeoPoint:new_local(1500,-500),
    CGeoPoint:new_local(3500,1000),
    CGeoPoint:new_local(1500,500),
    CGeoPoint:new_local(3500,-1000),
}

--激进单后卫打法开关
local AGRESSIVE = 0

--大巴防守开关
local BUSDEFENSE = 0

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
            return messi:passVel() * 1
        end

        return messi:passVel() * 1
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

    if state == "Pass" and AGRESSIVE == 1 then 
        if attackerAmount > 1 then
            attackerAmount = 1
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
        return "APass"..attackerAmount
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

    elseif state == "GetBall" and AGRESSIVE == 1 then
        if attackerAmount > 3 then 
            attackerAmount = 3
        end

        if getOurNum() > 3 then 
            gRoleNum["Leader"] = leaderNum()
        end
        return "AGetBall"..attackerAmount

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
        if getOurNum() <= 6 and messi:nextState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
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

function getStaticAttackPos(num, mode)
    return function()
        if mode == 0 then
            return CGeoPoint:new_local(-1000, -1000 + 1000 * num)
        else
            if ball.posY() < 0 then
                return CGeoPoint:new_local(1000+500*num,1000*num)
            else
                return CGeoPoint:new_local(1000+500*num,-1000*num)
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
    Center   = task.stop(),
    Assister = task.stop(),
    Defender = task.stop(),
    Goalie   = task.stop(),
    match    = "[LRCAD]"
},

["test3"] = {
    switch = function ()
        return ourBallJumpCondTest()
        -- return "test3"
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Middle   = task.zdrag(pos.getOtherPos(4)), 
    Fronter  = task.zdrag(pos.getOtherPos(3)), 
    Center   = task.zdrag(pos.getOtherPos(2)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zdrag(pos.getOtherPos(0)),
    Goalie   = task.zgoalie(),
    match    = "{L}[R][C][A][D][F][M]"
},
["test4"] = {
    switch = function ()
        return ourBallJumpCondTest()
    end,
    Leader   = leaderTask(),--task.zattack(pos.getPassPos(), _, getPassVel(), getFlag()),
    Receiver = receiverTask(), --task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS),
    Middle   = task.zdrag(pos.getOtherPos(4)), 
    Fronter  = task.zdrag(pos.getOtherPos(3)), 
    Center  = task.zdrag(pos.getOtherPos(2)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zdrag(pos.getOtherPos(0)),
    Goalie = task.zgoalie(),
    match    = "{LR}[C][A][D][F][M]"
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
    Center  = task.zdrag(pos.getOtherPos(2)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zdrag(pos.getOtherPos(0)),
    Goalie = task.zgoalie(),
    match    = "{L}[R][C][A][D]"
},
["initState"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "initState"
    end,
    Leader   = task.zget(),
    Special  = task.zback(4, 3),
    Middle   = task.zmarking("Zero",_,getAttackerNum(0)),
    Fronter  = task.zback(4, 4),
    Breaker  = task.zmarking("First",_,getAttackerNum(1)),
    Defender = task.zback(4,1),
    Assister = task.zback(4,2),
    Goalie   = task.zgoalie(),
    match    = "[L][ADMSFB]"
},

["Pass0"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "initState"
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(3)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    -- Defender = task.zback(2, 1),
    -- Assister = task.zback(2, 2),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,2),
    --Assister = task.zdrag(pos.getOtherPos(4)),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(DF)[L][R][CBA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DF][CBA]"
        else 
            return "{L}[DF][R][CBA]"
        end
    end,--"{LR}[DA][M][F][C]"
},


["Pass1"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "initState"
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(3)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    -- Defender = task.zback(2, 1),
    -- Assister = task.zback(2, 2),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(DF)[L][R][CBA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DF][CBA]"
        else 
            return "{L}[DF][R][CBA]"
        end
    end,--"{LR}[DA][M][F][C]"
},

["Pass2"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "initState"
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(3)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Assister  = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(DF)[L][R][CBA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DF][CBA]"
        else 
            return "{L}[DF][R][CBA]"
        end
    end,--"{LR}[DA][M][F][C]"
},

--防守人太多了点
["Pass3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        
        if getOurNum() <= 3 then
            return "(FD)[L][R][C][BA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[FD][C][BA]"
        else 
            return "{L}[FD][R][C][BA]"
        end
    end,
},

["Pass4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("First",_,getAttackerNum(0)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(1)),
    Assister = task.zdrag(pos.getOtherPos(1)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        
        if getOurNum() <= 3 then
            return "(DF)[L][R][CB][A]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DF][CB][A]"
        else 
            return "{L}[DF][R][CB][A]"
        end
    end,
},

["Pass5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("First",_,getAttackerNum(0)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(1)),
    Assister = task.zmarking("Third",_,getAttackerNum(2)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        
        if getOurNum() <= 3 then
            return "(DF)[L][R][CBA]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[DF][CBA]"
        else 
            return "{L}[DF][R][CBA]"
        end
    end,
},

["GetBall0"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "GetBall0"
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    -- Center   = task.zsupport(),   
    -- Defender = task.zback(2, 1),
    -- Assister = task.zback(2, 2),
    Breaker  = task.zsupport(),
    Assister = task.zsupport(),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[R][C][BA]"
},

["GetBall1"] = {
    switch = function ()
        return ourBallJumpCond()
        --return "GetBall1"
    end,
    Leader   = leaderTask(),
    Receiver = task.zsupport(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Breaker  = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Assister = task.goCmuRush(getStaticDefPos(1),player.toBallDir,_,DSS),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[C][R][AB]"
},

["GetBall2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.goCmuRush(getStaticDefPos(0),player.toBallDir,_,DSS),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Breaker  = task.zmarking("First",_,getAttackerNum(1)),
    Assister = task.goCmuRush(getStaticDefPos(1),player.toBallDir,_,DSS),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[BC][RA]"
},

["GetBall3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zsupport(),
    Center   = task.zmarking("Second",_,getAttackerNum(0)),
    Breaker  = task.zmarking("First",_,getAttackerNum(1)),
    Assister = task.zmarking("Zero",_,getAttackerNum(2)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[ACB][R]"
},

["GetBall4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Assister = task.zmarking("Third",_,getAttackerNum(3)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[RCBA]"
},

["GetBall5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Assister = task.zmarking("Third",_,getAttackerNum(3)),
    Defender = task.zback(2,2),
    Fronter  = task.zback(2,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(DF)[RCAB]"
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

["2cardefend"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L]" 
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
    Center   = task.continue(),
    Breaker  = task.continue(),
    Defender = task.continue(),
    Assister = task.continue(),
    Fronter  = task.continue(),
    Goalie   = task.continue(),
    match    = "{L}[R][ABCDF]"
},

["BusDefense"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zback(5,1),
    Breaker  = task.zback(5,2),
    Defender = task.zback(5,3),
    Assister = task.zback(5,4),
    Fronter  = task.zback(5,5),
    Goalie   = task.zgoalie(),
    match    = "{L}[CBDAF][R]"
},

["APass0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zdrag(pos.getOtherPos(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.zdrag(pos.getOtherPos(0)),
    Assister = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(D)[L][R][CABF]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[D][CABF]"
        else 
            return "{L}[D][R][CABF]"
        end
    end,--"{LR}[DA][M][F][C]"
},

["APass1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()

        if getOurNum() <= 3 then
            return "(D)[L][R][C][AB][F]"
        elseif leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[D][C][AB][F]"
        else 
            return "{L}[D][R][C][AB][F]"
        end
    end,
},

["AGetBall0"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    -- Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.zdrag(pos.getOtherPos(0)),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    -- match    = "{L}(D)[AC][R]"
    match    = "{L}(D)[R][ABF][C]"

},
["AGetBall1"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = task.zmarking("Zero",_,getAttackerNum(0)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.zdrag(pos.getOtherPos(0)),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(D)[C][R][ABF]"
},
["AGetBall2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Assister = task.zdrag(pos.getOtherPos(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.zdrag(pos.getOtherPos(0)),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(D)[RC][ABF]"
},
["AGetBall3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
    Center   = task.zmarking("First",_,getAttackerNum(1)),
    Assister = task.zmarking("Second",_,getAttackerNum(2)),
    Breaker  = task.zdrag(pos.getOtherPos(1)),
    Fronter  = task.zdrag(pos.getOtherPos(0)),
    Defender = task.zback(1,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}(D)[RCA][BF]"
},

name = "NormalPlayMessi_8vs8",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}