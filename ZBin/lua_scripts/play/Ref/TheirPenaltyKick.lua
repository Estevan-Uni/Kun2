-- gCurrentPlay = gOppoConfig.PenaltyDef

-- zak modify 2022/12/8: choose between penalty and shootout automatically
if ball.posX() < 0 then
	gCurrentPlay = gOppoConfig.PenaltyDef
else
	gCurrentPlay = gOppoConfig.ShootoutDef
end