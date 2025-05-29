-- 测试分档：下发力度和目标接球点的映射是否合适
local isChip = false -- 测试平射or挑射
local fixPos = false -- Leader每次都回到起始点
local kickPos = CGeoPoint:new_local(-2000, 0)
local receivePos = kickPos + CVector:new_local(5000, 0)
local isShoot = false -- 是否测试射门速度


local kickFlag = flag.kick
if isChip then
    kickFlag = kickFlag + flag.chip
end
local vel = 0

gPlayTable.CreatePlay{
    firstState = isShoot and "fetch" or "init",
    ["init"] = {
        switch = function ()
            if bufcnt(player.toTargetDist("Receiver") < 200 and kickPos:dist(ball.pos()) < 200, 10) then
                return "kick"
            end
        end,
        Leader = task.fetchBall(kickPos,_,true),
        Receiver = task.goCmuRush(receivePos, player.toBallDir, _, flag.allow_dss),
        match = "{LR}"
    },
    ["kick"] = {
        switch = function ()
            vel = isChip and ballmodel:chipPassVel(ball.pos(), fixPos and receivePos or player.pos("Receiver")) or ballmodel:flatPassVel(ball.pos(), fixPos and receivePos or player.pos("Receiver"), player.pos("Receiver"), player.vel("Receiver"))
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 1000), "power: "..vel, 3)
            if player.kickBall("Leader") then
                return "getball"
            end
        end,
        Leader = task.zget(function ()
            return player.pos("Receiver")
        end, _, function ()
            return vel
        end, kickFlag),
        Receiver = task.stop(),
        match = "{LR}"
    },
    ["getball"] = {
        switch = function ()
            vel = isChip and ballmodel:chipPassVel(ball.pos(), fixPos and kickPos or player.pos("Leader")) or ballmodel:flatPassVel(ball.pos(), fixPos and kickPos or player.pos("Leader"), player.pos("Leader"), player.vel("Leader"))
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 1000), "power: "..vel, 3)
            if player.kickBall("Receiver") then
                if fixPos then
                    return "init"
                else
                    return "kick"
                end
            end
        end,
        Leader = task.stop(),
        Receiver = task.zget(function ()
            return player.pos("Leader")
        end, _, function ()
            return vel
        end, kickFlag),
        match = "{LR}"
    },


    ["fetch"] = {
        switch = function ()
            if bufcnt(kickPos:dist(ball.pos()) < 200, 10) then
                return "shoot"
            end
        end,
        Leader = task.fetchBall(kickPos,_,true),
        match = "{L}"
    },
    ["shoot"] = {
        switch = function ()
            vel =  CGetSettings("Shoot/FlatKickMax","Int")
            debugEngine:gui_debug_msg(CGeoPoint:new_local(-3000, 1000), "power: "..vel, 3)
            if player.kickBall("Leader") then
                return "stop"
            end
        end,
        Leader = task.zget(receivePos, _, function ()
            return vel
        end, flag.kick),
        match = "{L}"
    },
    ["stop"] = {
        switch = function ()
        end,
        Leader = task.stop(),
        match = "{L}"
    },

    name = "TestLevelofkick",
    applicable ={
        exp = "a",
        a = true,
    },
    attribute = "attack",
    timeout = 99999
}