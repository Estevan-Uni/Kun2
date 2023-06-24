local STOP_POS = pos.LEADER_STOP_POS
local WAIT_POS1 = CGeoPoint:new_local(0, 500)
local WAIT_POS2 = CGeoPoint:new_local(0, -500)
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.min_dss+flag.free_kick
local DSS_FLAG2 = flag.avoid_stop_ball_circle+flag.free_kick
local substitution_pos = CGeoPoint:new_local(0, -param.pitchWidth / 2 + 100)
local dangerDist = param.penaltyDepth * 1.414 + param.freeKickAvoidBallDist + param.playerRadius * 2
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}
local blockAmount = 0
local USE_SIUUU_BACK = true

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

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local substitutionPlayer = function()
    return gOurIndirectTable.rotationNum
end

local availablePlayer = function(num, total)
    return function()
        local onCourtPlayer = player.getOnCourtNum(num)
        if onCourtPlayer == gOurIndirectTable.rotationNum then
            return player.getOnCourtNum(total + 1)
        else
            return onCourtPlayer
        end
    end
end

local normalSwitch = function()
	if cond.isGameOn() then
		return "finish"
	end
	local ball2goal = ball.toOurGoalDist()
	if ball2goal > dangerDist then
		blockAmount = 3
	else
		blockAmount = 0
	end
end

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

local stopTask = function(index)
    return function()
        local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1)
        local attackerAmount = defenceSquence:attackerAmount() + dangerAmount
        local supportNum = defenceSquence:supportAmount()
        if index <= dangerAmount then
            return backTask(dangerAmount, index)
        elseif index <= attackerAmount then
			local enemyNum = getAttackerNum(index-dangerAmount-1)()
			if ball.toEnemyDist(enemyNum)<param.freeKickAvoidBallDist + param.playerRadius*4 and blockAmount>0 then
				blockAmount = blockAmount - 1
				return task.goCmuRush(blockPoint[blockAmount+1], player.toBallDir, _, DSS_FLAG)
			end
            return task.zmarking(number2str[index-dangerAmount], _,  getAttackerNum(index-dangerAmount-1))
        elseif index <= attackerAmount + blockAmount then
            return task.goCmuRush(blockPoint[4-(index-attackerAmount)], player.toBallDir, _, DSS_FLAG)
        else 
           return task.goCmuRush(defenceSquence:getSupportPos(index-attackerAmount-blockAmount-1),player.toBallDir,_,DSS)
        end
    end
end

local defendMatch = function()
	if gCurrentState == "attacker" then
		matchStr = ""
	else
		matchStr = "{L}"
	end
    subStr = {"T","M","D","A","S","B","F","C","R"}
    local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1)
    local attackerAmount = defenceSquence:attackerAmount() + dangerAmount
    local supportNum = defenceSquence:supportAmount()
    matchStr = matchStr.."("
    for i=1, math.min(dangerAmount,9) do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..')('
    for i= dangerAmount+1, 9 do
        matchStr = matchStr..subStr[i]
    end 
    if gCurrentState == "attacker" then
		matchStr = matchStr.."L)"
	else
		matchStr = matchStr..")"
	end
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    return matchStr
end

local subMatch = function()
    matchStr = "{L}"
    subStr = {"T","M","D","A","S","B","F","C","R"}
    local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1)
    local attackerAmount = math.min(defenceSquence:attackerAmount() + dangerAmount, 8)
    local supportNum = math.min(defenceSquence:supportAmount(), 8-attackerAmount)
    matchStr = matchStr.."("
    for i=1, math.min(dangerAmount,9) do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..')('
    for i= dangerAmount+1, math.min(attackerAmount,9) do
        matchStr = matchStr..subStr[i]
    end    
    matchStr = matchStr..')('
    for i=attackerAmount+1, math.min(attackerAmount+blockAmount, 9) do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr..")["
    for i=attackerAmount+blockAmount+1, 9 do
        matchStr = matchStr..subStr[i]
    end
    matchStr = matchStr.."]"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    return matchStr
end

gPlayTable.CreatePlay{

firstState = "beginning",

["beginning"] = {
	switch = function()
		if vision:getValidNum() < 6 then
			return "attacker"
		end
		local ball2goal = ball.toOurGoalDist()
		if ball2goal > dangerDist then
			blockAmount = 3
		else
			blockAmount = 0
		end
		gOurIndirectTable.rotationNum = player.getNextOnCourt()
		gRoleNum["Leader"] = gOurIndirectTable.rotationNum
		return "Substitution"
	end,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
    Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
	Leader   = stopTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

["Substitution"] = {
	switch = function()
		if cond.isGameOn() then
			return "finish"
		end
		local ball2goal = ball.toOurGoalDist()
		if ball2goal > dangerDist then
			blockAmount = 3
		else
			blockAmount = 0
		end
		gRoleNum["Leader"] = gOurIndirectTable.rotationNum
		debugEngine:gui_debug_msg(CGeoPoint:new_local(-500, -4000), string.format("%d, %d",gRoleNum["Leader"], gOurIndirectTable.rotationNum))
        if bufcnt(player.pos(gOurIndirectTable.rotationNum):dist(substitution_pos) < 200, 1 * param.frameRate) or gOurIndirectTable.rotationNum == -1 then
            return "attacker"
        end
    end,
    Leader   = task.substitution(),
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
	Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
    Goalie   = task.zgoalie(),
    match    = subMatch
},

["attacker"] = {
	switch   = normalSwitch,
    Tier     = stopTask(1),
    Middle   = stopTask(2),
    Defender = stopTask(3),
    Assister = stopTask(4),
    Special  = stopTask(5),
    Breaker  = stopTask(6),
    Fronter  = stopTask(7),
    Center   = stopTask(8),
    Receiver = stopTask(9),
	Leader   = stopTask(10),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_StopZMarking_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}