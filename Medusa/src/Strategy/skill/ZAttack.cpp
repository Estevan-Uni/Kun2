#include "ZAttack.h"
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
namespace {
    const int verbose = true;
    double deltaTime = -1.0;//0.0;
    enum class TaskMode{
        ZGET,
        ZPASS,
        ZBREAK,
        ZCIRCLE_PASS,
        ZBLOCKING,
        ZMARKING,
        ZSELFPASS,
        NO_TASK
    };
    auto taskMode = TaskMode::NO_TASK;
    auto lastTaskMode = TaskMode::NO_TASK;
    const double DEBUG_TEXT_MOD = -50*10;
    const double DEBUG_TEXT_DIR = -PARAM::Math::PI/2.5;
    double FRICTION = 135;
    const int maxFrared = 100;
    double IGNORE_CLOSE_ENEMY_DIST = 1000;
    bool ws_verbose = false;
    bool ws_debug = false;
    bool Aggressive_Mode = false;
    int SELFPASS_MODE;
    double SELFPASS_Q_THREAD = -2100;
}

// double Q_decide() //The higher, the more probability to SelfPass
// {
//     if (SELFPASS_MODE == 0) return -1e4; //No selfpass
//     else if(SELFPASS_MODE == 1) return 1e4; //Only selfpass
//     else return 72; //Can selfpass
// }

double CZAttack::PosSafeDist(const CVisionModule* pVision, CGeoPoint& candidate)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    static const double minDist = 2000;
    double safeDist = 1e4;
    std::vector<int> enemyNumVec;
    if (WorldModel::Instance()->getEnemyAmountInArea(candidate, minDist, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            auto& enemy = pVision->theirPlayer(enemyNum);
            double theta = (candidate-me.RawPos()).theta(enemy.Pos()-candidate);
            double dis = (candidate.dist(enemy.Pos()) + 1e-4)/(fabs(sin(theta)) + 1e-4);
            if (safeDist > dis) safeDist = dis;
        }
    }
    return safeDist;
}

CGeoPoint CZAttack::FinalSelfPassPos(const CVisionModule* pVision)
{
    double buffer = 200;
    CGeoPoint LeftPenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, PARAM::Field::PENALTY_AREA_WIDTH/2.0+buffer);
    CGeoPoint MiddlePenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, 0);
    CGeoPoint RightPenalty(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-buffer, -PARAM::Field::PENALTY_AREA_WIDTH/2.0-buffer);
    double leftDist = PosSafeDist(pVision, LeftPenalty);
    double middleDist = PosSafeDist(pVision, MiddlePenalty);
    double rightDist = PosSafeDist(pVision, RightPenalty);
    CGeoPoint finalPos = MiddlePenalty;
    double finalSafeDist = middleDist;
    if (leftDist > finalSafeDist)
    {
        finalPos = LeftPenalty;
        finalSafeDist = leftDist;
    }
    if (rightDist > finalSafeDist)
    {
        finalPos = RightPenalty;
        finalSafeDist = rightDist;
    }
    return finalPos;
}

double CZAttack::me2interTimeCal(const CVisionModule* pVision, CGeoPoint interPos)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    CVector me2inter = (interPos-me.RawPos()).unit();
    //rotateTimeCal
    double angle_dist = me2inter.theta(meDir);
    double aw_real, time_acc, time_dec, time_flat, rotateTime=0;
    if (fabs(angle_dist) > 0.2)
    {
        double acc_factor = 2.5, wmax = 10, dot_vw = 40;
        compute_motion_1d(-angle_dist, me.RotVel(), 0, dot_vw, dot_vw, wmax, acc_factor, 1.0, aw_real, rotateTime, time_acc, time_dec, time_flat, ROTATE);
    }

    //lineTimeCal
    double v0 = me.Vel()*me2inter;
    double max_acc = 3000, vmax = 4000, lineTime = 0;
    double line_dist = me.RawPos().dist(interPos);
    double accDist = (vmax*vmax-v0*v0)/(2*max_acc);
    if (line_dist < accDist)
        lineTime = (sqrt(v0*v0+2*max_acc*line_dist)-fabs(v0))/max_acc;
    else
        lineTime = (vmax-fabs(v0))/max_acc + (line_dist-accDist)/vmax;
    if (v0 < 0)
        lineTime += 2*fabs(v0)/max_acc;
    return rotateTime+lineTime;
}
double CZAttack::enemy2interTimeCal(CGeoPoint enemyPos, CVector enemyVel, CGeoPoint interPos)
{
    double v = enemyVel*(interPos-enemyPos).unit();
    if (v <= 0) return 9999;
    else return enemyPos.dist(interPos)/v;
}

