--zak temp write for tech challenge
local DSS_FLAG = flag.min_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0
local USE_SIUUU_BACK = true

local dangerDist = param.penaltyDepth * 1.414 + param.freeKickAvoidBallDist + param.playerRadius * 2
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local blockPoint = {
	INTER_POS, SIDE_POS, MIDDLE_POS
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
local defendTaskTable = {}

local generateDefendTask = function()
    defendTaskTable = {}
    matchStr = "(L)"
    subStr = {"T","M","D","A","S","B","F","C","R"}
    -- validNum - goalie - leader
    local curindex = 1
    local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-2)
    local attackerAmount = math.min(2+defenceSquence:attackerAmount(), 8)
    local blockAmount = 0
    local ball2goal = ball.toOurGoalDist()
	if ball2goal > dangerDist then
		blockAmount = 3
	else
		blockAmount = 0
	end
    -- Leader
    if cond.ballPlaceFinish() then
		BP_FINISH = true
    else
        BP_FINISH = false
	end
	if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
		table.insert(defendTaskTable, task.fetchBall(ball.placementPos,_,true))
	end
    -- back
    matchStr = matchStr.."("
    for i=1, dangerAmount do
        table.insert(defendTaskTable, backTask(dangerAmount, i))
        if curindex > 9 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Blocker
    for i=1, blockAmount do
    	table.insert(defendTaskTable, task.goCmuRush(blockPoint[4-i], player.toBallDir, _, DSS_FLAG))
    	if curindex > 9 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    -- Marking
    for i=dangerAmount+1, attackerAmount do
        table.insert(defendTaskTable, task.zmarking(i-dangerAmount))
        if curindex > 9 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")("
    -- Area
    local supportNum = math.min(defenceSquence:supportAmount()+attackerAmount, 8)
    for i=attackerAmount+1, supportNum do
        table.insert(defendTaskTable, task.goCmuRush(defenceSquence:getSupportPos(i-attackerAmount-1),player.toBallDir,_,DSS))
        if curindex > 9 then
        	break
        end
        matchStr = matchStr..subStr[curindex]
        curindex = curindex +1
    end
    matchStr = matchStr..")"
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
end 

local defendMatch = function()
    return matchStr
end

local defendTask = function(index)
    return function()
        return defendTaskTable[index]
    end
end

-- local defendTask = function(index)
--     return function()
--         local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1)
--         local attackerAmount = defenceSquence:attackerAmount() + dangerAmount
--         local supportNum = defenceSquence:supportAmount()
--         if index <= dangerAmount then
--             return backTask(dangerAmount, index)
--         elseif index <= attackerAmount then
-- 			local enemyNum = getAttackerNum(index-dangerAmount-1)()
-- 			if ball.toEnemyDist(enemyNum)<param.freeKickAvoidBallDist + param.playerRadius*4 and blockAmount>0 then
-- 				blockAmount = blockAmount - 1
-- 				return task.goCmuRush(blockPoint[blockAmount+1], player.toBallDir, _, DSS_FLAG)
-- 			end
--             return task.zmarking(number2str[index-dangerAmount], _,  getAttackerNum(index-dangerAmount-1))
--         elseif index <= attackerAmount + blockAmount then
--             return task.goCmuRush(blockPoint[4-(index-attackerAmount)], player.toBallDir, _, DSS_FLAG)
--         else 
--            return task.goCmuRush(defenceSquence:getSupportPos(index-attackerAmount-blockAmount-1),player.toBallDir,_,DSS)
--         end
--     end
-- end

-- local defendMatch = function()
-- 	matchStr = ""
--     subStr = {"T","M","D","A","S","B","F","C","R"}
--     local dangerAmount = math.min(2+defenceSquence:dangerAmount(), vision:getValidNum()-1)
--     local attackerAmount = defenceSquence:attackerAmount() + dangerAmount
--     local supportNum = defenceSquence:supportAmount()
--     matchStr = matchStr.."("
--     for i=1, math.min(dangerAmount,9) do
--         matchStr = matchStr..subStr[i]
--     end
--     matchStr = matchStr..')('
--     for i= dangerAmount+1, 9 do
--         matchStr = matchStr..subStr[i]
--     end    
-- 	matchStr = matchStr.."L)"
--     debugEngine:gui_debug_msg(CGeoPoint:new_local(0, -4000), matchStr)
--     return matchStr
-- end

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
	generateDefendTask()
end,

["beginning"] = {
	Leader   = defendTask(1),
	Tier     = defendTask(2),
    Middle   = defendTask(3),
    Defender = defendTask(4),
	Assister = defendTask(5),
    Special  = defendTask(6),
    Breaker  = defendTask(7),
    Fronter  = defendTask(8),
    Center   = defendTask(9),
    Receiver = defendTask(10),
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