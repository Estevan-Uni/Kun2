#include "ShootModule.h"
#include <ShootRangeList.h>
#include <RobotSensor.h>
#include "BallStatus.h"
#include "GDebugEngine.h"
#include "Compensate.h"
#include<fstream>
#include<sstream>
#include "Global.h"
#include "parammanager.h"
#include "kickregulation.h"
#include "SkillUtils.h"
#include "staticparams.h"
#include "TaskMediator.h"
namespace {
    bool TEST_PASS;
    bool FORCE_SHOOT;
    bool AGGRESSIVE_SHOOT;   //zak add: ignore backs and goalkeeper
//    bool VERBOSE_MODE = false;
    bool isDebug = false;
    bool SHOWALLINFOR = false;
    // double compensatevalue[100][50];
}

CShootModule::CShootModule():keepedCanShoot(false),_leaderCanShoot(false),keepedBestTarget(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)),_leaderBestTarget(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)),
keepedTimeDiff(-9999), _leaderTimeDiff(-9999)
{
//    reset();
    ZSS::ZParamManager::instance()->loadParam(TEST_PASS, "Messi/NoShoot", false);
    ZSS::ZParamManager::instance()->loadParam(FORCE_SHOOT, "Messi/FORCE_SHOOT", false);
    ZSS::ZParamManager::instance()->loadParam(AGGRESSIVE_SHOOT, "Messi/AGGRESSIVE_SHOOT", false);
    // ZSS::ZParamManager::instance()->loadParam(_needBallVel, "Shoot/FlatKickMax", 6300.0);
    ZSS::ZParamManager::instance()->loadParam(minAngle, "Shoot/MinAngle", 4);
    ZSS::ZParamManager::instance()->loadParam(tolerance, "Shoot/Tolerance", 4);    //zak modify: now represent angle tolerance
    ZSS::ZParamManager::instance()->loadParam(stepSize, "Shoot/StepSize", 1);
    ZSS::ZParamManager::instance()->loadParam(responseTime, "Shoot/ResponseTime", 0);
    ZSS::ZParamManager::instance()->loadParam(agressiveresponseTime, "Shoot/AgressiveResponseTime", 0);
    ZSS::ZParamManager::instance()->loadParam(suddenShootTime, "Shoot/SuddenShootTime", 0);
    ZSS::ZParamManager::instance()->loadParam(isDebug, "Shoot/isDebug", false);
    stepSize = stepSize / 180 * PARAM::Math::PI;    //转换为弧度制
    tolerance = tolerance / 180 * PARAM::Math::PI;
    minAngle = minAngle / 180 * PARAM::Math::PI;
    // const string path = PARAM::File::PlayBookPath;
    // string fullname = path + COMPENSATE_FILE_NAME;
    // ifstream infile(fullname.c_str());
    // if (!infile) {
    //     cerr << "error opening file data"<< endl;
    //     exit(-1);
    // }
    // string line;
    // int rowcount;
    // int columncount;
    // getline(infile,line);
    // istringstream lineStream(line);
    // lineStream>>rowcount>>columncount;
    // for (int i =0;i<rowcount;i++){
    //     getline(infile,line);
    //     istringstream lineStream(line);
    //     for(int j=0;j<columncount;j++){
    //         lineStream>>compensatevalue[i][j];
    //     }
    // }
}

// void CShootModule::reset()
// {
//     _kick_valid = false;
//     _is_compensated = false;

//     _raw_kick_dir = 0.0;
//     _compensate_value = 0.0;
//     _real_kick_dir = 1.0;

//     _kick_target = keepedBestTarget;
//     _compensate_factor = 0.0;
// }

// void CShootModule::calculateTolerance(const CGeoPoint& pos)
// {
//     if(Utils::InTheirPenaltyArea(pos, 5 * PARAM::Vehicle::V2::PLAYER_SIZE))
//         tolerance = 100;
//     else
//         tolerance = 100 + pos.dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) / PARAM::Field::PENALTY_AREA_DEPTH * 5;
// }

