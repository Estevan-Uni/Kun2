--zak temp write for tech challenge, NEED IMPROVE!!!
local STOP_POS1 = pos.LEADER_STOP_POS
local WAIT_POS1 = CGeoPoint:new_local(0, 500)
local WAIT_POS2 = CGeoPoint:new_local(0, -500)
local SIDE_POS, MIDDLE_POS, INTER_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.allow_dss+flag.free_kick
local DSS_FLAG2 = flag.avoid_stop_ball_circle+flag.free_kick

function getAttackerNum(i)
    return function ()
        return defenceSquence:getAttackNum(i)
    end
end

gPlayTable.CreatePlay{

firstState = "beginning",

switch = function()	
	local attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 7 then
		attackerAmount = 7
	end
	return "attacker"..attackerAmount
end,

["beginning"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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

["attacker0"] = {
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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
	Leader   = task.goCmuRush(STOP_POS1, player.toBallDir, _, DSS_FLAG),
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

["attacker6"] = {
	Leader   = task.zmarking("Fifth",DSS_FLAG2,getAttackerNum(5)),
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
	match    = "(DACF)[TRBMSL]"
},

["attacker7"] = {
	Leader   = task.zmarking("Fifth",DSS_FLAG2,getAttackerNum(5)),
	Special  = task.zmarking("Fourth",DSS_FLAG2,getAttackerNum(4)),
	Middle   = task.zmarking("Third",DSS_FLAG2,getAttackerNum(3)),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zmarking("Sixth",DSS_FLAG2,getAttackerNum(6)),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "(ACF)[TRBMSLD]"
},

name = "Ref_StopZMarking_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}