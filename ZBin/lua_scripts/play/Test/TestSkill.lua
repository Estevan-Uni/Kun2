local TARGET_DIR_VALUE = math.pi/2
local TARGET_DIR = function()
  return TARGET_DIR_VALUE
end
gPlayTable.CreatePlay{

firstState = "init",
-- firstState = "chase",

["init"] = {
  switch = function()
    -- if player.kickBall('a') then
    --   return "chase"
    -- end
  end,
  a = task.zget(CGeoPoint:new_local(-1000,-2000),nil,3800,kickflag.kick),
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
  a = task.goSmooth(nil,TARGET_DIR),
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
