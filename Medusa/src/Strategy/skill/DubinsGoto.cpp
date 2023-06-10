#include "DubinsGoto.h"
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
#include "DubinsCurve.h"
#include "staticparams.h"

namespace  {
    const double PLAYER_SIZE = 90;
    const double m_car = 3.6;
    const double ffmax = 10*1000; //kg*mm/s^2
    const double radius = 200;
    const double r_dubins = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double vball_thread = 50;
    const double v_prekick = 1200;
    const double step = 50;
    bool isSim = false;
}

CDubinsGoto::CDubinsGoto()
{
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    //initialize
    last_cycle = 0;
    clearParams();
}

void CDubinsGoto::clearParams()
{
    state_t2p = 0;
    state_p2q = 0;
    state_cir1 = 0;
    state_str = 0;
    state_cir2 = 0;
    pcenter1_fixed = CGeoPoint(0,0);
    pcenter2_fixed = CGeoPoint(0,0);
    p1_fixed = CGeoPoint(0,0);
    p2_fixed = CGeoPoint(0,0);
    isAntiCircle1_fixed = isAntiCircle2_fixed = 0;
    finalPos_fixed = CGeoPoint(0,0);
    ball_fixed_vel = CVector(0,0);
    kick_flag = 0;
    kick_cycle = 0;
}

