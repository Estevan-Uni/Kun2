--暂停脚本，我方暂停与敌方暂停都会调用，左右需要side调整
local TargetPosG  = CGeoPoint:new_local(-3800,0)
local centerPoint = CGeoPoint:new_local(-1000,0)
local levelDist = 700
local firstDist = 500
local angle = math.pi*0.4
local angle2 = math.pi/3
local angle3 = math.pi/2
local posList = {
	centerPoint + Utils.Polar2Vector(1*levelDist,math.pi-angle/2+angle/2*0),
	centerPoint + Utils.Polar2Vector(1*levelDist,math.pi-angle/2+angle/2*1),
	centerPoint + Utils.Polar2Vector(1*levelDist,math.pi-angle/2+angle/2*2),
	centerPoint + Utils.Polar2Vector(2*levelDist,math.pi-angle2/2+angle2/2*0),
	centerPoint + Utils.Polar2Vector(2*levelDist,math.pi-angle2/2+angle2/2*1),
	centerPoint + Utils.Polar2Vector(2*levelDist,math.pi-angle2/2+angle2/2*2),
	centerPoint + Utils.Polar2Vector(3*levelDist,math.pi-angle3/2+angle3/3*0),
	centerPoint + Utils.Polar2Vector(3*levelDist,math.pi-angle3/2+angle3/3*1),
	centerPoint + Utils.Polar2Vector(3*levelDist,math.pi-angle3/2+angle3/3*2),
	centerPoint + Utils.Polar2Vector(3*levelDist,math.pi-angle3/2+angle3/3*3),
}
local validRobotNum = playerNum or 11
local TargetPos = function(n)
	return posList[n+1]
end
local checkValidRobotNum = function()
	validRobotNum = 0
	for i = 0, param.maxPlayer - 1 do
		if player.valid(i) then
			validRobotNum = validRobotNum + 1
		end
	end
end
gPlayTable.CreatePlay{

firstState = "imuset",

["imuset"] = {
	switch = function ()
		checkValidRobotNum()
	end,
	a = task.goCmuRush(TargetPos(0),0,1500,flag.allow_dss),
	b = task.goCmuRush(TargetPos(1),0,1500,flag.allow_dss),
	c = task.goCmuRush(TargetPos(2),0,1500,flag.allow_dss),
	d = task.goCmuRush(TargetPos(3),0,1500,flag.allow_dss),
	e = task.goCmuRush(TargetPos(4),0,1500,flag.allow_dss),
	f = task.goCmuRush(TargetPos(5),0,1500,flag.allow_dss),
	g = task.goCmuRush(TargetPos(6),0,1500,flag.allow_dss),
	h = task.goCmuRush(TargetPos(7),0,1500,flag.allow_dss),
	i = task.goCmuRush(TargetPos(8),0,1500,flag.allow_dss),
	j = task.goCmuRush(TargetPos(9),0,1500,flag.allow_dss),
	Goalie   = task.goCmuRush(TargetPosG,0,1500,flag.allow_dss),
	match = "[abcdefghij]"
},

-- ["halt"] = {
-- 	switch = function()
-- 	end,
-- 	["Leader"]   = task.stop(),
-- 	["Special"]  = task.stop(),
-- 	["Assister"] = task.stop(),
-- 	["Defender"] = task.stop(),
-- 	["Middle"]   = task.stop(),
-- 	["Center"]   = task.stop(),
-- 	["Breaker"]  = task.stop(),
-- 	["Goalie"]   = task.stop(),
-- 	match = "[LSADMCB]"
-- },

name = "Ref_OurTimeoutV1",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}
