module(..., package.seeall)

-- this file will use functions of other files in worldmodel
-- c_xxx for recognize conditions, return true or false
-- g_xxx for calculate the grade in certain scenes
-- h_xxx for other functions that may help

--[[
now in autest.pkg:
    bool C_LeaderHaveFrare();
    void set_flag(int num, bool value);
    void set_int(int num, int value);
    void set_double(int num, double value);
    bool get_flag(int num);
    int get_int(int num);
    double get_double(int num);
    void H_Send_String(char* str);
    void H_Switch_SIDE();
--]]

function c_havefrare()
    exist_nums = {}
	for i=0,param.maxPlayer-1 do
		if player.valid(i) then
			table.insert(exist_nums,i)
		end
	end
	if table.getn(exist_nums) <= 0 then
		print("Error : no robots in field?")
        return 0
	end
    for _,num in pairs(exist_nums) do
        if player.infraredOn(num) then
            return true
        end
    end
    return false
end

function c_LeaderHaveFrare()
    return autest:C_LeaderHaveFrare()
end

function h_addtopath(PATH, str)
    local file = assert(io.open(PATH, 'a'), 'Error loading file')
    file:write(str.."\n")
    file:close()
end

function h_addtofile(NAME, str)
    h_addtopath('./lua_scripts/atest_results/'..NAME, str)
end

function h_reset(NAME, str)
    local name = gCurrentPlay
    local play = gPlayTable[name]
    if play.evaluateFunction ~= nil then
        selfTunning:setScore(play.evaluateFunction())
    else
        selfTunning:setScore(-9999)
    end
    print("doing reset...")
    autest:H_Send_String("RESET")
    os.execute("sleep 3")
    print("done reset...")
end

function h_tabletostring(tbl)
    local sorted_keys = {}
    res = ""
    for k, v in pairs(tbl) do
        table.insert(sorted_keys, k)
    end
    table.sort(sorted_keys)
    for i, k in ipairs(sorted_keys) do
        res = res .. k .. " " .. tbl[k] .. " "
    end
    return res
end

function y_or_b()
    if IS_YELLOW then
        return "[YELLOW]"
    else
        return "[BLUE]"
    end
end