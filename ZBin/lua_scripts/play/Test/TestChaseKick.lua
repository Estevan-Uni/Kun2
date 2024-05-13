goalPos = CGeoPoint:new_local(6000, 0)

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
    switch = function()

    end,
    -- Kicker = task.chaseNew(),
    Kicker = task.chaseKickV3(goalPos,_,6500,flag.kick,_,0.5),
    match = ""
},


name = "TestChaseKick",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}