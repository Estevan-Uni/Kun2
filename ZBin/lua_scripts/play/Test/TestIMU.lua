local TEST_MODE = "goCmuRush"
-- local TEST_MODE = "circleMotion"

local TEST_SCENE = "turnOnly"
-- local TEST_SCENE = "moveAndTurn"
-- local TEST_SCENE = "lineMove"

local ROLE = "Kicker"
local TURN_STEP = math.pi / 2
local CONTINUOUS_TURN_STEP = math.pi / 180 * 0.1
local ARRIVE_ANGLE = math.pi / 180 * 5
local ARRIVE_DIST = 1000
local HOLD_COUNT = 30
local CIRCLE_RADIUS = 1000
local CIRCLE_STYLE = 5
local CIRCLE_LINE_STYLE = 3
local GOTO_FLAG = flag.use_dir
local CIRCLE_USE_DIR = 1

local LINE_TARGETS = {
  CGeoPoint:new_local(-2600, 2500),
  CGeoPoint:new_local(-1400, -2500)
}

local MOVE_TARGETS = {
  CGeoPoint:new_local(-2400, 900),
  CGeoPoint:new_local(-1600, 900),
  CGeoPoint:new_local(-1600, -900),
  CGeoPoint:new_local(-2400, -900)
}

local baseDir = nil
local basePos = nil
local continuousTurnAngle = 0

local function isCircleMode()
  return TEST_MODE == "circleMotion"
end

local function isMoveAndTurnScene()
  return TEST_SCENE == "moveAndTurn"
end

local function isLineMoveScene()
  return TEST_SCENE == "lineMove"
end

local function ensureBaseDir()
  if baseDir == nil then
    baseDir = player.dir(ROLE)
  end
end

local function ensureBasePos()
  if basePos == nil then
    basePos = player.pos(ROLE)
  end
end

local function ensureBase()
  ensureBaseDir()
  ensureBasePos()
end

local function targetDir(step)
  ensureBase()
  if TEST_SCENE == "turnOnly" then
    return Utils.Normalize(baseDir + continuousTurnAngle)
  end
  if isLineMoveScene() then
    return Utils.Normalize((LINE_TARGETS[((step - 1) % 2) + 1] - LINE_TARGETS[(step % 2) + 1]):dir())
  end
  return Utils.Normalize(baseDir + step * TURN_STEP)
end

local function updateContinuousTurn()
  if TEST_SCENE == "turnOnly" then
    continuousTurnAngle = Utils.Normalize(continuousTurnAngle + CONTINUOUS_TURN_STEP)
  end
end

local function currentPos()
  return player.pos(ROLE)
end

local function moveTarget(step)
  return MOVE_TARGETS[((step - 1) % #MOVE_TARGETS) + 1]
end

local function targetPos(step)
  if isLineMoveScene() then
    return LINE_TARGETS[((step - 1) % 2) + 1]
  end
  if isMoveAndTurnScene() then
    return moveTarget(step)
  end
  return currentPos()
end

local function circleCenter(step)
  local dir = targetDir(step)
  return targetPos(step) + Utils.Polar2Vector(CIRCLE_RADIUS, dir)
end

local function angleReached(step)
  return math.abs(Utils.Normalize(player.dir(ROLE) - targetDir(step))) < ARRIVE_ANGLE
end

local function targetReached(step)
  return bufcnt(player.pos(ROLE):dist(targetPos(step)) < ARRIVE_DIST, 100)
end

local function taskReached(step)
  if isMoveAndTurnScene() then
    return angleReached(step) and targetReached(step)
  end
  if isLineMoveScene() then
    return targetReached(step)
  end
  return angleReached(step)
end

local function showMode(step)
  local dir = targetDir(step)
  local pos = player.pos(ROLE)
  local target = targetPos(step)
  local center = circleCenter(step)
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 4200), "TestIMU: " .. TEST_MODE .. " / " .. TEST_SCENE)
  debugEngine:gui_debug_msg(CGeoPoint:new_local(-4500, 4000), string.format("target: %.2f", dir))
  debugEngine:gui_debug_line(pos, target, 2)
  debugEngine:gui_debug_line(target, target + Utils.Polar2Vector(800, dir), 1)
  debugEngine:gui_debug_x(target, 1)
  debugEngine:gui_debug_arc(center, CIRCLE_RADIUS, 0, 360)
end

local function rotateTask(step)
  if isCircleMode() then
    if isLineMoveScene() then
      return task.goCircleV2(function() return targetPos(step) end,
                             CIRCLE_RADIUS,
                             function() return targetDir(step) end,
                             CIRCLE_USE_DIR,
                             CIRCLE_LINE_STYLE)
    end
    return task.goCircleV2(function() return circleCenter(step) end,
                           CIRCLE_RADIUS,
                           function() return targetDir(step) end,
                           CIRCLE_USE_DIR,
                           CIRCLE_STYLE)
  end
  return task.goCmuRush(function() return targetPos(step) end,
                        function() return targetDir(step) end,
                        _,
                        GOTO_FLAG)
end

local function firstState()
  if isLineMoveScene() then
    return "lineMoveA"
  end
  return isMoveAndTurnScene() and "moveTurn90" or "continuousTurn"
end

gPlayTable.CreatePlay{

firstState = firstState(),

["continuousTurn"] = {
  switch = function()
    updateContinuousTurn()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["turn90"] = {
  switch = function()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(1),
  match = ""
},

["turn180"] = {
  switch = function()
    showMode(2)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(2),
  match = ""
},

["turn270"] = {
  switch = function()
    showMode(3)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(3),
  match = ""
},

["turn360"] = {
  switch = function()
    showMode(4)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if isLineMoveScene() then
      return "lineMoveA"
    end
    return "continuousTurn"
  end,
  Kicker = rotateTask(4),
  match = ""
},

["moveTurn90"] = {
  switch = function()
    showMode(1)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(1), HOLD_COUNT) then
      return "moveTurn180"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["moveTurn180"] = {
  switch = function()
    showMode(2)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(2), HOLD_COUNT) then
      return "moveTurn270"
    end
  end,
  Kicker = rotateTask(2),
  match = ""
},

["moveTurn270"] = {
  switch = function()
    showMode(3)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(3), HOLD_COUNT) then
      return "moveTurn360"
    end
  end,
  Kicker = rotateTask(3),
  match = ""
},

["moveTurn360"] = {
  switch = function()
    showMode(4)
    if isLineMoveScene() then
      return "lineMoveA"
    end
    if not isMoveAndTurnScene() then
      return "continuousTurn"
    end
    if bufcnt(taskReached(4), HOLD_COUNT) then
      return "moveTurn90"
    end
  end,
  Kicker = rotateTask(4),
  match = ""
},

["lineMoveA"] = {
  switch = function()
    showMode(1)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if TEST_SCENE == "turnOnly" then
      return "continuousTurn"
    end
    if bufcnt(taskReached(1), HOLD_COUNT) then
      return "lineMoveB"
    end
  end,
  Kicker = rotateTask(1),
  match = ""
},

["lineMoveB"] = {
  switch = function()
    showMode(2)
    if isMoveAndTurnScene() then
      return "moveTurn90"
    end
    if TEST_SCENE == "turnOnly" then
      return "continuousTurn"
    end
    if bufcnt(taskReached(2), HOLD_COUNT) then
      return "lineMoveA"
    end
  end,
  Kicker = rotateTask(2),
  match = ""
},

name = "TestIMU",
applicable ={
  exp = "a",
  a = true
},
attribute = "attack",
timeout = 99999
}
