local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local BP_FINISH = false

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

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()	
	local attackerAmount = enemy.attackNum()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 4 then
		attackerAmount = 4
	end

	if gCurrentState == "beginning" then
		return "attacker"..attackerAmount
	else
		if cond.isGameOn() then
			return "finish"
		elseif enemy.situChanged() then
			return "attacker"..attackerAmount
		end
	end
end,

-- headback sideback defend middle
["beginning"] = {
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(SIDE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Center   = task.goCmuRush(INTER_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "(L)[AFMDCS]"
},

["attacker0"] = {
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(SIDE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Center   = task.goCmuRush(INTER_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}(AF)[MDCS]"
},

["attacker1"] = {
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(SIDE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Center   = task.zmarking("First"),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[C](AF)[MDS]"
},

["attacker2"] = {
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(SIDE_POS, player.toBallDir,_, flag.dodge_ball+flag.allow_dss),
	Defender = task.zmarking("Second"),
	Center   = task.zmarking("First"),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[CD](AF)[MS]"
},

["attacker3"] = {
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.zmarking("Third"),
	Defender = task.zmarking("Second"),
	Center   = task.zmarking("First"),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[CDM](AF)[S]"
},

["attacker4"] = {
	Leader   = LEADER_TASK,
	Special  = task.zmarking("Fourth"),
	Middle   = task.zmarking("Third"),
	Defender = task.zmarking("Second"),
	Center   = task.zmarking("First"),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[CDMS](AF)"
},

name = "Ref_BallPlace2Stop_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}