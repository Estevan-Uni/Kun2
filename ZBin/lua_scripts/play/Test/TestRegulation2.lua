local MX = 2000
local MY = 2000
local startballpos = CGeoPoint(-MX, MY)


local kicked = false
local failed = false
local file_name = "testregulation2"..string.format("%s",os.date('%Y-%m-%d-%H:%M:%S'))
local time0 = os.clock()

local move_vel = 500
local kick_force = 1000
local start_move_vel = 500
local start_kick_force = 1000
local max_move_vel = 1500
local max_kick_force = 6000
local delta_move_vel = 500
local delta_kick_force = 1000
-- vel   500 +500 1500
-- force 1000 +1000 6000

local update_param = function()
    move_vel = move_vel + delta_move_vel
    if move_vel > max_move_vel then
        move_vel = start_move_vel
        kick_force = kick_force + delta_kick_force
    end
    if kick_force > max_kick_force then
        kick_force = start_kick_force
    end
end

local get_move_vel = function ()
    return move_vel
end

local get_kick_force = function ()
    return kick_force
end

gPlayTable.CreatePlay{

firstState = "fetch",
["fetch"] = {
    switch = function()
        if(bufcnt(player.toPointDist("Receiver", startballpos)<150, 100)) then
            if not failed then
                update_param()
            else
                failed = false
            end
            return "turn"
        end
    end,
    Receiver = task.fetchBall(startballpos, _, true),
    match = "[R]"
},
["turn"] = {
    switch = function()
        if(bufcnt(math.abs(player.dir("Receiver")+math.pi/2)<math.pi/15, 2)) then
            return "toball"
        end
    end,
    Receiver = task.openSpeed(0, 100, player.toBallDir, _, 1),
    match = "[R]"
},
["toball"] = {
    switch = function()
        if player.posY("Receiver")<0 then
            failed = true
            return "fetch"
        end
        if(bufcnt(player.infraredOn("Receiver"), 15)) then
            return "move"
        end
    end,
    Receiver = task.openSpeed(1000, 0, -math.pi/2, _, 1),
    match = "[R]"
},
["move"] = {
    switch = function()
        if(bufcnt(not player.infraredOn("Receiver"), 3)) then
            failed = true
            return "fetch"
        end
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%d",player.vel("Receiver"):x()),3)
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%s",os.date('%Y-%m-%d-%H:%M:%S')),3)
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%.4f",os.clock()-time0),3)
        if(bufcnt(player.posX("Receiver")>0, 10)) then
            return "kick"
        end
    end,
    Receiver = task.openSpeed(0, get_move_vel, -math.pi/2, _, 1, flag.dribble),
    match = "[R]"
},
["kick"] = {
    switch = function()
        local str = string.format("num %d move_vel %d kick_force %d velX %d velY %d ballX %d ballY %d time %.4f", player.num("Receiver"), move_vel, kick_force, player.vel("Receiver"):x(),player.vel("Receiver"):y(), ball.pos():x(), ball.pos():y(), os.clock()-time0)
        atest.h_addtofile(file_name, str)
        debugEngine:gui_debug_msg(player.pos("Receiver"), str, 3)
        if player.kickBall("Receiver") then
            kicked = true
        end
        if bufcnt(kicked, 70) then
            atest.h_addtofile(file_name, " ")
            kicked = false
            return "fetch"
        end
    end,
    Receiver = task.openSpeed(0, get_move_vel, -math.pi/2, _, 1, flag.dribble + flag.force_kick, _, get_kick_force),
    match = "[R]"
},
name = "TestRegulation2",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}
