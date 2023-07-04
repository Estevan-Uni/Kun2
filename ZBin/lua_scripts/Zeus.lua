package.path = package.path .. ";./lua_scripts/skill/?.lua"
package.path = package.path .. ";./lua_scripts/play/?.lua"
package.path = package.path .. ";./lua_scripts/worldmodel/?.lua"
package.path = package.path .. ";./lua_scripts/utils/?.lua"
package.path = package.path .. ";./lua_scripts/opponent/?.lua"

ranStr=tostring(os.time()):reverse():sub(1, 3)
math.randomseed(ranStr)
math.random(1,10)

--print("RanSeed:"..ranStr)
require(OPPONENT_NAME)
require("Skill")
require("Play")
require("cond")
require("pos")
require("dir")
require("flag")
require("kickflag")
require("param")
require("player")
require("ball")
require("enemy")
require("pre")
require("kp")
require("cp")
require("task")
require("taskmore")
require("kick")
require("bit")
require("bufcnt")
require("learn")
require("file")
require("score")
require("atest")
--require("combo")

for _, value in ipairs(gSkill) do
	local filename = "./lua_scripts/skill/"..value..".lua"
	dofile(filename)
end

for _, value in ipairs(gPlay) do
	local filename = "./lua_scripts/play/"..value..".lua"
	dofile(filename)
end

if gRoleFixNum["Goalie"] ~= nil and gRoleFixNum["Goalie"][1] ~= nil then
	messi:setKeeper(gRoleFixNum["Goalie"][1])
end

if USE_AUTO_TEST then
	if IS_YELLOW then
		for _, value in ipairs(gSelfTunningTable.yellow) do
			selfTunning:setTunningParam(value[1],value[2],value[3],value[4])
		end
		selfTunning:initiate(AUTO_TEST_Y)
	else
		for _, value in ipairs(gSelfTunningTable.blue) do
			selfTunning:setTunningParam(value[1],value[2],value[3],value[4])
		end
	selfTunning:initiate(AUTO_TEST_B)
	end
end
