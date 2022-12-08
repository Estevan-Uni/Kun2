local STOP_POS = pos.LEADER_STOP_POS
local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.allow_dss+flag.free_kick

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
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir,_, DSS_FLAG),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, DSS_FLAG),
	Assister = task.goCmuRush(SIDE_POS, player.toBallDir,_, DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[AMSD]"
},

["attacker0"] = {
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir,_, DSS_FLAG),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, DSS_FLAG),
	Assister = task.goCmuRush(SIDE_POS, player.toBallDir,_, DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[AMSD]"
},

["attacker1"] = {
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir,_, DSS_FLAG),
	Defender = task.goCmuRush(MIDDLE_POS, player.toBallDir,_, DSS_FLAG),
	Assister = task.zmarking("First", DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[A][MSD]"
},

["attacker2"] = {
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir,_, DSS_FLAG),
	Defender = task.zmarking("Second", DSS_FLAG),
	Assister = task.zmarking("First", DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[DA][MS]"
},

["attacker3"] = {
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.goPassPos("Leader", DSS_FLAG),
	Middle   = task.zmarking("Third", DSS_FLAG),
	Defender = task.zmarking("Second", DSS_FLAG),
	Assister = task.zmarking("First", DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[MDA][S]"
},

["attacker4"] = {
	Leader   = task.goCmuRush(STOP_POS, player.toBallDir,_, DSS_FLAG),
	Special  = task.zmarking("Fourth", DSS_FLAG),
	Middle   = task.zmarking("Third", DSS_FLAG),
	Defender = task.zmarking("Second", DSS_FLAG),
	Assister = task.zmarking("First", DSS_FLAG),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[SMDA]"
},

name = "Ref_StopZMarking_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}