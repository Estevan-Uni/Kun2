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
#include "kickregulation.h"

namespace  {
    const double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double vball_thread = 50;
    const double angle_thread = 0.2;
    const bool chaseball_verbose = false;
    double CHASE_ACC = 4000;
    double CHASE_SPEED = 4000;
    double RUSH_SPEED = 1200;
    bool isSim = false;
    double FRICTION;
    double meDirRatio = 0.8;
    double kickPowerRatio = 0.6;
}

CChaseBall::CChaseBall()
{
    //initialize
    last_cycle = 0;
    _frared = false;
    startPos = endPos = CGeoPoint(9999,9999);
    _ball_vel = CVector(0,0);
    newRushStartPos = CGeoPoint(-9999,-9999);
    lastBallPos = CGeoPoint(-9999,-9999);   // fix bugs in new rush very ugly, need a more elegant way

    clearParams();
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
    ZSS::ZParamManager::instance()->loadParam(CHASE_ACC,"CGotoPositionV2/MNormalAcc",4000);
    ZSS::ZParamManager::instance()->loadParam(CHASE_SPEED,"CGotoPositionV2/MNormalSpeed",4000);
    ZSS::ZParamManager::instance()->loadParam(RUSH_SPEED, "GetBall/RushSpeed", 1200);
    if (isSim)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);
}

void CChaseBall::clearParams()
{
    kick_flag = 0;
    kick_cycle = 0;
    target_pos = CGeoPoint(0,0);
    if (chaseball_verbose)
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,3000),"chaseball_clear");
}

double CChaseBall::generateKickPower(const CVisionModule* pVision)
{
//    if (me.RawPos().dist(me_cutline_pro)<close_thread) kick_power = 0;
//    if (me.RawPos().dist(target_pos) < close_thread) kick_power = 0;
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(task().executor);
    double kick_power = 0;
    double need_power = 0;
    double target_dis = me.Pos().dist(target_pos);
    double ball_vel = ball.Valid()? ball.Vel().mod() : me.Vel().mod();
    if (isSim)
    {
        kick_power = me.Pos().dist(target_pos) - me.Vel().rotate(-me.Dir()).x();
        kick_power = fmin(kick_power, 4000);
        kick_power = fmax(kick_power, 2000);
    }
    else
    {
//         kick_power = ball.Valid()? me.Pos().dist(target_pos)-ball.Vel().mod() : me.Pos().dist(target_pos)-me.Vel().mod();
// //        double chaseTime = predictedTime(me, target_pos, (target_pos-me.Pos()).unit()*500);
// //        double target_ball_vel = me.Pos().dist(target_pos)/chaseTime + chaseTime*FRICTION/4;
// //        kick_power = target_ball_vel;

//         double max_power = 1800;
//         double min_power = me.RawVel().mod() > 1500 ? 600 : 800;
//         kick_power = min(kick_power, max_power);
//         kick_power = max(kick_power, min_power);
//         kick_power*=kickPowerRatio;

        need_power = std::sqrt(FRICTION * target_dis);
        double kick_W = 0.046 * (std::pow(need_power, 2) - std::pow(ball_vel, 2)) / 2 ;
        if(kick_W > 0){
            kick_power = std::sqrt(2 * kick_W / 0.046);
        }
        else{
            kick_power = 10;
        }
    }
    if (fabs(task().player.kickpower) > 1e-4) kick_power = task().player.kickpower;
    kick_power*=kickPowerRatio;
    if (chaseball_verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(4500,3600), QString("chaseballPower: %1").arg(kick_power).toLatin1(),COLOR_WHITE);
    return kick_power;
}