// bool CShootModule::generateShootDir(const int player)
// {
//     //进行重置
//     reset();
//     CVisionModule* pVision = vision;
//     const MobileVisionT & ball = pVision->ball();
//     const PlayerVisionT & kicker = pVision->ourPlayer(player);
//     const CGeoPoint & ballPos = ball.Pos();
//     const CGeoPoint & kickerPos = kicker.Valid() ? kicker.RawPos() : kicker.Pos();
//     CGeoPoint bestTarget;
//     _kick_valid = generateBestTarget(pVision, bestTarget, ballPos);
//     _kick_target = bestTarget;
//     _raw_kick_dir  = (bestTarget- kickerPos).dir();
//     _real_kick_dir = (bestTarget- kickerPos).dir();
//     //******BestTarget已经确定,對射門力度和方向進行補償******
//     int compensateType = 0;
//     if(RobotSensor::Instance()->fraredOn(player) > 5) {
//         //吸的时间较长，应该用速度合成模型
//         KickRegulation::instance()->regulate(player, _kick_target, _needBallVel, _real_kick_dir);
//         compensateType = 1;
//     }else {
//         //吸的时间较短，查表方式补偿
//         double ballspeed = ball.Vel().mod();

//         double tempdir = (Utils::Normalize(Utils::Normalize(pVision->ball().Vel().dir()+PARAM::Math::PI)-(_kick_target - pVision->ourPlayer(player).Pos()).dir()))*180/PARAM::Math::PI;
//         int ratio = 0;
//         if (tempdir>0){
//             ratio = 1;
//         }else{
//             ratio = -1;
//         }
//         rawdir=abs((Utils::Normalize(Utils::Normalize(pVision->ball().Vel().dir()+PARAM::Math::PI)-(_kick_target - pVision->ourPlayer(player).Pos()).dir()))*180/PARAM::Math::PI);
//         // cout << rawdir << endl;
//         if (rawdir > 70 && rawdir < 110){
//             rawdir = 80;
//         }

//         shoot_speed = ballspeed;
//         shoot_dir = rawdir;

//         _compensate_value = Compensate::Instance()->checkCompensate(ballspeed,rawdir);

//         if (pVision->ball().Vel().mod()<500){
//             _compensate_value = 0;
//         }
//         _real_kick_dir= Utils::Normalize(Utils::Normalize(ratio*_compensate_value*PARAM::Math::PI/180)+_raw_kick_dir);
//         if(pVision->ball().Vel().mod()<500){
//             _real_kick_dir = _raw_kick_dir;
//         }
//         compensateType = 2;
//     }
//     //******Debug信息處理******
//     if (VERBOSE_MODE) {
//         GDebugEngine::Instance()->gui_debug_line(kickerPos,kickerPos+Utils::Polar2Vector(1000,_real_kick_dir),COLOR_CYAN);
//         GDebugEngine::Instance()->gui_debug_line(kickerPos,kickerPos+Utils::Polar2Vector(1000,_raw_kick_dir),COLOR_WHITE);
//         GDebugEngine::Instance()->gui_debug_line(kickerPos,kickerPos+Utils::Polar2Vector(1000,kicker.Dir()),COLOR_BLACK);
//     }
//     if(isDebug)
//     {
//         if(!_kick_valid) {
//             GDebugEngine::Instance()->gui_debug_line(kickerPos, _kick_target, COLOR_BLUE);
//             GDebugEngine::Instance()->gui_debug_x(_kick_target, COLOR_BLUE);
//         }else {
// //            GDebugEngine::Instance()->gui_debug_line(kickerPos, _kick_target, COLOR_RED);
//             GDebugEngine::Instance()->gui_debug_x(_kick_target, COLOR_RED);
//         }
//         GDebugEngine::Instance()->gui_debug_line(kickerPos, kickerPos+Utils::Polar2Vector(1000,_real_kick_dir),COLOR_GREEN);
//         GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(300, -100), QString("%1").arg(compensateType).toLatin1(), COLOR_RED);
//     }
//     return _kick_valid;
// }

// bool CShootModule::canShoot(const CVisionModule *pVision, CGeoPoint shootPos)
// {
//     if(TEST_PASS)
//         return false;
//     //ZPass在禁区附近强制射门
// //    if(Utils::InTheirPenaltyArea(shootPos, 3*PARAM::Vehicle::V2::PLAYER_SIZE) &&
// //            shootPos.x() <= PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH)
// //        return true;
//     // 只剩不多于1辆进攻车时，强开射门.
//     if (FORCE_SHOOT && pVision->getValidNum() <= 2)
//         return true;
// //    // 在后场不射门
// //    if (shootPos.x() < 0)
// //        return false;

