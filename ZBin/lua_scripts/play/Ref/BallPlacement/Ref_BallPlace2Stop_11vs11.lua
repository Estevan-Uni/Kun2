local COR_DEF_POS1 = CGeoPoint:new_local(-50*param.lengthRatio,-50*param.widthRatio)
local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local BP_FINISH = false
local DSS_FLAG = flag.dodge_ball+flag.allow_dss+flag.free_kick
local DSS_FLAG2 = flag.avoid_stop_ball_circle+flag.free_kick
local WAIT_POS1 = CGeoPoint:new_local(0, 500)
local WAIT_POS2 = CGeoPoint:new_local(0, -500)

local LEADER_TASK = function()
	if cond.ballPlaceFinish() then
		BP_FINISH = true
	end
	if cond.ballPlaceUnfinish() then
		BP_FINISH = false
	end
	if cond.ourBallPlace() and not (BP_FINISH) then
		return task.fetchBall(ball.placementPos,_,true)
	end
	return task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
end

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
	local attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 5 then
		attackerAmount = 5
	end
	return "attacker"..attackerAmount
end

gPlayTable.CreatePlay{

firstState = "beginning",

["beginning"] = {
	switch = function()
		if vision:getValidNum() < 6 then
			return "attacker0"
		end
		gOurIndirectTable.rotationNum = player.getNextOnCourt()
		return "Substitution"
	end,
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(WAIT_POS1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(WAIT_POS2, player.toBallDir, _, DSS_FLAG),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[SMBRT]"
},

["Substitution"] = {
	switch = function()
		if cond.isGameOn() then
			return "finish"
		end
        if bufcnt(player.pos(gOurIndirectTable.rotationNum):dist(substitution_pos) < 200, 1 * param.frameRate) or gOurIndirectTable.rotationNum == -1 then
            return "attacker0"
        end
    end,
    [substitutionPlayer] = task.substitution(),
    [availablePlayer(1,9)] = LEADER_TASK,
    [availablePlayer(2,9)] = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(3,9)] = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(4,9)] = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(5,9)] = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
    [availablePlayer(6,9)] = task.zback(4,1),
    [availablePlayer(7,9)] = task.zback(4,2),
    [availablePlayer(8,9)] = task.zback(4,3),
    [availablePlayer(9,9)] = task.zback(4,4),
    Goalie   = task.zgoalie(),
    match    = ""
},

["attacker0"] = {
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(WAIT_POS1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(WAIT_POS2, player.toBallDir, _, DSS_FLAG),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[SMBRT]"
},

["attacker1"] = {
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(WAIT_POS1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[T][SMBR]"
},

["attacker2"] = {
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(WAIT_POS1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[TR][SMB]"
},

["attacker3"] = {
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(WAIT_POS1, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[TRB][SM]"
},

["attacker4"] = {
	Leader   = LEADER_TASK,
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.zmarking("Third",DSS_FLAG2,getAttackerNum(3)),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[TRBM][S]"
},

["attacker5"] = {
	Leader   = LEADER_TASK,
	Special  = task.zmarking("Fourth",DSS_FLAG2,getAttackerNum(4)),
	Middle   = task.zmarking("Third",DSS_FLAG2,getAttackerNum(3)),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[TRBMS]"
},

name = "Ref_BallPlace2Stop_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}