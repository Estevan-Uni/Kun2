gPlayTable.CreatePlay{

firstState = "defense",

["defense"] = {
    switch = function()
    end,
    -- b = task.siuuuBack(2),
    Goalie = task.zgoalie(),
    -- d = task.siuuuBack(2),
    match = "[G]"
    -- match = "{gbd}"
},

name = "TestDefend",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}