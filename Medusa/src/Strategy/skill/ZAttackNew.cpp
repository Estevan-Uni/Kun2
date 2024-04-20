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
#include "messidecisionnew.h"


// switches for zattacknew
namespace {
    const int verbose = true;
    double deltaTime = -1.0;//0.0;
    enum class TaskMode{
        ZGET,
        ZPASS,
        ZBREAK_FOR_SHOOT,
        ZBREAK_FOR_PASS,
        ZBREAK_FOR_SELFPASS,
        ZCIRCLE_PASS,
        ZBLOCKING,
        ZMARKING,
        ZSELFPASS,
        ZCLEAR,
        ZCHASE,
        ZSTEP,
        NO_TASK
    };
    auto taskMode = TaskMode::NO_TASK;
    auto lastTaskMode = TaskMode::NO_TASK;
    const double DEBUG_TEXT_MOD = -50*10;
    const double DEBUG_TEXT_DIR = -PARAM::Math::PI/2.5;
    double FRICTION = 135;
    const int maxFrared = 100;
    double IGNORE_CLOSE_ENEMY_DIST = 300;
    bool ws_verbose = false;
    bool ws_debug = false;
    bool Aggressive_Mode = false;
    bool USE_STEP = true;
    int SELFPASS_MODE;
    double SELFPASS_Q_THREAD = -2100;
    double shoot_limit = 0;
    double CHASE_DIR = 45;
    double DRIBBLE_DIST;
    const double passAvoidDist = 2000;
    const double passAvoidAngle = PARAM::Math::PI/12.0;
    const double selfpassAvoidDist = 2000;
    const double selfpassAvoidAngle = PARAM::Math::PI/3.5;

    // step touch
    const double NORMAL_TOUCH_DIR = 70.0;   //根据球踢出后偏移的角度判断是否要touch
    const int STEP_POS_NUM = 7;
    const double STEP_DIST = 600;
}

CZAttackNew::CZAttackNew() : fraredOn(0) {

    bool isYellow = false;
    
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    if (IS_SIMULATION)
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Sim",800);
    else
        ZSS::ZParamManager::instance()->loadParam(FRICTION,"AlertParam/Friction4Real",1520);

    ZSS::ZParamManager::instance()->loadParam(IGNORE_CLOSE_ENEMY_DIST,"Messi/IGNORE_CLOSE_ENEMY_DIST",700);
    keep_theirBall = 0;
    miniSelfPassPos.fill(9999, 9999);
    haveStepped = false;
    lastRobotNum = -1;
    CrossOverPos = CGeoPoint(PARAM::Field::PITCH_LENGTH/2.0-PARAM::Field::PENALTY_AREA_DEPTH-500, 0);
    ZSS::ZParamManager::instance()->loadParam(SELFPASS_MODE, "Messi/SELFPASS_MODE", 0);
    ZSS::ZParamManager::instance()->loadParam(shoot_limit, "Shoot/FlatKickMax", 6300);
    ZSS::ZParamManager::instance()->loadParam(CHASE_DIR, "Messi/CHASE_DIR", 45);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_DIST,"ZBreak/DRIBBLE_DIST",70*10);
    ZSS::ZParamManager::instance()->loadParam(isYellow,"ZAlert/IsYellow",false);
    ZSS::ZParamManager::instance()->loadParam(USE_STEP,"ZAttackNew/USE_STEP",true);

    // USE_STEP = isYellow ? false : true;
}


