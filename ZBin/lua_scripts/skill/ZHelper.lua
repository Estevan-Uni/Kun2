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
