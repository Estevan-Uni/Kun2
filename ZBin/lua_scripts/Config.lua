IS_TEST_MODE = false
IS_SIMULATION = CGetIsSimulation()
USE_SWITCH = false
USE_AUTO_REFEREE = false
OPPONENT_NAME = "Other"
SAO_ACTION = CGetSettings("Alert/SaoAction","Int")
IS_YELLOW = CGetSettings("ZAlert/IsYellow","Bool")
IS_RIGHT = CGetSettings("ZAlert/IsRight", "Bool")
DEBUG_MATCH = CGetSettings("Debug/RoleMatch","Bool")
gStateFileNameString = string.format(os.date("%Y%m%d%H%M"))
USE_AUTO_TEST = false

gTestPlay = "TestRegulationData"

AUTO_TEST_B = "TestMoveAuto"
AUTO_TEST_Y = "TestMove"

gSelfTunningTable = {
        blue = {
                -- {name, defaultvalue, lowerlimit, upperlimit}
                {"x",2000,2000,4500},
                {"y",1500,-1500,1500}
        },
        yellow = {
                {"MIN_DIST_TO_TEAMMATE",223,180,270}
        }
}

gRoleFixNum = {
        -- ["Kicker"]   = {15},
        ["Goalie"]   = {15},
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

-- used for test 
-- (USE_AUTO_TEST = true) to enter, else false
------------------------------------------------------------

--读全部
function load(fileName)
        assert(type(fileName) == 'string', 'Parameter "fileName" must be a string.');
        local file = assert(io.open(fileName, 'r'), 'Error loading file : ' .. fileName);
        local data = {};
        local section;
        for line in file:lines() do
            local tempSection = line:match('^%[([^%[%]]+)%]$');
            if(tempSection)then
                section = tonumber(tempSection) and tonumber(tempSection) or tempSection;
                data[section] = data[section] or {};
            end
            local param, value = line:match('^([%w|_]+)%s-=%s-(.+)$');
            if(param and value ~= nil)then
                value = string.gsub(value, '^%s*(.-)%s*$', '%1')
                if(tonumber(value))then
                    value = tonumber(value);
                elseif(value == 'true')then
                    value = true;
                elseif(value == 'false')then
                    value = false;
                end
                if(tonumber(param))then
                    param = tonumber(param);
                end
                data[section][param] = value;
            end
        end
        file:close();
        return data;
    end
--写全部
function save(fileName, data)
        assert(type(fileName) == 'string', 'Parameter "fileName" must be a string.');
        assert(type(data) == 'table', 'Parameter "data" must be a table.');
        local file = assert(io.open(fileName, 'w+b'), 'Error loading file :' .. fileName);
        local contents = '';
        for section, param in pairs(data) do
                contents = contents .. ('[%s]\n'):format(section);
                for key, value in pairs(param) do
                        contents = contents .. ('%s=%s\n'):format(key, tostring(value));
                end
                contents = contents .. '\n';
        end
        file:write(contents);
        file:close();
    end
--读单条
function ReadIni(IniPath,Section,Key)
        local data=load(IniPath)
        return data[Section][Key]
end
--写单条
function WriteIni(IniPath,Section,Key,Value)
        local data=load(IniPath)
        data[Section][Key]=Value
        save(IniPath, data)
end
    
local function tableContains(tbl, element)
        for _, v in ipairs(tbl) do
                if (rawequal(v, element)) then
                        return true;
                end
        end
        return false;
end

function try(func)
        local success, result = pcall(func)
        if success then
            return result
        else
            return nil, result -- return nil and error message
        end
    end

if USE_AUTO_TEST then
        -- print(IS_YELLOW)
        autest:H_Switch_SIDE()
        -- IS_YELLOW = CGetSettings("ZAlert/IsYellow","Bool")
        -- IS_RIGHT = CGetSettings("ZAlert/IsRight", "Bool")
        table.insert(gTestPlayTable, "Test/".."AUTO_TEST_B")
        table.insert(gTestPlayTable, "Test/".."AUTO_TEST_Y")
        gTestPlay = IS_YELLOW and "AUTO_TEST_Y" or "AUTO_TEST_B"


        -- local data = load('./lua_scripts/chenv.ini')
        -- local get_yellow_play = data.MAIN.yellow
        -- local get_blue_play = data.MAIN.blue
        -- if not tableContains(gTestPlayTable, "Test/"..get_yellow_play) then
        --         table.insert(gTestPlayTable, "Test/"..get_yellow_play)
        -- end
        -- if not tableContains(gTestPlayTable, "Test/"..get_blue_play) then
        --         table.insert(gTestPlayTable, "Test/"..get_blue_play)
        -- end
        -- gTestPlay = IS_YELLOW and get_yellow_play or get_blue_play
        
end