bool CZAttack::canSelfPassCheck(const CVisionModule* pVision, CGeoPoint selfPass_nextPos, double selfPass_nextQ)
{
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    const auto& ball = pVision->ball();
    if (ws_verbose) GDebugEngine::Instance()->gui_debug_line(me.RawPos(), selfPass_nextPos);
    CVector meDir = Utils::Polar2Vector(1, me.Dir());
    bool Free_Rotate = true;
    bool canSelfPass = true;
    static const double minBreakDist = 2000;
    const double enemy_close_thread = 500;
    double meResponseTime = 0.2;
    std::vector<int> enemyNumVec;
    if(ws_debug)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-600), QString("vw: %1").arg(me.RotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-700), QString("imu_vw: %1").arg(me.ImuRotateVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-800), QString("vx: %1").arg(me.Vel().rotate(-me.Dir()).x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1000), QString("vy: %1").arg(me.Vel().rotate(-me.Dir()).y()).toLatin1());
    }

    if (selfPass_nextQ < SELFPASS_Q_THREAD)
    {
        if (ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000),"Q<-420");
        StopSelfPass = true;
        canSelfPass = false;
    }

    //judge vx inverse and too close to field
    CVector meInverseVec = Utils::Polar2Vector(1500, me.Dir()+PARAM::Math::PI);
    CGeoPoint meInversePos = me.RawPos() + meInverseVec;
    if (me.Vel().rotate(-me.Dir()).x() < 0 && !Utils::IsInFieldV2(meInversePos, 0))
    {
        if (ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2200),"vx<0 and beside field");
        canSelfPass = false;
    }

    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), minBreakDist, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);

            //judge enemyTooClose and InFront'
            double enemyAlpha = (enemy.Pos() - me.RawPos()).theta(selfPass_nextPos - me.RawPos());
//            if (enemy.Pos().dist(me.RawPos()) < enemy_close_thread && fabs(enemyAlpha) < PARAM::Math::PI/2)
//            {
//                if (ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2400),"enemy InFrontOf nextPos");
//                canSelfPass = false;
//            }

            if (enemy.Pos().dist(me.RawPos()) < 1500 && fabs(enemyAlpha) < 3*PARAM::Math::PI/5) Free_Rotate = false;
            else if(ws_debug){
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1200), QString("enemyNum: %1").arg(enemyNum).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1400), QString("enemydist: %1").arg(enemy.Pos().dist(me.RawPos())).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1600), QString("enemyAlpha: %1").arg(enemyAlpha).toLatin1());
            }

            //judge enemyInFront
            double enemyTheta = (enemy.Pos() - me.RawPos()).theta(meDir);
            if (me.RawPos().dist(enemy.Pos()) < 400 && fabs(enemyTheta) < PARAM::Math::PI/3) StopSelfPass = true;
            double enemyTowardsBall_v = enemy.Vel()*(ball.Pos()-enemy.Pos()).unit();
            bool enemyInFront = /*fabs(enemyTheta) < PARAM::Math::PI/4 || */fabs(enemyAlpha) < PARAM::Math::PI/3;
            enemyInFront = enemyTowardsBall_v>500 ? enemyInFront : me.RawPos().dist(enemy.Pos())<1000 && enemyInFront;

            //judge enemyTowardsMe
            bool enemyTowardsMe = false;
            if (enemy.Vel().mod() < 100) enemyTowardsMe = false;
            else
            {
                CVector me2nextVec = (selfPass_nextPos-me.RawPos()).unit()*600;
                CGeoPoint extensionPos(me.RawPos().x()+me2nextVec.x(), me.RawPos().y()+me2nextVec.y());
                CGeoSegment me2nextSeg(me.RawPos(), extensionPos);
                CGeoSegment enemySeg(enemy.Pos(), enemy.Pos()+enemy.Vel());
                if (me2nextSeg.IsSegmentsIntersect(enemySeg))
                {
                    CGeoPoint intersectPos = me2nextSeg.Intersection(enemySeg);
                    double me2interTime = me2interTimeCal(pVision, intersectPos);
                    double enemy2interTime = enemy2interTimeCal(enemy.Pos(), enemy.Vel(), intersectPos);
                    if (ws_debug)
                    {
                        GDebugEngine::Instance()->gui_debug_x(intersectPos);
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-1800), QString("me2interTime: %1").arg(me2interTime).toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2000), QString("enemy2interTime: %1").arg(enemy2interTime).toLatin1());
                    }
                    if (me2interTime + meResponseTime < enemy2interTime) enemyTowardsMe = false;
                    else enemyTowardsMe = true;
                }
                else enemyTowardsMe = false;
            }
            if (ws_debug && enemyInFront)
            {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2600),QString("enemy%1 InFrontOf me").arg(enemyNum).toLatin1());
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2700),QString("enemyTheta:%1 enemyAlpha:%2").arg(enemyTheta).arg(enemyAlpha).toLatin1());
            }
            if (ws_debug && enemyTowardsMe) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-2800),"enemyTowardsMe");
            if (enemyInFront || enemyTowardsMe)
            {
                canSelfPass = false;
                break;
            }
        }
    }
