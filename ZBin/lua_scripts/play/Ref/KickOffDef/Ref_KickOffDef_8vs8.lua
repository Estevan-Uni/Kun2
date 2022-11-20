local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_half_field + flag.avoid_stop_ball_circle
local function KICKOFF_DEF_POS(str)
	return function()
		local x, y
		x, y = CKickOffDefPos(str)
		return CGeoPoint:new_local(x,y)
	end
end

local MiddlePos = CGeoPoint:new_local(-2500,0)
local DefenderPos = CGeoPoint:new_local(-3300,0)

local DefendPos = {
	CGeoPoint:new_local(-200,1800),
	CGeoPoint:new_local(-200,-1800),
}

gPlayTable.CreatePlay{

firstState = "attacker1",

switch = function()
	if cond.ballMoved() then
		return "exit"
	else
		-- if defenceSquence:attackerAmount() < 2 then
		-- 	return "attacker1"
		-- elseif defenceSquence:attackerAmount() >= 5 then
		-- 	return "attacker5"
		-- else
		-- 	return "attacker"..defenceSquence:attackerAmount()
		-- end
		return "attacker1"
	end
end,

["attacker1"] = {
	Leader   = task.goSpeciPos(DefendPos[1], 0, DSS_FLAG),
	Special  = task.goSpeciPos(DefendPos[2], 0, DSS_FLAG),
	Assister = task.goSpeciPos(KICKOFF_DEF_POS("middle"), 0, DSS_FLAG),
	Middle   = task.zback(4,1),
	Defender = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[LS][MDCF][A]"
},

["attacker2"] = {
	Leader   = task.zmarking("First", DSS_FLAG),
	Special  = task.zmarking("Second", DSS_FLAG),
	Assister = task.goSpeciPos(KICKOFF_DEF_POS("middle"), 0, DSS_FLAG),
	Middle   = task.zback(4,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(4,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(4,3,_,flag.avoid_stop_ball_circle),
	Fronter  = task.zback(4,4,_,flag.avoid_stop_ball_circle),
	Goalie   = task.zgoalie(),
	match    = "[MDCF][ALS]"
},

["attacker3"] = {
	Leader   = task.zmarking("First", DSS_FLAG),
	Special  = task.zmarking("Second", DSS_FLAG),
	Assister = task.goSpeciPos(KICKOFF_DEF_POS("middle"), 0, DSS_FLAG),
	Middle   = task.zback(4,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(4,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(4,3,_,flag.avoid_stop_ball_circle),
	Fronter  = task.zback(4,4,_,flag.avoid_stop_ball_circle),
	Goalie   = task.zgoalie(),
	match    = "[MDCF][ALS]"
},

["attacker4"] = {
    Leader   = task.zmarking("First", DSS_FLAG),
    Special  = task.zmarking("Second", DSS_FLAG),
    Assister = task.zmarking("Third", DSS_FLAG),
	Middle   = task.zback(4,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(4,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(4,3,_,flag.avoid_stop_ball_circle),
	Fronter  = task.zback(4,4,_,flag.avoid_stop_ball_circle),
    Goalie   = task.zgoalie(),
    match    = "[DMCF][ALS]"
},

["attacker5"] = {
    Leader   = task.zmarking("First", DSS_FLAG),
    Special  = task.zmarking("Second", DSS_FLAG),
    Assister = task.zmarking("Third", DSS_FLAG),
    Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Middle   = task.zback(3,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(3,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(3,3,_,flag.avoid_stop_ball_circle),
    Goalie   = task.zgoalie(),
    match    = "[DMC][ALSF]"
},

["attacker6"] = {
    Leader   = task.zmarking("First", DSS_FLAG),
    Special  = task.zmarking("Second", DSS_FLAG),
    Assister = task.zmarking("Third", DSS_FLAG),
    Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Middle   = task.zback(3,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(3,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(3,3,_,flag.avoid_stop_ball_circle),
    Goalie   = task.zgoalie(),
    match    = "[DMC][ALSF]"
},

["attacker7"] = {
    Leader   = task.zmarking("First", DSS_FLAG),
    Special  = task.zmarking("Second", DSS_FLAG),
    Assister = task.zmarking("Third", DSS_FLAG),
    Fronter  = task.zmarking("Fourth", DSS_FLAG),
	Middle   = task.zback(3,1,_,flag.avoid_stop_ball_circle),
	Defender = task.zback(3,2,_,flag.avoid_stop_ball_circle),
	Center   = task.zback(3,3,_,flag.avoid_stop_ball_circle),
    Goalie   = task.zgoalie(),
    match    = "[DMC][ALSF]"
},

name = "Ref_KickOffDef_8vs8",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
