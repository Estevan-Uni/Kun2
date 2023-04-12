local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local AFTER_KICK_FLAG = flag.allow_dss + flag.dodge_ball
local pass_pos = messi:freeKickPos();
local wait_pos = messi:freeKickWaitPos()
local fake_pos = CGeoPoint:new_local(0,0)
local pick_pos = CGeoPoint:new_local(0,0)
local roll_pos = CGeoPoint:new_local(0,0)
local support_pos = CGeoPoint:new_local(-param.pitchLength / 3, 0)
local target_pos = CGeoPoint:new_local(0,0)
local strategy = 0
local leftFlag  = 1
local TO_TARGET_CNT = 0
local CHIP_CNT      = 0
local HOLDING_CNT   = 0
local FIX_CNT       = 0
local BUFFER_TIME   = 20
local BACK_KICK   = false
local MIDDLE_KICK = false
local CAN_DIRECT_SHOOT = false
local RUN_FLAG = false
local STOP_BALL_PLACE = true
local BP_FINISH = false

local PASS_POS = function ()
	return pass_pos
end
local WAIT_POS = function ()
	return wait_pos
end
local FAKE_POS = function ()
	return fake_pos
end
local PICK_POS = function (num)
    return function()
        if pick_pos:y() > 0 then
            return pick_pos + CVector:new_local(- 100 * num, 100 * num)
        else
            return pick_pos + CVector:new_local(- 100 * num, - 100 * num)
        end
    end
end
local ROLL_POS = function ()
    return roll_pos
end
local TARGET_POS = function ()
    return target_pos
end
local lineUpPos = function (num)
    return CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 400 * num, 0)
end
local BACK_ATTACK_POS = function ()
    return MIDDLE_KICK and support_pos or RUN_FLAG and PICK_POS(2) or lineUpPos(3)
end

local initVariable = function()
	pass_pos = messi:freeKickPos()
	wait_pos = messi:freeKickWaitPos()
	if wait_pos:y() > 0 then
		leftFlag = -1
	else
		leftFlag = 1
	end
    pick_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth, leftFlag * param.penaltyWidth / 2)
    roll_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 100, leftFlag * (param.penaltyWidth / 2 + 200))
    fake_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 300, -leftFlag * (param.penaltyWidth / 2 + 200))
	BACK_KICK     = false
	MIDDLE_KICK   = false
	CAN_DIRECT_SHOOT = false
    RUN_FLAG = false
    TO_TARGET_CNT = 0
	CHIP_CNT      = 0
	FIX_CNT       = 0
	HOLDING_CNT   = 0
	if wait_pos:x() < -param.pitchLength / 6 then
		BACK_KICK = true
	elseif wait_pos:x() < param.pitchLength / 3 then
		MIDDLE_KICK = true
	end
end

local checkTarget = function()
    
end

local KICKER_TASK = function(pos)
	return function()
		if cond.ballPlaceFinish() then
			BP_FINISH = true
		end
		if cond.ballPlaceUnfinish() then
			BP_FINISH = false
		end
		if cond.ourBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then
			debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BP_FINISH and "T" or "F"),3)
			return task.fetchBall(ball.placementPos,_,true)
		end

		if cond.theirBallPlace() and not (STOP_BALL_PLACE and BP_FINISH) then 
			return task.staticGetBall(pos, _, flag.free_kick + flag.allow_dss)
			-- return task.goCmuRush(CGeoPoint:new_local(-400, -400), player.toBallDir, _, DSS_FLAG)
		end

		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Static " .. (BP_FINISH and "T" or "F"),4)
		return task.staticGetBall(pos, _, flag.free_kick + flag.allow_dss + flag.our_ball_placement)
	end
end

local LEFTBACK_TASK = function ()
	return BACK_KICK and task.zback(2,1) or task.goCmuRush(BACK_ATTACK_POS(), player.toBallDir, _, DSS_FLAG)
end

local RIGHTBACK_TASK = function ()
	return BACK_KICK and task.zback(2,2) or MIDDLE_KICK and task.zback(1,1) or task.goCmuRush(support_pos, player.toBallDir, _, DSS_FLAG)
end

