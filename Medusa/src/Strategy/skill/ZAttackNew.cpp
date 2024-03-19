#include "ZAttackNew.h"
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


// switches for zattacknew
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
        ZCLEAR,
        ZCHASE,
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
    double shoot_limit = 0;
    double CHASE_DIR = 45;
    double DRIBBLE_DIST;
    int lastVec = -1;
}

CZAttackNew::CZAttackNew() : fraredOn(0) {
    bool IS_SIMULATION;
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    ZSS::ZParamManager::instance()->loadParam(IGNORE_CLOSE_ENEMY_DIST,"Messi/IGNORE_CLOSE_ENEMY_DIST",700);
    keep_theirBall = 0;
    miniSelfPassPos.fill(9999, 9999);
    CrossOverPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-500, 0);
    ZSS::ZParamManager::instance()->loadParam(SELFPASS_MODE, "Messi/SELFPASS_MODE", 0);
    ZSS::ZParamManager::instance()->loadParam(shoot_limit, "Shoot/FlatKickMax", 6300);
    ZSS::ZParamManager::instance()->loadParam(CHASE_DIR, "Messi/CHASE_DIR", 45);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_DIST,"ZBreak/DRIBBLE_DIST",70*10);
}


void CZAttackNew::plan(const CVisionModule* pVision) {
    /* ---------------------------------- Step 1. preprocess vision and lua information ----------------------------------*/
    const auto& ball = pVision->ball();
    const CGeoPoint passTarget = task().player.pos;
    const CGeoPoint waitPos(task().player.kickpower, task().player.chipkickpower);  // 这里的kickpower和chipkickpower为复用的老接口，实际上是用来存放waitPos的x和y坐标的
    int robotNum = task().executor;
    const auto& me = pVision->ourPlayer(robotNum);
    int bestEnemyNum = ZSkillUtils::instance()->getTheirBestPlayer();
    const auto& enemy = pVision->theirPlayer(bestEnemyNum);
    double power = task().player.rotdir;    // 同理复用老接口
    const int kick_flag = task().player.kick_flag;
    const int flag = PlayerStatus::ALLOW_DSS;
    double precision = task().player.kickprecision > 0 ? task().player.kickprecision : -1; //传球精度控制,-1表示使用默认精度

    // initialize goal
    CGeoPoint ourGoal = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
    CGeoPoint theirGoal = CGeoPoint(PARAM::Field::PITCH_LENGTH/2, 0);   //temp note:这个变量的原名是GoalPos，注意代码迁移时的变量名修改

    // preprocess important vectors
    CVector me2ball = ball.Pos() - me.Pos();
    CVector me2enemy = enemy.Pos() - me.Pos();
    CVector enemy2ball = ball.Pos() - enemy.Pos();
    CVector enemy2ourGoal = ourGoal - enemy.Pos();

    // preprocess frared counter
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if(frared) fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
    else fraredOn = 0;

    // preprocess flag
    bool needkick = kick_flag & PlayerStatus::KICK;
    bool needchip = kick_flag & PlayerStatus::CHIP;
    bool forcekick = kick_flag & PlayerStatus::FORCE_KICK;

    // get inter time
    auto ourInterTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
    auto theirInterTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);

    // preprocess ball status
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool _theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");
    bool shootGoal = Utils::InTheirPenaltyArea(passTarget, 0); // 目标点发在对方禁区内，说明是射门

    // preprocess other important variables
    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2; // 对方在带球
    bool canShootGoal = ShootModule::Instance()->canShoot(); // 是否有射门机会
    bool blocked = teammateBlock(pVision, me.Pos(), passTarget, 300);   // 是否有队友挡住了传球路线
    bool needClearance = Utils::InOurPenaltyArea(me.Pos(), 5 * PARAM::Vehicle::V2::PLAYER_SIZE) && fraredOn > 5 && blocked;
    bool ZSelfPass_ZBreak = false;
    bool MINI_SELFPASS = false;
    double dirDiff = fabs(Utils::Normalize(me.Dir() - (passTarget - me.Pos()).dir())); 
    static CGeoPoint clearStartPos = me.Pos();
    if(fraredOn == 0) clearStartPos = me.Pos();

    // >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> 注意：这里有cudamodule的调用setNeymar，应该被迁移至newmessi中 <<<<<<<<<<<<<<<<<<<<<<<<<<     

    // >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> 注意：这里有cudamodule的调用getBestSelfPass，应该从newmessi拿点 <<<<<<<<<<<<<<<<<<<<<<<<<<    

    /* ---------------------------------- Step 2. judge task mode ----------------------------------*/

    // our ball
    if (!_theirBall || fraredOn > 10) {
        // >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> 注意：这里有cudamodule的获取分数，应该迁移至newmessi中 <<<<<<<<<<<<<<<<<<<<<<<<<<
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
        if (shootGoal && (needkick || forcekick) && frared){
            power = shoot_limit;
            // can shoot goal
            bool inTheirPenalty = Utils::InTheirPenaltyArea(me.Pos(), 1000);
            if (canShootGoal || !inTheirPenalty){
                if (ws_verbose) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2000,1100), "shoooooooooooooot_zget");
                //zget
                taskMode = TaskMode::ZGET;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Shoot", COLOR_ORANGE);
            }
            // cannot shoot goal
            else{
                taskMode = TaskMode::ZBREAK;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Prepare Shoot", COLOR_PURPLE);
            }
        }
        else {
            // >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>> 注意：这里有对selfpass分数的判断 <<<<<<<<<<<<<<<<<<<<<<<<<<
            bool ForceSelfPass = pVision->getValidNum() <= 1 || SELFPASS_MODE == 1;
            StopSelfPass = false;
            static bool chooseSelfPass = false;
            if(selfPass_nextQ > maxQ + 5)
                chooseSelfPass = true;
            else if(selfPass_nextQ < maxQ - 5)
                chooseSelfPass = false;
            if(ForceSelfPass)
                chooseSelfPass = true;
            if(!SELFPASS_MODE)
                chooseSelfPass = false;

            //zak add: wait for shoot
            if(shootGoal && (needkick || forcekick)){ // canshootgoal but no frared
                power = shoot_limit*0.95;
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Wait for Shoot", COLOR_WHITE);
                const double chaseDir = me2ball.dir();
                const double ballVelDir = ball.Vel().dir();
                const double targetDir = (ShootModule::Instance()->getBestTarget() - ball.Pos()).dir();
                const double chaseAngle = lastTaskMode == TaskMode::ZCHASE ? (CHASE_DIR + 5) * PARAM::Math::PI / 180 : CHASE_DIR * PARAM::Math::PI / 180; 
                if(fabs(Utils::Normalize(ballVelDir - targetDir)) < chaseAngle && fabs(Utils::Normalize(chaseDir - ballVelDir)) < chaseAngle
                        && fabs(Utils::Normalize(chaseDir - targetDir)) < chaseAngle && (lastTaskMode == TaskMode::ZCHASE || ball.Pos().dist(me.Pos()) > 1000))
                    taskMode = TaskMode::ZCHASE;
                else
                    taskMode = theirInterTime < 0.50 ? TaskMode::ZBREAK : TaskMode::ZGET;
            }
            // zak add: clear
            else if(needClearance){
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Clearance", COLOR_GRAY);
                taskMode = TaskMode::ZCLEAR;
            }
            else if (!chooseSelfPass || MessiDecision::Instance()->leaderPos().dist(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2,0)) < PARAM::Field::PITCH_WIDTH / 4)
            {
                if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Pass", COLOR_CYAN);
                ZSelfPass_ZBreak = false;
                taskMode = TaskMode::ZBREAK;
            }
            else
            {              
                bool canSelfPass = canSelfPassCheckV2(pVision);

                if(canSelfPass && frared)
                {
                    if (verbose){
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS").toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "SELFPASS!!!", COLOR_BLUE);
                    }
                    ZSelfPass_ZBreak = true;
                    taskMode = TaskMode::ZSELFPASS;
                }
                else
                {
                    ZSelfPass_ZBreak = true;
                    if (verbose) {
                        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZSELFPASS -> ZBREAK").toLatin1());
                        GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Prepare SelfPass", COLOR_YELLOW);
                    }
                    taskMode = TaskMode::ZBREAK;
                }
            }
            CGeoPoint mini_nextPos(9999,9999);
            if (judgeMiniSelfPass(pVision))
            {
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,-100), QString("MINI_SELFPASS").toLatin1());
                taskMode = TaskMode::ZSELFPASS;
                MINI_SELFPASS = true;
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
                        if (verbose) {
                            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(100,100), QString("ZGET -> ZBREAK").toLatin1());
                            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 400, DEBUG_TEXT_DIR), "Avoid enemy", COLOR_WHITE);
                        }
                        taskMode = TaskMode::ZBREAK;
                        break;
                    }
                }
            }
        }            
        }
    }
    // their ball
    else {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "TheirBall", COLOR_ORANGE);
        keep_theirBall++;
        bool enemyHoldBall = enemy2ball.mod() < 20*10 && fabs(Utils::Normalize(enemy.Dir() - enemy2ball.dir())) < PARAM::Math::PI/4;
        bool enemyFaceGoal = fabs(Utils::Normalize(enemy2ourGoal.dir() - enemy.Dir())) < PARAM::Math::PI/2;
        taskMode = TaskMode::ZGET;
    }

    // print debug
    if(ws_debug) {
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-200), QString("pVision->getCycle():%1").arg(pVision->getCycle()).toLatin1());
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-400), QString("SelfPass_firstCycle:%1").arg(SelfPass_firstCycle).toLatin1());
    }

    /* ---------------------------------- Step 3. maintain task mode ----------------------------------*/

    if(frared) {
        if (lastTaskMode == TaskMode::ZCLEAR && !needClearance){
            if(precision == -1 ? dirDiff < PARAM::Math::PI/30 : dirDiff < precision){
                if(needchip) KickStatus::Instance()->setChipKick(robotNum, power);
                else if(needkick) KickStatus::Instance()->setKick(robotNum, power);
            }
            else taskMode = TaskMode::ZBREAK;
        }
        if (lastTaskMode == TaskMode::ZBREAK && !ZSelfPass_ZBreak && !MINI_SELFPASS && !needClearance) {
            if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "Keep Zbreak", COLOR_BLACK);
            taskMode = TaskMode::ZBREAK;
        }
        if (lastTaskMode == TaskMode::ZSELFPASS && pVision->getCycle()-SelfPass_firstCycle < 40 && !StopSelfPass){
            if (verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "Keep SelfPass", COLOR_BLACK);
            taskMode = TaskMode::ZSELFPASS;
        }
        else if(lastTaskMode == TaskMode::ZSELFPASS && StopSelfPass && verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 600, DEBUG_TEXT_DIR), "DANGER!!!");
        else if(StopSelfPass && ws_debug) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3200),"tootootooDangerous");
        if(lastTaskMode == TaskMode::ZCHASE && shootGoal && needkick)
            taskMode = TaskMode::ZCHASE;
    }
    else { // no frared
        if(!canShootGoal){
            if (Aggressive_Mode)
            {
                if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 15 && robotNum == lastVec) taskMode = TaskMode::ZSELFPASS;
            }
            else if (lastTaskMode == TaskMode::ZSELFPASS && keep_theirBall <= 5 && robotNum == lastVec)
            {
                taskMode = TaskMode::ZSELFPASS;
            }
        }
    }

    /* ---------------------------------- Step 4. set subtask ----------------------------------*/

        if (taskMode == TaskMode::ZGET){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZGET", COLOR_RED);
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
    }
    // if (taskMode == TaskMode::ZPASS){
    //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZPASS", COLOR_RED);
    //     setSubTask(PlayerRole::makeItZPass(robotNum, passTarget, power, kick_flag, precision));
    // }
    if (taskMode == TaskMode::ZBREAK) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
        // ZSelfPass_ZBreak = flag_shift;
        if (!ZSelfPass_ZBreak) setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
        else
        {
            setSubTask(PlayerRole::makeItZBreak(robotNum, selfPass_nextPos, power, 0, precision));
            MessiDecision::Instance()->fixedReceiver(true);
        }
    }
    if (taskMode == TaskMode::ZSELFPASS) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSELFPASS", COLOR_RED);
        if (SelfPass_firstCycle == 0) SelfPass_firstCycle = pVision->getCycle();
        if (MINI_SELFPASS) setSubTask(PlayerRole::makeItChaseBall(robotNum, miniSelfPassPos, me.Dir()));
        else
        {
            double selfpass_angle = (GoalPos-CrossOverPos).dir();
            setSubTask(PlayerRole::makeItSelfPass(robotNum, CrossOverPos, selfpass_angle, /*precision*/ 0));
        }
        MessiDecision::Instance()->fixedReceiver(true);
    }
    else SelfPass_firstCycle = 0;

    if (taskMode != TaskMode::ZSELFPASS && !ZSelfPass_ZBreak && !(RobotSensor::Instance()->IsKickerOn(MessiDecision::Instance()->leaderNum()) > 0))
    {
        MessiDecision::Instance()->fixedReceiver(false);
    }

