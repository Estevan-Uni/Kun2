local PLACE_BALL = false --放置球
local BALL_PLACED = false --球被放置
local pass_pos = CGeoPoint:new_local(0,0)
local shoot_pos = CGeoPoint:new_local(0,0)
local DIRECT_KICK = false
local TACTICAL_PASS = false
local SIDE_PASS = false
local MIDDLE_PASS = false
local left_ground = false
local right_ground = false
local our_ground = false
local their_ground = false
local target_pos = CGeoPoint:new_local(0,0)
local sidepass_pos = CGeoPoint:new_local(0,0)
local middlepass_pos = CGeoPoint:new_local(0,0)
local receiver_pos = CGeoPoint:new_local(0,0)
local Assister_pos = CGeoPoint:new_local(-param.pitchLength / 2 ,0)
local kickPower = 0
local left_flag = -1
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick
local HOLDING_CNT = 30
--function1
local initVariable = function()
    pass_pos = messi:freeKickPos()
    ball_pos = ball.refPos()
    --左半场还是右半场
    if ball_pos:y() > 0 then
        left_ground = true
        left_flag = 1
    else 
        right_ground = false
        left_flag = -1
    end
    --己方半场还是对方半场 
    if ball_pos:x() > 0 then
        their_ground = true
    else 
        our_ground = false
    end
end

--function2
local debug = function()

end
--生成传球或射门目标点
local generateTarget = function()
    if our_ground then
       DIRECT_KICK = false
       TACTICAL_PASS = true
       if math.abs(ball.PosY()) < param.pitchWidth / 3 then
          MIDDLE_PASS = true
          pass_pos = CGeoPoint:new_local(param.pitchLength / 2, -left_flag * param.penaltyWidth / 2)
          receiver_pos = CGeoPoint:new_local(param.pitchLength / 2 + 50, -left_flag * (param.penaltyWidth / 2 + 30))
       end
       if math.abs(ball_pos.PosY()) >= param.pitchWidth / 3 then
          SIDE_PASS = true
          pass_pos = CGeoPoint:new_local(param.pitchLength / 1.5, -ball_pos.PosY())
          receiver_pos = CGeoPoint:new_local(param.pitchLength / 1.5, -ball_pos.PosY())
       end
       target_pos = pass_pos
       return pass_pos
    end
    if their_ground then
       if math.abs(ball_pos.PosY()) < 200 then
          DIRECT_KICK = true
          shoot_pos = CGeoPoint:new_local(param.pitchLength / 2, -left_flag * param.goalWidth / 2.2)
          receiver_pos = CGeoPoint:new_local(param.pitchLength - param.penaltyDepth, -left_flag * param.penaltyWidth)
          target_pos = shoot_pos
          return shoot_pos
       else
          TACTICAL_PASS = true
          MIDDLE_PASS = true
          pass_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth, -left_flag * param.penaltyWidth / 2)
          receiver_pos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth, -left_flag * param.penaltyWidth / 2)
          target_pos = pass_pos
          return pass_pos
       end
    end
end

--function4
local lineUpPos = function (num)
    return CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - 50 * num, 0)
end

--function5
local KICKER_TASK = function()
	return function()
		if ball.velMod() <= 10 then
			BALL_PLACED = true
        else
            BALL_PLACED = false
		end
		if not (not PLACE_BALL and BALL_PLACED) then
			debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Fetch " .. (BALL_PLACED and "T" or "F"),3)
			return task.fetchBall(ball.placementPos,_,true)
		end
		if not (not PLACE_BALL and BALL_PLACED) then 
            return task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
		end
		debugEngine:gui_debug_msg(ball.pos()+CVector:new_local(30,30),"Static " .. (BALL_PLACED and "T" or "F"),4)
		return task.goCmuRush(pos.LEADER_STOP_POS, player.toBallDir, _, flag.dodge_ball+flag.allow_dss)
	end
end

