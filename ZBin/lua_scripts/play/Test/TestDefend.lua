
-- if not gRoleFixNum then
--     gRoleFixNum = {}
-- end
-- gRoleFixNum["Goalie"] = {15} 

gPlayTable.CreatePlay{

firstState = "defense",

["defense"] = {
    switch = function()
    end,
    b = task.siuuuBack(2),
    g = task.zgoalie(),
    d = task.siuuuBack(2),
    match = "{gbd}"
},

name = "TestDefend",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}