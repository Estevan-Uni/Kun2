local defender = 0
local targetPos = CGeoPoint:new_local(4500,0)
local DSS_FLAG = flag.allow_dss + flag.dodge_ball

local function chipPos()
    return function()
        return CGeoPoint:new_local(3500, ball.posY() * 1000 / (4500 - ball.posX()))
    end
end

local function chipPow()
    return function()
        if ball.posX() < 0 then
            return 4500
        else
            return 4500 - 1.5 * ball.posX()
        end
    end
end

local function passPos()
    return function()
        if enemy.posX(defender) > ball.posX() and enemy.pos(defender):dist(ball.pos()) < 1000 and
        math.abs(enemy.posY(defender) - ball.posY()) < 200 and enemy.isGoalie(defender) == false then
            if enemy.posY(defender) <= ball.posY() then
                return CGeoPoint:new_local(ball.posX() + 120, ball.posY() + 150)
            else
                return CGeoPoint:new_local(ball.posX() + 120, ball.posY() - 150)
            end
        else
            return CGeoPoint:new_local(ball.posX() + 150, ball.posY())
        end
    end
end

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 - 100, -param.pitchWidth / 2 + (num - 1) * 300)
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
            defender = skillUtils:getTheirGoalie()
            return "selfpass"
        end
    end,
    Leader   = task.staticGetBall(targetPos, false, flag.free_kick + flag.allow_dss + flag.our_ball_placement),
	Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
    match    = "{L}{RAFMCTBSD}"
},

["selfpass"] = {
	switch = function ()
        if enemy.posX(defender) - enemy.velMod(defender) * math.cos(enemy.velDir(defender)) * 0.5 < 2000 then
            return "chip"
        end
        if ball.posX() > param.pitchLength * 0.2 or (enemy.isGoalie(defender) == false and enemy.pos(defender):dist(ball.pos()) - enemy.velMod(defender) < 1000) then
            return "shoot_getball"
        end
	end,
	Leader   = task.goChaseBall(passPos()),
	Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
    match    = "{LRAFMCTBSD}"
},

["chip"] = {
	switch = function ()
        if bufcnt(player.kickBall("Leader"), 1 ,9999) then
            return "selfpass"
        end
	end,
	Leader   = task.zget(chipPos(), _, chipPow(), flag.kick + flag.chip + flag.safe + flag.dribble + flag.rush + flag.min_dss),
    Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
    match    = "{LRAFMCTBSD}"
},

["shoot_getball"] = {
    switch = function ()
        if bufcnt(player.infraredOn("Leader"), 3, 9999) then
            return "shoot"
        end
    end,
    Leader   = task.zget(ballPos(), _, _, flag.safe + flag.rush + flag.min_dss),
    Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
    match    = "{LRAFMCTBSD}"
},

["shoot"] = {
	switch = function ()
        if bufcnt(not player.infraredOn("Leader"), 3, 9999) then
            return "shoot_getball"
        end
	end,
    Leader   = task.zbreak(targetPos, _, _, _, 1),
    Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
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