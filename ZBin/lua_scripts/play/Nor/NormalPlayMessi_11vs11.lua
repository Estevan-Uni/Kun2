local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local supportPos = {
    CGeoPoint:new_local(-param.pitchLength/2+param.penaltyDepth+500, 0),
    CGeoPoint:new_local(-param.pitchLength/2+param.penaltyDepth+500, -param.penaltyWidth/2),
    CGeoPoint:new_local(-param.pitchLength/2+param.penaltyDepth+500, param.penaltyWidth/2),
    CGeoPoint:new_local(-param.pitchLength/2+param.penaltyDepth, -param.penaltyWidth/2-500),
    CGeoPoint:new_local(-param.pitchLength/2+param.penaltyDepth, param.penaltyWidth/2+500),
}
local lastmatchStr = ""
local needchangestate = false
local lastLeader = 0
local number2str = {
    "First",
    "Second",
    "Third",
    "Fourth",
    "Fifth",
    "Sixth",
    "Seventh",
    "Eighth",
    "Nineth"
}

--大巴防守开关
local BUSDEFENSE = false

--使用helper的开关
local USE_HELPER = false

local USE_SIUUU_BACK = true

--进攻防守测试开关，比赛不！！！要！！！开！！！
local ATTACK_TEST = false
local DEFEND_TEST = false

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
        if messi:kickNow() then
            return messi:passVel()
        end
        if messi:needChip() then 
            return messi:passVel()
        end

        return messi:passVel() * 0.95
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
        if messi:kickNow() then
            f = f + flag.force_kick
        end
        return f
    end
    return flag
end

local function ourBallJumpCond()
    -- local leader = leaderNum()
    -- if lastLeader ~= leader then
    --     lastLeader = leader
    --     needchangestate = true
    -- end
    -- gRoleNum["Leader"] = leader
    -- if needchangestate then
    --     return "GetBall"
    -- end
    -- return ""
    if ATTACK_TEST then
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
            
        else
            gRoleNum["Leader"] = leader
        end
        return "AttackTest"
    end
    if DEFEND_TEST then
        gRoleNum["Leader"] = leaderNum()
        return "DefendTest"
    end
    local state = messi:nextState()
    local attackerAmount = defenceSquence:attackerAmount()
    if attackerAmount < 0 then 
        attackerAmount = 0
    end

    if BUSDEFENSE then
        gRoleNum["Leader"] = leaderNum() 
        return "BusDefense"
    end

    if getOurNum() <= 7 then    --少车时的特殊脚本
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) and state == "Pass" then
            gRoleNum["Leader"] = leaderNum()
            gRoleNum["Receiver"] = receiverNum()
            
        else
            gRoleNum["Leader"] = leaderNum()
        end
        return (getOurNum()+1).."car"
    end

    if state == "Pass" then 
        if attackerAmount > 4 then
            attackerAmount = 4
        end
        --绕过match直接赋值
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
            
        else
            gRoleNum["Leader"] = leader
        end
        return "Pass"..attackerAmount

    elseif state == "GetBall" then
        if attackerAmount > 5 then 
            attackerAmount = 5
        end
        gRoleNum["Leader"] = leaderNum()
        return state
    elseif state == "fix" then
        gRoleNum["Leader"] = leaderNum()
        return "fix"
    end
end

local function leaderTask (t, w, p, f)
    return function()
        if USE_ZGET then
            return task.zget(pos.getPassPos(), _, getPassVel(), getFlag())
        elseif ball.inOurPenaltyCheck(0) and ball.velMod() < 100 then
            return task.zdrag(messi:goaliePassPos())
        else
            return task.zattack(pos.getPassPos(), _, getPassVel(), getFlag())
        end
    end
end

