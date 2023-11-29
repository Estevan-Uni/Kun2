#include "messidecisionnew.h"

CMessiDecisionNew::CMessiDecisionNew()
    : pVision(nullptr)
    , cycle(0)
    , target(0, 0)
    , messiState(MessiState::Nothing)
    , lastMessiState(MessiState::Nothing)
    , leaderState(LeaderState::Nothing)
    , leaderNum(-1)
    , receiverNum(-1)
    , leaderPos(0, 0)
    , debugSwitch(false)
{

}

CMessiDecisionNew::~CMessiDecisionNew()
{

}

void CMessiDecisionNew::generateAttackDecision()
{
    // 判断攻守状态
    judgeState();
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
    // 我方控球，为进攻
    // 对方控球，为防守
    // 无人控球，判断截球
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
