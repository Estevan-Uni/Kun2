#include "ZPenaltyKick.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include "ControlModel.h"
#include <utils.h>
#include <DribbleStatus.h>
#include <ControlModel.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "WorldModel.h"
#include "ShootModule.h"
#include "CUDAModule/CUDAModule.h"
#include "kickregulation.h"
#include "messidecisionnew.h"
#include <fstream>
#include <cmath>

//初始化
CZPenaltyKick::CZPenaltyKick(){
    
    start = false;
    zgetAngle = 0.3; 
    zgetPower = 1800;
    firstZGET = true;
    shootLine = 2200;
    selfPassPower = 500;
    ZSS::ZParamManager::instance()->loadParam(zgetAngle, "Penalty/zgetAngle", 0.2);
    ZSS::ZParamManager::instance()->loadParam(zgetPower, "Penalty/zgetPower", 1800);
    ZSS::ZParamManager::instance()->loadParam(shootLine, "Penalty/shootLine", 2000);
    ZSS::ZParamManager::instance()->loadParam(selfPassPower, "Penalty/selfPassPower", 500);

}

//规划函数
void CZPenaltyKick::plan(const CVisionModule* pVision) {
    //我方踢点球的人
    robotNum = task().executor;
    //判断对方守门员
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++){
        if(vision->theirPlayer(i).Valid() && Utils::InTheirPenaltyArea(vision->theirPlayer(i).Pos(), 0)){
            keeperNum = i;
            break;
        }
    }
    const CGeoPoint shootTarget = MessiDecisionNew::Instance()->getTarget();
    const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);  // 这里的kickpower和chipkickpower为复用的老接口，实际上是用来存放waitPos的x和y坐标的
    const auto& me = pVision->ourPlayer(robotNum);
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    double power = task().player.rotdir;    // 同理复用老接口
    const int kickFlag = task().player.kick_flag;
    const int flag = PlayerStatus::ALLOW_DSS;
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1; //传球精度控制,-1表示使用默认精度
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), "PenaltyKick");

    //点球是否开始
    start = vision->gameState().canEitherKickBall();

    // setSubTask(PlayerRole::makeItGoto(robotNum, CGeoPoint(-2200, 0), zgetAngle));
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2400), QString("start %1").arg(start).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2600), QString("robotNum %1").arg(robotNum).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 2800), QString("shootLine %1").arg(shootLine).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3000), QString("(robotNum).Pos().x() %1").arg(vision->ourPlayer(robotNum).Pos().x()).toLatin1(), 2);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400, 3200), QString("theirKeeper %1").arg(keeperNum).toLatin1(), 2);

    //开始规划
    if(!start){
        // setSubTask(PlayerRole::makeItGoto(robotNum, CGeoPoint(vision->ball().Pos().x() - 90, vision->ball().Pos().y() - 30), zgetAngle, PlayerStatus::DODGE_BALL));
        setSubTask(PlayerRole::makeItStaticGetBallNew(robotNum, zgetAngle, CVector(0,0), PlayerStatus::DODGE_BALL, 12, CMU_TRAJ));
    }
    //normal start
    else{
        int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;    
        if(firstZGET){
            int forceKickFlag = kickFlag | PlayerStatus::FORCE_KICK;
            setSubTask(PlayerRole::makeItGetBallV4(robotNum, forceKickFlag, CGeoPoint(-2000 + 2000 * cos(zgetAngle), 2000 * sin(zgetAngle)), CGeoPoint(9999,9999), zgetPower, -1));
            if(RobotSensor::Instance()->IsKickerOn(robotNum)){
                firstZGET = false;
            }
        }
        else{
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000, 2000), QString("needshoot %1").arg(needShoot()).toLatin1(), 2);                
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2200, 2200), QString("needchip %1").arg(needChip()).toLatin1(), 2);                

            // int kickFlag = PlayerStatus::KICK | PlayerStatus::RUSH | PlayerStatus::DRIBBLE;    

            if(needChip()){
                kickFlag |= PlayerStatus::CHIP;
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, CGeoPoint(6000, 0), CGeoPoint(0, 0), 3000, 0.1));
            }
            else if(needShoot()){
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, MessiDecisionNew::Instance()->getShootTarget(),CGeoPoint(0, 0), 6300, -1));
            }
            else{
                setSubTask(PlayerRole::makeItGetBallV4(robotNum, kickFlag, MessiDecisionNew::Instance()->getShootTarget(), CGeoPoint(0, 0), selfPassPower, -1));
            }

            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2200, 3400), QString("kickflag %1").arg(kickFlag).toLatin1(), 2);  
        }

    }
    
    recordData();
    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZPenaltyKick::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}

bool CZPenaltyKick::keeperComeOut(){
    if(fabs(vision->theirPlayer(keeperNum).Pos().y()) <= 1800 && vision->theirPlayer(keeperNum).Pos().x() > 4200){
        return false;
    }
    else{
        return true;
    }
}

bool CZPenaltyKick::needChip(){
    if(keeperComeOut()){
        return true;
    }
    else{
        return false;
    }

}
bool CZPenaltyKick::needShoot(){
    if(vision->ourPlayer(robotNum).Pos().x() > shootLine){
        return true;
    }
    else{
        return false;
    }
}

void CZPenaltyKick::recordData(){    //读取数据，若空白
    std::ofstream outFile("../../../../ZBin/record/penaltyKick.txt", std::ios::app);

    if (!outFile) {
        std::cerr << "Unable to open file for writing.";
        return;
    }
    outFile << "theirKeeperComeOut: " << theirKeeperComeOut << "\n";
    outFile << "theyThreatenAndCower: " << theyThreatenAndCower << "\n";
    outFile << "achieveGoal: " << achieveGoal << "\n";
    outFile << "shootLine: " << shootLine << "\n";
    outFile << "zgetPower: " << zgetPower << "\n";
    outFile << "zgetAngle: " << zgetAngle << "\n";
    outFile.close();
}

bool CZPenaltyKick::readData(){
    std::ifstream inFile("../../../../ZBin/record/penaltyKick.txt");

    if (!inFile) {
        std::cerr << "Unable to open file for reading.";
        isFirstTime = true;
        return false;
    }
}
