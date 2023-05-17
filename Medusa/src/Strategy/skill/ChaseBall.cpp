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
#include "parammanager.h"
#include <fstream>

namespace  {
    const double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double vball_thread = 50;
    const double close_thread = 200;
    const double precise_angle = 0.1;
    const double rough_angle = 0.2;
    const bool chaseball_verbose = false;
    bool isSim = false;
    bool testPower_Mode = false;
    int line_dribble = 1;
}

ofstream ofs;

CChaseBall::CChaseBall()
{
    //initialize
    last_cycle = 0;
    _frared = false;
    startPos = endPos = CGeoPoint(9999,9999);
    _ball_vel = CVector(0,0);

    clearParams();
    if(testPower_Mode) ofs.open("/home/zjunlict/ws/FuckerMoving/chaseDist.txt", ios::trunc);
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(line_dribble, "CircleMotion/Line_dribble", 1);
}

void CChaseBall::clearParams()
{
    state_adjust = 0;
    ball_fixed_vel = CVector(0,0);
    kick_flag = 0;
    kick_cycle = 0;
    me_temp_pos = target_pos = CGeoPoint(0,0);
    if (chaseball_verbose)
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,3000),"chaseball_clear");
}

double CChaseBall::getChaseDist(const CVisionModule* pVision)
{
    double chaseDist = 0;
    double kick_power = task().player.kickpower;
    const int robotNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    const MobileVisionT& ball = pVision->ball();
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    CGeoPoint initPos(9999,9999);
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if (_frared && !frared)
    {
        startPos = me.RawPos();
        _ball_vel = ball.Vel();
    }
    if (!_frared && frared) endPos = me.RawPos();

    if (startPos.dist(initPos) > 1e-4 && endPos.dist(initPos) > 1e-4 && (endPos-startPos)*me_dir > 0)
    {
        chaseDist = startPos.dist(endPos);
        startPos = endPos = initPos;
    }
    else chaseDist = 0;

    if (chaseDist > 1e-4 && _ball_vel.mod() > 1e-4)
    {
        ofs.open("/home/zjunlict/ws/FuckerMoving/chaseDist.txt", ios::app);
        ofs << "kick_power: " << kick_power << endl;
        ofs << "ball_vel: " << _ball_vel.mod() << endl;
        ofs << "chaseDist: " << chaseDist << endl;
        ofs.close();
    }
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2400), QString("chaseDist:%1").arg(chaseDist).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2600),QString("startPos(%1,%2)").arg(startPos.x()).arg(startPos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2800),QString("endPos(%1,%2)").arg(endPos.x()).arg(endPos.y()).toLatin1());
    }
    return chaseDist;
}

void CChaseBall::generateKickPower(double& KP_normal, double& KP_small)
{
    const int robotNum = task().executor;
    switch (robotNum)
    {
        case 0: //done
        {
            KP_normal = 1200;
            KP_small = 1000;
            break;
        }
        case 1:
        {
            KP_normal = 1000;
            KP_small = 600;
            break;
        }
        case 2: // bad done
        {
            KP_normal = 1200;
            KP_small = 1000;
            break;
        }
        case 3: // bad done
        {
            KP_normal = 1100;
            KP_small = 700;
            break;
        }
        case 4: //done
        {
            KP_normal = 1000;
            KP_small = 600;
            break;
        }
        case 5:
        {
            KP_normal = 1000;
            KP_small = 200;
            break;
        }
        case 6:
        {
            KP_normal = 1000;
            KP_small = 800;
            break;
        }
        case 9: // done
        {
            KP_normal = 1100;
            KP_small = 1000;
            break;
        }
        case 10: //bad
        {
            KP_normal = 1200;
            KP_small = 1000;
            break;
        }
        case 11: //medium
        {
            KP_normal = 1000;
            KP_small = 400;
            break;
        }
        case 12: //medium
        {
            KP_normal = 1000;
            KP_small = 600;
            break;
        }
        case 13: //medium done
        {
            KP_normal = 1300;
            KP_small = 800;
            break;
        }
        case 14:
        {
            KP_normal = 1000;
            KP_small = 200;
            break;
        }
        default:
        {
            KP_normal = 1000;
            KP_small = 200;
            break;
        }
    }
}