//    if (!Free_Rotate && fabs(me.RotVel()) > 1.0) //judge vw too big or vy too big
//    {
//        canSelfPass = false;
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000),"vw too big");
//    }
    return canSelfPass;
}

double CZAttack::closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum)
{
    const auto& ball = pVision->ball();
    const auto& me = pVision->ourPlayer(robotNum);
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    const double closeThread = 300;
    const double veryCloseThread = 130;
    double OffsetTime = 0;
    if (me.RawPos().dist(ball.Pos()) < closeThread && enemy.RawPos().dist(ball.Pos()) > me.RawPos().dist(ball.Pos())) OffsetTime = deltaTime;
    else OffsetTime = 0;
    if (me.RawPos().dist(ball.Pos()) < veryCloseThread && enemy.RawPos().dist(ball.Pos()) > veryCloseThread) OffsetTime = deltaTime;
    return OffsetTime;
}

CZAttack::CZAttack() : fraredOn(0) {
    bool IS_SIMULATION;
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    ZSS::ZParamManager::instance()->loadParam(IGNORE_CLOSE_ENEMY_DIST,"Messi/IGNORE_CLOSE_ENEMY_DIST",700);
    keep_theirBall = 0;
    CrossOverPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-500, 0);
    ZSS::ZParamManager::instance()->loadParam(SELFPASS_MODE, "Messi/SELFPASS_MODE", 0);
}

