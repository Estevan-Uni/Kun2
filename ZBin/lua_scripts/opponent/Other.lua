gOppoConfig = {
	CornerKick  = {801,802,803,804,805},      --{"TestDynamicKickPickVersion"},
	FrontKick   = {801,802,803,804,805},
	MiddleKick  = {"Ref_FrontKickV1901"}, --{"Ref_FrontKickV804"},
	BackKick    = {801, 802},
	CenterKick  = function()
	    if ball.refPosX() > 0 * param.pitchLength then
	        return {"Ref_FrontKickV802"}
	    else
	        return {"Ref_FrontKickV1901"}
	    end
	end,
	KickOff     = "Ref_KickOffV801",    --V1挑门

	CornerDef   = "Ref_CornerDef_8vs8",   -- V1防头球 V2全盯人
	BackDef     = "Ref_BackDefV1_8vs8",
	MiddleDef   = "Ref_MiddleDef_8vs8",
	FrontDef    = "Ref_FrontDef_8vs8",
	KickOffDef  = "Ref_KickOffDef_8vs8",

	PenaltyKick = "Ref_PenaltyKickV3_8V8", --小点球
	-- PenaltyKick = "Ref_Big_PenaltyKick_8V8", --大点球
	-- PenaltyDef  = "Ref_Big_PenaltyDef_8V8", --大点球
	PenaltyDef = "Ref_PenaltyDefV1_8V8", --小点球

	NorPlay     = "NormalPlayMessi_8vs8",
	IfHalfField = false,
	USE_ZPASS = false
}
