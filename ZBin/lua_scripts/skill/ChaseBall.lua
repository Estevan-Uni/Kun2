function ChaseBall(task)
	local mpos
	local angle
	local flag
	matchPos = function()
		if type(task.pos) == "function" then
			mpos = task.pos()
		else
			mpos = task.pos
		end
		return mpos
	end
	execute = function(runner)
		if type(task.pos) == "function" then
			mpos = task.pos()
		else
			mpos = task.pos
		end

		if type(task.angle) == "function" then
			angle = task.angle()
		else
			angle = task.angle
		end

		if type(task.flag) == "function" then
			flag = task.flag()
		else
			flag = task.flag
		end
		
		return CChaseBall(runner, mpos:x(), mpos:y(), angle, flag)
	end

	return execute, matchPos
end
gSkillTable.CreateSkill{
	name = "ChaseBall",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}