void CZAttackNew::plan(const CVisionModule* pVision) {
    /* ---------------------------------- Step 1. preprocess vision and lua information ----------------------------------*/
    const auto& ball = pVision->ball();
    const CGeoPoint passTarget = MessiDecisionNew::Instance()->getTarget();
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
    CVector me2target = passTarget - me.Pos();
    CVector enemy2ball = ball.Pos() - enemy.Pos();
    CVector enemy2ourGoal = ourGoal - enemy.Pos();

    // preprocess frared counter
    bool frared = RobotSensor::Instance()->IsInfraredOn(robotNum);
    if(frared) fraredOn = fraredOn > maxFrared ? maxFrared : fraredOn + 1;
    else fraredOn = 0;
    // preprocess flag
    // bool needkick = kick_flag & PlayerStatus::KICK;
    // bool needchip = kick_flag & PlayerStatus::CHIP;
    // bool forcekick = kick_flag & PlayerStatus::FORCE_KICK;
    bool needkick = MessiDecisionNew::Instance()->getCanKick();
    bool needchip = MessiDecisionNew::Instance()->getIsFlat();
    bool forcekick = MessiDecisionNew::Instance()->getCanKickNow();

    // get inter time
    auto ourInterTime = ZSkillUtils::instance()->getOurInterTime(robotNum);
    CGeoPoint ourInterPoint = ZSkillUtils::instance()->getOurInterPoint(robotNum);
    auto theirInterTime = ZSkillUtils::instance()->getTheirInterTime(bestEnemyNum);
    CGeoPoint theirInterPoint = ZSkillUtils::instance()->getTheirInterPoint(bestEnemyNum);

    // preprocess ball status
    string ballStatus = ZSkillUtils::instance()->getBallStatus();
    bool _ourBall = (ballStatus == "Our" || ballStatus == "OurHolding");
    bool _theirBall = (ballStatus == "Their" || ballStatus == "TheirHolding");

    // preprocess other important variables
    bool enemyDribble = enemy2ball.mod() < PARAM::Vehicle::V2::PLAYER_SIZE * 2; // 对方在带球
    bool blocked = teammateBlock(pVision, me.Pos(), passTarget, 300);   // 是否有队友挡住了传球路线
    bool needClearance = Utils::InOurPenaltyArea(me.Pos(), 5 * PARAM::Vehicle::V2::PLAYER_SIZE) && fraredOn > 5 && blocked;
    bool ZSelfPass_ZBreak = false;
    bool MINI_SELFPASS = false;
    double dirDiff = fabs(Utils::Normalize(me.Dir() - (passTarget - me.Pos()).dir())); 
    static CGeoPoint clearStartPos = me.Pos();
    if(fraredOn == 0) clearStartPos = me.Pos();

    // messi interface
    CMessiDecisionNew::LeaderState leaderState = MessiDecisionNew::Instance()->getLeaderState();
    CGeoPoint selfpass_NextPos = CGeoPoint(9999,9999);  // 下一次自传的位置
    selfpass_NextPos = MessiDecisionNew::Instance()->getDribbleTarget();

    //wanglijie add not necessary
    CrossOverPos = MessiDecisionNew::Instance()->getFinalSelfPassPos();
    ZCUDAModule::instance()->setNeymar(robotNum);
    ZCUDAModule::instance()->setNeymarPos(CrossOverPos);    
    
    /* ---------------------------------- Step 2. judge basic task mode ----------------------------------*/


    // ourball
    if (!_theirBall || fraredOn > 10) {
        switch (leaderState) {
            // decide to shoot goal
            case CMessiDecisionNew::LeaderStates::Shoot: {
                // shoot goal basic judge
                bool isShootingGoal = Utils::InTheirPenaltyArea(passTarget, 0); // 目标点发在对方禁区内，说明是射门
                bool inTheirPenalty = Utils::InTheirPenaltyArea(me.Pos(), 1000); // 在对方禁区附近

                // can shoot goal
                if (isShootingGoal && (needkick || forcekick) && frared || !inTheirPenalty) {
                    taskMode = TaskMode::ZGET;
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Shoot", COLOR_ORANGE);
                }
                // cannot shoot goal
                else {
                    taskMode = TaskMode::ZBREAK_FOR_SHOOT;
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Prepare for Shoot", COLOR_PURPLE);
                }
            } break;

            // decide to pass to teammate
            case CMessiDecisionNew::LeaderStates::Pass: {
                // bool needAvoidEnemy = false;
                // std::vector<int> enemyNumVec;
                // if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), passAvoidDist, enemyNumVec, 0)) {
                //     for (auto enemyNum : enemyNumVec) {
                //         if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
                //         bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me.Dir())) < passAvoidAngle;
                //         bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= IGNORE_CLOSE_ENEMY_DIST;
                //         needAvoidEnemy = enemyInFront || enemyTooClose;
                //         if (needAvoidEnemy) break;
                //     }
                // }
                // if (theirInterTime < 0.50 /* || needAvoidEnemy */) {
                //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "ZBreak for Pass", COLOR_ORANGE);
                //     taskMode = TaskMode::ZBREAK_FOR_PASS;
                // }
                // else {
                //     if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Pass", COLOR_ORANGE);
                //     taskMode = TaskMode::ZGET;
                // }
                taskMode = TaskMode::ZBREAK_FOR_PASS;
                if(verbose) {
                    // // enemyInFront detect area
                    // GDebugEngine::Instance()->gui_debug_arc(me.Pos(), passAvoidDist, Utils::Normalize(me.Dir() - passAvoidAngle) / PARAM::Math::PI * 180, Utils::Normalize(2*passAvoidAngle) / PARAM::Math::PI * 180, COLOR_ORANGE);
                    // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(passAvoidDist, me.Dir() - passAvoidAngle), COLOR_ORANGE);
                    // GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(passAvoidDist, me.Dir() + passAvoidAngle), COLOR_ORANGE); 
                    // // enemyTooClose detect area
                    // GDebugEngine::Instance()->gui_debug_arc(me.Pos(), IGNORE_CLOSE_ENEMY_DIST, 0, 360, COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Pass", COLOR_ORANGE);
                }
            } break;

            // deceide to dribble to target point
            case CMessiDecisionNew::LeaderStates::Dribble: {
                bool needAvoidEnemy = false;
                std::vector<int> enemyNumVec;
                const double enemyCloseThres = fmin(2*me.Pos().dist(CrossOverPos), selfpassAvoidDist);
                if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), enemyCloseThres, enemyNumVec, 0)) {
                    for (auto enemyNum : enemyNumVec) {
                        if(Utils::InTheirPenaltyArea(pVision->theirPlayer(enemyNum).Pos(), 0)) continue;
                        bool enemyInFront = fabs(Utils::Normalize((pVision->theirPlayer(enemyNum).Pos() - me.Pos()).dir() - me.Dir())) < selfpassAvoidAngle;
                        // bool enemyTooClose = pVision->theirPlayer(enemyNum).Pos().dist(me.Pos()) <= IGNORE_CLOSE_ENEMY_DIST;
                        bool enemyTooClose = false;
                        needAvoidEnemy = enemyInFront || enemyTooClose;
                        if (needAvoidEnemy) break;
                    }
                }
                if (needAvoidEnemy || ball.Vel().mod() > 2000) {
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "ZBreak for Selfpass", COLOR_ORANGE);
                    selfpassLastCycle = 0;
                    taskMode = TaskMode::ZBREAK_FOR_SELFPASS;
                }
                else {
                    if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD - 200, DEBUG_TEXT_DIR), "Selfpass", COLOR_ORANGE);
                    if (selfpassLastCycle == 0) selfpassLastCycle = pVision->getCycle();
                    taskMode = TaskMode::ZSELFPASS;
                }
                if(verbose) {
                    // enemyInFront detect area
                    GDebugEngine::Instance()->gui_debug_arc(me.Pos(), selfpassAvoidDist, Utils::Normalize(me.Dir() - selfpassAvoidAngle) / PARAM::Math::PI * 180, 2*selfpassAvoidAngle / PARAM::Math::PI * 180, COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, me.Dir() - selfpassAvoidAngle), COLOR_ORANGE);
                    GDebugEngine::Instance()->gui_debug_line(me.Pos(), me.Pos()+Utils::Polar2Vector(selfpassAvoidDist, me.Dir() + selfpassAvoidAngle), COLOR_ORANGE); 
                    // enemyTooClose detect area
                    GDebugEngine::Instance()->gui_debug_arc(me.Pos(), IGNORE_CLOSE_ENEMY_DIST, 0, 360, COLOR_ORANGE);
                }
            } break;

            default:
                break;
        }
        // debug
        if(verbose) { 
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "OurBall", COLOR_ORANGE);
        }
    }

    // theirball
    else {
        keep_theirBall++;
        bool enemyHoldBall = enemy2ball.mod() < 20*10 && fabs(Utils::Normalize(enemy.Dir() - enemy2ball.dir())) < PARAM::Math::PI/4;
        bool enemyFaceGoal = fabs(Utils::Normalize(enemy2ourGoal.dir() - enemy.Dir())) < PARAM::Math::PI/2;
        taskMode = TaskMode::ZGET;

        //debug
        if(verbose) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(2*DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "TheirBall", COLOR_ORANGE);
        }
    }

    /* ---------------------------------- Step 3. judge advanced task mode ----------------------------------*/

    // holding ball
    if(fraredOn > 10) {

    }

    // not holding ball
    else {

        // judge step
        CVector interPoint2target = passTarget - ourInterPoint;
        double touchDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - interPoint2target.dir()));
        std::vector<int> enemyNumVec500;
        std::vector<int> enemyNumVec700;
        WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 500, enemyNumVec500, 0);
        WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 700, enemyNumVec700, 0);
        if(USE_STEP && 
        leaderState != CMessiDecisionNew::LeaderStates::Shoot &&   // do not use step touch when shooting
        // touchDiff > 45.0 / 180.0 * PARAM::Math::PI &&  // do not use step touch when can inter touch directly to target
        enemyNumVec500.size() == 0 &&  // do not use step touch when enemy too close
        enemyNumVec700.size() <= 1 &&  // do not use step touch when too many enemy around
        ball.X() > -1000     // do not use step touch when ball is near our goal
        ) {
            // if(me2ball.mod() > 240) {    
            CVector interPoint2target = passTarget - ourInterPoint;
            CVector interPoint2ball = ball.Pos() - ourInterPoint;
            double ballAngleDiff = fabs(Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - me.Dir()));
            double touch_dir = NORMAL_TOUCH_DIR / 180.0 * PARAM::Math::PI;
            if (ballAngleDiff < touch_dir * 1.8 && ball.Vel().mod() > 800 && 
                me2target.mod() > STEP_DIST * 2.5
            ) { // May touch
                double bestScore = -9999;
                for(int i=0;i<STEP_POS_NUM;i++) {
                    double step_dir = Utils::Normalize(/* me.Dir() */interPoint2ball.dir() + touch_dir / STEP_POS_NUM * i*2 - touch_dir );
                    CGeoPoint step_pos = me.Pos() + Utils::Polar2Vector(STEP_DIST, step_dir);
                    double score = 0;

                    // for debug
                    double enemy2projscore = 0;
                    double enemy2stepscore = 0;
                    double enemypredict2stepscore = 0;
                    double target2stepscore = 0;
                    double dirDiffScore = 0;

                    // calculate score by enemy around
                    CGeoLine step_line(me.Pos(),me.Pos() + Utils::Polar2Vector(9999, step_dir));
                    std::vector<int> enemyNumVec;
                    if (WorldModel::Instance()->getEnemyAmountInArea(me.Pos(), 3000, enemyNumVec, 0)) {
                        for (auto enemyNum : enemyNumVec) {
                            CGeoPoint enemyPos = pVision->theirPlayer(enemyNum).Pos();
                            CGeoPoint proj = step_line.projection(enemyPos);

                            if(Utils::InTheirPenaltyArea(enemyPos, 0)) continue;

                            double enemy2proj = (enemyPos-proj).mod();
                            // double enemy2me = (enemyPos-me.Pos()).mod() * 0.33;
                            double enemy2step = (enemyPos-step_pos).mod();

                            if((enemyPos - me.Pos()).theta(Utils::Polar2Vector(100,me.Dir())) > PARAM::Math::PI / 2.0) {
                                // enemy behind me
                                enemy2proj /= 6;
                                enemy2step /= 6;
                            }
                            

                            // method 1: use maximum distance
                            // score = fmax(score, enemy2proj + enemy2step/*  + enemy2me + target2step */);

                            // method 2: use sum of distance
                            score += enemy2proj + enemy2step;

                            // for debug
                            enemy2projscore += enemy2proj;
                            enemy2stepscore += enemy2step;

                        }
                    }
                    score /= (enemyNumVec.size() + 1);
                    enemy2projscore /= (enemyNumVec.size() + 1);
                    enemy2stepscore /= (enemyNumVec.size() + 1);

                    // double target2step = (3000 - (passTarget-step_pos).mod()) * 0.15;
                    double target2step = (-fabs(Utils::Normalize(me2target.dir() - step_dir))) * 700;
                    double beta = Utils::Normalize(ball.Vel().dir() + PARAM::Math::PI - (step_pos - me.RawPos()).dir());
                    double dirDiff = (-fabs(Utils::Normalize(step_dir - me.Dir()+beta/2))) * (3000 - me2ball.mod()) * 0.15;

                    score += target2step + dirDiff;

                    // out of legal area
                    if(Utils::InTheirPenaltyArea(step_pos, 80) ||
                        Utils::InOurPenaltyArea(step_pos, 80) ||
                        !Utils::IsInField(step_pos, 80)
                    ) {
                        score = -9999;
                    }

                    // for debug
                    target2stepscore = target2step;
                    dirDiffScore = dirDiff;

                    // select the pos with highest score
                    if(score > bestScore) {
                        bestStepPos = step_pos;
                        bestScore = score;
                    }


                    if(verbose) {
                        GDebugEngine::Instance()->gui_debug_x(step_pos, COLOR_WHITE);
                        GDebugEngine::Instance()->gui_debug_msg(step_pos,QString("%1").arg(int(score)).toLatin1(), COLOR_WHITE, 0, 50);
                        GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(200, step_dir),QString("%1").arg(int(enemy2projscore)).toLatin1(), COLOR_YELLOW, 0, 50);
                        GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(400, step_dir),QString("%1").arg(int(enemy2stepscore)).toLatin1(), COLOR_CYAN, 0, 50);
                        GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(600, step_dir),QString("%1").arg(int(target2stepscore)).toLatin1(), COLOR_GREEN, 0, 50);
                        GDebugEngine::Instance()->gui_debug_msg(step_pos+Utils::Polar2Vector(800, step_dir),QString("%1").arg(int(dirDiffScore)).toLatin1(), COLOR_RED, 0, 50);
                    }
                }

                if(bestScore > -8888) {
                        taskMode = TaskMode::ZSTEP;
                }
            }
            // }
            // else {  // ball is too close, cannot change step touch pos
            //     taskMode = TaskMode::ZSTEP;

            //     if(verbose) {
            //         GDebugEngine::Instance()->gui_debug_x(bestStepPos, COLOR_WHITE);
            //     }
            // }
        }
    }

    // if(WorldModel::Instance()->IsBallKicked(robotNum)) haveStepped = true;
    // if(lastRobotNum != robotNum) haveStepped = false;

    /* ---------------------------------- Step 4. set subtask ----------------------------------*/

    // default: don't fix receiver
    MessiDecisionNew::Instance()->fixedReceiver(false);

    if (taskMode == TaskMode::ZGET){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZGET", COLOR_RED);
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, kick_flag, passTarget, waitPos, power, precision));
    }
    if (taskMode == TaskMode::ZBREAK_FOR_SHOOT) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK_FOR_SHOOT", COLOR_RED);
        setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
    }
    if (taskMode == TaskMode::ZBREAK_FOR_PASS){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
        setSubTask(PlayerRole::makeItZBreak(robotNum, passTarget, power, kick_flag, precision));
    }
    if (taskMode == TaskMode::ZBREAK_FOR_SELFPASS){
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZBREAK", COLOR_RED);
        setSubTask(PlayerRole::makeItZBreak(robotNum, selfpass_NextPos, power, 0, precision));
        MessiDecisionNew::Instance()->fixedReceiver(true); //wang lijie add
    }
    if (taskMode == TaskMode::ZSELFPASS) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSELFPASS", COLOR_RED);
        double selfpass_angle = (theirGoal-CrossOverPos).dir();
        setSubTask(PlayerRole::makeItSelfPass(robotNum, CrossOverPos, selfpass_angle, 0));
        MessiDecisionNew::Instance()->fixedReceiver(true);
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
    if(taskMode == TaskMode::ZSTEP) {
        if(verbose) GDebugEngine::Instance()->gui_debug_msg(me.Pos()+ Utils::Polar2Vector(DEBUG_TEXT_MOD, DEBUG_TEXT_DIR), "ZSTEP", COLOR_RED);
        double step_power = IS_SIMULATION ? 1500 : 1000;
        setSubTask(PlayerRole::makeItGetBallV4(robotNum, PlayerStatus::KICK, bestStepPos, waitPos, step_power, precision));
        // setSubTask(PlayerRole::makeItChaseBall(robotNum, bestStepPos, me.Dir()));
        MessiDecisionNew::Instance()->fixedReceiver(true);
    }

    if(pVision->getCycle() - selfpassLastCycle < 40){
        MessiDecisionNew::Instance()->fixedReceiver(true);
    }
    // process before return
    lastTaskMode = taskMode;
    lastRobotNum = robotNum;
    lastBestStepPos = bestStepPos;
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
