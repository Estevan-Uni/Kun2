-- zak write 2022/12/7: static options, could improve with more dynamic features
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.free_kick

local static = 1 -- 静态跑位开关
local strategyswitch = 1 --战术任意球选项开关

local frontpos = CGeoPoint:new_local(0,0)
local middlepos = CGeoPoint:new_local(0,0)
local backpos = CGeoPoint:new_local(0,0)
local supportpos = CGeoPoint:new_local(0,0)
local finalpos = CGeoPoint:new_local(0,0)
local kickerpos = CGeoPoint:new_local(0,0)
local leftFlag = -1		-- 处理左右对称
local strategy = 1 		-- 战术任意球
local distToPenalty = 500  -- 站位离禁区线的距离

local init = function()
	if ball.refPosY() > 0 then
		leftFlag = 1
	else
		leftFlag = -1
	end
	if ball.refPosX() < - param.pitchLength / 4 then --后场任意球，不采取战术，接应车也要对应退后而非站在禁区前
		distToPenalty = 2500
	else
		distToPenalty = 600
	end

	frontpos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - distToPenalty, param.penaltyWidth / 2 * leftFlag)
	middlepos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - distToPenalty, 0)
	backpos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - distToPenalty, -param.penaltyWidth / 2 * leftFlag)
	finalpos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - distToPenalty + 400, 600 * leftFlag)

	if ball.refPosX() > param.pitchLength / 2 - param.penaltyDepth then --corner
		kickerpos = CGeoPoint:new_local(ball.refPosX() + 200, ball.refPosY() + 200 * leftFlag)
		supportpos = CGeoPoint:new_local(ball.refPosX() - 600, ball.refPosY() - 600 * leftFlag)
	else --normal freekick
		kickerpos = CGeoPoint:new_local(ball.refPosX() - 200, ball.refPosY() + 200 * leftFlag)
		supportpos = CGeoPoint:new_local(ball.refPosX() + 800, ball.refPosY() - 800 * leftFlag)
	end

	if strategyswitch == 0 or ball.refPosX() < -param.pitchLength / 4 then
		strategy = 2
	else
		strategy = math.random(2)
	end
	if strategy == 2 then	--不采取战术任意球，则不用接应车
		supportpos = CGeoPoint:new_local(param.pitchLength / 2 - param.penaltyDepth - distToPenalty + 500, 
																		(-param.penaltyWidth / 2 - 500)* leftFlag)
	end
end

local FrontPos = function()
	return frontpos
end

local MiddlePos = function()
	return middlepos
end

local BackPos = function()
	return backpos
end

local SupportPos = function()
	return supportpos
end

local FinalPos = function()
	return finalpos
end

local KickerPos = function()
	return kickerpos
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if messi:needChip() then
            f = f + flag.chip
        end
        if messi:needKick() then
            f = f + flag.kick
        end
        return f
    end
    return flag
end

local KickerTask = function()
	if strategy == 1 then --战术任意球，此时球已经开出，可以使用其他skill
		if static == 1 then
			return task.zattack(FinalPos,_,_,getFlag())
		else
			debugEngine:gui_debug_msg(messi:freeKickPos(),"FreeKickPos")
			return task.zattack(messi:freeKickPos(),_,_,getFlag())
		end
	else --直接罚球，只能用zfreekick
		if static == 1 then
			return task.zfreekick(FinalPos,_,_,flag.kick+flag.chip)
		else
			debugEngine:gui_debug_msg(messi:freeKickPos(),"FreeKickPos")
			return task.zfreekick(messi:freeKickPos(),_,_,flag.kick+flag.chip)
		end
	end
end

local ScorerTask = function()
	if static==1 then
		return task.goCmuRush(FinalPos,player.toBallDir,_,DSS_FLAG)
	else
		return task.goCmuRush(messi:freeKickPos(),player.toBallDir,_,DSS_FLAG)
	end
end

