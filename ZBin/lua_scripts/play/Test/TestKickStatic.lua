-- 测试分档：下发力度和目标接球点的映射是否合适
local isChip = true -- 测试平射or挑射
local power = 5 * (10  +1 +1 +1  +1  +1  +1 +1  +1 +1  +1  +1  +1    ) -- 测试力度，无分档处理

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
        Leader = task.openSpeed(0,0,0,0,0,function ()
            return flag.dribble
        end,_,_),
        match = "(L)"
    },
    ["kick"] = {
        switch = function ()
            if player.kickBall("Leader") then
                return "stop"
            end
        end,
        Leader = task.openSpeed(0,0,0,0,0,function ()
            return kickFlag
        end,_,power),
        match = "{L}"
    },
    ["stop"] = {
        switch = function ()
            
        end,
        Leader = task.stop(),
        match = "{L}"
    },
    name = "TestKickStatic",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}