local function receiverTask (p,F)
    return function ()
        if messi:nextState() == "GetBall" and USE_HELPER then
            return task.zhelper()
        elseif (getOurNum() <= 10 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        else
            return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
        end
    end
end

local function otherTask(num)
    return function()
        if num == 0 then
            return task.zmarking("First",_,getAttackerNum(1))
        elseif messi:nextState() == "Pass" then
            return task.zdrag(pos.getOtherPos(num))
        else
            return task.zmarking(num + 1, _,getAttackerNum(num + 1))
        end
    end
end

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

local defendTask = function(index)
    return function()
        local dangerAmount = 2+defenceSquence:dangerAmount()
        local attackerAmount = defenceSquence:attackerAmount() + dangerAmount - 1
        local supportNum = defenceSquence:supportAmount()
        if index <= dangerAmount then
            return backTask(dangerAmount, index)
        elseif index <= attackerAmount then
            return task.zmarking(number2str[index-dangerAmount], _, getAttackerNum(index-dangerAmount+1))
        elseif index <= attackerAmount + supportNum then
            return task.goCmuRush(defenceSquence:getSupportPos(index-attackerAmount-1),player.toBallDir,_,DSS)
        else 
           return task.zdrag(pos.getOtherPos(index - (attackerAmount + supportNum) + 2))
        end
    end
end

local defendMatch = function()
    matchStr = "{L}"
    subStr = {"T","M","D","A","S","B","F","C"}
    local dangerAmount = 2+defenceSquence:dangerAmount()
    local attackerAmount = math.min(defenceSquence:attackerAmount() + dangerAmount, 8)
    local supportNum = math.min(defenceSquence:supportAmount(), 8-attackerAmount)
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..')(R'
    for i= dangerAmount+1, attackerAmount do
        matchStr = matchStr..subStr[i]
    end    
    matchStr = matchStr..')['
    for i=attackerAmount+1, attackerAmount+supportNum do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr.."]["
    for i=attackerAmount+supportNum+1, 8 do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr.."]"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    if lastmatchStr == matchStr then
        needchangestate = false
    else
        needchangestate = true
        lastmatchStr = matchStr
    end 

    return matchStr
end

gPlayTable.CreatePlay{
firstState = "GetBall",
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
    Tier     = backTask(3,1),
    Middle   = backTask(3,2),
    Defender = backTask(3,3),
    Goalie   = task.zgoalie(),
    match    = "[L][R][ASBFCTMD]"
},

["AttackTest"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[CFBS]"
        else 
            return "{L}[R][CFBS]"
        end
    end,
},

["DefendTest"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    -- Receiver = task.zhelper(),  
    Receiver = task.zmarking("Third",_,getAttackerNum(3)),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    -- Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Breaker  = backTask(4,4),
    Tier     = backTask(4,3),
    Middle   = backTask(4,2),
    Defender = backTask(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[BTMD][ASR]",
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
    Tier     = backTask(3,3),
    Middle   = backTask(3,2),
    Defender = backTask(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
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
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zdrag(pos.getOtherPos(4)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = backTask(3,3),
    Middle   = backTask(3,2),
    Defender = backTask(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        if USE_SIUUU_BACK then
            return "{LR}[TMD][A][SBFC]"
        else
            return "{LR}[A][TMD][SBFC]"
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
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zdrag(pos.getOtherPos(3)),
    Fronter  = task.zdrag(pos.getOtherPos(2)),
    Center   = task.zdrag(pos.getOtherPos(1)),
    Tier     = backTask(3,3),
    Middle   = backTask(3,2),
    Defender = backTask(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[AS][TMD][BFC]"
        else 
            return "{L}[AS][TMD][R][BFC]"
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
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.zdrag(pos.getOtherPos(1)),
    Center   = backTask(4,4),
    Tier     = backTask(4,3),
    Middle   = backTask(4,2),
    Defender = backTask(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[ASB][CTMD][F]"
        else 
            return "{L}[ASB][CTMD][R][F]"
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
    Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
    Center   = backTask(4,4),
    Tier     = backTask(4,3),
    Middle   = backTask(4,2),
    Defender = backTask(4,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[ASBF][CTMD]"
        else 
            return "{L}[ASBF][CTMD][R]"
        end
    end,
},

["Pass5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zmarking("Zero",_,getAttackerNum(0)),
    Special  = task.zmarking("First",_,getAttackerNum(1)),
    Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
    Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
    Center   = task.zmarking("Fourth",_,getAttackerNum(4)),
    Tier     = backTask(3,3),
    Middle   = backTask(3,2),
    Defender = backTask(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[ASBFC][TMD]"
        else 
            return "{L}[ASBFC][TMD][R]"
        end
    end,
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = defendTask(4),
    Special  = defendTask(5),
    Breaker  = defendTask(6),
    Fronter  = defendTask(7),
    Center   = defendTask(8),
    Tier     = defendTask(1),
    Middle   = defendTask(2),
    Defender = defendTask(3),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = defendMatch,
},


-- ["GetBall0"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.goCmuRush(supportPos,player.toBallDir,_,DSS),
--     Special  = task.zsupport(),
--     Breaker  = task.zdrag(pos.getOtherPos(3)),
--     Fronter  = task.zdrag(pos.getOtherPos(2)),
--     Center   = task.zdrag(pos.getOtherPos(1)),
--     Tier     = backTask(3,3),
--     Middle   = backTask(3,2),
--     Defender = backTask(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[TMD][R][A][S][BFC]",
-- },

-- ["GetBall1"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.goCmuRush(supportPos,player.toBallDir,_,DSS),
--     Breaker  = task.zsupport(),
--     Fronter  = task.zdrag(pos.getOtherPos(2)),
--     Center   = task.zdrag(pos.getOtherPos(1)),
--     Tier     = backTask(3,3),
--     Middle   = backTask(3,2),
--     Defender = backTask(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[TMD][A][R][S][BFC]",
-- },

-- ["GetBall2"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.goCmuRush(supportPos,player.toBallDir,_,DSS),
--     Fronter  = task.zsupport(),
--     Center   = task.zdrag(pos.getOtherPos(1)),
--     Tier     = backTask(3,3),
--     Middle   = backTask(3,2),
--     Defender = backTask(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[TMD][AS][R][BFC]",
-- },

-- ["GetBall3"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
--     Fronter  = task.goCmuRush(supportPos,player.toBallDir,_,DSS),
--     Center   = backTask(4,4),
--     Tier     = backTask(4,3),
--     Middle   = backTask(4,2),
--     Defender = backTask(4,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[CTMD][ASB][R][F]",
-- },

-- ["GetBall4"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
--     Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
--     Center   = backTask(4,4),
--     Tier     = backTask(4,3),
--     Middle   = backTask(4,2),
--     Defender = backTask(4,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function()
--         if vision:getValidNum() > 8 then
--             return "{L}[CTMD][ASBF][R]"
--         else
--             return "{L}[CTM][ASBF][DR]"
--         end
--     end,
-- },

-- ["GetBall5"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
--     Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
--     Center   = task.zmarking("Fourth",_,getAttackerNum(4)),
--     Tier     = backTask(3,3),
--     Middle   = backTask(3,2),
--     Defender = backTask(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function()
--         if vision:getValidNum() > 9 then
--             return "{L}[TMD][ASBFC][R]"
--         else
--             return "{L}[TM][ASBFC][DR]"
--         end
--     end,
-- },

-- ["GetBall6"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = task.zmarking("Fourth",_,getAttackerNum(4)),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Special  = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Second",_,getAttackerNum(2)),
--     Fronter  = task.zmarking("Third",_,getAttackerNum(3)),
--     Center   = task.zmarking("Fifth",_,getAttackerNum(5)),
--     Tier     = backTask(3,3),
--     Middle   = backTask(3,2),
--     Defender = backTask(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function()
--         if vision:getValidNum() > 9 then
--             return "{L}[TMD][ASBFRC]"
--         else
--             return "{L}[TM][ASBFRC][D]"
--         end
--     end,
-- },

["1car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "" 
},

["2car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "[L]" 
},

["3car"] = {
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
    match    = "{L}[C][R]" 
},

["5car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = backTask(2,1),
    Defender = backTask(2,2),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CD][R]" 
},

["6car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = backTask(2,1),
    Defender = backTask(2,2),
    Assister = task.zmarking("First",_,getAttackerNum(1)),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CD][A][R]" 
},

["7car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = backTask(2,1),
    Defender = backTask(2,2),
    Assister = task.zmarking("First",_,getAttackerNum(1)),
    Special  = task.zmarking("Second",_,getAttackerNum(2)),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CD][AS][R]" 
},

["8car"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Center   = backTask(3,1),
    Defender = backTask(3,2),
    Tier     = backTask(3,3),
    Assister = task.zmarking("First",_,getAttackerNum(1)),
    Special  = task.zmarking("Second",_,getAttackerNum(2)),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = "{L}[CDT][AS][R]" 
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