void CChaseBall::plan(const CVisionModule* pVision)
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

    bool chaseBallFix = false;

    //can't see the ball
    CVector meFrontVec = Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
    CGeoPoint ballPos = ball.Valid() ? ball.Pos() : me.RawPos() + meFrontVec;

    CGeoLine cutline(task().player.pos, (task().player.pos-me.RawPos()).dir()+PARAM::Math::PI/2);
    CGeoPoint me_cutline_pro = cutline.projection(me.RawPos());
    if (frared)
    {
        double kick_power = generateKickPower(pVision);
        if (canKick(pVision, target_pos, kick_power))
        {
            KickStatus::Instance()->setKick(robotNum, kick_power);
            myTask.player.style = 1; //style
            myTask.player.pos = ballPos;
            myTask.player.angle = (target_pos-me.RawPos()).dir();
            myTask.player.dribble_power = 0;
            kick_cycle = pVision->getCycle();
            locked_angle = (target_pos-me.RawPos()).dir();
            double vclose = ball.Vel().mod() > CHASE_ACC/PARAM::Vision::FRAME_RATE ? ball.Vel().mod()-CHASE_ACC/PARAM::Vision::FRAME_RATE : me.Vel().rotate(-me.Dir()).x()-CHASE_ACC/PARAM::Vision::FRAME_RATE;
            vclose = fmax(vclose, 0);
            myTask.player.vel = CVector(vclose,0).rotate(me.Dir());
            myTask.player.max_speed = 3000;
        }
        else
        {
            //turn
            double wmax = 10;
            CVector target_vec = (target_pos-me.RawPos()).unit();
            double angle_dist = target_vec.theta(me_dir);
            myTask.player.pos = ballPos;
            int rot_dir = 0;
            double rotate_radius = 100;
            if (marseilleTurnCheck(pVision, target_pos, rot_dir, rotate_radius))
            {
                myTask.player.rotate_radius = rotate_radius;
                myTask.player.style = 0; //Xavi turn
                myTask.player.dribble_power = 2;    // 3 before japan
                myTask.player.rotdir = rot_dir;
                myTask.player.max_rot_speed = wmax;
                if (chaseball_verbose)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2400), "marseilleTurn!!!");
            }
            else
            {
                double aw_real, time_acc, time_dec, time_flat, time_all;
                double acc_factor = isSim ? 3.5 : 3.0;  //if not overshoot, acc_factor for sim should be 3.5
                double dot_vw = 20;
                compute_motion_1d(-angle_dist, me.RotVel(), 0, dot_vw, dot_vw, wmax, acc_factor, 1.0, aw_real, time_all, time_acc, time_dec, time_flat, ROTATE);
    //            double moveDist = BallModel::instance()->flatMoveDist(ball.Vel(), time_all);
    //            double rotate_radius = fmax(moveDist/2, radius);
    //            if (isSim) rotate_radius = radius;
                myTask.player.rotate_radius = 120;
                myTask.player.style = 2; //style
                myTask.player.dribble_power = isSim ? 2 : 1; //dribble_power
                double angle_dist_offset = 31.4 - fabs(angle_dist)*10;
                CVector ori_vx = (!ball.Valid() && Utils::IsInFieldV2(ball.Pos())) ? me.Vel() : ball.Vel();
                double ori_vx_offset = ori_vx.rotate(-me.Dir()).x() - CHASE_ACC/PARAM::Vision::FRAME_RATE;
                ori_vx_offset = fmax(ori_vx_offset, 300);
                double vx_offset = angle_dist_offset + ori_vx_offset;
                vx_offset = fmin(vx_offset, 1500);
                if (isSim) vx_offset /= 2;
                myTask.player.vel = CVector(vx_offset, 0).rotate(me.Dir());
                myTask.player.angle = (target_pos-me.RawPos()).dir(); //circle_out_angle
                myTask.player.max_rot_speed = wmax;
            }
            if (chaseball_verbose)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"turning");          
        }
    }

    else //!frared
    {
        CVector me2ball = ballPos - me.Pos();
        double chaseAngDiff = fabs(Utils::Normalize(me2ball.dir() - me.Dir()));
        if((me.RawPos().dist(ballPos) <= PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE + 30)) {
            GDebugEngine::Instance()->gui_debug_line(me.RawPos(), ballPos, COLOR_ORANGE);
        }
        bool USE_CHSAE_FIX = false;
        if((me.RawPos().dist(ballPos) <= (PARAM::Vehicle::V2::PLAYER_SIZE + PARAM::Field::BALL_SIZE)*2) && chaseAngDiff > PARAM::Vehicle::V2::DRIBBLE_ANGLE && USE_CHSAE_FIX) {
            // fix direction
            myTask.player.pos = ballPos;
            myTask.player.angle = ball.Vel().dir();
            // myTask.player.angle = me2ball.dir();
            myTask.player.flag = kick_flag;
            myTask.player.vel = ball.Vel()*0.8;
            chaseBallFix = true;
            setSubTask(PlayerRole::makeItGoto(robotNum, myTask.player.pos, myTask.player.angle, myTask.player.vel, 0, myTask.player.flag));
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+CVector(0,200), QString("ChaseBallFix").toLatin1(), COLOR_ORANGE);
            GDebugEngine::Instance()->gui_debug_line(myTask.player.pos, myTask.player.pos + myTask.player.vel, COLOR_ORANGE);
        }
        else {
            //chaseball
            // ball almost static, added by wzf 2024.5.16
            double ballStaticVel = 20;
            if(ball.Vel().mod() < ballStaticVel && pVision->getCycle() - last_cycle < 10 && ball.Pos().dist(lastBallPos) < 6) {
                if(newRushStartPos == CGeoPoint(-9999,-9999) && Utils::IsInField(me.RawPos()))
                    newRushStartPos = me.RawPos();
            }
            else newRushStartPos = CGeoPoint(-9999,-9999);
            lastBallPos = ball.Pos();

            // CVector ballVel = ball.Vel().mod() > 10 && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-me.RawPos();
            CVector ballVel;
            if(newRushStartPos == CGeoPoint(-9999,-9999))
                ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-me.RawPos();
            else ballVel = ball.Vel().mod() > ballStaticVel && ball.Vel().mod() < 7000 && ball.Vel()*(ballPos-me.RawPos())>0 ? ball.Vel() : ballPos-newRushStartPos;

            if(chaseball_verbose && !(newRushStartPos == CGeoPoint(-9999,-9999))) {
                GDebugEngine::Instance()->gui_debug_x(newRushStartPos, COLOR_YELLOW);
                GDebugEngine::Instance()->gui_debug_line(newRushStartPos, ball.Pos(), COLOR_YELLOW);
            }

            CVector me2ball_vel = (ballPos-me.RawPos()).unit();
            // double meDirRatio = fmin(500, me2ball_vel.mod())/500;
            double meDirRatio = 0.5;
            double target_angle = (meDirRatio*me2ball_vel + (1-meDirRatio)*ballVel.unit()).dir();
    //        target_angle = (pVision->getCycle() - kick_cycle < 5) ? locked_angle : target_angle;
            CGeoLine target_line(ballPos, target_angle);
            CGeoPoint meProPoint = target_line.projection(me.Pos());
            double relative_vel0 = ball.Vel().mod() > 10 && ball.Vel().mod() < 7000 ? (me.Vel()-ball.Vel())*Utils::Polar2Vector(1, target_angle) : me.Vel()*Utils::Polar2Vector(1, target_angle);

            double traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat;
            compute_motion_1d(-meProPoint.dist(ballPos), relative_vel0, 0,
                            CHASE_ACC+FRICTION/2.0, CHASE_ACC-FRICTION/2.0, CHASE_SPEED, 1.0, 1.0,
                            traj_accel, traj_time, traj_time_acc, traj_time_dec, traj_time_flat,
                            MOVE_X, ACCURATE);
            double run_dist = fmin(BallModel::instance()->flatMoveDist(ball.Vel(), traj_time), PARAM::Field::PENALTY_AREA_DEPTH) ;
            run_dist = fmax(0, run_dist);
            double vclose = fmin(ball.Vel().mod()+1000, 2*RUSH_SPEED);
            myTask.player.pos = ballPos + Utils::Polar2Vector(run_dist, target_angle);
            // myTask.player.pos = ZSkillUtils::instance()->getOurChasePoint(robotNum);
            myTask.player.angle = target_angle;
            myTask.player.style = 3; //onlytrackline
            myTask.player.vel = CVector(vclose, 0).rotate(me.Dir());
            myTask.player.max_speed = CHASE_SPEED;
            myTask.player.dribble_power = isSim ? 2 : 3;    // 3 before japan

            GDebugEngine::Instance()->gui_debug_msg(myTask.player.pos,"rush_pos",COLOR_GREEN);
            if (chaseball_verbose)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2400,2800),"chaseball");
        }
    }

    if (kick_cycle+15 > pVision->getCycle()) kick_flag = 1;
    else kick_flag = 0;
    //judge dribble
    if (kick_flag) myTask.player.dribble_power = 0;

    //debug
    if (chaseball_verbose)
    {
        GDebugEngine::Instance()->gui_debug_x(task().player.pos, 2);
        CGeoPoint target_plot_next(task().player.pos.x()+300*cos(task().player.angle), task().player.pos.y()+300*sin(task().player.angle));
        GDebugEngine::Instance()->gui_debug_line(task().player.pos, target_plot_next, 2);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1400),QString("Chaseball_target(%1,%2)").arg(task().player.pos.x()).arg(task().player.pos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-1600),QString("totarget_dist: %1").arg(me.RawPos().dist(task().player.pos)).toLatin1());
    }
    if(!chaseBallFix) {
        myTask.player.motion_mode = PlayerStatus::MotionMode::CIRCLE_MOTION;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(myTask));
    }
    last_cycle = pVision->getCycle();
    CStatedTask::plan(pVision);
}