void::CDubinsGoto::plan(const CVisionModule* pVision)
{
    //clear
    if (pVision->getCycle()-last_cycle > 5)
    {
        clearParams();
    }
    last_cycle = pVision->getCycle();

    TaskT myTask(task());
    const int robotNum = task().executor;
    myTask.executor = robotNum;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    CGeoPoint melast = pVision->ourPlayer(pVision->getCycle()-3, robotNum).Pos();
    CGeoPoint pcenter1(0,0), pcenter2(0,0), p1(0,0), p2(0,0);
    int isAntiCircle1 = 0, isAntiCircle2 = 0;
    double kick_power;
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    double close_thread = radius;
    CGeoPoint target_pos;

    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,0),QString("finalPos_fixed'.x(): %1").arg(finalPos_fixed.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-200),QString("finalPos_fixed'.y(): %1").arg(finalPos_fixed.y()).toLatin1());

    DubinsCurve(me.Pos(), me.Dir(), task().player.pos, task().player.angle, radius, pVision, PLAYER_SIZE*2, pcenter1, p1, isAntiCircle1, pcenter2, p2, isAntiCircle2);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2500),QString("task().player.pos.x: %1").arg(task().player.pos.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2700),QString("task().player.pos.y: %1").arg(task().player.pos.y()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2900),QString("finalPos_fixed.x(): %1").arg(finalPos_fixed.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3100),QString("finalPos_fixed.y(): %1").arg(finalPos_fixed.y()).toLatin1());
    if (finalPos_fixed.dist(task().player.pos) > radius)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500,-2000),"clean");
        clearParams();
    }
    //replanning
    if (kick_flag==0 && state_str && frared && me.Pos().dist(p2_fixed)>4*close_thread && me.Pos().dist(p1_fixed)>3*close_thread && me.Vel().mod()<v_prekick+200)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500,-2000),"replanning");
        clearParams();
    }

    if (pcenter1_fixed == CGeoPoint(0,0)) pcenter1_fixed = pcenter1;
    if (pcenter2_fixed == CGeoPoint(0,0)) pcenter2_fixed = pcenter2;
    if (p1_fixed == CGeoPoint(0,0)) p1_fixed = p1;
    if (p2_fixed == CGeoPoint(0,0)) p2_fixed = p2;
    if (isAntiCircle1_fixed == 0) isAntiCircle1_fixed = isAntiCircle1;
    if (isAntiCircle2_fixed == 0) isAntiCircle2_fixed = isAntiCircle2;
    if (finalPos_fixed == CGeoPoint(0,0))
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(3500,-2200),"final_refuzhi");
        finalPos_fixed = task().player.pos;
    }

    //all fixed
    CGeoLine cutline_t2p(p1_fixed, (p1_fixed-pcenter1_fixed).dir());
    CGeoLine cutline_p2q(p2_fixed, (p2_fixed-pcenter2_fixed).dir());
    CVector center1_me_vec = me.Pos()-pcenter1_fixed;
    CVector center2_me_vec = me.Pos()-pcenter2_fixed;
    CVector center1_p1_vec = p1_fixed-pcenter1_fixed;
    CVector center2_p2_vec = p2_fixed-pcenter2_fixed;

    if (( (melast.x()*cutline_t2p.a()+melast.y()*cutline_t2p.b()+cutline_t2p.c()) * (me.X()*cutline_t2p.a()+me.Y()*cutline_t2p.b()+cutline_t2p.c()) < 0 ) && pVision->ourPlayer(pVision->getCycle()-3,robotNum).Valid() && center1_me_vec*center1_p1_vec>0)
    {
        state_t2p = 1;
    }
    if (( (melast.x()*cutline_p2q.a()+melast.y()*cutline_p2q.b()+cutline_p2q.c()) * (me.X()*cutline_p2q.a()+me.Y()*cutline_p2q.b()+cutline_p2q.c()) < 0 ) && pVision->ourPlayer(pVision->getCycle()-3,robotNum).Valid() && center2_me_vec*center2_p2_vec>0)
    {
        state_p2q = 1;
    }
    if (state_t2p == 0)
    {
        state_cir1 = 1;
        state_str = 0;
        state_cir2 = 0;
    }
    else if (state_p2q == 0)
    {
        state_cir1 = 0;
        state_str = 1;
        state_cir2 = 0;
    }
    else
    {
        state_cir1 = 0;
        state_str = 0;
        state_cir2 = 1;
    }

    if (state_cir1)
    {
        CVector micro_vec1 = (me.RawPos()-pcenter1_fixed).unit().rotate(isAntiCircle1_fixed*PARAM::Math::PI/2)*step;
        CGeoPoint micro_pos1(me.RawPos().x()+micro_vec1.x(), me.RawPos().y()+micro_vec1.y());
        target_pos = micro_pos1;
    }
    if (state_str)
    {
       CVector micro_str = (p2_fixed-p1_fixed).unit()*step;
       CGeoPoint micro_pos(me.RawPos().x()+micro_str.x(), me.RawPos().y()+micro_str.y());
       target_pos = micro_pos;
    }
    if (state_cir2)
    {
        CVector micro_vec2 = (me.RawPos()-pcenter2_fixed).unit().rotate(isAntiCircle2_fixed*PARAM::Math::PI/2)*step;
        CGeoPoint micro_pos2(me.RawPos().x()+micro_vec2.x(), me.RawPos().y()+micro_vec2.y());
        target_pos = micro_pos2;
    }

    //Dubins
    //can't see the ball
    CVector me2ball = Utils::Polar2Vector(r_dubins, me.Dir());
    CGeoPoint ballPos = (!ball.Valid() && Utils::IsInFieldV2(ball.Pos())) ? CGeoPoint(me.RawPos().x()+me2ball.x(), me.RawPos().y()+me2ball.y()) : ball.Pos();

    myTask.player.pos = ballPos;
    myTask.player.rotate_radius = r_dubins;
    myTask.player.use_dir = 0; //usedir
    myTask.player.style = 2; //style
    myTask.player.dribble_power = isSim ? 2 : 0 ; //dribble_power
    myTask.player.vel = CVector(1000, 0).rotate(me.Dir());
    myTask.player.angle = (target_pos-me.RawPos()).dir(); //circle_out_angle
    myTask.player.max_rot_speed = 10; //wmax

//    myTask.player.needdribble = 1;
    myTask.player.specify_path_plan_area = true; //don't avoid penalty and outfield
    setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));
    CStatedTask::plan(pVision);
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-500),QString("state_cir1: %1").arg(state_cir1).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-700),QString("state_str: %1").arg(state_str).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,-900),QString("state_cir2: %1").arg(state_cir2).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1200),QString("kick_flag: %1").arg(kick_flag).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1300),QString("pcenter1_fixed.x(): %1").arg(pcenter1_fixed.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1100),QString("pcenter1_fixed.y(): %1").arg(pcenter1_fixed.y()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1500),QString("p1_fixed.x(): %1").arg(p1_fixed.x()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1700),QString("p2_fixed.y(): %1").arg(p2_fixed.y()).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,1900),QString("isAntiCircle1_fixed: %1").arg(isAntiCircle1_fixed).toLatin1());
    // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,2100),QString("isAntiCircle2_fixed: %1").arg(isAntiCircle2_fixed).toLatin1());
}

CPlayerCommand* CDubinsGoto::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}


