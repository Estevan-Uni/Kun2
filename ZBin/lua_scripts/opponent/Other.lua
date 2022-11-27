gOppoConfig = {
	CornerKick  = {801,802,803,804,805},
	FrontKick   = {801,802,803,804,805},
	MiddleKick  = {"Ref_FrontKickV1901"},
	BackKick    = {801, 802},
	CenterKick  = function()
	    if ball.refPosX() > 0 * param.pitchLength then
	        return {"Ref_FrontKickV802"}
	    else
	        return {"Ref_FrontKickV1901"}
	    end
	end,
	KickOff     = "Ref_KickOff_11V11",

	CornerDef   = "Ref_CornerDef_11vs11",
	BackDef     = "Ref_CornerDef_11vs11",
	MiddleDef   = "Ref_CornerDef_11vs11",
	FrontDef    = "Ref_CornerDef_11vs11",
	KickOffDef  = "Ref_KickOffDef_11vs11",

	PenaltyKick = "Ref_PenaltyKick_11V11", --小点球
	-- PenaltyKick = "Ref_Big_PenaltyKick_8V8", --大点球
	-- PenaltyDef  = "Ref_Big_PenaltyDef_8V8", --大点球
	PenaltyDef = "Ref_PenaltyDef_11V11", --小点球

	NorPlay     = "NormalPlayMessi_11vs11",
	IfHalfField = false,
	USE_ZPASS = false
}
