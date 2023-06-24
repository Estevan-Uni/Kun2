--zak temp write for tech challenge
local DSS_FLAG = flag.min_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0
local blockAmount = 0
local USE_SIUUU_BACK = true

local dangerDist = param.penaltyDepth * 1.414 + param.freeKickAvoidBallDist + param.playerRadius * 2
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
}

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

local function backTask(total, num)
    if USE_SIUUU_BACK then
        return task.siuuuBack(total, num)
    else
        return task.zback(total, num)
    end
end

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local BP_FINISH = false
local defendTask = function(index)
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
	matchStr = ""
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
	matchStr = matchStr.."L)"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
    return matchStr
end

local LEADER_TASK = function()
	if cond.ballPlaceFinish() then
		BP_FINISH = true
    else
        BP_FINISH = false
	end
	if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
		return task.fetchBall(ball.placementPos,_,true)
	end
	return defendTask(10)
end


gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if cond.ballMoved() and not cond.ourBallPlace() then
		return "exit"
	end
	local ball2goal = ball.toOurGoalDist()
	if ball2goal > dangerDist then
		blockAmount = 3
	else
		blockAmount = 0
	end
end,

["beginning"] = {
	Leader   = LEADER_TASK,
	Tier     = defendTask(1),
    Middle   = defendTask(2),
    Defender = defendTask(3),
	Assister = defendTask(4),
    Special  = defendTask(5),
    Breaker  = defendTask(6),
    Fronter  = defendTask(7),
    Center   = defendTask(8),
    Receiver = defendTask(9),
	Goalie   = task.zgoalie(),
	match    = defendMatch
},

name = "Ref_FreeKickDef_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}