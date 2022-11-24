-- TestReguZbreak

local testPos  = {
	CGeoPoint:new_local(6000,0),
}
local vel = CVector:new_local(0, 0)
local maxvel=0
local time = 120
local DSS_FLAG = bit:_or(flag.allow_dss, flag.dodge_ball)
gPlayTable.CreatePlay{

firstState = "test",
["test"] = {
	switch = function()
	end,
	Goalie = task.zbreak(testPos[1], 8000, _, flag.kick),
    match = ""
},


name = "TestReguZbreak",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
