local STOP_POS1 = pos.LEADER_STOP_POS
local WAIT_POS = CGeoPoint:new_local(0, 0)
local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local LEADER_TASK = function ()
	if ball.posX() < 0 then
		return task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick)
	else
		return task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick)
	end
end
gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()	
	if gCurrentState == "beginning" and 
		enemy.attackNum() <= 6 and enemy.attackNum() > 0 then
		return "attacker"..enemy.attackNum()
	else
		if cond.isGameOn() then
			return "finish"
		elseif enemy.situChanged() and
			enemy.attackNum() <= 6 and enemy.attackNum() > 0 then
			return "attacker"..enemy.attackNum()
		end
	end
end,
-- headback sideback defend middle
["beginning"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.goPassPos("Leader", flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Middle   = task.goCmuRush(WAIT_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[SM]"
},

["attacker1"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.goPassPos("Leader", flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L](DACF)[SM]"
},

["attacker2"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.goPassPos("Leader", flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Middle   = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L](ACF)[DSM]"
},

["attacker3"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("First", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(L)(ACF)[SMD]"
},

["attacker4"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zmarking("Fourth",flag.avoid_stop_ball_circle+flag.free_kick),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[SMDA]"
},

["attacker5"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zmarking("Fourth",flag.avoid_stop_ball_circle+flag.free_kick),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[SMDA]"
},

["attacker6"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zmarking("Fourth",flag.avoid_stop_ball_circle+flag.free_kick),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[SMDA]"
},

["attacker7"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zmarking("Fourth",flag.avoid_stop_ball_circle+flag.free_kick),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L](CF)[SMDA]"
},

["attacker8"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss+flag.free_kick),
	Special  = task.zmarking("Second", flag.avoid_stop_ball_circle+flag.free_kick),
	Middle   = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Defender = task.zmarking("Third", flag.avoid_stop_ball_circle+flag.free_kick),
	Assister = task.zmarking("Fourth",flag.avoid_stop_ball_circle+flag.free_kick),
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