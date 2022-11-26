local ORIGIN = CGeoPoint:new_local(0, 0)
local TARGET = CGeoPoint:new_local(600, 0)
local POS = CGeoPoint:new_local(300, 170)
-- local TEST_POS = {
--   CGeoPoint:new_local(-100, -100),
--   CGeoPoint:new_local(100, -100),
--   CGeoPoint:new_local(0, 100),
-- }

local USE_ZPASS = gOppoConfig.USE_ZPASS

gPlayTable.CreatePlay{

firstState = "run1_blue",

["run1_blue"] = {
  switch = function()
  end,
  a = task.zhelper(),
  -- a = task.goSimplePos(pos.theirBestPlayer()),
  match = "[a]"
},

name = "TestSkill",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