gPlayTable.CreatePlay{

firstState = "initState",

["initState"] = {
	switch = function()
        STOP_BALL_PLACE = false
		BP_FINISH = false
        initVariable()
		return "Prepare"
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Defender = task.stop(),
    Goalie   = task.zgoalie(),
	match    = "[LRASD]"
},

["Prepare"] = {
    switch = function()
        if bufcnt(
            player.toTargetDist("Assister") < 200 and 
            player.toTargetDist("Special")  < 200 and 
            player.toTargetDist("Defender") < 200 and 
            player.toTargetDist("Receiver") < 200
            ,20 ,100) then
			STOP_BALL_PLACE = true
		end
		if STOP_BALL_PLACE and not cond.ourBallPlace() and not cond.theirBallPlace() then
            strategy = math.random(1, 3)
            if strategy == 1 then
                target_pos = roll_pos
            elseif strategy == 2 then
                target_pos = fake_pos
            else
                target_pos = pass_pos
            end
            return "comfirmReceiver"
        end
    end,
    Leader   = KICKER_TASK(TARGET_POS),
    Receiver = task.goCmuRush(lineUpPos(2), player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(lineUpPos(1), player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{L}[SD][RA]"
},

["comfirmReceiver"] = {
	switch = function()
		if bufcnt(true, 1) then
			return "Judge"
		end
	end,
	Leader   = task.staticGetBall(TARGET_POS),
	Receiver = task.goCmuRush(TARGET_POS, player.toTheirGoalDir, _, DSS_FLAG),
	Assister = task.continue(),
	Special  = LEFTBACK_TASK,
	Defender = RIGHTBACK_TASK,
	Goalie   = task.zgoalie(),
	match = "{L}[R][SD][A]"
},

["Judge"] = {
	switch = function()
		CAN_DIRECT_SHOOT = messi:canDirectKick()
		if bufcnt(player.infraredCount("Leader") > 20, 1, 100) then
			BUFFER_TIME = BACK_KICK and 10 or MIDDLE_KICK and 20 or 30
			TO_TARGET_CNT = player.toTargetTime(TARGET_POS, "Receiver") + BUFFER_TIME
			CHIP_CNT = cp.toTargetTime(TARGET_POS)
			if CAN_DIRECT_SHOOT then
				return "DirectKick"
			elseif TO_TARGET_CNT > CHIP_CNT then
				HOLDING_CNT = TO_TARGET_CNT - CHIP_CNT
			end
            return "Strategy"..strategy
		end
	end,
	Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(lineUpPos(2), player.toBallDir, _, DSS_FLAG),
	Assister = task.continue(),
	Special  = LEFTBACK_TASK,
	Defender = RIGHTBACK_TASK,
	Goalie   = task.zgoalie(),
	match = "{LR}[SD][A]"
},

["DirectKick"] = {
	switch = function()
		if bufcnt(player.kickBall("Leader"), 1,150) then
		    return "finish" 
		end
	end,
	Leader   = task.zget(_, _, _, flag.kick + flag.safe + flag.norush),
	Receiver = task.zsupport(),
	Assister = task.zmarking("First"),
	Special  = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match = "[L][SD][RA]"
},

["Strategy1"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) then
            return "Kick"
        end
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(ROLL_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(PICK_POS(1), player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LR}[SD][A]"
},

["Strategy2"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) then
            return "Kick"
        end
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(ROLL_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LR}[SD][A]"
},

["Strategy3"] = {
    switch = function()
        if bufcnt(true, HOLDING_CNT) then
            return "Kick"
        end
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = task.goCmuRush(PASS_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.goCmuRush(FAKE_POS, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LR}[SD][A]"
},

["Kick"] = {
    switch = function()
        if player.kickBall("Leader") then
            return "Fix"
        end
    end,
    Leader   = task.zfreekick(TARGET_POS,_,_,flag.kick + flag.chip),
    Receiver = task.goCmuRush(TARGET_POS, player.toBallDir, _, DSS_FLAG),
    Assister = task.continue(),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LR}[SD][A]"
},

["Fix"] = {
    switch = function()
        if bufcnt(true, CHIP_CNT) then
            return "Attack"
        end
    end,
    Leader   = task.goCmuRush(lineUpPos(1), player.toBallDir, _, DSS_FLAG),
    Receiver = task.continue(),
    Assister = task.continue(),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{R}[SD][LA]"
},

["Attack"] = {
    switch = function()
		if bufcnt(player.kickBall("Receiver"), 1,150) then
		    return "finish" 
		end
	end,
	Leader   = task.zsupport(),
	Receiver = task.zattack(_, _, _, flag.kick + flag.safe),
	Assister = task.zmarking("First"),
	Special  = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match = "{R}[SD][LA]"
},

name = "Ref_FreeKick_6vs6",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}