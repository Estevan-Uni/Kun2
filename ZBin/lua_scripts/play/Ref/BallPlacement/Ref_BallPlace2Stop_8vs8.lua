local COR_DEF_POS1 = CGeoPoint:new_local(-50*param.lengthRatio,-50*param.widthRatio)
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

-- switch = function()	
-- 	enemyAttack = enemy.attackNum()
-- 	debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),"Hello World!")
-- 	if gCurrentState == "beginning" and 
-- 		enemy.attackNum() <= 8 and enemy.attackNum() > 0 then
-- 		return "attacker"..enemy.attackNum()
-- 	else
-- 		if cond.isGameOn() then
-- 			return "finish"
-- 		elseif enemy.situChanged() and
-- 			enemy.attackNum() <= 8 and enemy.attackNum() > 0 then
-- 			return "attacker"..enemy.attackNum()
-- 		end
-- 	end
-- end,

-- headback sideback defend middle
["beginning"] = {
	switch = function()
		if enemy.attackNum() > 0 and enemy.attackNum() <= 8 then
			return "attacker"..enemy.attackNum()
		else 
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(COR_DEF_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss),
	Defender = task.zback(4,1),
	Center   = task.zback(4,2),
	Assister = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "(L)(SMDCAF)"
},

["attacker1"] = {
	switch = function ()
		if enemy.attackNum() ~= 1 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.goCmuRush(COR_DEF_POS1, player.toBallDir, _, flag.dodge_ball+flag.allow_dss),
	Defender = task.zback(4,1),
	Center   = task.zback(4,2),
	Assister = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker2"] = {
	switch = function ()
		if enemy.attackNum() ~= 2 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.goPassPos("Leader"),
	Middle   = task.zmarking("First"), 
	Defender = task.zback(4,1),
	Center   = task.zback(4,2),
	Assister = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker3"] = {
	switch = function ()
		if enemy.attackNum() ~= 3 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zback(4,1),
	Center   = task.zback(4,2),
	Assister = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker4"] = {
	switch = function ()
		if enemy.attackNum() ~= 4 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zmarking("Third"),
	Center   = task.zback(3,1),
	Assister = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker5"] = {
	switch = function ()
		if enemy.attackNum() ~= 5 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zmarking("Third"),
	Center   = task.zmarking("Fourth"),
	Assister = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker6"] = {
	switch = function ()
		if enemy.attackNum() ~= 6 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zmarking("Third"),
	Center   = task.zmarking("Fourth"),
	Assister = task.zmarking("Fifth"),
	Fronter  = task.zback(1,1),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker7"] = {
	switch = function ()
		if enemy.attackNum() ~= 7 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zmarking("Third"),
	Center   = task.zmarking("Fourth"),
	Assister = task.zmarking("Fifth"),
	Fronter  = task.zmarking("Sixth"),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

["attacker8"] = {
	switch = function ()
		if enemy.attackNum() ~= 8 then
			return "attacker"..enemy.attackNum()
		else
			if cond.isGameOn() then
				return "finish"
			end
		end
	end,
	Leader   = LEADER_TASK,
	Special  = task.zmarking("First"),
	Middle   = task.zmarking("Second"),
	Defender = task.zmarking("Third"),
	Center   = task.zmarking("Fourth"),
	Assister = task.zmarking("Fifth"),
	Fronter  = task.zmarking("Sixth"),
	Goalie   = task.zgoalie(),
	match    = "{L}(SMDCAF)"
},

name = "Ref_BallPlace2Stop_8vs8",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}