------------------------------------------------------------------
--- <1>
------------------------------------------------------------------

local leaderNum = function ()
    return messi:leaderNum()
end
local receiverNum = function ()
    return messi:receiverNum()
end

function receiverTask (p,d)
    return function ()
        -- return task.goCmuRush(player.pos("Receiver"),player.toBallDir,_,DSS)
        return task.goCmuRush(CGeoPoint:new_local(xboxControl:XBox_GetFlag(4), xboxControl:XBox_GetFlag(5)), player.toBallDir, _, DSS)
    end
end


local testPos  = {
	CGeoPoint:new_local(-2000,1000),
	CGeoPoint:new_local(2000,1000),
	CGeoPoint:new_local(-1000,0),
	CGeoPoint:new_local( 1000,0),
	CGeoPoint:new_local(-4000,-100),
	CGeoPoint:new_local(-4000,-200),
	CGeoPoint:new_local(-4000,-300),
	CGeoPoint:new_local(-4000,-400),
	CGeoPoint:new_local(-4000,-500),
	CGeoPoint:new_local(-4000,-600),
	CGeoPoint:new_local(-4000,-700),
	CGeoPoint:new_local(-4000,-800),
	CGeoPoint:new_local(-4000,-900),
	CGeoPoint:new_local(-4000,-1000),
	CGeoPoint:new_local(-4000,-1100),
	CGeoPoint:new_local(-4000,-1200),
	CGeoPoint:new_local(-4000,-1300),
	CGeoPoint:new_local(-4000,-1400),
	CGeoPoint:new_local(-4000,-1500),
	CGeoPoint:new_local(-4000,-1600),
	CGeoPoint:new_local(-4000,-1600),
	CGeoPoint:new_local(-4000,-1700),
	CGeoPoint:new_local(-4000,-1800),
	CGeoPoint:new_local(-4000,-1900),
	CGeoPoint:new_local(-4000,-2000),
	CGeoPoint:new_local(-4000,-2100),
	CGeoPoint:new_local(-4000,-2200),
	CGeoPoint:new_local(-4000,-2300),
	CGeoPoint:new_local(-4000,-2400),
	CGeoPoint:new_local(-4000,-2500),
	CGeoPoint:new_local(-4000,-2600),
	CGeoPoint:new_local(-4000,-2700),
}

local i
local last_leader = -1
local next_leader = -1
local can_change_next = 1
local kicked = 0
-- IsInfraredOn and off for three frame
local frare = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0}
local DEBUG = (xboxControl:XBox_GetFlag(3) == 1)

function myKick()
	if frare[1] == 0 and frare[2] == 0 and frare[3] == 1 and frare[4] == 1 and frare[5] == 1 then
		return 1
	else
		return 0
	end
end

function myKicked()
	if frare[1] == 0 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 1 and frare[6] == 1 and frare[7] == 1 then
		return 1
	else
		return 0
	end
end

xboxControl:XBox_SetFlag(1, -1)

function check()
	if ball.valid() then
		if ball.posX() < 0 then
			return -1
		else
			return 1
		end
	end
	return 0
end