//     if (taskMode == TaskMode::ZMARKING){
//         if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZMARKING", COLOR_RED);

//         CGeoSegment shootLine = CGeoSegment(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500*10, enemy.Dir()));
//         CGeoPoint foot = shootLine.projection(me.Pos());
//         bool intersectant = shootLine.IsPointOnLineOnSegment(foot);

//         CGeoPoint gotoPoint = ball.Pos();
//         if(intersectant){
//             CGeoPoint interPoint = CGeoPoint(-9999*10, -999*10);
//             double interceptTime = 9999;
//             ZSkillUtils::instance()->predictedInterTimeV2(Utils::Polar2Vector(500*10, enemy.Dir()), enemy.Pos(), me, interPoint, interceptTime, 0);
//             auto enemy2interPoint = interPoint - enemy.Pos();
//             gotoPoint = interPoint;
//             if((enemy.Pos()-foot).mod() < enemy2interPoint.mod()) gotoPoint = foot;
//             if((foot-me.Pos()).mod() < 30*10) gotoPoint = ball.Pos();
//             if(!Utils::IsInField(gotoPoint, 9*10)) gotoPoint = ball.Pos();
//             if(Utils::InTheirPenaltyArea(gotoPoint, 32*10)) gotoPoint = Utils::MakeOutOfTheirPenaltyArea(gotoPoint, 32*10);
// //            GDebugEngine::Instance()->gui_debug_arc(interPoint, 10, 0.0f, 360.0f, COLOR_ORANGE);
// //            GDebugEngine::Instance()->gui_debug_line(me.Pos(), foot, COLOR_YELLOW);
// //            GDebugEngine::Instance()->gui_debug_line(enemy.Pos(), enemy.Pos()+Utils::Polar2Vector(1500, enemy.Dir()), COLOR_RED);
//         }
//         setSubTask(PlayerRole::makeItGoto(robotNum, gotoPoint, me2ball.dir(), flag));
//     }
    if (taskMode == TaskMode::ZCLEAR){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCLEAR", COLOR_RED);
        CVector offset = me.Pos().x() > -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH ? CVector(800,0) : me.Pos().y() > 0 ? CVector(0, 800) : CVector(0, -800);
        if((me.Pos() - clearStartPos).mod() > 800) offset = CVector(0,0);
        setSubTask(PlayerRole::makeItGoto(robotNum, me.RawPos()+offset, (passTarget - me.Pos()).dir()));
    }
    if (taskMode == TaskMode::ZCHASE){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZCHASE", COLOR_ORANGE);
        TaskT chaseTask;
        chaseTask.executor = robotNum;
        chaseTask.player.pos = passTarget;
        chaseTask.player.kickpower = power;
        chaseTask.player.kick_flag = kick_flag;
        chaseTask.player.motion_mode = PlayerStatus::MotionMode::CHASE_BALL;
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(chaseTask));
    }

    // process before return
    lastTaskMode = taskMode;
    lastVec = robotNum;
    DribbleStatus::Instance()->setDribbleCommand(robotNum, 3);
    _lastCycle = pVision->getCycle();


    return CStatedTask::plan(pVision);
}

