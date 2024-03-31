#include "Global.h"

CVisionModule*   vision;
CKickStatus*    kickStatus;
CDribbleStatus* dribbleStatus;
CGDebugEngine*  debugEngine;
CWorldModel*	world;
CKickDirection* kickDirection;
CGuardPos* guardpos;
CGuardPosV2* guardposV2;
SkillUtils* skillUtils;
//CBestPlayer* bestPlayer;
CDefenceInfo* defenceInfo;
//CChipBallJudge* chipBallJudge;
//CSupportPos* supportPos;
//CAssistPoint* assistPoint;
CMessiDecision* messi;
CMessiDecisionNew* messinew;
//CGetLuaData* getluadata;
CDefenceSquence* defenceSquence;
CZJUmotion* zjumotion;
//XBoxControl* xboxControl;
CGamepadMonitor* gamepadMonitor;
void initializeSingleton()
{
	vision        = VisionModule::Instance();
	kickStatus    = KickStatus::Instance();
	dribbleStatus = DribbleStatus::Instance();
	debugEngine   = GDebugEngine::Instance();
	world		  = WorldModel::Instance();
    kickDirection = KickDirection::Instance();
    skillUtils = ZSkillUtils::instance();
    defenceInfo = DefenceInfo::Instance();
    messi = MessiDecision::Instance();
//	getluadata = GetLuaData::Instance();
    messi = MessiDecision::Instance();
    messinew = MessiDecisionNew::Instance();
    messinew = MessiDecisionNew::Instance();
    guardpos = GuardPos::Instance();
    guardposV2 = GuardPosV2::Instance();
    defenceSquence = DefenceSquence::Instance();
    zjumotion = CZJUMotion::Instance();
    //xboxControl = XboxControl::Instance();
    gamepadMonitor = GamepadMonitor::Instance();
}
