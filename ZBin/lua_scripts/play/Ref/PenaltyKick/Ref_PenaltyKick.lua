local defender = 0
local targetPos = CGeoPoint:new_local(param.pitchLength/2,0)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle
local pushTime =  60
local function chipPos()
    return function()
        return CGeoPoint:new_local(param.pitchLength/2, 0)
    end
end
local PASS_REMOTE = 2000
local PASS_MIDDLE = 1600
local PASS_CLOSE  = 150
local leftflag = IS_RIGHT and -1 or 1

local shootTarget = function()
	if enemy.posY(defender) > 0 then
		return CGeoPoint:new_local(param.pitchLength/2, -650)
	end
	return CGeoPoint:new_local(param.pitchLength/2, 650)
end

function passPow()
    return function()
        if ball.posX()  < -500 then
            return PASS_REMOTE
        else
            if ball.posX()  < 1500 then
                return PASS_MIDDLE
            else
                return PASS_CLOSE
            end
        end
    end
end


local function chipPow()
    return cp.toTarget(chipPos())
end


local function passPos(dx)
	return function()
		return CGeoPoint:new_local(ball.posX() + dx + 800,  500) --CGeoPoint:new_local(ball.posX() + dx, math.min(ball.posY() + 10, param.penaltyWidth/4.0))
	end
end

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 - 100, (num - math.floor(num/2)*2-0.5)*2*(-param.pitchWidth / 2 + (num - 1) * 250))
end

local function keeperComeOut()
	if  enemy.pos(defender):dist(ball.pos()) < 2000 and ball.posX() <  2800 then
        return true
    else
        return false
    end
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


["Judge"] = {
    switch = function ()
        if keeperComeOut() then
            return "Chip"
        end
        if ball.posX() > 2700 then
            return "PrepareShoot"
        end
	end,
	Leader   = task.zget(passPos(200), _, passPow(), flag.kick + flag.safe + flag.rush + flag.min_dss),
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
		if bufcnt(player.kickBall("Leader"), 1 ,100) then
            return "Judge"
        end
	end,
	Leader   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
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

["PrepareShoot"] = {
	switch = function ()
		if keeperComeOut() then
			return "Chip"
		end
	end,
    Leader   = task.zget(shootTarget,_,6300,flag.kick,_, 0.5),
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