void::CChaseBall::plan(const CVisionModule* pVision)
{
    //clear
    if (pVision->getCycle()-last_cycle > 10*PARAM::Vision::FRAME_RATE * 0.1)
    {
        clearParams();
    }
    last_cycle = pVision->getCycle();

    if (target_pos.dist(task().player.pos) > radius)
    {
        clearParams();
    }
    target_pos = task().player.pos;

    TaskT myTask(task());

    myTask.player.style = 10; //default style = 10 (nextSpeed and rotVel won't change)
    const int robotNum = task().executor;
    myTask.executor = robotNum;
    myTask.player.flag = task().player.flag;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(robotNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    int preciseMode = task().player.style;
    double kick_angle_thread = preciseMode==1? precise_angle : rough_angle;
    double kick_power;

    if (isSim) kick_power = 2200;
    else
    {
//        kick_power = min(1200 - ball.Vel().mod()/2, BallModel::instance()->chipPassVel(pVision, target_pos)/1.5);
//        kick_power = min(kick_power, 1500.0);
//        kick_power = max(kick_power, 100.0);
//        if (!ball.Valid()) kick_power = 100;

        double KP_normal = 0, KP_small = 0;
        generateKickPower(KP_normal, KP_small);
        if (BallModel::instance()->chipPassVel(pVision, target_pos) < 501 && ball.Vel().mod()>1500) kick_power = KP_small;
        else kick_power = KP_normal;
    }

    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2000),QString("flatPassVel: %1").arg(BallModel::instance()->flatPassVel(pVision, target_pos, robotNum, 0.2)).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2200),QString("chipPassVel: %1").arg(BallModel::instance()->chipPassVel(pVision, target_pos)).toLatin1());
    }
    //can't see the ball
    CVector me2ball = Utils::Polar2Vector(radius, me.Dir());
    CGeoPoint ballPos = (!ball.Valid() && Utils::IsInFieldV2(ball.Pos())) ? CGeoPoint(me.RawPos().x()+me2ball.x(), me.RawPos().y()+me2ball.y()) : ball.Pos();

    CGeoLine cutline(task().player.pos, (task().player.pos-me.RawPos()).dir()+PARAM::Math::PI/2);
    CGeoPoint me_cutline_pro = cutline.projection(me.RawPos());
    if (frared)
    {
        CVector meVel_local = me.Vel().rotate(-me.Dir());
        if (fabs(meVel_local.x()) > 2000) myTask.player.rotdir = 1; //decelerateMode

        if (me.RawPos().dist(me_cutline_pro)<close_thread) kick_power = 0;
        if (me.RawPos().dist(target_pos) < close_thread) kick_power = 0;

        std::vector<int> enemyNumVec;
        bool Free_Rotate = true;
        if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), 2000, enemyNumVec, 0))
        {
            for (auto enemyNum : enemyNumVec)
            {
                if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
                auto& enemy = pVision->theirPlayer(enemyNum);
                double enemyTheta = (enemy.RawPos() - me.RawPos()).theta(Utils::Polar2Vector(1,me.Dir()));
                if (fabs(enemyTheta)<3*PARAM::Math::PI/5)
                {
                    Free_Rotate = false;
                    break;
                }
            }
        }
        bool rotateSafety = Free_Rotate || (!Free_Rotate && fabs(me.RotVel()) < 1.0);

        if (fabs(me_dir.theta(target_pos-me.RawPos())) < kick_angle_thread && state_adjust == 0 && rotateSafety
                && me.Vel().rotate(-me.Dir()).x() > 0 && fabs(me.Vel().rotate(-me.Dir()).y()) < 1000)
        {
            if (testPower_Mode) kick_power = task().player.kickpower;
//            kick_power = 2000;
//            if (BallModel::instance()->chipPassVel(pVision, target_pos) < 501 && ball.Vel().mod()>1500) kick_power = 200;
            KickStatus::Instance()->setKick(robotNum, kick_power);
            myTask.player.style = 1; //style
            myTask.player.pos = target_pos;
            myTask.player.angle = (target_pos-me.RawPos()).dir();
            myTask.player.dribble_power = line_dribble; //dribble_power
            myTask.player.use_dir = 0; //usedir
            kick_cycle = pVision->getCycle();
            locked_angle = (target_pos-me.RawPos()).dir();
            myTask.player.vel = CVector(400,0); //vclose
            myTask.player.max_speed = 3000;
            
        }
        else
        {
            state_adjust = 1;
            //turn
            CVector target_vec = (target_pos-me.RawPos()).unit();
            double angle_dist = target_vec.theta(me_dir);
            int isAntiCircle = angle_dist>0 ? 1 : -1;
            CVector ball2me = me.RawPos() - ballPos;
            double bias_dir = ball2me.rotate(isAntiCircle*PARAM::Math::PI/2).dir();


//            CVector v1 = Utils::Polar2Vector(1000, me.Dir());
//            CVector v2 = ballPos - me.RawPos();
//            v2 = Utils::Polar2Vector(1000, v2.dir());
//            double add_angle = v2.theta(v1);

//            double off_angle = ball2me.rotate(isAntiCircle*PARAM::Math::PI/2 + add_angle).dir();
//            CVector center_off_vec = Utils::Polar2Vector(center_offset, off_angle);
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-1000,200), QString("meVelx:%1").arg(me.Vel().rotate(me.Dir()).x()).toLatin1());

            double p = PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER;
            double limit_dist = (180+p)*fabs(angle_dist)*0.6-p;

            CGeoPoint turn_center = ballPos + Utils::Polar2Vector(limit_dist, bias_dir);