gPlayTable.CreatePlay{

firstState = "run1",

["run1"] = {
	switch = function()

		for i= 1,8 do
			frare[10-i] = frare[9-i]
		end
		if world:IsInfraredOn(last_leader) then
			frare[1] = 1
		else
			frare[1] = 0
		end

		if myKicked() == 1 then -- fix the difference between nl and ll
			next_leader = last_leader
		end

		if last_leader < 0 then
			gRoleNum["Leader"] = leaderNum()
			last_leader = gRoleNum["Leader"]
		end

		if ( next_leader >= 0 and last_leader ~= next_leader )then
			if player.kickBall(last_leader) or ( myKick() == 1 and xboxControl:XBox_GetFlag(0) == 0 and xboxControl:bnX(0) == 1) then
				gRoleNum["Leader"] = next_leader
				last_leader = gRoleNum["Leader"]
				xboxControl:XBox_SetFlag(2, 1)
			end
		end

		if (last_leader ~= next_leader) then
			debugEngine:gui_debug_msg(testPos[22], string.format("setting rec %d", next_leader), 1)
			gRoleNum["Receiver"] = next_leader
		else
			gRoleNum["Receiver"] = -1
		end
		-- gRoleNum["Receiver"] = next_leader
		if gRoleNum["Receiver"] == last_leader then
			debugEngine:gui_debug_msg(testPos[21], "deleted rec", 1)
			gRoleNum["Receiver"] = -1
		end

		next_leader = xboxControl:XBox_GetFlag(1)

		if xboxControl:XBox_GetFlag(3) == 1 then
			debugEngine:gui_debug_msg(testPos[9], string.format("last_leader %d", last_leader),1)
			debugEngine:gui_debug_msg(testPos[10], string.format("next_leader %d", next_leader),1)
			debugEngine:gui_debug_msg(testPos[11], string.format("can_change_next %d", can_change_next),1)
			debugEngine:gui_debug_msg(testPos[12], string.format("kick %s", tostring(player.kickBall(last_leader))),1)
			debugEngine:gui_debug_msg(testPos[13], string.format("kicked %d", kicked),1)
			debugEngine:gui_debug_msg(testPos[14], string.format("bnX %d", xboxControl:bnX(0)),1)
			debugEngine:gui_debug_msg(testPos[15], string.format("myKick() %d", myKick()),1)
			debugEngine:gui_debug_msg(testPos[16], string.format("myKicked() %d", myKicked()),1)
			debugEngine:gui_debug_msg(testPos[17], string.format("leaderNum() %d", leaderNum()),1)

			debugEngine:gui_debug_msg(testPos[23], string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)),1)
			debugEngine:gui_debug_msg(testPos[24], string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)),1)
			debugEngine:gui_debug_msg(testPos[25], string.format("xbox_flag[2]%d", xboxControl:XBox_GetFlag(2)),1)
			debugEngine:gui_debug_msg(testPos[26], string.format("xbox_flag[3]%d", xboxControl:XBox_GetFlag(3)),1)
			debugEngine:gui_debug_msg(testPos[27], string.format("xbox_flag[4]%d", xboxControl:XBox_GetFlag(4)),1)
			debugEngine:gui_debug_msg(testPos[28], string.format("xbox_flag[5]%d", xboxControl:XBox_GetFlag(5)),1)
			debugEngine:gui_debug_msg(testPos[29], string.format("xbox_flag[6]%d", xboxControl:XBox_GetFlag(6)),1)
			debugEngine:gui_debug_msg(testPos[30], string.format("xbox_flag[7]%d", xboxControl:XBox_GetFlag(7)),1)
		end
	end,

	Leader = task.xbox(testPos[1]),
	Receiver = receiverTask(),
	-- Fronter  = task.zdrag(pos.getOtherPos(0)),
	
	match = ""
	-- match = "{L}"
	-- match = "{L}[F]"
},

-- ["run1"] = {
-- 	switch = function()
-- 		debugEngine:gui_debug_msg(testPos[5], string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)),1)
-- 		debugEngine:gui_debug_msg(testPos[6], string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)),1)
-- 		if next_leader < 0 then
-- 			gRoleNum["Leader"] = leaderNum()
-- 			last_leader = gRoleNum["Leader"]
-- 			debugEngine:gui_debug_msg(testPos[7], string.format("leaderNum()%d", leaderNum()),1)
-- 		end
		
-- 		for i= 1,8 do
-- 			frare[10-i] = frare[9-i]
-- 		end
-- 		frare[2] = frare[1]
-- 		if world:IsInfraredOn(messi:leaderNum()) then
-- 			frare[1] = 1
-- 		else
-- 			frare[1] = 0
-- 		end

-- 		if xboxControl:bnX(0) == 1 and player.kickBall(leaderNum()) and frame_lock1 == 0 then
-- 			kicked = 1
-- 		end