//     //进行一般判断，出现可行小球路经即return true，否则return false
//     CGeoPoint bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//     if(shootPos.dist(bestTarget) > 4000)
//         return false;
//      return generateBestTarget(pVision, bestTarget, shootPos, false);
//     //return ShootModule::Instance()->GenerateShootDir(robotNum);
// }

bool CShootModule::theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer)
{
    CGeoPoint startPos;
    if (std::abs(shootPos.x()) < -16000) {
        startPos = pVision->ball().Pos();
    }else {
        startPos = shootPos;
    }
    const CGeoPoint leftPost(-PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2);
    const CGeoPoint rightPost(-PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - startPos).dir();
    const CVector leftPostVel = Utils::Polar2Vector(6500, leftPostAngle);
    const CVector rightPostVel = Utils::Polar2Vector(6500, rightPostAngle);
    const double AngleRange = abs(leftPostAngle - rightPostAngle);
    if(AngleRange < 4 * PARAM::Math::PI / 180)
        return false;
    double ballMoveTime = 0;
    bool leftCanInter = false;
    bool rightCanInter = false;
    while (true) {
        double oneInterTime = 9999;
        ballMoveTime += 0.1;
        CGeoPoint ballPos1 = BallModel::instance()->flatPos(shootPos, leftPostVel, ballMoveTime);
        CGeoPoint ballPos2 = BallModel::instance()->flatPos(shootPos, rightPostVel, ballMoveTime);
        double ballMoveDist = BallModel::instance()->flatMoveDist(leftPostVel, ballMoveTime);
        double ballVel = BallModel::instance()->flatMoveVel(6500, ballMoveTime);
        //截球点坐标
        ballPos1 = shootPos + Utils::Polar2Vector(ballMoveDist, leftPostAngle);
        ballPos2 = shootPos + Utils::Polar2Vector(ballMoveDist, rightPostAngle);
        //已经进球
        if (!Utils::IsInField(ballPos1) || !Utils::IsInField(ballPos2)) {
            return true;
        }
        CVector adjustDir1 = pVision->ourPlayer(TaskMediator::Instance()->goalie()).Pos() - ballPos1;
        CVector adjustDir2 = pVision->ourPlayer(TaskMediator::Instance()->goalie()).Pos() - ballPos2;
        CGeoPoint testPoint1 = ballPos1 + Utils::Polar2Vector(50, adjustDir1.dir());
        CGeoPoint testPoint2 = ballPos2 + Utils::Polar2Vector(50, adjustDir2.dir());
        double interTime1 = predictedTime(pVision->ourPlayer(TaskMediator::Instance()->goalie()), testPoint1);
        double interTime2 = predictedTime(pVision->ourPlayer(TaskMediator::Instance()->goalie()), testPoint2);
        if(interTime1 - ballMoveTime < buffer)
            leftCanInter = true;
        if(interTime2 - ballMoveTime < buffer)
            rightCanInter = true;
        if(leftCanInter && rightCanInter)
            return false;
    }
}

void CShootModule::generateShootInfo(const CVisionModule *pVision)
{
    if(TEST_PASS){
        keepedCanShoot = false;
        _leaderCanShoot = false;
        return;
    }
    if(pVision->ball().Pos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) > 4500){
        keepedCanShoot = false;
        keepedBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
        keepedTimeDiff = -9999;
    }
    else
        calculateTime(pVision, false);
    if(MessiDecision::Instance()->leaderPos().dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)) > 4500){
        _leaderCanShoot = false;
        _leaderBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
        _leaderTimeDiff = -9999;
    }
    else
        calculateTime(pVision, true);
    
    // 只剩不多于1辆进攻车时，强开射门.
    if (FORCE_SHOOT && pVision->getValidNum() <= 2)
        keepedCanShoot = _leaderCanShoot = true;
}

bool CShootModule::canShootFrom(const CVisionModule *pVision, const CGeoPoint &shootPos, double &interTime)
{
    interTime = calculateTime(pVision, false, shootPos);
    return interTime > 0;
}

