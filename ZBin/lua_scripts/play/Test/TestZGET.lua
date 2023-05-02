---- test intercept 
-- start_pos = CGeoPoint:new_local(-3000,2000)
-- start_pos2 = start_pos + CVector(0,-1500)
-- shoot_target = CGeoPoint:new_local(3000,-2000)
-- shoot_vel = 2500

---- test touch
local start_pos = CGeoPoint:new_local(3000,-2100)
local start_pos2 = CGeoPoint:new_local(2600,0)
local shoot_target = start_pos2
local shoot_vel = 2600

---
local fetchTask = taskmore.FETCH(start_pos)

shoot_flag = flag.dribble + flag.safe + flag.rush + flag.kick
gPlayTable.CreatePlay{

-- firstState = "testparam",
firstState = "init",

["init"] = {
  switch = function()
    if fetchTask.finish() then
      return "kick"
    end
  end,
  a = fetchTask.task,
  b = task.goCmuRush(start_pos2),
  match = "(ba)"
},

["kick"] = {
  switch = function()
    if player.kickBall("a") then
      return "test"
    end
  end,
  a = task.zget(shoot_target,_,shoot_vel,shoot_flag),
  b = task.continue(),
  match = "{}"
},
['fix'] = {
  switch = function()
    if bufcnt(true,10) then
      return "test"
    end
  end,
  a = task.stop(),
  b = task.continue(),
  match = "{}"
},

["test"] = {
  switch = function()
  end,
  a = task.stop(),
  b = task.zget(_,_,4000,shoot_flag),
  match = "{}"
},

['testparam'] = {
  switch = function()
    for i = 0, param.maxPlayer - 1 do
      if player.valid(i) then
        debugEngine:gui_debug_msg(CGeoPoint:new_local(1500,i*100),"dist(robot2ball) : " .. (player.pos(i)-ball.pos()):mod())
      end
    end
  end,
  match = ""
},

name = "TestZGET",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