-- 		if ( last_leader ~= next_leader and kicked == 1 )then
-- 			debugEngine:gui_debug_msg(testPos[8], string.format("change to %d", next_leader),1)
-- 			gRoleNum["Leader"] = next_leader
-- 			can_change_next = 0
-- 			kicked = 0
-- 			frame_lock1 = 1
-- 			last_leader = next_leader
-- 		end
-- 		if (frare[1] == 1 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 0 and frare[6] == 0 and frare[7] == 0 and frare[8] == 0 and frare[9] == 0 and frare[10] == 0) then
-- 			can_change_next = 1
-- 		end
-- 		if (next_leader > 0 and xboxControl:bnX(0) == 1 and next_leader ~= last_leader) then
-- 			xboxControl:XBox_SetFlag(1, last_leader)
-- 			next_leader = last_leader
-- 		else
-- 			if can_change_next == 1 then
-- 				next_leader = xboxControl:XBox_GetFlag(1)
-- 			end
-- 		end
-- 		if (last_leader ~= next_leader) then
-- 			gRoleNum["Receiver"] = next_leader
-- 		else
-- 			gRoleNum["Receiver"] = -1
-- 		end

-- 		if frame_lock1 == 1 then
-- 			frame_lock1 = 0
-- 		end


-- 		debugEngine:gui_debug_msg(testPos[9], string.format("last_leader %d", last_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[10], string.format("next_leader %d", next_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[11], string.format("can_change_next %d", can_change_next),1)
-- 		debugEngine:gui_debug_msg(testPos[12], string.format("kick %s", tostring(player.kickBall(leaderNum()))),1)
-- 		debugEngine:gui_debug_msg(testPos[13], string.format("kicked %d", kicked),1)
-- 		debugEngine:gui_debug_msg(testPos[14], string.format("bnX %d", xboxControl:bnX(0)),1)
-- 	end,
-- 	Leader = task.xbox(testPos[1]),
-- 	Receiver = receiverTask(),
	
-- 	match = ""
-- },

-- ["run1"] = {
-- 	switch = function()
-- 		debugEngine:gui_debug_msg(testPos[5], string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)),1)
-- 		debugEngine:gui_debug_msg(testPos[6], string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)),1)
-- 		if next_leader < 0 then
-- 			gRoleNum["Leader"] = leaderNum()
-- 			last_leader = gRoleNum["Leader"]
-- 			debugEngine:gui_debug_msg(testPos[7], string.format("leaderNum()%d", leaderNum()),1)
-- 		end
		
-- 		for i= 1,8 do
-- 			frare[10-i] = frare[9-i]
-- 		end
-- 		frare[2] = frare[1]
-- 		if world:IsInfraredOn(messi:leaderNum()) then
-- 			frare[1] = 1
-- 		else
-- 			frare[1] = 0
-- 		end

