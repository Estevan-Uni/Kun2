--[[
    此脚本用于测试快速过禁区角点路径规划
]]

gPlayTable.CreatePlay{

firstState = "defense",

["defense"] = {
	switch = function()
	end,
	Goalie = task.zgoalie(_,1800,flag.kick+flag.chip),
	-- Kicker = LEADER_TASK_ONETEAM,
	-- a = task.siuuuBack(4),
	-- b = task.siuuuBack(4),
	-- c = task.siuuuBack(4),
	-- d = task.siuuuBack(4),
	-- a = task.zback(3, 1),
	-- b = task.zback(3, 2),
	-- c = task.zback(3, 3),
	b = task.siuuuBack(2),
	d = task.siuuuBack(2),
	-- c = task.zmarking("Zero",_,getAttackerNum(0)),
	-- e = task.zmarking("First"),
	-- d = task.zget(),
	match = "{bd}"
	-- match = "{abcd}"
},

name = "TestBack",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999

}