local STOP_POS = pos.LEADER_STOP_POS
local WAIT_POS1 = CGeoPoint:new_local(0, 500)
local WAIT_POS2 = CGeoPoint:new_local(0, -500)
local SIDE_POS, MIDDLE_POS, INTER_POS , SIDE2_POS, INTER2_POS = pos.refStopAroundBall()
local DSS_FLAG = flag.dodge_ball+flag.allow_dss+flag.free_kick
local DSS_FLAG2 = flag.avoid_stop_ball_circle+flag.free_kick
local substitution_pos = CGeoPoint:new_local(0, -param.pitchWidth / 2 + 100)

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
	if cond.isGameOn() then
		return "finish"
	end
	local attackerAmount = defenceSquence:attackerAmount()
	if attackerAmount < 0 then
		attackerAmount = 0
	elseif attackerAmount > 7 then
		attackerAmount = 7
	end
	return "attacker"..attackerAmount
end

gPlayTable.CreatePlay{

firstState = "beginning",

["beginning"] = {
	switch = function()
		gOurIndirectTable.rotationNum = player.getNextOnCourt()
		if vision:getValidNum() < 6 then
			return "attacker0"
		end
		return "Substitution"
	end,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(SIDE2_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER2_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][DACF][SMBRT]"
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
    [availablePlayer(1,9)] = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(2,9)] = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(3,9)] = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(4,9)] = task.goCmuRush(SIDE2_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(5,9)] = task.goCmuRush(INTER2_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(6,9)] = task.goCmuRush(STOP_POS, player.toBallDir, _, DSS_FLAG),
    [availablePlayer(7,9)] = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
    [availablePlayer(8,9)] = task.zback(2,1),
    [availablePlayer(9,9)] = task.zback(2,2),
    Goalie   = task.zgoalie(),
    match    = ""
},

["attacker0"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(SIDE2_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER2_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.goCmuRush(STOP_POS, player.toBallDir, _, DSS_FLAG),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][DACF][SMBRT]"
},

["attacker1"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(SIDE2_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.goCmuRush(INTER2_POS, player.toBallDir, _, DSS_FLAG),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][T][DACF][SMBR]"
},

["attacker2"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.goCmuRush(SIDE2_POS, player.toBallDir, _, DSS_FLAG),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][TR][DACF][SMB]"
},

["attacker3"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.goCmuRush(SIDE_POS, player.toBallDir, _, DSS_FLAG),
	Middle   = task.goCmuRush(INTER_POS, player.toBallDir, _, DSS_FLAG),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zback(4,1),
	Assister = task.zback(4,2),
	Center   = task.zback(4,3),
	Fronter  = task.zback(4,4),
	Goalie   = task.zgoalie(),
	match    = "[L][TRB][DACF][SM]"
},

["attacker4"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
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
	match    = "[L][TRBM][DACF][S]"
},

["attacker5"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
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
	match    = "[L][TRBMS][DACF]"
},

["attacker6"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.zmarking("Fourth",DSS_FLAG2,getAttackerNum(4)),
	Middle   = task.zmarking("Third",DSS_FLAG2,getAttackerNum(3)),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zmarking("Fifth",DSS_FLAG2,getAttackerNum(5)),
	Assister = task.zback(3,1),
	Center   = task.zback(3,2),
	Fronter  = task.zback(3,3),
	Goalie   = task.zgoalie(),
	match    = "[L][TRBMSD][ACF]"
},

["attacker7"] = {
	switch   = normalSwitch,
	Leader   = task.goCmuRush(MIDDLE_POS, player.toBallDir, _, DSS_FLAG),
	Special  = task.zmarking("Fourth",DSS_FLAG2,getAttackerNum(4)),
	Middle   = task.zmarking("Third",DSS_FLAG2,getAttackerNum(3)),
	Breaker  = task.zmarking("Second",DSS_FLAG2,getAttackerNum(2)),
	Receiver = task.zmarking("First",DSS_FLAG2,getAttackerNum(1)),
	Tier     = task.zmarking("Zero",DSS_FLAG2,getAttackerNum(0)),
	Defender = task.zmarking("Fifth",DSS_FLAG2,getAttackerNum(5)),
	Assister = task.zmarking("Sixth",DSS_FLAG2,getAttackerNum(6)),
	Center   = task.zback(2,1),
	Fronter  = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "[L][TRBMSDA][CF]"
},

name = "Ref_StopZMarking_11vs11",
applicable ={
	exp = "a",
	a   = true
},
attribute = "defense",
timeout   = 99999
}