CPlayerCommand* CChaseBall::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}

bool CChaseBall::marseilleTurnCheck(const CVisionModule *pVision, const CGeoPoint nextPos, int& rot_dir, double& radius)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    const double enemy_close_thread = 500;
    const double enemy_infront_thread = PARAM::Math::PI/1.5;
    const double max_radius = 300;
    double radius_factor = max_radius/enemy_infront_thread;
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);

    if (!enemy.Valid() || enemy.Pos().dist(me.RawPos()) > enemy_close_thread) return false;
    else
    {
        double enemyNext = (enemy.Pos() - me.RawPos()).theta(nextPos - me.RawPos());
        double enemyInfront = (enemy.Pos() - me.RawPos()).theta(meDir);

        if (chaseball_verbose)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2600), QString("bestEnemyNum:%1").arg(bestEnemyNum).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2800), QString("enemyDist:%1").arg(enemy.Pos().dist(me.RawPos())).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3000), QString("enemyInfront:%1").arg(enemyInfront).toLatin1());
        }

        if (fabs(enemyInfront) > enemy_infront_thread) return false;
        else
        {
//            radius = (fabs(enemyInfront))*radius_factor;
//            radius = fmax(radius, 50);
            rot_dir = enemyInfront > 0 ? -1 : 1;
            return true;
        }
    }
}

bool CChaseBall::canKick(const CVisionModule* pVision, const CGeoPoint targetPos, const double kickpower)
{
    if (kickpower < 1) return false;
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector ball_predicted_vel = KickRegulation::instance()->predictWithKickPower(robotNum, kickpower);
    CVector composeVec = meDir.unit()*meDirRatio + ball_predicted_vel.unit()*(1-meDirRatio);
    CVector targetVec = targetPos-me.RawPos();
    if (fabs(composeVec.theta(targetVec)) > angle_thread) return false;

    std::vector<int> enemyNumVec;
    if (fabs(me.RotVel()) > 1 && WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), 2000, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyTheta = (enemy.RawPos() - me.RawPos()).theta(Utils::Polar2Vector(1,me.Dir()));
            if (fabs(enemyTheta)<3*PARAM::Math::PI/5) return false;
        }
    }
    if (me.Vel().rotate(-me.Dir()).x() < 0 || fabs(me.Vel().rotate(-me.Dir()).y()) > 1000) return false;
    return true;
}
