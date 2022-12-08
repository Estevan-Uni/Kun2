enemy.updateCorrectGoaliePos()
-- gCurrentPlay = gOppoConfig.PenaltyKick

-- zak modify 2022/12/8: choose penalty or shootout script automatically
if ball.posX() > 0 then
	gCurrentPlay = gOppoConfig.PenaltyKick
else
	gCurrentPlay = gOppoConfig.Shootout
end