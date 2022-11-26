local function PriToNum(str)
	local num
	if str == "Zero" then
		num = 0
	elseif str == "First" then
		num = 1
	elseif str == "Second" then
		num = 2
	elseif str == "Third" then
		num = 3
	elseif str == "Fourth" then
		num = 4
	elseif str == "Fifth" then
		num = 5
	elseif str == "Sixth" then
		num = 6
	elseif str == "Seventh" then
		num = 7
	else
		print("Error Priority in ZMarking Skill!!!!!")
	end

	return num
end

function ZHelper(task)
    execute = function(runner)
        return CZHelper(runner)
    end

    matchPos = function()
        return ball.pos()
    end

    return execute, matchPos
end

gSkillTable.CreateSkill{
    name = "ZHelper",
    execute = function (self)
        print("This is in skill"..self.name)
    end
}