--function6
local LEFTBACK_TASK = function()
	return our_ground and task.zback(2,1) or task.zdrag(lineUpPos(3))
end


--function7
local RIGHTBACK_TASK = function()
	return our_ground and task.zback(2,2) or their_ground and task.zback(1,1) or task.goCmuRush(receiver_pos, player.toBallDir, _, DSS_FLAG)
end

local RECEIVER_TASK = function()
    if DIRECT_KICK then
        return task.goCmuRush(receiver_pos, player.toBallDir, _, DSS_FLAG)
    end
    if TACTICAL_PASS then
        if MIDDLE_PASS then
            return task.zdrag(lineUpPos(2))
        end
        if SIDE_PASS then
            return task.zdrag(lineUpPos(1))
        end
    end
end

--function9
local TARGET_POS = function ()
    if type(target_pos) == "function" then
        return target_pos()
    else
        return target_pos
    end
end

--function10
local getflag = function()
    if ball.posX() < -param.pitchLength / 4 then
       return flag.chip
    else
        return flag.kick
    end  
end
--function
local POWER = function ()
    kickPower = cp.toTarget(target_pos, 3.0)
    return kickPower
end

local Debug = function()
    -- debugEngine:gui_debug_msg(TARGET_POS(), "Target")
    -- debugEngine:gui_debug_msg(target_pos, "Target")
    -- debugEngine:gui_debug_msg(receiver_pos, "Receiver")
end
gPlayTable.CreatePlay{      

firstState = "initState",

["initState"] = {
   switch = function ()
       PLACE_BALL = true
       BALL_PLACED = false
       initVariable()
       Debug() 
       return "judge"
   end,
   Leader   = task.stop(),
   Receiver = task.stop(),
   Assister = task.stop(),
   Special  = task.stop(),
   Defender = task.stop(),
   Goalie   = task.zgoalie(),
   match    = "[LRASD]"
},
["judge"] = {
    switch = function()
        generateTarget()
        if bufcnt(player.infraredCount("Leader") > 20, 1, 100) then
           if DIRECT_KICK then
               return "directKick"
           end
           return "tacticalPass"
        end
        if ball.velMod() > 100 then
           return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(target_pos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match = "{LR}{SDA}"
},
["directKick"] = {
    switch = function()
		if bufcnt(player.kickBall("Leader"), 1,900) then
		    return "finish" 
		end
        if ball.velMod() > 10 then
            return "exit"
        end
        Debug()
	end,
	Leader   = task.zget(_, _, _, flag.kick + flag.safe + flag.norush),
	Receiver = task.zsupport(),
	Assister = task.zmarking("First"),
	Special  = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match = "[L][SD][RA]"
},
["Kick"] = {
    switch = function()
        debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1500), "kick")
        if player.kickBall("Leader") then
            return "fix"
        end
        Debug()
    end,
    Leader   = task.zfreekick(target_pos, POWER,_, getflag()),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"

},
["fix"] = {
    switch = function()
        if bufcnt(true, 30 * 0.7) then
            return "finish"
        end
        Debug()
    end,
    Leader   = task.goCmuRush(lineUpPos(1), player.toBallDir, _, DSS_FLAG),
    Receiver = RECEIVER_TASK,
    Assister = task.continue(),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},
["tacticalPass"] = {
    switch = function()
        if bufcnt(true, 1000) then
            debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1500), "tacticalPass")
            -- return "fix"
            return "Kick"
        end
        if ball.velMod() > 10 then
            return "exit"
        end
        Debug()
    end,
    Leader   = task.staticGetBall(TARGET_POS, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
    Receiver = RECEIVER_TASK,
    Assister = task.goCmuRush(Assister_pos, player.toBallDir, _, DSS_FLAG),
    Special  = LEFTBACK_TASK,
    Defender = RIGHTBACK_TASK,
    Goalie   = task.zgoalie(),
    match    = "{LRSDA}"
},
name = "WardProwseFreeKick",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}