//            myTask.player.pos = turn_center;
//            myTask.player.rotate_radius = /*0.2*fabs(me.Vel().rotate(me.Dir()).x())*/ 130;
//            if (fabs(angle_dist) < PARAM::Math::PI/6)
//            {
//                myTask.player.pos = ballPos;
//                myTask.player.rotate_radius = radius;
//            }

            myTask.player.pos = ballPos;
            myTask.player.rotate_radius = radius;

            myTask.player.use_dir = 0; //usedir
            myTask.player.style = 2; //style
            myTask.player.dribble_power = 1; //dribble_power 1
            double target_vel = 500; //used to be 200
            if (fabs(me_dir.theta(target_pos-me.RawPos())) < kick_angle_thread) {
                target_vel = 1500;
            }
            double acc = target_vel - VisionModule::Instance()->previousLocalCommand(task().executor,1).x();
            acc = std::copysign(std::fmin(std::abs(acc), 20), acc);
            target_vel = VisionModule::Instance()->previousLocalCommand(task().executor,1).x() + acc;

            myTask.player.speed_x = std::fmin(target_vel, 500); //used  to be 500
            if (myTask.player.speed_x < 0) myTask.player.speed_x = 0; //vx_offset

            myTask.player.angle = (target_pos-me.RawPos()).dir(); //circle_out_angle
            myTask.player.max_rot_speed = 10; //wmax
            if (chaseball_verbose)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"turning");
            //decide when to stop adjusting
            if (me_temp_pos == CGeoPoint(0,0)){
                if(fabs(me_dir.theta(target_pos-me.RawPos())) < kick_angle_thread) me_temp_pos = me.RawPos();
            }
            else {
                CVector me2next = Utils::Polar2Vector(50, (task().player.pos-me_temp_pos).dir());
                CGeoPoint me_next_pos(me_temp_pos.x()+me2next.x(), me_temp_pos.y()+me2next.y());
                CGeoLine cutline_str(me_next_pos, (task().player.pos-me_temp_pos).dir()+PARAM::Math::PI/2);
                if ( ((target_pos.x()*cutline_str.a()+target_pos.y()*cutline_str.b()+cutline_str.c()) * (me.RawPos().x()*cutline_str.a()+me.RawPos().y()*cutline_str.b()+cutline_str.c()) >=0 )
                     && pVision->ourPlayer(pVision->getCycle()-3,robotNum).Valid())
                {
                    state_adjust = 0;
                }
                if (chaseball_verbose)
                {
                    GDebugEngine::Instance()->gui_debug_x(me_next_pos);
                    CGeoPoint plot_p(me_next_pos.x()+1000*cos((task().player.pos-me_temp_pos).dir()+PARAM::Math::PI/2), me_next_pos.y()+1000*sin((task().player.pos-me_temp_pos).dir()+PARAM::Math::PI/2));
                    GDebugEngine::Instance()->gui_debug_line(me_next_pos, plot_p);
                }
            }

        }
    }

    else //!frared
    {
        //chaseball
        me_temp_pos = CGeoPoint(0,0);
        myTask.player.dribble_power = 1;
        myTask.player.pos = ballPos;
        if (ball.Vel().mod() >= vball_thread && ball.Vel()*(ballPos-me.RawPos())>0 ) ball_fixed_vel = ball.Vel();
        else ball_fixed_vel = ballPos-me.RawPos();
        CVector me2ball_vel = (ballPos-me.RawPos()).unit();
        double target_angle = (me2ball_vel + ball_fixed_vel.unit()).dir();
        myTask.player.angle = (pVision->getCycle() - kick_cycle<10)? locked_angle : target_angle;
        // myTask.player.angle = target_angle;
        myTask.player.use_dir = 0;
        myTask.player.style = 1;
        myTask.player.vel = isSim ? CVector(ball.Vel().mod()+250,0):CVector(ball.Vel().mod()+400,0); //vclose
//        if (ball.Vel().mod() > 1200) myTask.player.max_speed = ball.Vel().mod() - 100;
//        else myTask.player.max_speed = ball.Vel().mod()+ 100; //!!!
//        if (!Utils::IsInFieldV2(ball.Pos())) myTask.player.max_speed = 0;
        myTask.player.max_speed = 4000;
        myTask.player.rotdir = 2; //onlytrackline


        if (chaseball_verbose)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"chaseball");
        }
    }

    if (kick_cycle+15 > pVision->getCycle()) kick_flag = 1;
    else kick_flag = 0;
    //judge dribble
    if (kick_flag) myTask.player.dribble_power = 0; //dribble power

    //avoid
    double buffer = 50;
    if ((!Utils::IsInFieldV2(ball.Pos(), buffer) || Utils::InOurPenaltyArea(ball.Pos(), buffer) || Utils::InTheirPenaltyArea(ball.Pos(), buffer))
            && (Utils::IsInFieldV2(me.RawPos(), buffer) && !Utils::InOurPenaltyArea(me.RawPos(), buffer) && !Utils::InTheirPenaltyArea(me.RawPos(), buffer)))
    {
        myTask.player.dribble_power = 0; //dribble
        myTask.player.pos = me.RawPos();
        myTask.player.angle = me.Dir();
        myTask.player.use_dir = 0;
        myTask.player.style = 1; //style
        myTask.player.vel = CVector(0,0); //vclose
        myTask.player.max_speed = 50;
    }