void CZAttack::plan(const CVisionModule* pVision) {
    /******** get infomation for lua and vision *******/
    const auto& ball = pVision->ball();
    const CGeoPoint passTarget = task().player.pos;
    const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    double power = task().player.rotdir;
    const int kick_flag = task().player.kick_flag;
    const int flag = PlayerStatus::ALLOW_DSS;
    // 传球精度控制,-1表示使用默认精度
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1;
    /******** get important variable *******/
    CGeoPoint ourGoal = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
    CVector me2ball = ball.Pos() - me.Pos();
    CVector me2enemy = enemy.Pos() - me.Pos();
//    CVector ball2target = passTarget - ball.Pos();
//    CVector ball2ourGoal = ourGoal - ball.Pos();
//    CVector me2target = passTarget - me.Pos();
    CVector enemy2ball = ball.Pos() - enemy.Pos();
    CVector enemy2ourGoal = ourGoal - enemy.Pos();

    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if(frared) fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
    else fraredOn = 0;

    bool flag_shift = false;
    CGeoPoint GoalPos(PARAM::Field::PITCH_LENGTH/2.0,0);
    double maxPassQ = 0, maxShootQ = 0, maxQ = 0;
//    auto interPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);

    /*********** task *************/
//    TaskT getballTask(task());

    /********  judge task mode ************/
//    auto ourTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
    auto theirTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool _theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
    bool shootGoal = Utils::InTheirPenaltyArea(passTarget, 0);
//    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE + 5.0;
    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2;
    CGeoPoint shoot_target(PARAM::Field::PITCH_LENGTH/2,0);
    bool canShootGoal = ShootModule::Instance()->generateBestTarget(pVision,shoot_target,ball.Pos());
    bool needkick = kick_flag & PlayerStatus::KICK;
    bool ZSelfPass_ZBreak = false;
    CGeoPoint selfPass_nextPos = ZCUDAModule::instance()->getBestSelfPass();
//    bool hasShoot = BallStatus::Instance()->IsBallKickedOut(robotNum);

    // our ball
//    bool use_zpass = (me.X() > 350*10 && fabs(me.Y()) < 220*10) && !canShootGoal;
    if (ws_debug)
    {
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000,0),QString("selfpass_score:%1").arg(Q_decide()).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,0),QString("ourtime:%1").arg(ourTime).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,200),QString("theirTime:%1").arg(theirTime).toLatin1());
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,400),QString("closeOffsetTime:%1").arg(closeOffsetTime(pVision, robotNum, bestEnemyNum)).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,600),  QString("me2bestenemy_dist: %1").arg(me.RawPos().dist(enemy.Pos())).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,800),  QString("bestEnemyNum: %1").arg(bestEnemyNum).toLatin1());
    }
    if (/*ourTime + closeOffsetTime(pVision, robotNum, bestEnemyNum) < theirTime*/!_theirBall || fraredOn > 10){
        //ws
        keep_theirBall = 0;
        maxPassQ = max(ZCUDAModule::instance()->getBestFlatPassQ(), ZCUDAModule::instance()->getBestChipPassQ());
        maxShootQ = max(ZCUDAModule::instance()->getBestFlatShootQ(), ZCUDAModule::instance()->getBestChipShootQ());
        maxQ = max(maxPassQ, maxShootQ);
        double selfPass_nextQ = ZCUDAModule::instance()->getBestSelfPassQ();
        CrossOverPos = FinalSelfPassPos(pVision);
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "OurBall", COLOR_ORANGE);
        if (ws_verbose)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,2100), QString("selfpassBestPos(%1, %2)").arg(selfPass_nextPos.x()).arg(selfPass_nextPos.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1900), QString("selfpassBestQ: %1").arg(selfPass_nextQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1700), QString("maxQ: %1").arg(maxQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1500), QString("maxPassQ: %1").arg(maxPassQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1300), QString("maxShootQ: %1").arg(maxShootQ).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,1100), QString("shootGoal: %1").arg(shootGoal).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,900), QString("needkick: %1").arg(needkick).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,700), QString("canShootGoal: %1").arg(canShootGoal).toLatin1());
        }
        // shoot goal
        if (shootGoal && needkick && frared){ //!!!
            // can shoot goal
            bool inTheirPenalty = Utils::InTheirPenaltyArea(me.Pos(), 1000);
            if (canShootGoal || !inTheirPenalty){
                if (ws_verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1100), "shoooooooooooooot_zget");
                //zget
                taskMode = TaskMode::ZGET;
            }
            // cannot shoot goal
            else{
//                if((passTarget - me.Pos()).mod() < 900) taskMode = TaskMode::ZGET;
                //zpass new
//                if (use_zpass) {
//                    taskMode = TaskMode::ZPASS;
//                }
//                else {
                taskMode = TaskMode::ZBREAK;
//                }
            }
        }
        // pass ball
        else{        
            bool SelfPass_score_check = selfPass_nextQ < SELFPASS_Q_THREAD && pVision->getValidNum() > 1;
            StopSelfPass = false;
            if (SelfPass_score_check) StopSelfPass = true;
            if (ws_debug)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000,0),QString("check:%1").arg(SelfPass_score_check).toLatin1());
            // if (maxQ > Q_decide() || SelfPass_score_check)
            if (SELFPASS_MODE == 0 || (selfPass_nextQ < maxQ && SELFPASS_MODE != 1) || SelfPass_score_check)
            {
                flag_shift = theirTime < 0.50 ? true : false;
                taskMode = flag_shift ? TaskMode::ZBREAK : TaskMode::ZGET; // chh added
//                taskMode = theirTime < 0.50 ? TaskMode::ZBREAK : // TaskMode::ZGET;
//                                              fraredOn > maxFrared - 2 ? TaskMode::ZBREAK : TaskMode::ZGET; // chh added
            }
            else
            {              
                flag_shift = 1;
                bool canSelfPass = canSelfPassCheck(pVision, selfPass_nextPos, selfPass_nextQ);
                if (canSelfPass && frared)
                {
                    if (verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS").toLatin1());
                    taskMode = TaskMode::ZSELFPASS;
                }
                else
                {
                    if (verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS -> ZBREAK").toLatin1());
                    taskMode = TaskMode::ZBREAK;
                }
            }
        }
        if(taskMode == TaskMode::ZGET && !Utils::InTheirPenaltyArea(me.Pos(), 15*PARAM::Vehicle::V2::PLAYER_SIZE)){
            static const double minBreakDist = 1000;
            std::vector<int> enemyNumVec;
            if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), minBreakDist, enemyNumVec, 0)) {
                for (auto enemyNum : enemyNumVec) {
                    if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
                    bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me.Dir())) < PARAM::Math::PI/3;
                    bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= IGNORE_CLOSE_ENEMY_DIST;
                    if (enemyInFront && enemyTooClose){
                        if (verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZBREAK").toLatin1());
                        taskMode = TaskMode::ZBREAK;
                        break;
                    }
                }
            }
        }
