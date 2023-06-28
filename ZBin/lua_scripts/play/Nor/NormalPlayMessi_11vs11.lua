local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")
local matchStr = ""
local lastmatchStr = ""
local needchangestate = false
local defendTaskTable = {}
local attackTaskTable = {}

--大巴防守开关
local BUSDEFENSE = false

--使用helper的开关
local USE_HELPER = false

local USE_SIUUU_BACK = true

--进攻防守测试开关，比赛不！！！要！！！开！！！
local ATTACK_TEST = false
local DEFEND_TEST = false

local laststate = "initState"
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
            return messi:passVel() * 0.87
        end

        return messi:passVel() * 0.98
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

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "{L}"
    local subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 8)
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")(R"
    -- Receiver
    if USE_HELPER then
        table.insert(defendTaskTable, 1, task.zhelper())
        matchStr = matchStr..")("
    elseif (getOurNum() <= 10 or BUSDEFENSE == 1) and attackerAmount>dangerAmount and messi:nextState() == "GetBall" then
        table.insert(defendTaskTable, 1, task.zmarking("Zero"))
        attackerAmount = attackerAmount - 1
    else
        table.insert(defendTaskTable, 1, task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS))
        matchStr = matchStr..")("
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(defendTaskTable, task.zmarking(i-dangerAmount))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")("
    -- Area
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 8)
    for i=attackerAmount+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
end 

local generateAttackTask = function()
    local leader = leaderNum()
    local receiver = receiverNum()
    attackTaskTable = {}
    if leader ~= receiver and player.valid(receiver) then
        if gRoleNum["Leader"] ~= leader or gRoleNum["Receiver"] ~= receiver then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        gRoleNum["Receiver"] = receiver
        matchStr = "{LR}"
    else
        if gRoleNum["Leader"] ~= leader then
            needchangestate = true
        end
        gRoleNum["Leader"] = leader
        matchStr = "{L}[R]"
    end
    local subStr = {"T","M","D","A","S","B","F","C"}
    -- validNum - goalie - leader
    local dangerAmount = math.max(math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2),0)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 8)
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(attackTaskTable, backTask(dangerAmount, i))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")("
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(attackTaskTable, task.zmarking(i-dangerAmount+1))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")("
    -- attack
    for i=attackerAmount+1,8 do
        table.insert(attackTaskTable, task.zdrag(pos.getOtherPos(i-attackerAmount-1)))
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
end 

local function ourBallJumpCond()
    local state = messi:nextState()
    local leader = leaderNum()
    local receiver = receiverNum()
    -- local state = "GetBall"
    if ATTACK_TEST then
        if leader ~= receiver and player.valid(receiver) then
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            gRoleNum["Leader"] = leader
        end
        state = "AttackTest"
    elseif DEFEND_TEST then
        gRoleNum["Leader"] = leader
        state = "DefendTest"
    elseif BUSDEFENSE then
        gRoleNum["Leader"] = leader
        state = "BusDefense"
    elseif messi:needSubstitute() then
        if leader ~= receiver and player.valid(receiver) then
            if gRoleNum["Leader"] ~= leader or gRoleNum["Receiver"] ~= receiver then
                needchangestate = true
            end
            gRoleNum["Leader"] = leader
            gRoleNum["Receiver"] = receiver
        else
            if gRoleNum["Leader"] ~= leader then
                needchangestate = true
            end
            gRoleNum["Leader"] = leader
        end
        state = "Substitution"
    else
        -- if getOurNum() <= 7 then    --少车时的特殊脚本
        --     state = "GetBall"
        -- end

        needchangestate = false
        if matchStr ~= lastmatchStr then
            lastmatchStr = matchStr
            needchangestate = true
        end
        if defenceSquence:enemyOrderChanged() then
            needchangestate = true
        end
        if state == "Pass" then
            generateAttackTask()
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
        elseif state == "GetBall" then
            generateDefendTask()  
            if gRoleNum["Leader"] ~= leader then
                gRoleNum["Leader"] = leader
                needchangestate = true
            end
        elseif state == "fix" then
            generateAttackTask()
            if matchStr ~= lastmatchStr then
                lastmatchStr = matchStr
                needchangestate = true
            end
            state = "Pass"
        end
    end

    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4500), state)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(-2000,4700),laststate)

    if laststate ~= state or needchangestate then
        laststate = state
        return state
    end
    
end

local function leaderTask (t, w, p, f)
    return function()
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,DSS)
        end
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
        if messi:nextState() == "fix" then
            return task.goCmuRush(pos.getOtherPos(6),player.toBallDir,_,DSS)
        end
        if messi:nextState() == "GetBall" and USE_HELPER then
            return task.zhelper()
        elseif (getOurNum() <= 10 or BUSDEFENSE == 1) and messi:nextState() == "GetBall" then 
           return task.zmarking("Zero",_,getAttackerNum(0))
        else
            return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
        end
    end
