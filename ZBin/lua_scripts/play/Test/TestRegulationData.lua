local MX = 1000
local MY = -450
local startballpos = CGeoPoint(MX, MY)
local spin_point = CGeoPoint(0, 0)

local kicked = false
local failed = false
local file_name = "testregulation2"..string.format("%s",os.date('%Y-%m-%d-%H:%M:%S'))

local test_type = "ymove"
local log_created = false
local kick_dir = 0
-- local kick_dir = -math.pi/2

local time0 = os.clock()

local move_vel = 600
local kick_force = 1000
local rot_vel = 2

local start_move_vel = 600
local max_move_vel = 1000
local delta_move_vel = 100

local start_kick_force = 1000
local max_kick_force = 6000
local delta_kick_force = 1000

local start_rot_vel = 2
local max_rot_vel = 8
local delta_rot_vel = 2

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

local update_param_spin = function()
    rot_vel = rot_vel + delta_rot_vel
    if rot_vel > max_rot_vel then
        rot_vel = start_rot_vel
        kick_force = kick_force + delta_kick_force
    end
    if kick_force > max_kick_force then
        kick_force = start_kick_force
    end
end

local toball_dir = function ()
    return player.toBallDir("Receiver")
end

local get_move_vel = function ()
    return move_vel
end

local get_kick_force = function ()
    return kick_force
end

local get_rot_vel = function ()
    return rot_vel
end
local get_rot_flag = function ()
    if math.abs(player.dir("Receiver")-kick_dir)<math.pi/180*3 then
        return flag.dribble + flag.force_kick
    else
        return flag.dribble
    end
end

gPlayTable.CreatePlay{

firstState = test_type,
["ymove"] = {
    switch = function()
        if not log_created then
            atest.h_addtofile(file_name, "ymove")
            log_created = true
        end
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
        if(bufcnt(math.abs(player.dir("Receiver")-kick_dir)<math.pi/15, 2)) then
            return "toball"
        end
    end,
    Receiver = task.openSpeed(0, -150, player.toBallDir, _, 1),
    match = "[R]"
},
["toball"] = {
    switch = function()
        if player.posY("Receiver")*MY<0 then
            failed = true
            return "ymove"
        end
        if(bufcnt(player.infraredOn("Receiver"), 5)) then
            return "move"
        end
    end,
    Receiver = task.openSpeed(300, 0, toball_dir, _, 1),
    match = "[R]"
},
["move"] = {
    switch = function()
        if(bufcnt(not player.infraredOn("Receiver"), 3)) then
            failed = true
            return "ymove"
        end
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%d",player.vel("Receiver"):x()),3)
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%s",os.date('%Y-%m-%d-%H:%M:%S')),3)
        -- debugEngine:gui_debug_msg(player.pos("Receiver"),string.format("%.4f",os.clock()-time0),3)
        -- if(bufcnt((player.posX("Receiver")-800)*MX<0, 10)) then
        if(bufcnt(player.posY("Receiver")>0, 10)) then
            return "kick"
        end
    end,
    Receiver = task.openSpeed(0, get_move_vel, kick_dir, _, 1, flag.dribble),
    match = "[R]"
},
["kick"] = {
    switch = function()
        local str = string.format("num %d move_vel %d kick_force %d dir %.4f rotVel %.4f velX %d velY %d ballVX %d ballVY %d time %.4f", player.num("Receiver"), move_vel, kick_force, player.dir("Receiver"), player.rawRotVel("Receiver"), player.vel("Receiver"):x(),player.vel("Receiver"):y(), ball.vel():x(), ball.vel():y(), os.clock()-time0)
        atest.h_addtofile(file_name, str)
        debugEngine:gui_debug_msg(player.pos("Receiver"), str, 3)
        if player.kickBall("Receiver") then
            kicked = true
        end
        if bufcnt(kicked, 70) then
            atest.h_addtofile(file_name, " ")
            kicked = false
            return "ymove"
        end
        -- if player.toBallDist("Receiver")>200 and not kicked then
        --     kicked = false
        --     return "ymove"
        -- end
    end,
    Receiver = task.openSpeed(0, get_move_vel, kick_dir, _, 1, flag.dribble + flag.force_kick, _, get_kick_force),
    match = "[R]"
},

["spin"] = {
    switch = function()
        if not log_created then
            atest.h_addtofile(file_name, "spin")
            log_created = true
        end
        if(bufcnt(player.toPointDist("Receiver", spin_point)<150, 100)) then
            if not failed then
                update_param_spin()
            else
                failed = false
            end
            return "rotate"
        end
    end,
    Receiver = task.fetchBall(spin_point, _, true),
    match = "[R]"
},
["rotate"] = {
    switch = function()
        if (bufcnt(not player.infraredOn("Receiver"), 3)) then
            failed = true
            return "spin"
        end
        if bufcnt(true, 100) then
            return "spinkick"
        end
    end,
    Receiver = task.openSpeed(0, 0, get_rot_vel, _, 0, flag.dribble),
    match = "[R]"
},
["spinkick"] = {
    switch = function()
        local k = 0
        if player.toBallDist("Receiver")>120 then
            k = 1
        end
        local infr = 0
        if player.infraredOn("Receiver") then
            infr = 1
        end
        local str = string.format("num %d rot_vel %d kick_force %d kicked %d infr %d real_rot_vel %.4f car_dir %.4f ballVX %d ballVY %d time %.4f", player.num("Receiver"), rot_vel, kick_force, k, infr, player.rotVel("Receiver"), player.dir("Receiver"), ball.vel():x(), ball.vel():y(), os.clock()-time0)
        atest.h_addtofile(file_name, str)
        debugEngine:gui_debug_msg(player.pos("Receiver"), str, 3)
        if player.toBallDist("Receiver")>120 then
            debugEngine:gui_debug_msg(player.pos("Receiver"), "###", 3)
        end
        if bufcnt(player.toBallDist("Receiver")>120, 70) then
            atest.h_addtofile(file_name, " ")
            return "spin"
        end
    end,
    Receiver = task.openSpeed(0, 0, get_rot_vel, _, 0, get_rot_flag, _, get_kick_force),
    match = "[R]"
},

name = "TestRegulationData",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}