//        CGeoPoint dribblePoint = RobotSensor::Instance()->dribblePoint(robotNum);
//        if (me.RawPos().dist(dribblePoint) > 900)
//        {
//            taskMode = TaskMode::ZBREAK;
//            if(ws_debug) GDebugEngine::Instance()->gui_debug_msg(dribblePoint, "Almost Out of Circle");
//        }
    }
    // their ball
    else{
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "TheirBall", COLOR_ORANGE);
        keep_theirBall ++;
        bool enemyHoldBall = enemy2ball.mod() < 20*10 && fabs(Utils::Normalize(enemy.Dir() - enemy2ball.dir())) < PARAM::Math::PI/4;
        bool enemyFaceGoal = fabs(Utils::Normalize(enemy2ourGoal.dir() - enemy.Dir())) < PARAM::Math::PI/2;
//        if(ourTime - theirTime > -0.2){
//            taskMode = TaskMode::ZBREAK;
//        }
//        else {
//            taskMode = TaskMode::ZMARKING;
//        }
//        if(enemyHoldBall && enemyFaceGoal && me2ball.mod() - enemy2ball.mod() > 2 * PARAM::Vehicle::V2::PLAYER_SIZE){
//            taskMode = TaskMode::ZBLOCKING;
//        }
//        else{
//            taskMode = TaskMode::ZBREAK;
//        }
        taskMode = TaskMode::ZGET;
    }
    if(ws_debug)
    {
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-200), QString("pVision->getCycle():%1").arg(pVision->getCycle()).toLatin1());
       GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-400), QString("SelfPass_firstCycle:%1").arg(SelfPass_firstCycle).toLatin1());
    }
    if(frared){
//        if (lastTaskMode == TaskMode::ZPASS && shootGoal) {
//            taskMode = TaskMode::ZPASS;
//        }
        if (lastTaskMode == TaskMode::ZBREAK && !flag_shift/*&& !shootGoal*/) {
            taskMode = TaskMode::ZBREAK;
        }
        //!!!
        if (lastTaskMode == TaskMode::ZSELFPASS && pVision->getCycle()-SelfPass_firstCycle < 30 && !StopSelfPass) taskMode = TaskMode::ZSELFPASS;
        else if(StopSelfPass && ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3200),"fuckingDangerous");
    }
    else //no frared
    {
        if (Aggressive_Mode)
        {
            if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 15) taskMode = TaskMode::ZSELFPASS;
        }
        else if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 5)
        {
            taskMode = TaskMode::ZSELFPASS;
        }
    }

//    if((passTarget - me.Pos()).mod() < 900) taskMode = TaskMode::ZGET;
    lastTaskMode = taskMode;