end

local getMatch = function()
    return matchStr
end

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

local attackTask = function(index)
    return function()
        return attackTaskTable[index]
    end
end

-- local defendTask = function(index)
--     return function()
--         local dangerAmount = 2+defenceSquence:dangerAmount()
--         local attackerAmount = defenceSquence:attackerAmount() + dangerAmount - 1
--         local supportNum = defenceSquence:supportAmount()
--         if index <= dangerAmount then
--             return backTask(dangerAmount, index)
--         elseif index <= attackerAmount then
--             return task.zmarking(number2str[index-dangerAmount], _, getAttackerNum(index-dangerAmount+1))
--         elseif index <= attackerAmount + supportNum then
--             return task.goCmuRush(defenceSquence:getSupportPos(index-attackerAmount-1),player.toBallDir,_,DSS)
--         else 
--            return task.zdrag(pos.getOtherPos(index - (attackerAmount + supportNum) + 2))
--         end
--     end
-- end

-- local defendMatch = function()
--     matchStr = "{L}"
--     subStr = {"T","M","D","A","S","B","F","C"}
--     local dangerAmount = 2+defenceSquence:dangerAmount()
--     local attackerAmount = math.min(defenceSquence:attackerAmount() + dangerAmount, 8)
--     local supportNum = math.min(defenceSquence:supportAmount(), 8-attackerAmount)
--     matchStr = matchStr.."("
--     for i=1, dangerAmount do
--         matchStr = matchStr..subStr[i]
--     end
--     matchStr = matchStr..')(R'
--     for i= dangerAmount+1, attackerAmount do
--         matchStr = matchStr..subStr[i]
--     end    
--     matchStr = matchStr..')['
--     for i=attackerAmount+1, attackerAmount+supportNum do
--         matchStr = matchStr..subStr[i]
--     end
--     matchStr = matchStr.."]["
--     for i=attackerAmount+supportNum+1, 8 do
--         matchStr = matchStr..subStr[i]
--     end
--     matchStr = matchStr.."]"
--     debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
--     if matchStr ~= lastMatchStr then
--         lastMatchStr = matchStr
--         needchangestate = true
--     end
--     return matchStr
-- end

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

["Substitution"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.substitution(),
    Special  = task.zdrag(pos.getOtherPos(3)),
    Breaker  = task.zdrag(pos.getOtherPos(2)),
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
            return  "{LRA}(CTMD)[FBS]"
        else 
            return "{LA}(CTMD)[RFBS]"
        end
    end,
},

["GetBall"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = defendTask(1),
    Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
    Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = getMatch,
},

["Pass"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Tier     = attackTask(1),
    Middle   = attackTask(2),
    Defender = attackTask(3),
    Assister = attackTask(4),
    Special  = attackTask(5),
    Breaker  = attackTask(6),
    Fronter  = attackTask(8),
    Center   = attackTask(8),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = getMatch,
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
            return  "{LR}[TMD][CFBSA]"
        else 
            return "{L}[TMD][R][CFBSA]"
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
    Tier     = backTask(3,3),
    Middle   = backTask(3,2),
    Defender = backTask(3,1),
    Goalie   = task.zgoalie(goaliePassPos()),
    match    = function ()
        local leader = leaderNum()
        local receiver = receiverNum()
        if leader ~= receiver and player.valid(receiver) then 
            return  "{LR}[TMD][CFBSA]"
        else 
            return "{L}[TMD][R][CFBSA]"
        end
    end,
},

["Pass2"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(4)),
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
            return  "{LR}[S][TMD][CFBA]"
        else 
            return "{L}[S][TMD][R][CFBA]"
        end
    end,
},

["Pass3"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(2)),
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
            return  "{LR}[SB][CTMD][FA]"
        else 
            return "{L}[SB][CTMD][R][FA]"
        end
    end,
},

["Pass4"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(1)),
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
            return  "{LR}[SBF][CTMD][A]"
        else 
            return "{L}[SBF][CTMD][AR]"
        end
    end,
},

["Pass5"] = {
    switch = function ()
        return ourBallJumpCond()
    end,
    Leader   = leaderTask(),
    Receiver = receiverTask(),
    Assister = task.zdrag(pos.getOtherPos(1)),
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


-- ["fix"] = {
--     switch = function ()
--         local nextState = ourBallJumpCond()
--         if nextState ~= "fix" then
--             return nextState
--         end
--     end,
--     Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
--     Receiver = receiverTask(),  
--     Assister = task.continue(),
--     Special  = task.continue(),
--     Breaker  = task.continue(),
--     Fronter  = task.continue(),
--     Center   = task.continue(),
--     Tier     = task.continue(),
--     Middle   = task.continue(),
--     Defender = task.continue(),
--     Goalie   = task.continue(),
--     match    = "{L}[R][ASBFCTMD]"
-- },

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