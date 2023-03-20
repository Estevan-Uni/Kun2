local testAxis = 4 --1:x; 2:y; 3:z; 4:-x
local vel = 0
local acc = 0

local getVel = function()
	return function()
		return vel
	end
end

local getAcc = function()
	return function()
		return acc
	end
end

local drawDebug = function()
	debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,1000),vel)
	debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,800),acc)
end

gPlayTable.CreatePlay{
firstState = "initState",

["initState"] = {
	switch = function()
		if testAxis == 1 then
			vel = math.random(0,3000)
			acc = math.random(0,3000)
		elseif testAxis == 2 then
			vel = math.random(0,2000)
			acc = math.random(0,2000)
		elseif testAxis == 3 then
			vel = math.random(0,1000) * 0.01
		else
			vel = math.random(-3000,0)
			acc = math.random(0,3000)
		end
		return "fetch"
	end,
	Center = task.stop(),
	match = "{C}"
},

["fetch"] = {
	switch = function()
		if ball.toPointDist(CGeoPoint:new_local(0,0)) < 100 then
			return "wait"
		end
		drawDebug()
	end,
	Center = task.fetchBall(CGeoPoint:new_local(0,0),_,true),
	match = "{C}"
},

["wait"] = {
	switch = function()
		if bufcnt(true, 300) then
			return "test"..testAxis
		end
		drawDebug()
	end,
	Center = task.zget(),
	match = "{C}"
},

["test1"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			vel = math.random(0,3000)
			acc = math.random(0,3000)
			return "fetch"
		end
		if not ball.inFieldCheck(1000) then
			vel = math.random(0,3000)
			acc = math.random(0,3000)
			return "emergencyStop"
		end
		drawDebug()
	end,
	Center = task.openSpeed(getVel(),_,_,getAcc(),_,flag.dribble,_,_),
	match = "{C}"
},

["test2"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			vel = math.random(0,2000)
			acc = math.random(0,2000)
			return "fetch"
		end
		if not ball.inFieldCheck(1000) then
			vel = math.random(0,2000)
			acc = math.random(0,2000)
			return "emergencyStop"
		end
		drawDebug()
	end,
	Center = task.openSpeed(_,getVel(),_,getAcc(),_,flag.dribble,_,_),
	match = "{C}"
},

["test3"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			vel = math.random(0,1000) * 0.01
			return "fetch"
		end
		if not ball.inFieldCheck(1000) then
			vel = math.random(0,1000) * 0.01
			acc = math.random(0,1000) * 0.01
			return "emergencyStop"
		end
		drawDebug()
	end,
	Center = task.openSpeed(_,_,getVel(),_,_,flag.dribble,_,_),
	match = "{C}"
},

["test4"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			vel = math.random(-3000,0)
			acc = math.random(-3000,0)
			return "fetch"
		end
		if not ball.inFieldCheck(1000) then
			vel = math.random(-3000,0)
			acc = math.random(0,3000)
			return "emergencyStop"
		end
		drawDebug()
	end,
	Center = task.openSpeed(getVel(),_,_,getAcc(),_,flag.dribble,_,_),
	match = "{C}"
},

["emergencyStop"] = {
	switch = function()
		if bufcnt(true, 300) then
			return "fetch"
		end
	end,
	Center = task.stop(),
	match = "{C}"
},

name = "TestHoldBall",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}