//    //test turn
//    myTask.player.pos = me.RawPos() + Utils::Polar2Vector(radius, me.Dir());
//    myTask.player.angle = radius;
//    myTask.player.ispass = 0; //usedir
//    myTask.player.flag = 2; //style
//    myTask.player.kick_flag = 0; //dribble_power
//    myTask.player.speed_x = 0;
//    myTask.player.max_rot_speed = 0; //circle_out_angle
//    myTask.player.max_deceleration = 10; //wmax

    if (testPower_Mode)
    {
        getChaseDist(pVision);
        _frared = frared;
    }

    //debug
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_x(task().player.pos, 2);
        CGeoPoint target_plot_next(task().player.pos.x()+300*cos(task().player.angle), task().player.pos.y()+300*sin(task().player.angle));
        GDebugEngine::Instance()->gui_debug_line(task().player.pos, target_plot_next, 2);
        GDebugEngine::Instance()->gui_debug_line(CGeoPoint(-3000,500),CGeoPoint(-3000+ball.VelX(), 500+ball.VelY()));
    }
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2600),QString("state_adjust: %1").arg(state_adjust).toLatin1());
    }
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1400),QString("Chaseball_target.x: %1").arg(task().player.pos.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1600),QString("Chaseball_target.y: %1").arg(task().player.pos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1800),QString("totarget_dist: %1").arg(me.RawPos().dist(task().player.pos)).toLatin1());
    }
    setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(myTask));
    CStatedTask::plan(pVision);
}

CPlayerCommand* CChaseBall::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

