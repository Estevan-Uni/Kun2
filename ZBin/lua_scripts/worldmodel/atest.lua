module(..., package.seeall)

-- this file will use functions of other files in worldmodel
-- c_xxx for recognize conditions, return true or false
-- g_xxx for calculate the grade in certain scenes
-- h_xxx for other functions that may help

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