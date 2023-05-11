local DSS_FLAG = flag.allow_dss + flag.dodge_ball

local linePos = function(num)
    return CGeoPoint:new_local(-param.pitchLength/2 - 100, -param.pitchWidth / 2 + (num - 1) * 300)
end

gPlayTable.CreatePlay{

firstState = "Prepare",

["Prepare"] = {
    switch = function ()
        if cond.isNormalStart() then
            return "Defend"
        end
    end,
    Leader   = task.goCmuRush(linePos(0), _, _, DSS_FLAG),
	Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.goCmuRush(CGeoPoint:new_local(-param.pitchLength/2, 0), _, _),
    match    = "{LRAFMCTBSD}"
},

["Defend"] = {
    switch = function ()
        if bufcnt(skillUtils:getOurBestInterTime() < skillUtils:getTheirBestInterTime(), 20) or
            ball.posX() < -param.pitchLength / 6 then
            return "ComeOut"
        end
    end,
    Leader   = task.goCmuRush(linePos(0), _, _, DSS_FLAG),
	Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.zgoalie(),
    match    = "{LRAFMCTBSD}"
},

["ComeOut"] = {
    switch = function ()
        if bufcnt(skillUtils:getOurBestInterTime() > skillUtils:getTheirBestInterTime(), 50) then
            return "Defend"
        end
    end,
    Leader   = task.goCmuRush(linePos(0), _, _, DSS_FLAG),
	Receiver = task.goCmuRush(linePos(1), _, _, DSS_FLAG),
	Assister = task.goCmuRush(linePos(2), _, _, DSS_FLAG),
	Fronter  = task.goCmuRush(linePos(3), _, _, DSS_FLAG),
	Middle   = task.goCmuRush(linePos(4), _, _, DSS_FLAG),
	Center   = task.goCmuRush(linePos(5), _, _, DSS_FLAG),
	Tier     = task.goCmuRush(linePos(6), _, _, DSS_FLAG),
	Breaker  = task.goCmuRush(linePos(7), _, _, DSS_FLAG),
	Special  = task.goCmuRush(linePos(8), _, _, DSS_FLAG),
	Defender = task.goCmuRush(linePos(9), _, _, DSS_FLAG),
	Goalie   = task.zget(),
    match    = "{LRAFMCTBSD}"
},

name = "Ref_PenaltyDef",
applicable = {
	exp = "a",
	a = true
},
attribute = "attack",
timeout = 99999
}