-- 		if last_leader ~= next_leader and frare[1] == 0 and frare[2] == 0 and frare[3] == 1 then
-- 			debugEngine:gui_debug_msg(testPos[8], string.format("change to %d", next_leader),1)
-- 			gRoleNum["Leader"] = next_leader
-- 			can_change_next = 0
-- 			kicked = 0
-- 			last_leader = next_leader
-- 		end
-- 		if frare[1] == 1 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 0 and frare[6] == 0 and frare[7] == 0 and frare[8] == 0 and frare[9] == 0 and frare[10] == 0 then
-- 			can_change_next = 1
-- 		end
-- 		if next_leader > 0 and xboxControl:bnX(leaderNum()) == 1 and next_leader ~= last_leader then
-- 			xboxControl:XBox_SetFlag(1, last_leader)
-- 			next_leader = last_leader
-- 		else
-- 			if can_change_next == 1 then
-- 				next_leader = xboxControl:XBox_GetFlag(1)
-- 			end
-- 		end
-- 		debugEngine:gui_debug_msg(testPos[9], string.format("last_leader %d", last_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[10], string.format("next_leader %d", next_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[11], string.format("can_change_next %d", can_change_next),1)
-- 		-- debugEngine:gui_debug_msg(testPos[12], string.format("frare1 %d", frare1),1)
-- 		-- debugEngine:gui_debug_msg(testPos[13], string.format("frare2 %d", frare2),1)
-- 		-- debugEngine:gui_debug_msg(testPos[13], string.format("world:IsInfraredOn(messi:leaderNum()) %", world:IsInfraredOn(messi:leaderNum())),1)
-- 	end,
-- 	Leader = task.xbox(testPos[1]),
	
-- 	match = ""
-- },

-- ["run1"] = {
-- 	switch = function()
-- 		debugEngine:gui_debug_msg(testPos[5], string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)),1)
-- 		debugEngine:gui_debug_msg(testPos[6], string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)),1)
-- 		if next_leader < 0 then
-- 			gRoleNum["Leader"] = leaderNum()
-- 			last_leader = gRoleNum["Leader"]
-- 			debugEngine:gui_debug_msg(testPos[7], string.format("leaderNum()%d", leaderNum()),1)
-- 		end
-- 		frare[5] = frare[4]
-- 		frare[4] = frare[3]
-- 		frare[3] = frare[2]
-- 		frare[2] = frare[1]
-- 		if world:IsInfraredOn(messi:leaderNum()) then
-- 			frare[1] = 1
-- 		else
-- 			frare[1] = 0
-- 		end
-- 		if last_leader ~= next_leader and frare[1] == 0 and frare[2] == 0 and frare[3] == 1 then
-- 			debugEngine:gui_debug_msg(testPos[8], string.format("change to %d", next_leader),1)
-- 			gRoleNum["Leader"] = next_leader
-- 			last_leader = next_leader
-- 			can_change_next = 0
-- 		end
-- 		if frare[1] == 1 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 0 then
-- 			can_change_next = 1
-- 		end
-- 		if next_leader > 0 and next_leader ~= last_leader and frare[1] == 0 and frare[2] == 0 and frare[3] == 0 and frare[4] == 0 and frare[5] == 0 then
-- 			xboxControl:XBox_SetFlag(1, last_leader)
-- 			next_leader = last_leader
-- 		else
-- 			if can_change_next == 1 then
-- 				next_leader = xboxControl:XBox_GetFlag(1)
-- 			end
-- 		end
-- 		debugEngine:gui_debug_msg(testPos[9], string.format("last_leader %d", last_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[10], string.format("next_leader %d", next_leader),1)
-- 		debugEngine:gui_debug_msg(testPos[11], string.format("can_change_next %d", can_change_next),1)
-- 		-- debugEngine:gui_debug_msg(testPos[12], string.format("frare1 %d", frare1),1)
-- 		-- debugEngine:gui_debug_msg(testPos[13], string.format("frare2 %d", frare2),1)
-- 		-- debugEngine:gui_debug_msg(testPos[13], string.format("world:IsInfraredOn(messi:leaderNum()) %", world:IsInfraredOn(messi:leaderNum())),1)
-- 	end,
-- 	Leader = task.xbox(testPos[1]),
	
-- 	match = ""
-- },

-- ["run1"] = {
-- 	switch = function()
-- 		debugEngine:gui_debug_msg(testPos[5], string.format("xbox_flag[0]%d", xboxControl:XBox_GetFlag(0)),1)
-- 		debugEngine:gui_debug_msg(testPos[6], string.format("xbox_flag[1]%d", xboxControl:XBox_GetFlag(1)),1)
-- 		if next_leader < 0 then
-- 			gRoleNum["Leader"] = leaderNum()
-- 			debugEngine:gui_debug_msg(testPos[7], string.format("leaderNum()%d", leaderNum()),1)
-- 		end
-- 		if last_leader > 0 and last_leader ~= xboxControl:XBox_GetFlag(1) then
-- 			debugEngine:gui_debug_msg(testPos[8], string.format("last_leader%d", last_leader),1)
-- 			next_leader = xboxControl:XBox_GetFlag(1)
-- 		end
-- 		if xboxControl:XBox_GetFlag(0) == 0 and last_leader > 0 then
-- 			debugEngine:gui_debug_msg(testPos[9], string.format("change to %d", next_leader),1)
-- 			gRoleNum["Leader"] = next_leader
-- 		end
-- 		if xboxControl:XBox_GetFlag(1) >= 0 then
-- 			last_leader = xboxControl:XBox_GetFlag(1)
-- 			debugEngine:gui_debug_msg(testPos[10], string.format("last_leader %d", last_leader),1)
-- 		end
-- 	end,
-- 	-- Leader = leaderNum(),
-- 	Leader = task.xbox(testPos[1]),
-- 	-- Receiver = receiverTask(),
	
-- 	match = ""
-- },

name = "TestRunXbox",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999

}


------------------------------------------------------------------
--- </1>
------------------------------------------------------------------

------------------------------------------------------------------
--- <2>
------------------------------------------------------------------

-- local DSS = bit:_or(flag.allow_dss,flag.dodge_ball)--avoid_ball_and_shoot_line)
-- USE_ZGET = CGetSettings("Messi/USE_ZGET", "Bool")

