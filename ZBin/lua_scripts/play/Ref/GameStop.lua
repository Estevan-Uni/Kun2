-- if ball.refPosX() < -param.pitchLength/3 and math.abs(ball.refPosY()) > param.pitchWidth/3 then
-- 	gCurrentPlay = "Ref_Stop4CornerDef"
-- elseif ball.refPosX() > param.pitchLength/3 and math.abs(ball.refPosY()) > param.pitchWidth/3 then
-- 	gCurrentPlay = "Ref_Stop4CornerKick"
-- else
-- 	gCurrentPlay = "Ref_StopV2"
-- end

if CHALLENGE_WIND then
    gCurrentPlay = "TestStopCar"
else
    gCurrentPlay = "Ref_StopZMarking_8vs8"
end