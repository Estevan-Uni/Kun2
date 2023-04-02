local testAxis = 4 --1:x; 2:y; 3:z; 4:-x
local testPos = {
	CGeoPoint:new_local(3500,0),
	CGeoPoint:new_local(3500,0),
	CGeoPoint:new_local(0,0),
	CGeoPoint:new_local(-3500,0)
}
local maxv = 0

local drawDebug = function()
	debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,800),maxv)
	debugEngine:gui_debug_msg(CGeoPoint:new_local(1000,600),player.velMod("Center"))
end

gPlayTable.CreatePlay{
firstState = "initState",

["initState"] = {
	switch = function()
		return "fetch"
	end,
	Center = task.stop(),
	match = "{C}"
},

["fetch"] = {
	switch = function()
		if ball.toPointDist(CGeoPoint:new_local(0,0)) < 100 then
			return "test"..testAxis
		end
		drawDebug()
	end,
	Center = task.fetchBall(CGeoPoint:new_local(0,0),_,true),
	match = "{C}"
},

["test1"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10,1000) then
			vel.x = vel.x - 100
			return "fetch"
		end
		if not ball.inFieldCheck(1500) then
			vel.x = vel.x + 300
			return "emergencyStop"
		end
		drawDebug()
	end,
	-- p, d, a, f, r, v
	Center = task.goCmuRush(CGeoPoint:new_local(3500,0),0,_,flag.dribbling,_,_),
	match = "{C}"
},

["test2"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10,1000) then
			vel = vel - 50
			return "fetch"
		end
		if not ball.inFieldCheck(1500) then
			vel = vel + 200
			return "emergencyStop"
		end
		drawDebug()
	end,
	-- Center = task.openSpeed(_,getVel(),_,getAcc(),_,flag.dribbling,_,_),
	match = "{C}"
},

["test3"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10) then
			vel = vel - 0.5
			return "fetch"
		elseif bufcnt(true, 300) then
			vel = vel + 1
			return "fetch"
		end
		drawDebug()
	end,
	-- Center = task.openSpeed(_,_,getVel(),_,_,flag.dribble,_,_),
	match = "{C}"
},

["test4"] = {
	switch = function()
		if bufcnt(not player.infraredOn("Center"),10,1000) then
			maxv = player.velMod("Center")
			vel.x = vel.x + 100
			return "fetch"
		end
		if not ball.inFieldCheck(1500) then
			vel.x = vel.x - 300
			return "emergencyStop"
		end
		drawDebug()
	end,
	-- p, d, a, f, r, v
	Center = task.goCmuRush(CGeoPoint:new_local(-3500,0),_,_,flag.rush,1,_),
	match = "{C}"
},

["emergencyStop"] = {
	switch = function()
		if bufcnt(true, 300) then
			return "initState"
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