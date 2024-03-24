#include "SelfPass.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"
#include <math.h>
#include "Global.h"
#include "CircleMotionV2.h"
#include "RobotSensor.h"
#include "staticparams.h"
#include "ChaseBall.h"
#include "ballmodel.h"
#include <ctime>
#include "CUDAModule/CUDAModule.h"

namespace  {
    const double close_thread = 200;
    const bool selfpass_verbose = false;
    const int upgrade_cycle = 20;  //!!!
    // bool sim_game;
    bool is_yellow;
    int selfpass_dt;
}

CSelfPass::CSelfPass()
{
    replan_flag = true;
    next_pos = ZCUDAModule::instance()->getBestSelfPass();
    next_q = ZCUDAModule::instance()->getBestSelfPassQ();
    next_angle = task().player.angle;
    last_cycle = 0;
    // ZSS::ZParamManager::instance()->loadParam(sim_game,"Alert/SIM_GAME",false);
    ZSS::ZParamManager::instance()->loadParam(is_yellow, "ZAlert/IsYellow", false);
    ZSS::ZParamManager::instance()->loadParam(selfpass_dt, "Messi/selfpass_dt", 1);
}

CGeoPoint CSelfPass::generateRandomPos(const CVisionModule* pVision)
{
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    double step = 1000;
    srand((unsigned)time(NULL));
    double angle =  double(2*PARAM::Math::PI*rand()/double(RAND_MAX));
    CVector me2next = Utils::Polar2Vector(step, angle);
    return CGeoPoint(me.RawPos() + me2next);
}


void::CSelfPass::plan(const CVisionModule* pVision)
{
    if (pVision->getCycle() - last_cycle > selfpass_dt)
    {
        replan_flag = true;
    }
    last_cycle = pVision->getCycle();
//    if (pVision->getCycle()-first_cycle < 5) replan_flag = true;
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1800),QString("first_cycle: %1").arg(first_cycle).toLatin1());
//    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000),QString("pVision->getCycle(): %1").arg(pVision->getCycle()).toLatin1());
    const int robotNum = task().executor;
    ZCUDAModule::instance()->setNeymar(robotNum);
    if (final_pos.dist(task().player.pos) > 1e-4) {
        ZCUDAModule::instance()->setNeymarPos(task().player.pos);
    }
    final_pos = task().player.pos;
    final_angle = task().player.angle;
    TaskT myTask(task());

    myTask.executor = robotNum;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    int fraredon = RobotSensor::Instance()->fraredOn(robotNum);
    if (!frared || fraredon % upgrade_cycle == 3 || next_pos.dist(final_pos)<1e-4 || ZCUDAModule::instance()->getBestSelfPassQ() < -9000) replan_flag = true;
    if (selfpass_verbose){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-400),QString("replan_flag: %1").arg(replan_flag).toLatin1());
    }

    if (replan_flag)
    {
        next_pos = ZCUDAModule::instance()->getBestSelfPass();
        next_q = ZCUDAModule::instance()->getBestSelfPassQ();
        replan_flag = false;
    }
    next_angle = (final_pos-next_pos).dir();

    //sendtask
//    next_pos = final_pos;
    myTask.player.style = task().player.style;  //preciseMode
    myTask.player.flag = task().player.flag; 
//    myTask.player.flag |= PlayerStatus::NOT_AVOID_OUR_VEHICLE;
////    myTask.player.flag |= PlayerStatus::NOT_AVOID_THEIR_VEHICLE;
//    myTask.player.flag |= PlayerStatus::ALLOW_DSS;
//    myTask.player.flag |= PlayerStatus::MIN_DSS;

    myTask.player.pos = next_pos;
    myTask.player.angle = next_angle;
    myTask.player.kickpower = task().player.kickpower;

    setSubTask(TaskFactoryV2::Instance()->ChaseBall(myTask));
    CStatedTask::plan(pVision);

    //debug
    if (selfpass_verbose){
        static const double minBreakDist = 1000;
        std::vector<int> enemyNumVec;
        if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), minBreakDist, enemyNumVec, 0))
        {
            for (auto enemyNum : enemyNumVec)
            {
                auto & enemy = pVision->theirPlayer(enemyNum);
                GDebugEngine::Instance()->gui_debug_line(enemy.RawPos(), enemy.RawPos()+enemy.Vel());
            }
        }
        GDebugEngine::Instance()->gui_debug_line(me.RawPos(), next_pos);
        GDebugEngine::Instance()->gui_debug_x(next_pos,2);
        GDebugEngine::Instance()->gui_debug_x(final_pos,1);
    }
    if (selfpass_verbose){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-600),QString("next_pos(%1, %2)").arg(next_pos.x()).arg(next_pos.y()).toLatin1());
        CGeoPoint bestSelfPassPos = ZCUDAModule::instance()->getBestSelfPass();
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-800),QString("bestSelfPassPos(%1, %2)").arg(bestSelfPassPos.x()).arg(bestSelfPassPos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-1000), QString("bestSelfPassQ: %1").arg(ZCUDAModule::instance()->getBestSelfPassQ()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2600,-1200), QString("fraredon % upgrade_cycle: %1").arg(fraredon % upgrade_cycle).toLatin1());
    }
}

CPlayerCommand* CSelfPass::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

