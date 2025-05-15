-- 测试前打开zbreak的testMode，防止踢球，测试完后关闭
testPos = {
    CGeoPoint:new_local(3000,-400),
    CGeoPoint:new_local(-4500,3000)
}
local dis = 500
local pi = 3.14

local function targetPos()
    x = math.random() *6.28 - pi
    y = math.random() *6.28 - pi
    local gPos = function ()
        return CGeoPoint:new_local(player.posX("Leader")+dis*math.cos(player.dir("Leader")+x),player.posY("Leader")+dis*math.sin(player.dir("Leader")+y))
    end
    return gPos
end

-- local function targetPos()
--     return CGeoPoint:new_local(6000,0)
-- end
    
gPlayTable.CreatePlay{

    firstState = "init",

    ["init"] = {
        switch = function()
            -- local dis = ball.pos("Leader"):dist(testPos[1])
            if bufcnt(1, 600) then
            -- if bufcnt(dis<200, 40) then
                return "break"
            end
        end,
        Leader = task.fetchBall(testPos[1],_,true),
        -- leader = task.goCmuRush(testPos[1],player.toBallDir,_,DSS),
        match = "{L}"
    },

    ["break"] = {
        switch = function()
            if bufcnt(true, 4000) then
                return "break"
            end
        end,
        Leader = task.zbreak(targetPos(), 1000, _, flag.kick),
        match = "{L}"
    },


name = "TestBreak",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}