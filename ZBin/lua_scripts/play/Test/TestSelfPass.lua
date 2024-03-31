-- testPos = {
--     CGeoPoint:new_local(-3000,0),
--     CGeoPoint:new_local(6050,0),
--     CGeoPoint:new_local(3000,0),
--     CGeoPoint:new_local(3000,400),
--     CGeoPoint:new_local(3000,-400)
-- }

-- local selfpass_flag = false

-- gPlayTable.CreatePlay{

-- firstState = "wait",

-- ["wait"] = {
-- 	switch = function()
-- 		if bufcnt((player.pos("Kicker") - ball.pos()):mod() < 8000,10) then
--             return "selfpass"
-- 		end
-- 	end,
--     Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
-- 	match = ""
-- },

-- ["selfpass"] = {
-- 	switch = function()
-- 		if bufcnt(player.toTheirGoalDist("Kicker") < 6000,60) or selfpass_flag == false then
--             return "attack"
-- 		end
-- 	end,
--     Kicker = task.goSelfPass(testPos[3],player.toTheirGoalDir("Kicker")),
-- 	match = ""
-- },

-- ["attack"] = {
-- 	switch = function()
-- 		if bufcnt(ball.toTheirGoalDist() < 2500,60) then
--             return "reset"
-- 		end
-- 	end,
--     Kicker = task.zattack(testPos[2],_,_,flag.kick),
-- 	match = ""
-- },

-- ["reset"] = {
-- 	switch = function()
-- 		if bufcnt(player.toTargetDist("Kicker") < 50,60) then
--             return "wait"
-- 		end
-- 	end,
--     Kicker = task.goCmuRush(testPos[1],player.toBallDir("Kicker")),
-- 	match = ""
-- },

-- name = "TestSelfPass",
-- applicable ={
-- 	exp = "a",
-- 	a = true
-- },
-- attribute = "attack",
-- timeout = 99999
-- }




testPos = {
    CGeoPoint:new_local(5800,4300),
    CGeoPoint:new_local(6050,0),
    CGeoPoint:new_local(3000,0),
    CGeoPoint:new_local(-5800,4300),
    CGeoPoint:new_local(3000,-400)
}

local selfpass_flag = false

gPlayTable.CreatePlay{

firstState = "selfpass1",


["selfpass1"] = {
	switch = function()
		if bufcnt(ball.toPointDist(testPos[3]) < 500,10) then
            return "selfpass2"
		end
	end,
    Kicker = task.goSelfPass(testPos[3]),
	match = ""
},

["selfpass2"] = {
	switch = function()
		if bufcnt(ball.toPointDist(testPos[3]) < 500,10)  then
            return "selfpass1"
		end
	end,
    Kicker = task.goSelfPass(testPos[1]),
	match = ""
},

name = "TestSelfPass",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}