CPlayerCommand* CZAttackNew::execute(const CVisionModule* pVision) {
    if (subTask()) {
        return subTask()->execute(pVision);
    }
    return nullptr;
}

double CZAttackNew::PosSafeDist(const CVisionModule* pVision, CGeoPoint& candidate)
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

CGeoPoint CZAttackNew::FinalSelfPassPos(const CVisionModule* pVision)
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

double CZAttackNew::me2interTimeCal(const CVisionModule* pVision, CGeoPoint interPos)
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
double CZAttackNew::enemy2interTimeCal(CGeoPoint enemyPos, CVector enemyVel, CGeoPoint interPos)
{
    double v = enemyVel*(interPos-enemyPos).unit();
    if (v <= 0) return 9999;
    else return enemyPos.dist(interPos)/v;
}

bool CZAttackNew::canSelfPassCheck(const CVisionModule* pVision, CGeoPoint selfPass_nextPos, double selfPass_nextQ)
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

    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), minBreakDist, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);

            //judge enemyTooClose and InFront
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

            //judge enemyTowardsMeenemy_infront_thread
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

bool CZAttackNew::canSelfPassCheckV2(const CVisionModule *pVision)
{
    CGeoPoint nextPos = ZCUDAModule::instance()->getBestSelfPass();
    double bestQ = ZCUDAModule::instance()->getBestSelfPassQ();
    if (bestQ < -9000)
    {
        StopSelfPass = true;
        return false;
    }
    const auto& me = pVision->ourPlayer(task().executor);
    const double enemy_close_thread = fmin(2*me.Pos().dist(nextPos), 2000);
    const double enemy_infront_thread = PARAM::Math::PI/6;
    const auto& ball = pVision->ball();
    CGeoPoint ballPos = ball.Valid()? ball.Pos() : me.RawPos()+Utils::Polar2Vector(PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER, me.Dir());
    std::vector<int> enemyNumVec;
    if (WorldModel::Instance()->getEnemyAmountInArea(me.RawPos(), enemy_close_thread, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 300)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyInfront = (enemy.Pos() - me.RawPos()).theta(nextPos - me.RawPos());
            if (fabs(enemyInfront) < enemy_infront_thread) return false;
        }
    }
    return true;
}


