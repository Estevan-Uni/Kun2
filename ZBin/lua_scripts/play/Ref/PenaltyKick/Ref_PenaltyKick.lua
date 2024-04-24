-- 新写了一个penalty Kick的脚本，整体思想是球员利用自传快速将球带到预备射门点，然后利用zbreak射门
-- 如果守门员过来抢球，立刻挑射射门。
-- 主要是解决之前带球速度过慢导致超时的问题和射门前摇太长易被抢球的问题
-- 如果要启用注意在Other.lua中进行修改，同时在Tacticlist.lua中添加"Ref/PenaltyKick/Ref_PenaltyKickNew"
-- added by Wang Jiaxuan, 2024.4
local defender = 0
local targetPos = CGeoPoint:new_local(param.pitchLength/2,0)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle
local pushTime =  60
local function chipPos()
    return function()
        return CGeoPoint:new_local(param.pitchLength/2, 0)
    end
end
local PASS_REMOTE = 1500
local PASS_MIDDLE = 1000
local PASS_CLOSE  = 250
-- 自传球的力度的参数，根据球的位置进行更改git

local shootTarget = function()
	if enemy.posY(defender) > 0 then
		return CGeoPoint:new_local(param.pitchLength/2, -800)
	end
	return CGeoPoint:new_local(param.pitchLength/2, 800)
end

function passPow()
    return function()
        if ball.posX() < -500 then
            return PASS_REMOTE
        else
            if ball.posX() < 1500 then
                return PASS_MIDDLE
            else
                return PASS_CLOSE
            end
        end
    end
end

local function getFlag()
    local flag = function ()
        local f = flag.dribble + flag.safe + flag.rush
        if not messinew:getIsFlat() then
            f = f + flag.chip
        end
        if messinew:getCanKick() then    --messinew:getCanKick()
            f = f + flag.kick
        end
        if messinew:getCanKickNow() then
            f = f + flag.force_kick
        end
        return f
    end
    return flag
end

local function enemyclose()
	if enemy.pos(defender):dist(ball.pos()) < 800 then 
		return true
	else
		return false
	end
end

local function chipPow()
    return cp.toTarget(chipPos())
end

local function passPos(dx)
	return function()
		-- return CGeoPoint:new_local(ball.posX() + dx, ball.posY())
		if enemy.posY(defender) <= ball.posY() then
			return CGeoPoint:new_local(ball.posX() + dx + 500,  param.penaltyWidth/5.0) --CGeoPoint:new_local(ball.posX() + dx, math.min(ball.posY() + 10, param.penaltyWidth/4.0))
		else
			return CGeoPoint:new_local(ball.posX() + dx + 500, param.penaltyWidth/5.0)
		end
	end
end

local function getPassVel()
    local vel = function ()
        if messinew:getCanKickNow() then
            return messinew:getPassVel() --1.1
        end
        if not messinew:getIsFlat() then 
            return messinew:getPassVel() * 0.95 -- 1.1  --
        end
        return messinew:getPassVel()  --
    end
    return vel
end

local function backPos(dx)
	return function()
		return CGeoPoint:new_local(ball.posX() + dx, ball.posY())
	end
end

local movedir = function()
	return player.toBallDir("Leader")
end

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 - 100, (num - math.floor(num/2)*2-0.5)*2*(-param.pitchWidth / 2 + (num - 1) * 250))
end

local function keeperComeOut()
    -- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth - 2000 
	-- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth + 500 
    --     or enemy.pos(defender):dist(ball.pos()) < 2000 then
	if   enemy.pos(defender):dist(ball.pos()) < 2000 and ball.posX()<2800 then
        return true
    else
        return false
    end
	-- if enemy.posX(defender) + enemy.velMod(defender) * math.cos(enemy.velDir(defender)) < param.pitchLength / 2 - param.penaltyDepth 
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
            defender = skillUtils:getTheirGoalie()
            return "Judge"
        end
    end,
    Leader   = task.staticGetBall(targetPos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(linePos(1), 0, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), 0, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), 0, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), 0, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), 0, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), 0, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), 0, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), 0, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), 0, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{L}{RAFMCTBSD}"

},

["Selfpass"] = {
	switch = function ()
        if keeperComeOut() then
            return "Chip"
        end
        if ball.posX() > 2500  then
            return "Judge"
        end
        if bufcnt(true,pushTime) then
            return "Judge"
        end
	end,
	-- Leader   = task.goChaseBall(passPos(200)),
	-- Leader   = task.zget(passPos(200), _, kp.toTarget(passPos(100)), flag.kick + flag.safe + flag.dribble + flag.rush + flag.min_dss),
	-- Leader   = task.goCmuRush(backPos(-200), movedir),--original -150
	Leader   = task.zget(passPos(200), _, passPow(), flag.kick + flag.safe + flag.rush + flag.min_dss),
	--Leader   = task.zattackNew(pos.getPassPos(), _, getPassVel(), getFlag()),
	-- Leader   = task.zget(ball.pos, _, _, flag.safe+flag.norush),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

["Judge"] = {
    switch = function ()
        if keeperComeOut() then
		-- if true then
            return "Chip"
        end
        if ball.posX() > 0  then
            pushTime = 40
        end
        if ball.posX() > 2700  then
            return "PrepareShoot"
        end
        if bufcnt(true,pushTime) then
            return "Selfpass"
        end
	end,
	Leader   = task.fetchBall(passPos(500),_,true),
	Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

["Chip"] = {
	switch = function ()
        -- if bufcnt(player.kickBall("Leader"), 1 ,9999) then
		if bufcnt(player.kickBall("Leader"), 1 ,100) then
            return "Judge"
        end
	end,
	Leader   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
	-- Leader   = task.zpass(),
    Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

-- ["PrepareShoot"] = {
--     switch = function ()
        
--     end,
--     Leader   = task.zget(CGeoPoint:new_local(param.pitchLength/2, -800), _, kp.full(), flag.safe+flag.norush+flag.kick),
--     Receiver = task.stop(),
-- 	Assister = task.stop(),
-- 	Fronter  = task.stop(),
-- 	Middle   = task.stop(),
-- 	Center   = task.stop(),
-- 	Tier     = task.stop(),
-- 	Breaker  = task.stop(),
-- 	Special  = task.stop(),
-- 	Defender = task.stop(),
-- 	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
--     match    = "{LRAFMCTBSD}"
-- },

["PrepareShoot"] = {
	switch = function ()
        -- if bufcnt(not player.infraredOn("Leader"), 3, 9999) then
        --     return "PrepareShoot"
        -- end
		-- if enemyclose()  then 
		if keeperComeOut() then
			return "Chip"
		end
	end,
    Leader   = task.zget(shootTarget,_,6300,flag.kick,_, 0.5),-- task.zbreak(shootTarget, kp.full(), _, _, 1),
    Receiver = task.stop(),
	Assister = task.stop(),
	Fronter  = task.stop(),
	Middle   = task.stop(),
	Center   = task.stop(),
	Tier     = task.stop(),
	Breaker  = task.stop(),
	Special  = task.stop(),
	Defender = task.stop(),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), 0, _),
    match    = "{LRAFMCTBSD}"
},

name = "Ref_PenaltyKick",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}