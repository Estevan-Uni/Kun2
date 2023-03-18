local ZPos  = {
    CGeoPoint:new_local(2000,1500),
    CGeoPoint:new_local(2000,0),
    CGeoPoint:new_local(2000,-1500),
    CGeoPoint:new_local(666,-750),
    CGeoPoint:new_local(-666,750),
    CGeoPoint:new_local(-2000,1500),
    CGeoPoint:new_local(-2000,0),
    CGeoPoint:new_local(-2000,-1500)
}

local JPos  = {
    CGeoPoint:new_local(1600,-1000),
    CGeoPoint:new_local(800,-1000),
    CGeoPoint:new_local(0,-1000),
    CGeoPoint:new_local(-800,-1000),
    CGeoPoint:new_local(1600,1000),
    CGeoPoint:new_local(2200,0),
    CGeoPoint:new_local(1600,-1000),
    CGeoPoint:new_local(800,-1000)
}

local UPos  = {
    CGeoPoint:new_local(1000,-1500),
    CGeoPoint:new_local(0,-1500),
    CGeoPoint:new_local(-1000,-1300),
    CGeoPoint:new_local(-2000,-500),
    CGeoPoint:new_local(2000,-500),
    CGeoPoint:new_local(1000,-1300),
    CGeoPoint:new_local(0,-1500),
    CGeoPoint:new_local(-1000,-1500)
}

local delay = 500

gPlayTable.CreatePlay{

firstState = "init",

["init"] = {
  switch = function()
  	if IS_YELLOW then
  		return "ZYellow"
  	else
  		return "ZBlue"
  	end
  end,
  Leader = task.goCmuRush(ZPos[1],_,_,flag.allow_dss),
  Assister = task.goCmuRush(ZPos[2],_,_,flag.allow_dss),
  Special = task.goCmuRush(ZPos[3],_,_,flag.allow_dss),
  Defender = task.goCmuRush(ZPos[4],_,_,flag.allow_dss),
  match = "{LASD}"
},

["ZBlue"] = {
  switch = function()
    if bufcnt(1, delay) then
      return "JBlue"
    end
  end,
  Leader = task.goCmuRush(ZPos[1],_,_,flag.allow_dss),
  Assister = task.goCmuRush(ZPos[2],_,_,flag.allow_dss),
  Special = task.goCmuRush(ZPos[3],_,_,flag.allow_dss),
  Defender = task.goCmuRush(ZPos[4],_,_,flag.allow_dss),
  match = "{LASD}"
},

["ZYellow"] = {
  switch = function()
  if bufcnt(1, delay) then
      return "JYellow"
    end
  end,
  Leader = task.goCmuRush(ZPos[1],_,_,flag.allow_dss),
  Assister = task.goCmuRush(ZPos[2],_,_,flag.allow_dss),
  Special = task.goCmuRush(ZPos[3],_,_,flag.allow_dss),
  Defender = task.goCmuRush(ZPos[4],_,_,flag.allow_dss),
  match = "{LASD}"
},

["JBlue"] = {
  switch = function()
  if bufcnt(1, delay) then
      return "UBlue"
    end
  end,
  Leader = task.goCmuRush(JPos[1],_,_,flag.allow_dss),
  Assister = task.goCmuRush(JPos[2],_,_,flag.allow_dss),
  Special = task.goCmuRush(JPos[3],_,_,flag.allow_dss),
  Defender = task.goCmuRush(JPos[4],_,_,flag.allow_dss),
  match = "{LASD}"
},

["JYellow"] = {
  switch = function()
  if bufcnt(1, delay) then
      return "UYellow"
    end
  end,
  Leader = task.goCmuRush(JPos[5],_,_,flag.allow_dss),
  Assister = task.goCmuRush(JPos[6],_,_,flag.allow_dss),
  Special = task.goCmuRush(JPos[7],_,_,flag.allow_dss),
  Defender = task.goCmuRush(JPos[8],_,_,flag.allow_dss),
  match = "{LASD}"
},

["UBlue"] = {
  switch = function()
  if bufcnt(1, delay) then
      return "ZBlue"
    end
  end,
  Leader = task.goCmuRush(UPos[1],_,_,flag.allow_dss),
  Assister = task.goCmuRush(UPos[2],_,_,flag.allow_dss),
  Special = task.goCmuRush(UPos[3],_,_,flag.allow_dss),
  Defender = task.goCmuRush(UPos[4],_,_,flag.allow_dss),
  match = "{LASD}"
},

["UYellow"] = {
  switch = function()
  if bufcnt(1, delay) then
      return "ZYellow"
    end
  end,
  Leader = task.goCmuRush(UPos[5],_,_,flag.allow_dss),
  Assister = task.goCmuRush(UPos[6],_,_,flag.allow_dss),
  Special = task.goCmuRush(UPos[7],_,_,flag.allow_dss),
  Defender = task.goCmuRush(UPos[8],_,_,flag.allow_dss),
  match = "{LASD}"
},



name = "zju",
applicable ={
    exp = "a",
    a = true
},
attribute = "attack",
timeout = 99999
}