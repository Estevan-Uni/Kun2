function SmoothGoto(task)
    local idir = task.dir or 0
	local ikp = task.kp or 0.0
	local iflag = task.kick_flag or 0
	execute = function(runner)
		if type(ikp) == "function" then
			kp = ikp()
        else
            kp = ikp
        end
		if type(idir) == "function" then
			mdir = idir()
        else
            mdir = idir
        end
		if type(iflag) == "function" then
			kick_flag = iflag()
		else
			kick_flag = iflag
		end

		return CSmoothGoto(runner,mdir,kp,kick_flag)
	end

	matchPos = function()
		-- if type(task.pos) == "function" then
		-- 	mpos = task.pos()
		-- else
		-- 	mpos = task.pos
		-- end
		return ball.pos()
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "SmoothGoto",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}