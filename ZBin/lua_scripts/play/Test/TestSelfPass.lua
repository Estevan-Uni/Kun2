testPos = {
    CGeoPoint:new_local(-3000,0),
    CGeoPoint:new_local(6050,0),
    CGeoPoint:new_local(3000,0),
    CGeoPoint:new_local(3000,400),
    CGeoPoint:new_local(3000,-400)
}

local selfpass_flag = false
-- local selfpass_flag = true


gPlayTable.CreatePlay{

firstState = "wait",

["wait"] = {
	switch = function()
		if bufcnt((player.pos("Kicker") - ball.pos()):mod() < 8000,10) then
            return "selfpass"
		end
	end,
    Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
	match = ""
},

["selfpass"] = {
	switch = function()
		if bufcnt(player.toTheirGoalDist("Kicker") < 6000,60) or selfpass_flag == false then
            return "attack"
		end
	end,
    -- Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
    Kicker = task.goSelfPass(testPos[3],player.toTheirGoalDir("Kicker")),
	match = ""
},

["attack"] = {
	switch = function()
		if bufcnt(ball.toTheirGoalDist() < 2500,60) then
            return "reset"
		end
	end,
    Kicker = task.zattack(testPos[2],_,_,flag.kick),
	match = ""
},

["reset"] = {
	switch = function()
		if bufcnt(player.toTargetDist("Kicker") < 50,60) then
            return "wait"
		end
	end,
    Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
	match = ""
},


-- ["init"] = {
-- 	switch = function()
-- 		if player.toBallDist(passer_number) > player.toBallDist(kicker_number) then
-- 			switchrole()
-- 		end
-- 		return "fetch"
-- 	end,
-- 	match = ""
-- },

-- ["fetch"] = {
-- 	switch = function()
-- 		local dis1 = player.pos(passer_number):dist(testPos[3])
-- 		local dis2 = player.pos(passer_number):dist(testPos[4])
-- 		-- debugEngine:gui_debug_msg(CGeoPoint:new_local(0,2000),testPos[2].x() .. " " .. testPos[2].y())
-- 		if bufcnt(dis1<200 or dis2 < 200, 40) then
-- 			return "pass"
-- 		end
-- 	end,
-- 	[passer] = task.fetchBall(getWaitPos(),_,true),
-- 	[kicker] = task.goCmuRush(getKickPos(),getWaitDir()),
-- 	match = ""
-- },

-- ["pass"] = {
-- 	switch = function()
-- 		if player.kickBall(passer_number) then
-- 			return "shoot"
-- 		end
-- 		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
-- 			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
-- 			return "init"		
-- 		end
-- 	end,
-- -- zget(target, waitpos, p, f,freekickflag, precision)
-- 	[passer] = task.zget(getTarget(),_,getPassVel(),getFlag(),_,1),
-- 	[kicker] = task.goCmuRush(getKickPos(),getWaitDir()),
-- 	match = ""
-- },

-- ["shoot"] = {
-- 	switch = function()
-- 		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
-- 			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
-- 			return "init"
-- 		end
-- 	end,
-- 	[passer] = task.stop(),
-- 	[kicker] = task.zget(testPos[1],_,_,flag.kick,_,1),
-- 	match = ""
-- },

name = "TestSelfPass",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}