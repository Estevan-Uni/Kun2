function SmoothGoto(task)
    local ipos = task.pos or CGeoPoint:new_local(0,0)
    local idir = task.dir or 0
    local ivel = task.vel or CVector:new_local(0,0)
	execute = function(runner)
		if type(ipos) == "function" then
			mpos = ipos()
        else
            mpos = ipos
        end
		if type(idir) == "function" then
			mdir = idir()
        else
            mdir = idir
        end
        if type(ivel) == "function" then
			mvel = ivel()
        else
            mvel = ivel
        end

		return CSmoothGoto(runner,mpos:x(),mpos:y(),mdir,mvel:x(),mvel:y())
	end

	matchPos = function()
		-- if type(task.pos) == "function" then
		-- 	mpos = task.pos()
		-- else
		-- 	mpos = task.pos
		-- end
		return CGeoPoint:new_local(0,0)
	end

	return execute, matchPos
end

gSkillTable.CreateSkill{
	name = "SmoothGoto",
	execute = function (self)
		print("This is in skill"..self.name)
	end
}