double CZAttackNew::closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum)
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

bool CZAttackNew::teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const
{
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(i == task().executor) continue;
        if(!pVision->ourPlayer(i).Valid()) continue;
        double targetDir = (target - start).dir();
        double blockDir = (pVision->ourPlayer(i).Pos() - start).dir();
        if(pVision->ourPlayer(i).Pos().dist(start) < threshold && fabs(Utils::Normalize(blockDir - targetDir)) < PARAM::Math::PI / 4)
        {
            return true;
        }
    }
    return false;
}

int CZAttackNew::needBlockEnemy(const CVisionModule* pVision, const int &num) const
{
    const CGeoPoint pos = pVision->ourPlayer(num).Pos();
    if(!Utils::InOurPenaltyArea(pos, 1000)) return -1;
    if(!pVision->ball().Valid() || pVision->ball().Vel().mod() < 300) return -1;
    const CGeoLine ballLine(pVision->ball().Pos(), pVision->ball().Vel().dir());
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(!pVision->theirPlayer(i).Valid()) continue;
        CGeoPoint enemy = pVision->theirPlayer(i).Pos();
        double enemy2Goal = (CGeoPoint(-PARAM::Field::PITCH_LENGTH / 2,0) - enemy).dir();
        double enemyDir = pVision->theirPlayer(i).Dir();
        double dirDiff = fabs(Utils::Normalize(enemy2Goal - enemyDir));
        CGeoPoint enemyInterPos = ballLine.projection(enemy);
        if(Utils::InOurPenaltyArea(enemyInterPos, 0))
            enemyInterPos = Utils::MakeOutOfOurPenaltyArea(enemyInterPos, 100, pVision->ball().Vel().dir());
        double enemy2BallLine = enemyInterPos.dist(enemy);
        CGeoPoint meInterPos = ballLine.projection(pos);
        if(Utils::InOurPenaltyArea(meInterPos, 0))
            meInterPos = Utils::MakeOutOfOurPenaltyArea(meInterPos, 100, pVision->ball().Vel().dir());
        double me2BallLine = meInterPos.dist(pos);
        if(enemy2BallLine < 1000 && dirDiff < PARAM::Math::PI / 2 && me2BallLine > enemy2BallLine + 100 
            && Utils::InOurPenaltyArea(enemy, 1000))
        {
            return i;
        }
    }
    return -1;
}

