testPos = {
    CGeoPoint:new_local(-2700,2000),
    CGeoPoint:new_local(-4500,3000)
}
local dis = 200
local pi = 3.14

-- local targetPos = function ()
--     return CGeoPoint:new_local(ball.posX()+dis*math.cos(0*pi/180),ball.posY()+dis*math.sin(0*pi/180))
-- end

local function targetPos()
    local gPos = function ()
        return CGeoPoint:new_local(player.posX("Leader")+dis*math.cos(player.dir("Leader")+pi),player.posY("Leader")+dis*math.sin(player.dir("Leader")+pi))
    end
    return gPos
end


gPlayTable.CreatePlay{

    firstState = "init",

    ["init"] = {
        switch = function()
            local dis = ball.pos("Leader"):dist(testPos[1])
            if bufcnt(dis<200, 40) then
                return "break"
            end
        end,
        Leader = task.fetchBall(testPos[1],_,true),
        match = "{L}"
    },

    ["break"] = {
        switch = function()
            -- debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500,-1400), string.format("leader: %d,receiver: %d", player.num("Leader"), player.num("Receiver")))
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