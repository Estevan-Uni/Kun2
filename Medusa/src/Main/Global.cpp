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
//CGetLuaData* getluadata;
CDefenceSquence* defenceSquence;
CZJUmotion* zjumotion;
XBoxControl* xboxControl;
AuTest* autest;
SelfTunningModule* selfTunning;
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
    guardpos = GuardPos::Instance();
    guardposV2 = GuardPosV2::Instance();
    defenceSquence = DefenceSquence::Instance();
    zjumotion = CZJUMotion::Instance();
    xboxControl = XboxControl::Instance();
    autest        = AUTest::Instance();
    selfTunning = ZSelfTunningModule::Instance();
}
