--zak temp write for tech challenge
local DSS_FLAG = flag.allow_dss + flag.avoid_stop_ball_circle + flag.avoid_their_ballplacement_area
local attackerAmount = 0

--zak mark: fit 12*9 court. Better use field param
local COR_DEF_POS1 = {
	CGeoPoint:new_local(-5400,-1700),
	CGeoPoint:new_local(-4200,-500),
	CGeoPoint:new_local(-4200,500),
	CGeoPoint:new_local(-4400,-1600),
	CGeoPoint:new_local(-4400,1600),
}
local COR_DEF_POS2 = {
	CGeoPoint:new_local(-5400,1700),
	CGeoPoint:new_local(-4200,500),
	CGeoPoint:new_local(-4200,-500),
	CGeoPoint:new_local(-4400,1600),
	CGeoPoint:new_local(-4400,-1600),
}

local Pri = {
	"Zero",
	"First",
	"Second",
	"Third",
	"Fourth",
	"Fifth",
	"Sixth"
}

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

local DEFEND_POS = function(n)
	return function ()
		if ball.posY() >= 0 then
			return COR_DEF_POS1[n]
		else
			return COR_DEF_POS2[n]
		end
	end
end

local BP_FINISH = false
local KICKER_TASK = function()
	return function()
		if cond.ballPlaceFinish() then
			BP_FINISH = true
		end
		if cond.ballPlaceUnfinish() then
			BP_FINISH = false
		end
		if cond.ourBallPlace() and not (BP_FINISH) then
			return task.fetchBall(ball.placementPos,_,true)
		end
		return task.defendKick(_,_,_,_,DSS_FLAG)
	end
end

local DEFEND_TASK = function(num)
	return function()
		if num <= attackerAmount then
			return task.zmarking(Pri[num], DSS_FLAG, getAttackerNum(num - 1))
		else
			return task.goSpeciPos(DEFEND_POS(num - attackerAmount), player.toBallDir, DSS_FLAG)
		end
	end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()
	if cond.ballMoved() and not cond.ourBallPlace() then
		return "exit"
	end

	attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 7 then
		attackerAmount = 7
	end
	if gCurrentState == "DefendShoot" or messi:theyCanDirectKick() then
		return "DefendShoot"
	end
	return "attacker"..attackerAmount
end,

["beginning"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Tier     = task.goSpeciPos(DEFEND_POS(4), player.toBallDir, DSS_FLAG),
	Receiver = task.goSpeciPos(DEFEND_POS(5), player.toBallDir, DSS_FLAG),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][SMDTR][AFCB]"
},

["DefendShoot"] = {
	Leader   = KICKER_TASK(),
	Special  = DEFEND_TASK(1),
	Middle   = DEFEND_TASK(2),
	Defender = DEFEND_TASK(3),
	Tier     = DEFEND_TASK(4),
	Receiver = DEFEND_TASK(5),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][AFCB][S][M][D][T][R]"
},

["attacker0"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Tier     = task.goSpeciPos(DEFEND_POS(4), player.toBallDir, DSS_FLAG),
	Receiver = task.goSpeciPos(DEFEND_POS(5), player.toBallDir, DSS_FLAG),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][SMDTR][AFCB]"
},

["attacker1"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Tier     = task.goSpeciPos(DEFEND_POS(4), player.toBallDir, DSS_FLAG),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][R][SMDT][AFCB]"
},

["attacker2"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.goSpeciPos(DEFEND_POS(3), player.toBallDir, DSS_FLAG),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][RT][SMD][AFCB]"
},

["attacker3"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.goSpeciPos(DEFEND_POS(2), player.toBallDir, DSS_FLAG),
	Defender = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][RTD][SM][AFCB]"
},

["attacker4"] = {
	Leader   = KICKER_TASK(),
	Special  = task.goSpeciPos(DEFEND_POS(1), player.toBallDir, DSS_FLAG),
	Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Defender = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][RTDM][S][AFCB]"
},

["attacker5"] = {
	Leader   = KICKER_TASK(),
	Special  = task.zmarking("Fourth", DSS_FLAG, getAttackerNum(4)),
	Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Defender = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zback(4,1),
	Fronter  = task.zback(4,2),
	Center   = task.zback(4,3),
	Breaker  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][RTDMS][AFCB]"
},

["attacker6"] = {
	Leader   = KICKER_TASK(),
	Special  = task.zmarking("Fourth", DSS_FLAG, getAttackerNum(4)),
	Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Defender = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zmarking("Fifth", DSS_FLAG, getAttackerNum(5)),
	Fronter  = task.zback(3,1),
	Center   = task.zback(3,2),
	Breaker  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][RTDMSA][FCB]"
},

["attacker7"] = {
	Leader   = KICKER_TASK(),
	Special  = task.zmarking("Fourth", DSS_FLAG, getAttackerNum(4)),
	Middle   = task.zmarking("Third", DSS_FLAG, getAttackerNum(3)),
	Defender = task.zmarking("Second", DSS_FLAG, getAttackerNum(2)),
	Tier     = task.zmarking("First", DSS_FLAG, getAttackerNum(1)),
	Receiver = task.zmarking("Zero", DSS_FLAG, getAttackerNum(0)),
	Assister = task.zmarking("Fifth", DSS_FLAG, getAttackerNum(5)),
	Fronter  = task.zmarking("Sixth", DSS_FLAG, getAttackerNum(6)),
	Center   = task.zback(2,1),
	Breaker  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][RTDMSAF][CB]"
},

name = "Ref_FreeKickDef_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}