-- --激进单后卫打法开关
-- local AGRESSIVE = 0

-- --大巴防守开关
-- local BUSDEFENSE = 0

-- local leaderNum = function ()
--     return messi:leaderNum()
-- end
-- local receiverNum = function ()
--     return messi:receiverNum()
-- end
-- function getPassPos()
--     local rPos = function ()
--         return messi:passPos()
--     end
--     return rPos
-- end

-- function goaliePassPos()
--     local gPos = function ()
--         return messi:goaliePassPos()
--     end
--     return gPos
-- end

-- function getPassVel()
--     local vel = function ()
--         if messi:needChip() then 
--             return messi:passVel() * 1
--         end

--         return messi:passVel() * 1
--     end
--     return vel
-- end

-- function getAttackerNum(i)
--     return function ()
--         return defenceSquence:getAttackNum(i)
--     end
-- end

-- function getOurNum()
--     return vision:getValidNum()
-- end


-- function getFlag()
--     local flag = function ()
--         local f = flag.dribble + flag.safe + flag.rush
--         if messi:needChip() then
--             f = f + flag.chip
--         end
--         if messi:needKick() then
--             f = f + flag.kick
--         end
--         return f
--     end
--     return flag
-- end

-- local function ourBallJumpCond()
--     local state = messi:nextState()
--     local attackerAmount = defenceSquence:attackerAmount()
--     if attackerAmount < 0 then 
--         attackerAmount = 0
--     end

--     if BUSDEFENSE == 1 then
--         gRoleNum["Leader"] = leaderNum() 
--         return "BusDefense"
--     end

--     if getOurNum() == 5 then
--         gRoleNum["Leader"] = leaderNum() 
--         return "6car"
--     end
--     if getOurNum() == 4 then
--         gRoleNum["Leader"] = leaderNum() 
--         return "5car"
--     end
--     if getOurNum() == 3 then
--         gRoleNum["Leader"] = leaderNum() 
--         return "4car"
--     end

--     if getOurNum() == 2 then
--         gRoleNum["Leader"] = leaderNum()
--         return "3cardefend"
--     end
--     if getOurNum() == 1 then 
--         gRoleNum["Leader"] = leaderNum()
--         return "2cardefend"
--     end
--     if state == "Pass" and AGRESSIVE == 1 then 
--         if attackerAmount > 1 then
--             attackerAmount = 1
--         end
--         --绕过match直接赋值
--         local leader = leaderNum()
--         local receiver = receiverNum()
--         -- print("valid:", receiver, player.valid(receiver))
--         if getOurNum() > 5 then 
--             if leader ~= receiver and player.valid(receiver) then
--                 gRoleNum["Leader"] = leader
--                 gRoleNum["Receiver"] = receiver
                
--             else
--                 gRoleNum["Leader"] = leader
--             end
--         end
--         return "APass"..attackerAmount
--     end

--     if state == "Pass" then 
--         if attackerAmount > 5 then
--             attackerAmount = 5
--         end
--         --绕过match直接赋值
--         local leader = leaderNum()
--         local receiver = receiverNum()
--         -- print("valid:", receiver, player.valid(receiver))
--         if getOurNum() > 5 then 
--             if leader ~= receiver and player.valid(receiver) then
--                 gRoleNum["Leader"] = leader
--                 gRoleNum["Receiver"] = receiver
                
--             else
--                 gRoleNum["Leader"] = leader
--             end
--         end
--         return "Pass"..attackerAmount

--     elseif state == "GetBall" and AGRESSIVE == 1 then
--         if attackerAmount > 3 then 
--             attackerAmount = 3
--         end

--         if getOurNum() > 3 then 
--             gRoleNum["Leader"] = leaderNum()
--         end
--         return "AGetBall"..attackerAmount

--     elseif state == "GetBall" then
--         if attackerAmount > 5 then 
--             attackerAmount = 5
--         end

--         if getOurNum() > 5 then 
--             gRoleNum["Leader"] = leaderNum()
--         end
--         return state..attackerAmount
--     elseif state == "fix" then
--         gRoleNum["Leader"] = leaderNum()
--         return "fix"
--     end
-- end