//    taskMode = TaskMode::ZBLOCKING;
    /************ set sub-task *************/
    if (taskMode == TaskMode::ZGET){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZGET", COLOR_RED);
        if(shootGoal) power = 630*10;
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
    }
    if (taskMode == TaskMode::ZPASS){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZPASS", COLOR_RED);
        setSubTask(PlayerRole::makeItZPass(robotNum, passTarget, power, kick_flag, precision));
    }
    if (taskMode == TaskMode::ZBREAK) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
        ZSelfPass_ZBreak = flag_shift;
        if (!ZSelfPass_ZBreak) setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
        else
        {
            setSubTask(PlayerRole::makeItZBreak(robotNum, selfPass_nextPos, power, -1, precision));
            MessiDecision::Instance()->fixedReceiver(true);
        }
    }
    if (taskMode == TaskMode::ZSELFPASS) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSELFPASS", COLOR_RED);
        if (SelfPass_firstCycle == 0) SelfPass_firstCycle = pVision->getCycle();
        double selfpass_angle = (GoalPos-CrossOverPos).dir();
        setSubTask(PlayerRole::makeItSelfPass(robotNum, CrossOverPos, selfpass_angle, /*precision*/ 0));
        MessiDecision::Instance()->fixedReceiver(true);
    }
    else SelfPass_firstCycle = 0;

    if (taskMode != TaskMode::ZSELFPASS && !ZSelfPass_ZBreak)
    {
        MessiDecision::Instance()->fixedReceiver(false);
    }

    if (taskMode == TaskMode::ZBLOCKING){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBLOCKING", COLOR_RED);
        double blockingDist = 20*10;//PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER + PARAM::Vehicle::V2::PLAYER_SIZE;
        double rotDir = enemy.RotVel() > 0 ? 1.0 : -1.0;
        auto blockingPoint = enemy.Pos() + Utils::Polar2Vector(blockingDist, enemy2ourGoal.dir());
        auto blockingVel = enemy.Vel() + Utils::Polar2Vector(enemy.RotVel()*blockingDist , enemy.Dir() + rotDir*PARAM::Math::PI/2);
        if (me2enemy.mod() < 90*10)
            setSubTask(PlayerRole::makeItGoto(robotNum, blockingPoint, me2enemy.dir(), blockingVel, 0, flag));
        else
            setSubTask(PlayerRole::makeItGoto(robotNum, blockingPoint, me2enemy.dir(), blockingVel, 0, flag));
    }
    if (taskMode == TaskMode::ZCIRCLE_PASS){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCIRCLE_PASS", COLOR_RED);
        setSubTask(PlayerRole::makeItZCirclePass(robotNum, passTarget, power, kick_flag));
    }
    if (taskMode == TaskMode::ZMARKING){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZMARKING", COLOR_RED);

        CGeoSegment shootLine = CGeoSegment(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500*10, enemy.Dir()));
        CGeoPoint foot = shootLine.projection(me.Pos());
        bool intersectant = shootLine.IsPointOnLineOnSegment(foot);

        CGeoPoint gotoPoint = ball.Pos();
        if(intersectant){
            CGeoPoint interPoint = CGeoPoint(-9999*10, -999*10);
            double interceptTime = 9999;
            ZSkillUtils::instance()->predictedInterTimeV2(Utils::Polar2Vector(500*10, enemy.Dir()), enemy.Pos(), me, interPoint, interceptTime, 0);
            auto enemy2interPoint = interPoint - enemy.Pos();
            gotoPoint = interPoint;
            if((enemy.Pos()-foot).mod() < enemy2interPoint.mod()) gotoPoint = foot;
            if((foot-me.Pos()).mod() < 30*10) gotoPoint = ball.Pos();
            if(!Utils::IsInField(gotoPoint, 9*10)) gotoPoint = ball.Pos();
            if(Utils::InTheirPenaltyArea(gotoPoint, 32*10)) gotoPoint = Utils::MakeOutOfTheirPenaltyArea(gotoPoint, 32*10);
//            GDebugEngine::Instance()->gui_debug_arc(interPoint, 10, 0.0f, 360.0f, COLOR_ORANGE);
//            GDebugEngine::Instance()->gui_debug_line(me.Pos(), foot, COLOR_YELLOW);
//            GDebugEngine::Instance()->gui_debug_line(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500, enemy.Dir()), COLOR_RED);
        }
        setSubTask(PlayerRole::makeItGoto(robotNum, gotoPoint, me2ball.dir(), flag));
    }
    // force dribble -- mark
    DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
    /************** end ****************/
    _lastCycle = pVision->getCycle();
    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZAttack::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}
