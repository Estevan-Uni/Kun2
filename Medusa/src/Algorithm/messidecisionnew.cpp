#include "messidecisionnew.h"
#include "SkillUtils.h"
#include "RobotSensor.h"
#include "ballmodel.h"
#include "RefereeBoxIf.h"

CMessiDecisionNew::CMessiDecisionNew()
    : pVision(nullptr)
    , cycle(0)
    , target(-9999, -9999)
    , passVel(0)
    , messiState(MessiState::Nothing)
    , lastMessiState(MessiState::Nothing)
    , leaderState(LeaderState::Nothing)
    , leaderNum(-1)
    , receiverNum(-1)
    , needSubstitute(false)
    , leaderPos(-9999, -9999)
    , debugSwitch(false)
    , useChipSolver(false)
    , fixRatio(1.0)
{

}

CMessiDecisionNew::~CMessiDecisionNew()
{

}

void CMessiDecisionNew::generateAttackDecision()
{
    // 判断攻守状态
    judgeState();
    // 处理GC指令
    processGCCommand();
    // 选择leader
    chooseLeader();
    // 计算射门点、传球点等信息
    generateTarget();
    // 判断leader状态
    judgeLeaderState();
    // 打印debug
    if (debugSwitch)
        showDebug();
}

void CMessiDecisionNew::judgeState()
{
    // fix状态，用于挑球时避免错误判断，优先级最高
    static int fixBuf = 0;
    // 当挑球时，启动fix状态
    if (RobotSensor::Instance()->IsKickerOn(leaderNum) == IS_CHIP_KICK_ON) {
        messiState = MessiState::Fix;
        double fixTime = BallModel::instance()->chipJumpTime(passVel);
        fixBuf = static_cast<int>(fixTime * PARAM::Vision::FRAME_RATE * fixRatio);
        return;
    }
    // 球在飞行中
    if (fixBuf > 0) 
    {
        // 挑球预测模块计算出球落点, 且球落点在场内, 按照正常状态处理
        if (useChipSolver && pVision->ball().ChipBallState() && Utils::IsInField(pVision->ball().SecondChipPos()))
            fixBuf = 0;
        else {
            fixBuf--;
            messiState = MessiState::Fix;
            return;
        }
    }
    // 非fix情况，按照正常状态处理
    const std::string ballStatus = ZSkillUtils::instance()->getBallStatus();
    static int changeCount = 0;
    MessiState tempState = MessiState::Nothing;
    if (ballStatus == "OurHolding") { // 我方控球，为进攻
        messiState = MessiState::Attack;
        changeCount = 0;
    } else if (ballStatus == "TheirHolding") { // 对方控球，为防守
        messiState = MessiState::Defend;
        changeCount = 0;
    } else { // 其余情况，根据上一次状态和当前截球状态判断
        if (ballStatus == "Our")
            tempState = MessiState::Attack;
        else if (ballStatus == "Their")
            tempState = MessiState::Defend;
        else if (pVision->ball().Valid() && pVision->ball().Pos().x() < -PARAM::Field::PITCH_LENGTH / 3.0)
            tempState = MessiState::Defend;
        else
            tempState = messiState;

        if (tempState != messiState) {
            changeCount++;
            if (changeCount > 15) {
                messiState = tempState;
                changeCount = 0;
            }
        }
    }
}

void CMessiDecisionNew::processGCCommand()
{
    // zak add: substitution judgement
    if(messiState == MessiState::Defend) // trick: if defending, wait for autoref to stop the game
        needSubstitute = false;
    else if(pVision->getValidNum() + 1 > RefereeBoxInterface::Instance()->getMaxPlayer())
        needSubstitute = true;
    else
        needSubstitute = false;
    // zak add: advantage judgement
    if(messiState != MessiState::Defend && pVision->ball().Pos().x() > -PARAM::Field::PITCH_LENGTH / 4)
        RefereeBoxInterface::Instance()->setAdvantage(true);
    else if(pVision->getCurrentRefereeMsg() == "OurIndirectKick" || pVision->getCurrentRefereeMsg() == "OurDirectKick")
        RefereeBoxInterface::Instance()->setAdvantage(true);
    else
        RefereeBoxInterface::Instance()->setAdvantage(false);
}

void CMessiDecisionNew::chooseLeader()
{
    // 持球，leader不变
    // 传球，切换leader为receiver
    // 否则根据截球判断选择leader
}

void CMessiDecisionNew::generateTarget()
{
    // 计算能否直接射门
    // 计算有无摆脱射门机会
    // 计算能否直接传球
    // 计算传球点信息
}

void CMessiDecisionNew::judgeLeaderState()
{
    // 能直接射门，射门
    // 能摆脱射门，摆脱射门
    // 能直接传球或盘带
    // 普通传球
}

void CMessiDecisionNew::showDebug()
{

}
