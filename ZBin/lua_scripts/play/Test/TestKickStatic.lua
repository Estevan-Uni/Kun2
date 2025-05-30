-- 测试分档：下发力度和目标接球点的映射是否合适
local isChip = true -- 测试平射or挑射
local power = 110 -- 测试力度，无分档处理

local kickFlag = flag.kick + flag.dribble
if isChip then
    kickFlag = kickFlag + flag.chip
end

gPlayTable.CreatePlay{
    firstState = "dribble",
    ["dribble"] = {
        switch = function ()
            if bufcnt(true,90) then
                return "kick"
            end
        end,
        Kicker = task.openSpeed(0,0,0,0,0,function ()
            return flag.dribble
        end,_,_),
        match = ""
    },
    ["kick"] = {
        switch = function ()
            if player.kickBall("Kicker") then
                return "stop"
            end
        end,
        Kicker = task.openSpeed(0,0,0,0,0,function ()
            return kickFlag
        end,_,power),
        match = ""
    },
    ["stop"] = {
        switch = function ()
            
        end,
        Kicker = task.stop(),
        match = ""
    },
    name = "TestKickStatic",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}