double CShootModule::calculateTime(const CVisionModule *pVision, const bool isLeader, const CGeoPoint &shootPos)
{
    bool fromPos = false;
    CGeoPoint startPos = isLeader ? MessiDecision::Instance()->leaderPos() : pVision->ball().Valid() ? 
            pVision->ball().Pos() : MessiDecision::Instance()->leaderPos() + Utils::Polar2Vector(100, pVision->ourPlayer(MessiDecision::Instance()->leaderNum()).Dir());
    if(Utils::IsInField(shootPos))  //to reuse the function for calculation from a given shootPos
    {
        startPos = shootPos;
        fromPos = true;
    }
    CGeoPoint bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
    const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - startPos).dir();
    const double responsetime = Utils::InTheirPenaltyArea(startPos, 800) ? agressiveresponseTime : responseTime;
    double bestInterTime = -99999;
    double leftAngle, rightAngle;
    if(abs(leftPostAngle - rightPostAngle) < 2 * tolerance)
    {
        if(fromPos)
            return -9999;
        (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
        (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
        (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
        return -9999;
    }
    if(leftPostAngle > rightPostAngle){
        leftAngle = leftPostAngle - tolerance;
        rightAngle = rightPostAngle + tolerance;
    }
    else{
        leftAngle = leftPostAngle + tolerance;
        rightAngle = rightPostAngle - tolerance;
    }
    const double AngleRange = abs(leftAngle - rightAngle);
    if(AngleRange < minAngle)
    {
        if(!ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, bestTarget, bestInterTime, responsetime))
        {
            if(fromPos)
                return -9999;
            (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
            return -9999;
        }
        else
        {
            if(fromPos)
                return bestInterTime;
            (isLeader ? _leaderCanShoot : keepedCanShoot) = true;
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            return bestInterTime;
        }
    }
    for(int i = 0;  i * stepSize <= AngleRange; i++) {
        double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
        CGeoLine tempLine = CGeoLine(startPos, startPos + Utils::Polar2Vector(10000, tempDir));
        CGeoLineLineIntersection intersect = CGeoLineLineIntersection(tempLine,bottomLine);
        if(intersect.Intersectant()) {
            CGeoPoint tempTarget = intersect.IntersectPoint();
            double interTime;
            ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, interTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
            if(isDebug && SHOWALLINFOR) {
                GDebugEngine::Instance()->gui_debug_x(tempTarget, COLOR_BLACK);
                GDebugEngine::Instance()->gui_debug_msg(tempTarget, QString("%1").arg(interTime).toLatin1(), COLOR_RED);
            }
            if(interTime > bestInterTime) {
                bestInterTime = interTime;
                bestTarget = tempTarget;
            }
        }
    }
    if(fromPos)
        return bestInterTime;
    if(bestInterTime < 0)
    {
        (isLeader ? _leaderCanShoot : keepedCanShoot) = false;
        (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
        (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
    }
    else
    {
        double interTime = -9999;
        bool oldCanShoot = ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, isLeader ? _leaderBestTarget : keepedBestTarget, interTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
        if(!oldCanShoot)
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = -9999;
        (isLeader ? _leaderCanShoot : keepedCanShoot) = true;
        if(isLeader ? _leaderTimeDiff : keepedTimeDiff < 0) //newly available spot, update
        {
            (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
            (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
        }
        else
        {
            if(bestInterTime - (isLeader ? _leaderTimeDiff : keepedTimeDiff) > 0.1)    //new result significantly better than old one, update
            {
                (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
                (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            }
            //old spot not available, update
            else if(!oldCanShoot || interTime < 0.05)
            {
                (isLeader ? _leaderBestTarget : keepedBestTarget) = bestTarget;
                (isLeader ? _leaderTimeDiff : keepedTimeDiff) = bestInterTime;
            }
        }
    }
    if(isDebug)
    {
        GDebugEngine::Instance()->gui_debug_line(startPos, isLeader ? _leaderBestTarget : keepedBestTarget, isLeader ? COLOR_CYAN : COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(isLeader ? _leaderBestTarget : keepedBestTarget, QString("%1").arg(isLeader ? _leaderTimeDiff : keepedTimeDiff).toLatin1(), isLeader ? COLOR_CYAN : COLOR_RED);
    }
    return isLeader ? _leaderTimeDiff : keepedTimeDiff;
}

CGeoPoint CShootModule::getCurrentShootPos(const CVisionModule *pVision, const CGeoPoint &pos, const int playerNum)
{
    // check if the player can shoot at current angle
    if(playerNum != -1)
    {
        CGeoSegment ballLine(pos, pos + Utils::Polar2Vector(5000, pVision->ourPlayer(playerNum).Dir()));
        CGeoSegment goalLine(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2));
        CGeoLineLineIntersection goalIntersect = CGeoLineLineIntersection(ballLine, goalLine);
        if(goalIntersect.Intersectant() && goalLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()) && ballLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()))
        {
            double buffer = 0.0;
            if(!isBlocked(pVision, pos, goalIntersect.IntersectPoint(), buffer))
                return goalIntersect.IntersectPoint();
        }
    }
    // check if any angle is available
    double bestInterTime = -9999;
    CGeoPoint bestTarget;
    const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
    const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱
    const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
    const double leftPostAngle = (leftPost - pos).dir();   //vector.dir()都是弧度制
    const double rightPostAngle = (rightPost - pos).dir();
    double leftAngle, rightAngle;
    if(leftPostAngle > rightPostAngle){
        leftAngle = leftPostAngle - tolerance;
        rightAngle = rightPostAngle + tolerance;
    }
    else{
        leftAngle = leftPostAngle + tolerance;
        rightAngle = rightPostAngle - tolerance;
    }
    const double AngleRange = abs(leftAngle - rightAngle);
    if(AngleRange < minAngle)
    {
        return CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
    }
    for(int i = 0;  i * stepSize <= AngleRange; i++) {
        double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
        CGeoLine tempLine(pos, pos + Utils::Polar2Vector(10000, tempDir));
        CGeoLineLineIntersection tempIntersect(tempLine, bottomLine);
        CGeoSegment shootLine(pos, tempIntersect.IntersectPoint());
        double interTime = -9999;
        isBlocked(pVision, pos, tempIntersect.IntersectPoint(), interTime);
        if(interTime > bestInterTime) {
            bestInterTime = interTime;
            bestTarget = tempIntersect.IntersectPoint();
        }
    }
    return bestTarget;
}

bool CShootModule::canShootNow(const CVisionModule *pVision, const int &playerNum, double &power, CGeoPoint &target)
{
    double ballDir = 0.0;
    power = KickRegulation::instance()->predict(playerNum, power, false, ballDir);
    CGeoSegment ballLine(pVision->ball().Pos(), pVision->ball().Pos() + Utils::Polar2Vector(5000, ballDir));
    CGeoSegment goalLine(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2));
    CGeoLineLineIntersection goalIntersect(ballLine, goalLine);
    if(goalIntersect.Intersectant() && goalLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()) && ballLine.IsPointOnLineOnSegment(goalIntersect.IntersectPoint()))
    {
        double buffer = 0.0;
        const double targetDir = (goalIntersect.IntersectPoint() - pVision->ball().Pos()).dir();
        const double toLeftPostDir = (CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2) - pVision->ball().Pos()).dir();
        const double toRightPostDir = (CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2) - pVision->ball().Pos()).dir();
        const double leftPostAngle = fabs(Utils::Normalize(targetDir - toLeftPostDir));
        const double rightPostAngle = fabs(Utils::Normalize(targetDir - toRightPostDir));
        if(!isBlocked(pVision, pVision->ball().Pos(), goalIntersect.IntersectPoint(), buffer) && buffer > suddenShootTime && 
                leftPostAngle > tolerance && rightPostAngle > tolerance)
        {
            target = goalIntersect.IntersectPoint();
            if(isDebug)
            {
                GDebugEngine::Instance()->gui_debug_line(pVision->ball().Pos(), target, COLOR_PURPLE);
                GDebugEngine::Instance()->gui_debug_msg(target, QString("%1").arg(buffer).toLatin1(), COLOR_PURPLE);
            }
            return true;
        }
    }
    return false;
}

bool CShootModule::isBlocked(const CVisionModule *pVision, const CGeoPoint &shootPos, const CGeoPoint &target, double &buffer)
{
    CGeoSegment shootLine(shootPos, target);
    double bufferTime = 9999;
    // check if any opponent can block the shoot
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++)
    {
        if(!pVision->theirPlayer(i).Valid())
            continue;

        CGeoPoint interPos = shootLine.projection(pVision->theirPlayer(i).Pos());
        if(shootLine.IsPointOnLineOnSegment(interPos))
        {   
            // directly blocked, can't shoot
            if((interPos - pVision->theirPlayer(i).Pos()).mod() < 1.5 * PARAM::Vehicle::V2::PLAYER_SIZE)
            {
                buffer = -9999;
                return true;
            }
            double interTime = predictedTheirTime(pVision->theirPlayer(i), interPos);
            double ballTime = (interPos - shootPos).mod() / 6300;
            if(interTime - ballTime < bufferTime)
                bufferTime = interTime - ballTime;
        } 
    }
    buffer = bufferTime;
    if(buffer < 0)
        return true;
    return false;
}

// bool CShootModule::generateBestTarget(const CVisionModule *pVision, CGeoPoint &bestTarget, const CGeoPoint& pos, const bool findBest)
// {
//     // if (pVision->getCycle() - lastCycle >= 1) {
//     //     isCalculated = false;
//     //     lastCycle = pVision->getCycle();
//     //     keepedCanShoot = false;
//     //     keepedBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//     // }
//     // if(!isCalculated)
//     // {
//         // calculateTolerance(pos);
//         // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("cycle: %1").arg(pVision->getCycle()).toLatin1(), COLOR_RED);
//         CGeoPoint startPos;
//         if (std::abs(pos.x()) > 16000) {
//             startPos = pVision->ball().Pos();
//         }else {
//             startPos = pos;
//         }
//         bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//         // const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2 + tolerance); // 左门柱
//         // const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱 此处不使用tolerance是因为进行stepsize时会自动留有余量，而左门柱是起点
//         const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
//         const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱 zak modify: smart choose tolerance
//         const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
//         const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
//         const double rightPostAngle = (rightPost - startPos).dir();
//         const double responsetime = Utils::InTheirPenaltyArea(startPos, 800) ? agressiveresponseTime : responseTime;
//         double bestInterTime = -99999;
//         CGeoPoint lastTarget = leftPost;
//         double lastInterTime, nowInterTime;
//         double leftAngle, rightAngle;
//         if(abs(leftPostAngle - rightPostAngle) < 2 * tolerance)
//             return false;
//         if(leftPostAngle > rightPostAngle){
//             leftAngle = leftPostAngle - tolerance;
//             rightAngle = rightPostAngle + tolerance;
//         }
//         else{
//             leftAngle = leftPostAngle + tolerance;
//             rightAngle = rightPostAngle - tolerance;
//         }
//         const double AngleRange = abs(leftAngle - rightAngle);
//         // if(AngleRange < 8.0 / 180 * PARAM::Math::PI) //zak note: maybe shoot their keeper?
//         if(AngleRange < minAngle)
//         {
//             return false;
//             // keepedCanShoot = false;
//             // keepedBestTarget = bestTarget;
//             // return keepedCanShoot;
//         }
//         ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, lastTarget, lastInterTime, responsetime);
//         for(int i = 0;  i * stepSize <= AngleRange; i++) {
//             double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
//             CGeoLine tempLine = CGeoLine(startPos, startPos + Utils::Polar2Vector(10000, tempDir));
//             CGeoLineLineIntersection intersect = CGeoLineLineIntersection(tempLine,bottomLine);
//             if(intersect.Intersectant()) {
//                 CGeoPoint tempTarget = intersect.IntersectPoint();
//                 double interTime;
// //                ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, nowInterTime, responsetime);
//                 //zak modify: add options of a more agressive shoot choice
//                 ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, nowInterTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
//                 //interTime = (lastInterTime + nowInterTime) / 2;
//                 interTime = nowInterTime;
//                 if(isDebug && SHOWALLINFOR) {
//                     GDebugEngine::Instance()->gui_debug_x(tempTarget, COLOR_BLACK);
//                     GDebugEngine::Instance()->gui_debug_msg(tempTarget, QString("%1").arg(nowInterTime).toLatin1(), COLOR_RED);
//                 }
//                 if(interTime > bestInterTime) {
//                     bestInterTime = interTime;
// //                    bestTarget = CGeoPoint((lastTarget.x() + tempTarget.x()) / 2, (lastTarget.y() + tempTarget.y()) / 2);
//                     bestTarget = tempTarget;
//                 }
//                 lastTarget = tempTarget;
//                 lastInterTime = nowInterTime;
//                 if(!findBest && bestInterTime > 0)
//                     return true;
//             }
//         }
//         if(isDebug)
//         {
// //            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("%1").arg(bestInterTime).toLatin1(), COLOR_RED);
//             GDebugEngine::Instance()->gui_debug_line(startPos, bestTarget, COLOR_RED);
//         }
//         if(bestInterTime < 0)
//         {
//             // keepedCanShoot = false;
//             // keepedBestTarget = bestTarget;
//             return false;
//         }
//         else
//         {
//             // GDebugEngine::Instance()->gui_debug_x(bestTarget, COLOR_BLACK);
//             // GDebugEngine::Instance()->gui_debug_msg(bestTarget, QString("%1").arg(bestInterTime).toLatin1(), COLOR_RED);
//             // keepedCanShoot = true;
//             // keepedBestTarget = bestTarget;
//             return true;
//         }
//         // return keepedCanShoot;
//     // }
//     // else
//     // {
//     //     bestTarget = keepedBestTarget;
//     //     return keepedCanShoot;
//     // }
// }

// zak add: calculate best target using player's info
// bool CShootModule::generateBestTarget(const CVisionModule *pVision, CGeoPoint &bestTarget, const int playerNum)
// {
//     const PlayerVisionT& me = pVision->ourPlayer(playerNum);
//     if(!me.Valid())
//         return false;
//     CGeoPoint startPos;
//     if (std::abs(me.Pos().x()) > 16000) {
//         startPos = pVision->ball().Pos();
//     }else {
//         startPos = me.Pos();
//     }
//     bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//     const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2);
//     const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);
//     const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
//     const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
//     const double rightPostAngle = (rightPost - startPos).dir();
//     const double responsetime = Utils::InTheirPenaltyArea(startPos, 800) ? agressiveresponseTime : responseTime;
//     double bestInterTime = -99999;
//     double bestScore = -99999;
//     double leftAngle, rightAngle;
//     if(abs(leftPostAngle - rightPostAngle) < 2 * tolerance)
//         return false;
//     if(leftPostAngle > rightPostAngle){
//         leftAngle = leftPostAngle - tolerance;
//         rightAngle = rightPostAngle + tolerance;
//     }
//     else{
//         leftAngle = leftPostAngle + tolerance;
//         rightAngle = rightPostAngle - tolerance;
//     }
//     const double AngleRange = abs(leftAngle - rightAngle);
//     if(AngleRange < minAngle)
//     {
//         return false;
//     }
//     for(int i = 0;  i * stepSize <= AngleRange; i++) {
//         double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
//         CGeoLine tempLine = CGeoLine(startPos, startPos + Utils::Polar2Vector(10000, tempDir));
//         CGeoLineLineIntersection intersect = CGeoLineLineIntersection(tempLine,bottomLine);
//         if(intersect.Intersectant()) {
//             CGeoPoint tempTarget = intersect.IntersectPoint();
//             double interTime;
//             ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, interTime, responsetime, AGGRESSIVE_SHOOT?200:-9999);
//             if(isDebug && SHOWALLINFOR) {
//                 GDebugEngine::Instance()->gui_debug_x(tempTarget, COLOR_BLACK);
//                 GDebugEngine::Instance()->gui_debug_msg(tempTarget, QString("%1").arg(interTime).toLatin1(), COLOR_RED);
//             }
//             double dirDiff = tempDir - me.Dir();
//             if(dirDiff > PARAM::Math::PI)
//                 dirDiff -= 2 * PARAM::Math::PI;
//             else if(dirDiff < -PARAM::Math::PI)
//                 dirDiff += 2 * PARAM::Math::PI;
//             if(interTime > bestInterTime) {
//                 bestInterTime = interTime;
//             }
//             double dirScore = 1 - abs(dirDiff) / PARAM::Math::PI;
//             double turnScore = me.RotVel() < 3 ? 0 : me.RotVel() * dirDiff > 0 ? me.RotVel() / 5 : 0;
//             double score = interTime * 0.6 + dirScore * 0.3 + turnScore * 0.1;
//             if(score > bestScore) {
//                 bestScore = score;
//                 bestTarget = tempTarget;
//             }
//             // if(isDebug)
//             // {
//             //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,2500-i*200), QString("%1,%2,%3").arg(interTime).arg(dirDiff).arg(me.RotVel()).toLatin1(), COLOR_RED);
//             //     GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2500-i*200), QString("%1,%2").arg(i).arg(score).toLatin1(), COLOR_RED);
//             // }
//         }
//     }
//     if(bestInterTime < 0)
//     {
//         return false;
//     }
//     else
//     {
//         // if(isDebug){
//         //     GDebugEngine::Instance()->gui_debug_x(bestTarget, COLOR_BLACK);
//         //     GDebugEngine::Instance()->gui_debug_msg(bestTarget, QString("%1").arg(bestScore).toLatin1(), COLOR_RED);
//         // }
//         return true;
//     }
// }

//  double CShootModule::generateBestTimeDiff(const CVisionModule *pVision, const CGeoPoint &bestTarget, const CGeoPoint& pos)
//  {
//  //    if (pVision->getCycle() - lastCycle >= 1) {
//  //        isCalculated = false;
//  //        lastCycle = pVision->getCycle();
//  //        keepedCanShoot = false;
//  //        keepedBestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
//  //    }
//  //    if(!isCalculated)
//  //    {
//     // calculateTolerance(pos);
//     CGeoPoint startPos;
//     if (std::abs(pos.x()) > 16000) {
//         startPos = pVision->ball().Pos();
//     }else {
//         startPos = pos;
//     }
//     // bestTarget = CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0);
// //  const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2 + tolerance); // 左门柱
// // const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2 - 0.5 * tolerance); // 右门柱 此处不使用tolerance是因为进行stepsize时会自动留有余量，而左门柱是起点
//     const CGeoPoint leftPost(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2); // 左门柱
//     const CGeoPoint rightPost(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2); // 右门柱 zak modify: smart choose tolerance
//     const CGeoLine bottomLine = CGeoLine(leftPost, rightPost);
//     const double leftPostAngle = (leftPost - startPos).dir();   //vector.dir()都是弧度制
//     const double rightPostAngle = (rightPost - startPos).dir();
//     const double responsetime = Utils::InTheirPenaltyArea(startPos, 800) ? responseTime : agressiveresponseTime;
//     double bestInterTime = -99999;
//     CGeoPoint lastTarget = leftPost;
//     double lastInterTime, nowInterTime;
//     double leftAngle, rightAngle;
//     if(leftPostAngle > rightPostAngle){
//         leftAngle = leftPostAngle - tolerance;
//         rightAngle = rightPostAngle + tolerance;
//     }
//     else{
//         leftAngle = leftPostAngle + tolerance;
//         rightAngle = rightPostAngle - tolerance;
//     }
//     const double AngleRange = abs(leftAngle - rightAngle);
//     if(AngleRange < minAngle)
//     {
//     //  keepedCanShoot = false;
//     //  keepedBestTarget = bestTarget;
//         return -99999.0;
//     }
//     ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, lastTarget, lastInterTime, responsetime);
//     for(int i = 0;  i * stepSize <= AngleRange; i++) {
//         double tempDir = leftAngle + (leftAngle > rightAngle ? - i * stepSize : i * stepSize);
//         CGeoLine tempLine = CGeoLine(startPos, startPos + Utils::Polar2Vector(10000, tempDir));
//         CGeoLineLineIntersection intersect = CGeoLineLineIntersection(tempLine,bottomLine);
//         if(intersect.Intersectant()) {
//             CGeoPoint tempTarget = intersect.IntersectPoint();
//             double interTime;
//             ZSkillUtils::instance()->validShootPos(pVision, startPos, 6500, tempTarget, nowInterTime, responsetime);
//             //interTime = (lastInterTime + nowInterTime) / 2;
//             interTime = nowInterTime;
//             if(isDebug && SHOWALLINFOR) {
//                 GDebugEngine::Instance()->gui_debug_x(tempTarget, COLOR_BLACK);
//                 GDebugEngine::Instance()->gui_debug_msg(tempTarget, QString("%1").arg(nowInterTime).toLatin1(), COLOR_RED);
//             }
//             if(interTime > bestInterTime) {
//                 bestInterTime = interTime;
// //                    bestTarget = CGeoPoint((lastTarget.x() + tempTarget.x()) / 2, (lastTarget.y() + tempTarget.y()) / 2);
//                 // bestTarget = tempTarget;
//             }
//             lastTarget = tempTarget;
//             lastInterTime = nowInterTime;
//         }
//     }
// //     if(isDebug)
// //     {
// // //            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("%1").arg(bestInterTime).toLatin1(), COLOR_RED);
// //         GDebugEngine::Instance()->gui_debug_line(startPos, bestTarget, COLOR_RED);
// //     }
//     return bestInterTime;
//  //        if(bestInterTime < 0)
//  //        {
//  //            keepedCanShoot = false;
//  //            keepedBestTarget = bestTarget;
//  //        }
//  //        else
//  //        {
//  //            keepedCanShoot = true;
//  //            keepedBestTarget = bestTarget;
//  //        }
//  //        return keepedCanShoot;
//  //    }
//  //    else
//  //    {
//  //        bestTarget = keepedBestTarget;
//  //        return keepedCanShoot;
//  //    }
//  }