-- function ourBallJumpCondTest()
--     local leader = leaderNum()
--     local receiver = receiverNum()
--     local state = messi:nextState()
--     if state == "fix" then
--         gRoleNum["Leader"] = leader
--         return "testFix"
--     end
--     if leader ~= receiver and player.valid(receiver) then
--         gRoleNum["Leader"] = leader
--         gRoleNum["Receiver"] = receiver
--         return "test4"
--     else
--         gRoleNum["Leader"] = leader
--         return "test3"
--     end
-- end

-- function leaderTask (t, w, p, f)
--     return function()
--         return task.xbox(CGeoPoint:new_local(0,0))
--     end
-- end

-- function receiverTask (p,d)
--     return function ()
--     -- print("_ is :" , _)
--         if getOurNum() <= 3 and messi:nextState() == "GetBall" then 
--            return task.zmarking("Zero",_,getAttackerNum(0))
--         end

--         return task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS)
--     end
-- end
-- gPlayTable.CreatePlay{
-- firstState = "initState",
-- ["stop"] = {
--     switch = function ()

--     end,
--     Leader   = task.stop(),
--     Receiver = task.stop(),
--     Center   = task.stop(),
--     Assister = task.stop(),
--     Defender = task.stop(),
--     Goalie   = task.stop(),
--     match    = "[LRCAD]"
-- },

-- ["test3"] = {
--     switch = function ()
--         return ourBallJumpCondTest()
--         -- return "test3"
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Middle   = task.zdrag(pos.getOtherPos(4)), 
--     Fronter  = task.zdrag(pos.getOtherPos(3)), 
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     Assister = task.zdrag(pos.getOtherPos(1)),
--     Defender = task.zdrag(pos.getOtherPos(0)),
--     Goalie   = task.zgoalie(),
--     match    = "{L}[R][C][A][D][F][M]"
-- },
-- ["test4"] = {
--     switch = function ()
--         return ourBallJumpCondTest()
--     end,
--     Leader   = leaderTask(),--task.zattack(pos.getPassPos(), _, getPassVel(), getFlag()),
--     Receiver = receiverTask(), --task.goCmuRush(pos.getReceivePos(),player.toBallDir,_,DSS),
--     Middle   = task.zdrag(pos.getOtherPos(4)), 
--     Fronter  = task.zdrag(pos.getOtherPos(3)), 
--     Center  = task.zdrag(pos.getOtherPos(2)),
--     Assister = task.zdrag(pos.getOtherPos(1)),
--     Defender = task.zdrag(pos.getOtherPos(0)),
--     Goalie = task.zgoalie(),
--     match    = "{LR}[C][A][D][F][M]"
-- },
-- ["testFix"] = {
--     switch = function ()
--         local nextState = ourBallJumpCondTest()
--         if nextState ~= "testFix" then
--             return nextState
--         end
--     end,
--     Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
--     Receiver = receiverTask(),
--     Center  = task.zdrag(pos.getOtherPos(2)),
--     Assister = task.zdrag(pos.getOtherPos(1)),
--     Defender = task.zdrag(pos.getOtherPos(0)),
--     Goalie = task.zgoalie(),
--     match    = "{L}[R][C][A][D]"
-- },
-- ["initState"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "initState"
--     end,
--     Leader   = task.zget(),
--     Special  = task.zback(4, 3),
--     Middle   = task.zmarking("Zero",_,getAttackerNum(0)),
--     Fronter  = task.zback(4, 4),
--     Breaker  = task.zmarking("First",_,getAttackerNum(1)),
--     Defender = task.zback(4,1),
--     Assister = task.zback(4,2),
--     Goalie   = task.zgoalie(),
--     match    = "[L][ADMSFB]"
-- },

-- ["Pass0"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "initState"
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zdrag(pos.getOtherPos(0)),
--     Assister = task.zback(2,2),
--     Fronter  = task.zback(2,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()

--         if getOurNum() <= 3 then
--             return "(AF)[L][R][CBD]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[AF][CBD]"
--         else 
--             return "{L}[AF][R][CBD]"
--         end
--     end,--"{LR}[DA][M][F][C]"
-- },


-- ["Pass1"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "initState"
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zdrag(pos.getOtherPos(0)),
--     Assister = task.zback(2,2),
--     Fronter  = task.zback(2,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()

--         if getOurNum() <= 3 then
--             return "(AF)[L][R][CBD]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[AF][CBD]"
--         else 
--             return "{L}[AF][R][CBD]"
--         end
--     end,--"{LR}[DA][M][F][C]"
-- },

-- ["Pass2"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "initState"
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(3,3),
--     Assister = task.zback(3,2),
--     Fronter  = task.zback(3,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()

--         if getOurNum() <= 3 then
--             return "(DAF)[L][R][CB]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[DAF][CB]"
--         else 
--             return "{L}[DAF][R][CB]"
--         end
--     end,--"{LR}[DA][M][F][C]"
-- },

-- --防守人太多了点
-- ["Pass3"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     -- Center   = task.zdrag(pos.getOtherPos(2)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zmarking("Zero",_,getAttackerNum(0)),
--     Assister = task.zmarking("First",_,getAttackerNum(1)),
--     Fronter  = task.zback(2,2),
--     Breaker  = task.zback(2,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()
        
--         if getOurNum() <= 3 then
--             return "(FB)[L][R][DA][C]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[FB][DA][C]"
--         else 
--             return "{L}[FB][R][DA][C]"
--         end
--     end,
-- },

-- ["Pass4"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     -- Center   = task.zdrag(pos.getOtherPos(2)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(4,1),
--     Assister = task.zback(4,2),
--     Fronter  = task.zback(4,3),
--     Breaker  = task.zback(4,4),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()
        
--         if getOurNum() <= 3 then
--             return "(DAFB)[L][R][C]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[DAFB][C]"
--         else 
--             return "{L}[DAFB][R][C]"
--         end
--     end,
-- },

-- ["Pass5"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     -- Center   = task.zdrag(pos.getOtherPos(2)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zmarking("First",_,getAttackerNum(1)),
--     Assister = task.zback(3,1),
--     Fronter  = task.zback(3,2),
--     Breaker  = task.zback(3,3),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()
        
--         if getOurNum() <= 3 then
--             return "(AFB)[L][R][CD]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[AFB][CD]"
--         else 
--             return "{L}[AFB][R][CD]"
--         end
--     end,
-- },

-- ["GetBall0"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "GetBall0"
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     -- Center   = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
--     Center   = task.zsupport(),
    
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(2,1),
--     Assister = task.zback(2,2),
--     Breaker  = task.zdrag(pos.getOtherPos(0)),
--     Fronter  = task.zdrag(pos.getOtherPos(1)),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[DA][R][C][FB]"
-- },

-- ["GetBall1"] = {
--     switch = function ()
--         return ourBallJumpCond()
--         --return "GetBall1"
--     end,
--     Leader   = leaderTask(),
--     -- Leader   = task.zget(pos.getPassPos(), _, getPassVel(), getFlag()),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(3,1),
--     Assister = task.zback(3,2),
--     Breaker  = task.zback(3,3),
--     Fronter  = task.zdrag(pos.getOtherPos(1)),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[DAB][C][F][R]"
-- },

-- ["GetBall2"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     -- Leader   = task.zget(pos.getPassPos(), _, getPassVel(), getFlag()),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Zero",_,getAttackerNum(0)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(3,1),
--     Assister = task.zback(3,2),
--     Fronter  = task.zback(3,3),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[DAF][BC][R]"
-- },
-- ["GetBall3"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     -- Leader   = task.zget(pos.getPassPos(), _, getPassVel(), getFlag()),
--     Receiver = receiverTask(),
--     Fronter  = task.zmarking("Second",_,getAttackerNum(2)),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Breaker  = task.zmarking("Zero",_,getAttackerNum(0)),
--     -- Defender = task.zback(2, 1),
--     -- Assister = task.zback(2, 2),
--     Defender = task.zback(2,1),
--     Assister = task.zback(2,2),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[DA][FCB][R]"
-- },
-- ["GetBall4"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Defender = task.zmarking("Second",_,getAttackerNum(2)),
--     Breaker  = task.zmarking("Third",_,getAttackerNum(3)),
--     -- Assister = task.zback(1, 1),
--     Assister = task.zback(2,2),
--     Fronter = task.zback(2,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[AF][RCDB]"
-- },
-- ["GetBall5"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Defender = task.zmarking("Second",_,getAttackerNum(2)),
--     Assister = task.zmarking("Third",_,getAttackerNum(3)),
--     Breaker  = task.zmarking("Fourth",_,getAttackerNum(4)),
--     -- Assister = task.zmarking("Fourth",_,getAttackerNum(4)),
--     Fronter  = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}[RCDAB][F]"
-- },


-- ["3cardefend"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "[L][R]" 
-- },

-- ["2cardefend"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "[L]" 
-- },

-- ["4car"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     -- Center   = task.zback(1, 1),
--     Center   = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(C)[R]" 
-- },

-- ["5car"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     -- Center   = task.zback(1, 1),
--     Center   = task.zback(2,1),
--     Defender = task.zback(2,2),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(CD)[R]" 
-- },

-- ["6car"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     -- Center   = task.zback(1, 1),
--     Center   = task.zback(2,1),
--     Defender = task.zback(2,2),
--     Assister = task.zmarking("Zero",_,getAttackerNum(0)),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(CD)[A][R]" 
-- },


-- ["fix"] = {
--     switch = function ()
--         local nextState = ourBallJumpCond()
--         if nextState ~= "fix" then
--             return nextState
--         end
--     end,
--     Leader   = task.goCmuRush(pos.getLeaderWaitPos(),player.toBallDir,_,flag.allow_dss),
--     Receiver = receiverTask(),
--     Center   = task.continue(),
--     Defender = task.continue(),
--     Assister = task.continue(),
--     Goalie   = task.continue(),
--     match    = "{L}[R][DA][C]"
-- },

-- ["BusDefense"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = task.zback(6,1),
--     Receiver = task.zback(6,2),
--     Center   = task.zback(6,3),
--     Defender = task.zback(6,4),
--     Assister = task.zback(6,5),
--     Goalie   = task.zgoalie(),
--     match    = "[LRCDA]"
-- },

-- ["APass0"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.zdrag(pos.getOtherPos(0)),
--     Assister = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()

--         if getOurNum() <= 3 then
--             return "(D)[L][R][CABF]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[D][CABF]"
--         else 
--             return "{L}[D][R][CABF]"
--         end
--     end,--"{LR}[DA][M][F][C]"
-- },

-- ["APass1"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     Assister = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = function ()
--         local leader = leaderNum()
--         local receiver = receiverNum()

--         if getOurNum() <= 3 then
--             return "(D)[L][R][C][AB][F]"
--         elseif leader ~= receiver and player.valid(receiver) then 
--             return  "{LR}[D][C][AB][F]"
--         else 
--             return "{L}[D][R][C][AB][F]"
--         end
--     end,
-- },

-- ["AGetBall0"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     -- Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     Center   = task.goCmuRush(pos.getBackPos(),player.toBallDir,_,DSS),
--     Assister = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.zdrag(pos.getOtherPos(0)),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     -- match    = "{L}(D)[AC][R]"
--     match    = "{L}(D)[R][ABF][C]"

-- },
-- ["AGetBall1"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = receiverTask(),
--     Center   = task.zmarking("Zero",_,getAttackerNum(0)),
--     Assister = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.zdrag(pos.getOtherPos(0)),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(D)[C][R][ABF]"
-- },
-- ["AGetBall2"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Assister = task.zdrag(pos.getOtherPos(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.zdrag(pos.getOtherPos(0)),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(D)[RC][ABF]"
-- },
-- ["AGetBall3"] = {
--     switch = function ()
--         return ourBallJumpCond()
--     end,
--     Leader   = leaderTask(),
--     Receiver = task.zmarking("Zero",_,getAttackerNum(0)),
--     Center   = task.zmarking("First",_,getAttackerNum(1)),
--     Assister = task.zmarking("Second",_,getAttackerNum(2)),
--     Breaker  = task.zdrag(pos.getOtherPos(1)),
--     Fronter  = task.zdrag(pos.getOtherPos(0)),
--     Defender = task.zback(1,1),
--     Goalie   = task.zgoalie(goaliePassPos()),
--     match    = "{L}(D)[RCA][BF]"
-- },

-- name = "TestRunChh",
-- applicable ={
--     exp = "a",
--     a = true
-- },
-- attribute = "attack",
-- timeout = 99999
-- }

------------------------------------------------------------------
--- </2>
------------------------------------------------------------------