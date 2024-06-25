local function moveTask(num)
    factor = IS_YELLOW and -1 or 1
    local target = CGeoPoint:new_local(300 + 300 * num, -4200*factor)
    return task.goCmuRush(target, 0, _ ,flag.allow_dss + flag.dodge_ball + flag.avoid_stop_ball_circle)
end

gPlayTable.CreatePlay{

firstState = "move",


["move"] = {
    switch = function()

    end,
    a = moveTask(0),
    b = moveTask(1),
    c = moveTask(2),
    d = moveTask(3),
    e = moveTask(4),
    f = moveTask(5),
    g = moveTask(6),
    h = moveTask(7),
    i = moveTask(8),
    j = moveTask(9),
    k = moveTask(10),
    l = moveTask(11),
    m = moveTask(12),
    n = moveTask(13),
    o = moveTask(14),
    p = moveTask(15),
    match = "{abcdefghijklmnop}"
},


name = "TestLineUp",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}