gPlayTable.CreatePlay{

firstState = "initState",

["initState"] = {
	switch = function()
		init()
		return "prepare"
	end,
	Leader   = task.stop(),
	Receiver = task.stop(),
    Assister = task.stop(),
    Special  = task.stop(),
    Middle   = task.stop(),
    Fronter  = task.stop(),
    Defender = task.stop(),
    Goalie   = task.zgoalie(),
	match    = "[LARSFMD]"
},

["prepare"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Leader") < 200, 10, 600) then
			return "goPos"
		end
	end,
	Leader   = task.goSpeciPos(KickerPos,player.toBallDir,DSS_FLAG),
	Receiver = task.goCmuRush(FrontPos,player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(MiddlePos,player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(BackPos,player.toBallDir,_,DSS_FLAG),
	Assister = task.goCmuRush(SupportPos,player.toBallDir,_,DSS_FLAG),
	Middle   = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "(L)[ARSF][MD]"
},

["goPos"] = {
	switch = function ()
		if bufcnt(player.toTargetDist("Assister") < 200, 10) then
			return "choosePlay"
		elseif bufcnt(true, 300) then --战术接应车被拦住,直接开球
			debugEngine:gui_debug_msg(CGeoPoint:new_local(3500,-3500),"StrategyFailed")
			strategy = 2
			return "direct"
		end
	end,
	Leader   = task.staticGetBall(SupportPos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(FrontPos,player.toBallDir,_,DSS_FLAG),
	Special  = task.goCmuRush(MiddlePos,player.toBallDir,_,DSS_FLAG),
	Fronter  = task.goCmuRush(BackPos,player.toBallDir,_,DSS_FLAG),
	Assister = task.goCmuRush(SupportPos,player.toBallDir,_,DSS_FLAG),
	Middle   = task.zback(2,1),
	Defender = task.zback(2,2),
	Goalie   = task.zgoalie(),
	match    = "{L}[ARSF][MD]"
},

["choosePlay"] = {
	switch = function()
		if cond.isNormalStart() then
			if strategy == 1 then
				return "strategy"
			else
				return "direct"
			end
		end
		if cond.ballMoved() then
			return "exit"
		end
	end,
	Leader   = task.continue(),
	Receiver = task.continue(),
	Special  = task.continue(),
	Fronter  = task.continue(),
	Assister = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{L}[ARSF][MD]"
},

["strategy"] = {
	switch = function ()
		if player.kickBall("Leader") then
			return "strategyPass"
		end
	end,
	Leader   = task.zfreekick(SupportPos,_,_,flag.kick),
	Receiver = task.continue(),
	Special  = task.continue(),
	Fronter  = task.continue(),
	Assister = task.continue(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{L}(A)[RSF][MD]"
},

["strategyPass"] = {
	switch = function ()
		if player.kickBall("Assister") then
			return "fix"
		end
		if bufcnt(messi:nextState() == "GetBall", 60, 500) then --被断球或太长时间未传出球
			return "exit"
		end
	end,
	Leader   = task.goCmuRush(FrontPos,player.toBallDir,_,flag.allow_dss),
	Receiver = ScorerTask,
	Special  = task.goCmuRush(MiddlePos,player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(BackPos,player.toBallDir,_,flag.allow_dss),
	Assister = KickerTask,
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{A}[R][LSF][MD]"
},

["direct"] = {
	switch = function ()
		if bufcnt(player.toTargetDist("Receiver") < 500, 10, 300) then
			return "directPass"
		end
	end,
	Leader   = task.staticGetBall(SupportPos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = ScorerTask,
	Special  = task.goCmuRush(FrontPos,player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(MiddlePos,player.toBallDir,_,flag.allow_dss),
	Assister = task.goCmuRush(BackPos,player.toBallDir,_,flag.allow_dss),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{L}[R][SFA][MD]"
},

["directPass"] = {
	switch = function ()
		if player.kickBall("Leader") then
			return "fix"
		end
	end,
	Leader   = KickerTask,
	Receiver = ScorerTask,
	Special  = task.goCmuRush(FrontPos,player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(MiddlePos,player.toBallDir,_,flag.allow_dss),
	Assister = task.goCmuRush(BackPos,player.toBallDir,_,flag.allow_dss),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{L}[R][SFA][MD]"
},

["fix"] = { --传出球后等待一段时间再切入normalplay，成功接到传球的概率更高
	switch = function()
		if bufcnt(true,45) then
			return "finish"
		end
	end,
	Leader   = task.goCmuRush(FrontPos,player.toBallDir,_,flag.allow_dss),
	Receiver = ScorerTask,
	Special  = task.goCmuRush(MiddlePos,player.toBallDir,_,flag.allow_dss),
	Fronter  = task.goCmuRush(BackPos,player.toBallDir,_,flag.allow_dss),
	Assister = task.zsupport(),
	Middle   = task.continue(),
	Defender = task.continue(),
	Goalie   = task.zgoalie(),
	match    = "{R}[LASF][MD]"
},

name = "Ref_FreeKick_8vs8",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}