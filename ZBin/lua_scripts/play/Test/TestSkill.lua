local TARGET_DIR_VALUE = math.pi/2
local TARGET_DIR = function()
  return TARGET_DIR_VALUE
end
local startPos = CGeoPoint:new_local(-5000, -3000)
local playerPos = CGeoPoint:new_local(0, -3000)
gPlayTable.CreatePlay{

firstState = IS_YELLOW and "chase" or "init",
-- firstState = "chase",

["init"] = {
  switch = function()
    -- if player.kickBall('a') then
    --   return "chase"
    -- end
  end,
  -- a = task.zget(CGeoPoint:new_local(-1000,-2000),nil,3800,kickflag.kick),
  a = task.zbreak(CGeoPoint:new_local(param.pitchLength/2.0,0), 0),
  match = "[a]"
},
["chase"] = {
  switch = function()
    -- if ball.posX() > 2000 then
    --   TARGET_DIR_VALUE = math.pi
    -- end
    -- if ball.posX() < -2000 then
    --   TARGET_DIR_VALUE = 0
    -- end
  end,
  a = task.zget(CGeoPoint:new_local(param.pitchLength/2.0,0), _, _, flag.kick),
  match = "(a)"
},

name = "TestSkill",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