bool CZAttackNew::judgeMiniSelfPass(const CVisionModule* pVision)
{
    double dribble_dist_thread = DRIBBLE_DIST + 50;
    double mini_step = 600;
    double enemy_close_thread = 2*mini_step, enemy_infront_thred = PARAM::Math::PI/3;
    bool frared = RobotSensor::Instance()->IsInfraredOn(task().executor);
    CGeoPoint dribblePoint = RobotSensor::Instance()->dribblePoint(task().executor);
    const auto& me = pVision->ourPlayer(task().executor);
    if (taskMode == TaskMode::ZSELFPASS || SELFPASS_MODE == 0 || !frared) return false;
    if (me.Pos().dist(dribblePoint) < dribble_dist_thread) return false;
    std::vector<int> enemyNumVec;
    double angleOffset = 0;
    if (fabs(me.RotVel()) > 3) angleOffset = me.RotVel() > 0 ? 0.2 : -0.2;
    double targetDir = Utils::Normalize(me.Dir()+angleOffset);
    miniSelfPassPos = me.Pos()+Utils::Polar2Vector(mini_step, targetDir);
    if (ws_debug){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000,-3000), QString("targetDir: %1").arg(targetDir).toLatin1());
        GDebugEngine::Instance()->gui_debug_x(miniSelfPassPos, 2);
    }
    if (!Utils::IsInFieldV2(miniSelfPassPos, 500)) return false;
    if (miniSelfPassPos.dist(dribblePoint) < 1000) return false;
    if (WorldModel::Instance()->getEnemyAmountInArea(miniSelfPassPos, enemy_close_thread, enemyNumVec, 0))
    {
        for (auto enemyNum : enemyNumVec)
        {
            if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
            auto& enemy = pVision->theirPlayer(enemyNum);
            double enemyInfront = (enemy.Pos() - me.RawPos()).theta(Utils::Polar2Vector(1, me.Dir()));
            if (fabs(enemyInfront) < enemy_infront_thred) return false;
        }
    }
    return true;
}