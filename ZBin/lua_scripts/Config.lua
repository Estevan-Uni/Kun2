IS_TEST_MODE = CGetSettings("ZAlert/IsTestMode","Bool")
IS_SIMULATION = CGetIsSimulation()
USE_SWITCH = false
USE_AUTO_REFEREE = false
OPPONENT_NAME = "Other"
SAO_ACTION = CGetSettings("Alert/SaoAction","Int")
IS_YELLOW = CGetSettings("ZAlert/IsYellow","Bool")
IS_RIGHT = CGetSettings("ZAlert/IsRight", "Bool")
DEBUG_MATCH = CGetSettings("Debug/RoleMatch","Bool")
gStateFileNameString = string.format(os.date("%Y%m%d%H%M"))

-- gTestPlay = "TestRectangle"
--gTestPlay = "TestNewMessi"
<<<<<<< HEAD
gTestPlay = "TestFlatBallOut"
-- gTestPlay = "TestForFrictionAuto"

gRoleFixNum = {
        ["Kicker"]   = {14},
        ["Goalie"]   = {4},
        ["Tier"] = {1},
=======
-- gTestPlay = "TestNewMessiAndZattackNew"
gTestPlay = "TestVecControl"

gRoleFixNum = {
        ["Kicker"]   = {},
        ["Goalie"]   = {10},
        ["Tier"] = {4},
>>>>>>> a3f5356849b37935f9ca187bd549bd2c4df75f66
        -- ["Receiver"] = {} match before rolematch in messi by wangzai
}

-- 用来进行定位球的保持
-- 在考虑智能性时用table来进行配置，用于OurIndirectKick
gOurIndirectTable = {
        -- 在OurIndirectKick控制脚本中可以进行改变的值
        -- 上一次定位球的Cycle
        lastRefCycle = 0,
        -- 通过换人区的车号 added by zak
        rotationNum = 0
}

-- moved all tables to tactic.lua
