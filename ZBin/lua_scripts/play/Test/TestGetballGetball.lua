local passer_number = 14
local kicker_number = 15
local testPos  = {
	CGeoPoint:new_local(4550,0),
	CGeoPoint:new_local(2000,0),
	CGeoPoint:new_local(2000,2000),
	CGeoPoint:new_local(2000,-2000),
}

function CanPass()
	if player.dir(passer_number) - player.toPlayerDir(passer_number, kicker_number) > 0.5 then
		return false
	elseif player.dir(passer_number) - player.toPlayerDir(passer_number, kicker_number) < -0.5 then
		return false
	else
		return true
	end
end  

local getTarget = function()
	return function()
		return player.pos(kicker_number)
	end
end

local getFlag = function()
	return function()
		if CanPass() == true then
			return flag.kick
		else
			return flag.safe + flag.dribble + flag.rush
		end
	end
end

local getWaitPos = function()
	return function()
		if player.posY(passer_number)>0 then
			return testPos[3]
		else
			return testPos[4]
		end
	end
end

local getWaitDir = function()
	return function()
		return player.toBallDir(kicker_number)
	end
end

local switchrole = function()
	local num_dif = passer_number - kicker_number
	passer_number = passer_number - num_dif
	kicker_number = kicker_number + num_dif
end

local passer = function()
	return passer_number
end

local kicker = function()
	return kicker_number
end

function getPassVel()
    local vel = function ()
        if messi:needChip() then 
            return messi:passVel() * 1.3
        end

        return messi:passVel() * 0.8
    end
    return vel
end

local show_debug = function()
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,0),"e:"..player.dir(14),1)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,200),"f:"..player.dir(15),1)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,400),"e to:"..player.toPlayerDir(14, 15),1)
    debugEngine:gui_debug_msg(CGeoPoint:new_local(0,600),"f to:"..player.toPlayerDir(15, 14),1)
end

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
	switch = function()
		if player.toBallDist(passer_number) > player.toBallDist(kicker_number) then
			switchrole()
		end
		return "fetch"
	end,
	match = ""
},

["fetch"] = {
	switch = function()
		local dis1 = player.pos(passer_number):dist(testPos[3])
		local dis2 = player.pos(passer_number):dist(testPos[4])
		debugEngine:gui_debug_msg(CGeoPoint:new_local(0,2000),param.pitchLength)
		if bufcnt(dis1<200 or dis2 < 200, 40) then
			return "pass"
		end
	end,
	[passer] = task.fetchBall(getWaitPos(),_,true),
	[kicker] = task.goCmuRush(testPos[2],getWaitDir()),
	match = ""
},

["pass"] = {
	switch = function()
        show_debug()
		if player.kickBall(passer_number) then
			return "shoot"
		end
		if ball.inTheirPenaltyCheck(25)==true or ball.inFieldCheck(100)==false then
			debugEngine:gui_debug_msg(CGeoPoint:new_local(0,1000),"ball not reachable!")
			return "init"		
		end
	end,
-- zget(target, waitpos, p, f,freekickflag, precision)
	[passer] = task.zget(getTarget(),_,getPassVel(),getFlag(),_,1),
	[kicker] = task.goCmuRush(testPos[2],getWaitDir()),
	match = ""
},

["shoot"] = {
	switch = function()
        show_debug()
		if bufcnt(true, 100) then
			return "init"
		end
	end,
	[passer] = task.stop(),
	[kicker] = task.zget(),
	match = ""
},

name = "TestGetballGetball",
applicable ={
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}