#include "passposevaluate.h"
#include "staticparams.h"
#include "Global.h"
#include "ShootRangeList.h"
#include "RefereeBoxIf.h"
#include "parammanager.h"
namespace  {
    bool FREE_KICK_DEBUG = false;

    int FREEKICK_RANGE = 1200;

    double BREAKTHROUGH_INCLINATION = 0.0;

    // 传球点的参数
    namespace PASS_PARAM {
    const float wDist = 0.15f;             //0.15f;
    const float wPassLineDist = 0.1;
    const float wTurnAngle = 0.1; //0.1;
    const float wClosestEnemyDist = 0.10f;
    const float wUnderPass = 0.15;  //0
    const float wFrontPass = 0.15;  //zak add: avoid dangerous pass in back field
    const float wPassDist = 0.1;    //zak add: not too close
    const float minPassDist = 1500;
    const float minchipPassDist = 3000;
    const int minSelfPassDist = static_cast<int>(2*PARAM::Vehicle::V2::PLAYER_SIZE);
    }
    // 射门点的参数
    namespace SHOOT_PARAM {
    const float wShootAngle = 0.20f;
    const float wDist = 0.2f;
    const float wRefracAngle = 0.15f;
    const float wAngle2Goal = 0.1f;
    const float wPassLineDist = 0.05;
    const float wGuardTime = 0.07f;
    }
    // 任意球的参数
    namespace FREE_KICK_PARAM {
    const float wShootAngle = 0.3f;
    const float wClosestEnemyDist = 0.1f;
    const double wDist = 0.2;
    const float wRefracAngle = 0.0f;
    double wAngle2Goal = 0.0;
    const float wGuardTime = 0.1f;
    const float wSector = 0.0f;
    const float wPassLineDist = 0.8f;
    double min2PenaltyDist = 500;
    }


}
CPassPosEvaluate::CPassPosEvaluate(){
    ZSS::ZParamManager::instance()->loadParam(FREEKICK_RANGE, "FreeKick/range", 1000);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_DEBUG, "FreeKick/DEBUG", false);
    ZSS::ZParamManager::instance()->loadParam(BREAKTHROUGH_INCLINATION, "Messi/BREAKTHROUGH_INCLINATION", 0.0);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_PARAM::wAngle2Goal, "FreeKick/Angle2Goal", 0.0);
    ZSS::ZParamManager::instance()->loadParam(FREE_KICK_PARAM::min2PenaltyDist, "FreeKick/ToPenaltyDist", 500);
}

float CPassPosEvaluate::evaluateSelfPass(CGeoPoint candidate, CGeoPoint neymarPos, float neymarDir, float rotVel, CGeoPoint finalPos)
{
    float basic_score = 100.0;
    float alpha_score, beta_score;
    float alpha_factor = -30, beta_factor = -150, deduction_factor = -100;
    CVector me2nextVec = candidate-neymarPos;
    CVector meVec = Utils::Polar2Vector(1, neymarDir);

    //turn_angle part
    float alpha = me2nextVec.theta(meVec);
    alpha_score = alpha_factor*fabs(alpha);
    //reversal turn deduction
    if (alpha*rotVel<0) alpha_score += deduction_factor*fabs(alpha*rotVel);
    //next step turn_angle part
    CVector next2finalVec = finalPos-candidate;
    float beta = next2finalVec.theta(me2nextVec);
    beta_score = beta_factor*fabs(beta);

    return alpha_score + beta_score + basic_score;
}
std::vector<float> CPassPosEvaluate::evaluateFunc(CGeoPoint candidate,CGeoPoint leaderPos,EvaluateMode mode){
    std::vector<float> scores;
    CGeoPoint p0(candidate), p1(PARAM::Field::PITCH_LENGTH / 2, -PARAM::Field::GOAL_WIDTH / 2), p2(PARAM::Field::PITCH_LENGTH / 2, PARAM::Field::GOAL_WIDTH / 2);

    // 計算有效射門角度
    float shootAngle = 0;
    CShootRangeList shootRangeList(vision, 1, p0);
    const CValueRangeList& shootRange = shootRangeList.getShootRange();
    if (shootRange.size() > 0) {
        auto bestRange = shootRange.getMaxRangeWidth();
        if(bestRange) {
            shootAngle = bestRange->getWidth();
        }
    }
    // 計算折射角,折射角越小越适合touch，touch角度要求小于60度
    CVector v1 = leaderPos - p0;
    CVector v2 = p1.midPoint(p2) - p0;
    float refracAngle = fabs(v1.dir() - v2.dir());
    refracAngle = refracAngle > PARAM::Math::PI ? 2*PARAM::Math::PI - refracAngle : refracAngle;
    // 計算離球門的距離
    float defDist = fabs(p0.dist(CGeoPoint(PARAM::Field::PITCH_LENGTH / 2, 0)));
    float Angle2Goal = fabs(fabs(Utils::Normalize(v2.dir())) - PARAM::Math::PI / 4);
    float Angle2Goal4FreeKick = (fabs(Utils::Normalize(v2.dir())) < PARAM::Math::PI / 4.0f && fabs(Utils::Normalize(v2.dir())) > PARAM::Math::PI / 9.0f) ? 1 : 0;
    // 計算敵方到傳球線的距離
//    float passLineDist = 9999;
//    CGeoSegment BallLine(vision->ball().Pos(), p0);
//    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
//        if(!vision->theirPlayer(i ).Valid())
//            continue;
//        CGeoPoint targetPos = vision->theirPlayer(i ).Pos();
//        float dist = std::min(BallLine.dist2Point(targetPos), 1000.0);
//        if(dist < passLineDist)
//            passLineDist = dist;
//    }
    //zak debug: teammate on pass line
    float passLineDist = 9999;
    CGeoSegment BallLine(vision->ball().Pos(), p0);
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        CGeoPoint targetPos = vision->theirPlayer(i).Pos();
        float dist = std::min(BallLine.dist2Point(targetPos), 1000.0);
        if(dist < passLineDist)
            passLineDist = dist;
    }
    for(int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->ourPlayer(i).Valid())
            continue;
        CGeoPoint targetPos = vision->ourPlayer(i).Pos();
        float dist = std::min(BallLine.dist2Point(targetPos), 1000.0);
        if(dist < passLineDist)
            passLineDist = dist;
    }
    // 计算接球转身传球需要的角度
    CGeoPoint ballPos = vision->ball().Pos();
    CVector leaderToBall = ballPos - leaderPos;
    CVector leaderToPassPos = p0 - leaderPos;
    float turnAngle = fabs(leaderToBall.dir() - leaderToPassPos.dir());
    turnAngle = turnAngle > PARAM::Math::PI ? 2*PARAM::Math::PI - turnAngle : turnAngle;
    if(ballPos.x() < leaderPos.x()) turnAngle = PARAM::Math::PI;
    // 安全性 计算最近的敌方车的距离
    float closestEnemyDist = 9999;
    float closestEnemyDistToMe = 9999;
    for (int i=0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(!vision->theirPlayer(i).Valid())
            continue;
        if(Utils::InTheirPenaltyArea(vision->theirPlayer(i).Pos(), 0))
            continue;
        if(vision->theirPlayer(i).Pos().dist(p0) < closestEnemyDist)
            closestEnemyDist = vision->theirPlayer(i).Pos().dist(p0);
        if(vision->theirPlayer(i).Pos().dist(leaderPos) < closestEnemyDistToMe)
            closestEnemyDistToMe = vision->theirPlayer(i).Pos().dist(leaderPos);
    }
    // 下底传中 zak modify to fit mullerrun and TIKI_TAKA
    bool sideOfPenalty = (p0.x() < PARAM::Field::PITCH_LENGTH/2 && p0.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 500 &&
                          (p0.y() < -PARAM::Field::PENALTY_AREA_WIDTH / 2 || p0.y() > PARAM::Field::PENALTY_AREA_WIDTH / 2));
    bool inFrontOfPenalty = (p0.x() < PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH && p0.x() > PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - 2500 &&
                            p0.y() > -PARAM::Field::PENALTY_AREA_WIDTH / 2 && p0.y() < PARAM::Field::PENALTY_AREA_WIDTH / 2);
//    float underPass =  sideOfPenalty || inFrontOfPenalty ? 1 : 0;
    float underPass = 0;
    if(sideOfPenalty)   underPass = 2.0 - (PARAM::Field::PITCH_LENGTH / 2 - p0.x()) / (PARAM::Field::PENALTY_AREA_DEPTH + 500);
    if(inFrontOfPenalty)  underPass = 0.2;
    //预测后卫
    float guardMinTime = 9999;
//    auto& ballp = vision->Ball().Pos();
    CGeoSegment shootLine1(p0, p1), shootLine2(p0, p2);
    CGeoPoint p = WorldModel::Instance()->penaltyIntersection(shootLine1),
              q = WorldModel::Instance()->penaltyIntersection(shootLine2);
    WorldModel::Instance()->normalizeCoordinate(p);
    WorldModel::Instance()->normalizeCoordinate(q);
//    GDebugEngine::Instance()->gui_debug_msg(p, "IP",COLOR_RED);
//    GDebugEngine::Instance()->gui_debug_msg(q,"IQ", COLOR_RED);
    for(int i = 1; i < PARAM::Field::MAX_PLAYER; i++) {
        const PlayerVisionT& enemy = vision->theirPlayer(i);
        if (!Utils::InTheirPenaltyArea(enemy.Pos(), 0) && Utils::InTheirPenaltyArea(enemy.Pos(), 50)) {
            float pTime = WorldModel::Instance()->preditTheirGuard(enemy, p);
            float qTime = WorldModel::Instance()->preditTheirGuard(enemy, q);
            if (pTime < guardMinTime) {
                guardMinTime = pTime;
            }
            if (qTime < guardMinTime) {
                guardMinTime = qTime;
            }
        }
    }

    float sectorScore;
    float candiDir = RUNPOS_PARAM::maxSectorDir;
    float candiDist = RUNPOS_PARAM::maxSectorDist;
//    float candiDir = (candidate - ball.Pos()).dir();
//    float candiDist = candidate.dist(ball.Pos());
    for (int i = 0; i < PARAM::Field::MAX_PLAYER; i++) {
        if(vision->theirPlayer(i).Valid()) {
            const PlayerVisionT& enemy = vision->theirPlayer(i);
            float baseDir = (enemy.Pos() - vision->ball().Pos()).dir();
            float baseDist = enemy.Pos().dist(vision->ball().Pos());
//            if (fabs(Utils::Normalize(candiDir - baseDir)) < RUNPOS_PARAM::maxSectorDir && candiDist > baseDist) {
//                candiDir = fabs(Utils::Normalize(candiDir - baseDir));
//                candiDist = (candiDist - baseDist) > RUNPOS_PARAM::maxSectorDist ? RUNPOS_PARAM::maxSectorDist : candiDist - baseDist;
//            }
            if (fabs(Utils::Normalize((candidate - vision->ball().Pos()).dir() - baseDir)) < RUNPOS_PARAM::maxSectorDir && candidate.dist(vision->ball().Pos()) > baseDist) {
                candiDir = std::min(fabs(Utils::Normalize((candidate - vision->ball().Pos()).dir() - baseDir)), double(candiDir));
                candiDist = std::min(candidate.dist(vision->ball().Pos()), double(candiDist));
            }
        }
    }
    // zak add: avoid dangerous pass in backfield
    float frontPassScore = candidate.x() - leaderPos.x();
    // zak add: not too close
    float passDist = (candidate - leaderPos).mod();

    // 归一化
    shootAngle = shootAngle > 25 ? 1 : shootAngle/25;
    refracAngle = refracAngle < PARAM::Math::PI/6 ? PARAM::Math::PI/6 : refracAngle;
    refracAngle = defDist < PARAM::Field::PITCH_LENGTH/2 ? 1 - refracAngle/PARAM::Math::PI : 0;  // 折射角在一定范围内给固定奖励
    defDist = 1 - defDist/PARAM::Field::PITCH_LENGTH;
    Angle2Goal = 1 - Angle2Goal/PARAM::Math::PI;
    passLineDist = passLineDist > 1500 ? 1 : passLineDist / 1500;
    turnAngle = turnAngle < PARAM::Math::PI/12 ? PARAM::Math::PI/12 : turnAngle;
    turnAngle = 1 - turnAngle/PARAM::Math::PI;
    closestEnemyDist = closestEnemyDist > 1000 ? 1 : (closestEnemyDist < 50 ? 0 : (closestEnemyDist - 50)/1000);
    guardMinTime = guardMinTime > 999 ? 0 : guardMinTime > 2.0 ? 1 : guardMinTime / 2.0;
    sectorScore = candiDir / RUNPOS_PARAM::maxSectorDir * 0.3f + candiDist / RUNPOS_PARAM::maxSectorDist * 0.7f;
    frontPassScore = frontPassScore > PARAM::Field::PITCH_LENGTH / 6 ? 1 : frontPassScore / PARAM::Field::PITCH_LENGTH / 6;
    passDist = passDist > PARAM::Field::PITCH_WIDTH / 6 ? 1 : passDist / PARAM::Field::PITCH_WIDTH / 6;
    float selfPassScore = ((candidate - leaderPos).mod() < 900.0 && closestEnemyDistToMe < 700 && !Utils::InTheirPenaltyArea(candidate, 1500))? BREAKTHROUGH_INCLINATION: 0.0;
//    if((candidate - leaderPos).mod() < 1000.0) printf("selfpass:%f\n",selfPassScore);
    float totalWeight = 0;
    switch (mode) {
    case PASS:
        totalWeight = PASS_PARAM::wDist + PASS_PARAM::wPassLineDist + PASS_PARAM::wTurnAngle
                 + PASS_PARAM::wClosestEnemyDist + PASS_PARAM::wUnderPass + PASS_PARAM::wPassDist;
        scores.push_back(1/totalWeight * 100 * (PASS_PARAM::wDist * defDist
                         + PASS_PARAM::wPassLineDist * passLineDist
                         + PASS_PARAM::wTurnAngle * turnAngle
                         + PASS_PARAM::wClosestEnemyDist * closestEnemyDist
                         + PASS_PARAM::wUnderPass * underPass
                         + PASS_PARAM::wPassDist * passDist) + selfPassScore);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wUnderPass * underPass);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wPassDist * passDist);
        break;
    case SHOOT:
        totalWeight = SHOOT_PARAM::wShootAngle + SHOOT_PARAM::wRefracAngle
                + SHOOT_PARAM::wAngle2Goal + SHOOT_PARAM::wDist + SHOOT_PARAM::wPassLineDist + SHOOT_PARAM::wGuardTime;
        scores.push_back(1/totalWeight * 100 * (SHOOT_PARAM::wShootAngle * shootAngle
                         + SHOOT_PARAM::wRefracAngle * refracAngle
                         + SHOOT_PARAM::wDist * defDist
                         + SHOOT_PARAM::wAngle2Goal * Angle2Goal
                         + SHOOT_PARAM::wPassLineDist * passLineDist
                         + SHOOT_PARAM::wGuardTime * guardMinTime));
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wRefracAngle * refracAngle);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wAngle2Goal * Angle2Goal);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wPassLineDist * passLineDist);
        scores.push_back(1/totalWeight * 100 * SHOOT_PARAM::wGuardTime * guardMinTime);
        break;
    case FREE_KICK:
        totalWeight = FREE_KICK_PARAM::wShootAngle + FREE_KICK_PARAM::wClosestEnemyDist + FREE_KICK_PARAM::wRefracAngle
                + FREE_KICK_PARAM::wAngle2Goal + FREE_KICK_PARAM::wDist + FREE_KICK_PARAM::wGuardTime + FREE_KICK_PARAM::wSector + FREE_KICK_PARAM::wPassLineDist;
        scores.push_back(1/totalWeight * 100 * (FREE_KICK_PARAM::wShootAngle * shootAngle
                         + FREE_KICK_PARAM::wClosestEnemyDist * closestEnemyDist
                         + FREE_KICK_PARAM::wRefracAngle * refracAngle
                         + FREE_KICK_PARAM::wDist * defDist
                         + FREE_KICK_PARAM::wAngle2Goal * Angle2Goal4FreeKick
                         + FREE_KICK_PARAM::wGuardTime * guardMinTime
                         + FREE_KICK_PARAM::wSector * sectorScore
                         + FREE_KICK_PARAM::wPassLineDist * passLineDist));
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wShootAngle * shootAngle);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wClosestEnemyDist * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wRefracAngle * refracAngle);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wAngle2Goal * Angle2Goal4FreeKick);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wGuardTime * guardMinTime);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wSector * sectorScore);
        scores.push_back(1/totalWeight * 100 * FREE_KICK_PARAM::wPassLineDist * passLineDist);
        break;
    //zak add: fit mullerrun
    case SUPPORT:
        totalWeight = PASS_PARAM::wDist + 0.25/*pass line dist*/
                + PASS_PARAM::wTurnAngle + 0.55/*closest enemy dist*/ + PASS_PARAM::wUnderPass;
        scores.push_back(1/totalWeight * 100 * (PASS_PARAM::wDist * defDist
                         + 0.25 * passLineDist
                         + PASS_PARAM::wTurnAngle * turnAngle
                         + 0.55 * closestEnemyDist
                         + PASS_PARAM::wUnderPass * underPass) + selfPassScore);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wDist * defDist);
        scores.push_back(1/totalWeight * 100 * 0.25 * passLineDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * 0.55 * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wUnderPass * underPass);
        break;
    case BACK:
        totalWeight = 0.25/*pass line dist*/ + PASS_PARAM::wTurnAngle + 0.85/*closest enemy dist*/
                + PASS_PARAM::wFrontPass + PASS_PARAM::wUnderPass;
        scores.push_back(1/totalWeight * 100 * (0.25 * passLineDist
                         + PASS_PARAM::wTurnAngle * turnAngle
                         + 0.85 * closestEnemyDist
                         + PASS_PARAM::wFrontPass * frontPassScore
                         + PASS_PARAM::wUnderPass * underPass) + selfPassScore);
        scores.push_back(1/totalWeight * 100 * 0.35 * passLineDist);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wTurnAngle * turnAngle);
        scores.push_back(1/totalWeight * 100 * 0.85 * closestEnemyDist);
        scores.push_back(1/totalWeight * 100 * 0.25 * frontPassScore);
        scores.push_back(1/totalWeight * 100 * PASS_PARAM::wUnderPass * underPass);
        break;
    }
    return scores;
}

std::vector<CGeoPoint> CPassPosEvaluate::generateFreeKickPoints_static(){
    // 跟球门的距离
    static const int MIN_DIST_TO_GOAL = 1100;
    static const int MAX_DIST_TO_GOAL = MIN_DIST_TO_GOAL + FREEKICK_RANGE;
    // 跟球门的夹角
    static const int MAX_ANGLE_TO_GOAL = 60;
    // 距离、角度的最小单位
    static const int DIST_UNIT = 100;
    static const int ANGLE_UNIT = 3;
    // 挑球距离
    static const int MAX_CHIP_DIST = 6000;
    // 根据不同开球位置设置不同的起始点
    CGeoPoint GOAL;
    CGeoPoint kickStartPos;
    bool reference_line = false;
    if (VisionModule::Instance()->getCurrentRefereeMsg() == "OurBallPlacement") {
        kickStartPos.fill(RefereeBoxInterface::Instance()->getBallPlacementPosX(), RefereeBoxInterface::Instance()->getBallPlacementPosY());
    } else {
        kickStartPos = vision->ball().Pos();
    }
    GOAL.fill((PARAM::Field::PITCH_LENGTH / 2 - kickStartPos.x()) < MAX_CHIP_DIST ? PARAM::Field::PITCH_LENGTH / 2 : kickStartPos.x() + MAX_CHIP_DIST, 0);
    double freekickPointBuf = 0;
    freekickPointBuf = (PARAM::Field::PITCH_WIDTH / 2 - std::fabs(kickStartPos.y())) / 3;
    // 生成候选点
    std::vector<CGeoPoint> candidates;
    if(kickStartPos.x()<0){
        for (int dist=MIN_DIST_TO_GOAL; dist<=MAX_DIST_TO_GOAL; dist+=DIST_UNIT) {
            for (int angle=-MAX_ANGLE_TO_GOAL; angle<=MAX_ANGLE_TO_GOAL; angle+=ANGLE_UNIT) {
                CGeoPoint candidate = GOAL + Utils::Polar2Vector(dist, (angle + 180)*PARAM::Math::PI/180);
                candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist/10))
                    continue;
                if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
                    continue;
                if(!Utils::IsInField(candidate, 50)) continue;
                //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                    //continue;
                //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                    //continue;
                candidates.push_back(candidate);
            }
        }
    }
    else if(kickStartPos.x()>=0){
        if(kickStartPos.y()<PARAM::Field::PITCH_WIDTH/6 && kickStartPos.y()>-PARAM::Field::PITCH_WIDTH/6){
            for(double c_x=kickStartPos.x();c_x < PARAM::Field::PITCH_LENGTH/2 -PARAM::Field::PENALTY_AREA_DEPTH; c_x+=DIST_UNIT){
                for(double c_y=-PARAM::Field::PITCH_WIDTH/6-1500;c_y<PARAM::Field::PITCH_WIDTH/6+1500;c_y+=DIST_UNIT){
                    CGeoPoint candidate(c_x,c_y);
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 10) //防止离球过近
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Fi‘eld::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
                    candidates.push_back(candidate);
                }
            }
        }
        else if(kickStartPos.x()<3500){
            CGeoPoint referencepoint = CGeoPoint(PARAM::Field::PITCH_LENGTH/2-kickStartPos.x()*0.5,0);
            if(reference_line)GDebugEngine::Instance()->gui_debug_line(kickStartPos,referencepoint);
            double start_ang = (referencepoint-kickStartPos).dir()*180/PARAM::Math::PI;
            double ang_variance = 55;
            for (int dist=1000; dist<=MAX_DIST_TO_GOAL*2; dist+=2*DIST_UNIT) {
                for (int angle=start_ang-ang_variance; angle<=start_ang+ang_variance; angle+=ANGLE_UNIT) {
                    CGeoPoint candidate = kickStartPos + Utils::Polar2Vector(dist, (angle)*PARAM::Math::PI/180);
                    //candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
//                    if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
//                        continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
                    candidates.push_back(candidate);
                }
            }
        }
        else{
            if(reference_line)GDebugEngine::Instance()->gui_debug_line(kickStartPos,CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2*PARAM::Field::PENALTY_AREA_DEPTH,0));
            double start_ang = (CGeoPoint(PARAM::Field::PITCH_LENGTH/2-2*PARAM::Field::PENALTY_AREA_DEPTH,0)-kickStartPos).dir()*180/PARAM::Math::PI;
            double ang_variance = 55;
            for (int dist=1000; dist<=MAX_DIST_TO_GOAL*2; dist+=2*DIST_UNIT) {
                for (int angle=start_ang-ang_variance; angle<=start_ang+ang_variance; angle+=ANGLE_UNIT) {
                    CGeoPoint candidate = kickStartPos + Utils::Polar2Vector(dist, (angle)*PARAM::Math::PI/180);
                    //candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
                    if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                        continue;
                    if(!Utils::IsInField(candidate, 800)) continue;
//                    if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 6) //防止离球过近
//                        continue;
                    //if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                        //continue;
                    //if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                        //continue;
                    candidates.push_back(candidate);
                }
            }

        }
    }
    if(FREE_KICK_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("BUFDIST: %1").arg(freekickPointBuf).toLatin1(), COLOR_ORANGE);
    return candidates;
}
std::vector<CGeoPoint> CPassPosEvaluate::generateFreeKickPoints(){
    // 跟球门的距离
    static const int MIN_DIST_TO_GOAL = 1100;
    static const int MAX_DIST_TO_GOAL = MIN_DIST_TO_GOAL + FREEKICK_RANGE;
    // 跟球门的夹角
    static const int MAX_ANGLE_TO_GOAL = 60;
    // 距离、角度的最小单位
    static const int DIST_UNIT = 100;
    static const int ANGLE_UNIT = 3;
    // 挑球距离
    static const int MAX_CHIP_DIST = 6000;
    // 根据不同开球位置设置不同的起始点
    CGeoPoint GOAL;
    double freekickPointBuf = 0;
    CGeoPoint kickStartPos;
    if (VisionModule::Instance()->getCurrentRefereeMsg() == "OurBallPlacement") {
        kickStartPos.fill(RefereeBoxInterface::Instance()->getBallPlacementPosX(), RefereeBoxInterface::Instance()->getBallPlacementPosY());
    } else {
        kickStartPos = vision->ball().Pos();
    }
    GOAL.fill((PARAM::Field::PITCH_LENGTH / 2 - kickStartPos.x()) < MAX_CHIP_DIST ? PARAM::Field::PITCH_LENGTH / 2 : kickStartPos.x() + MAX_CHIP_DIST, 0);
    freekickPointBuf = (PARAM::Field::PITCH_WIDTH / 2 - std::fabs(kickStartPos.y())) / 3;
    // 生成候选点
    std::vector<CGeoPoint> candidates;
    for (int dist=MIN_DIST_TO_GOAL; dist<=MAX_DIST_TO_GOAL; dist+=DIST_UNIT) {
        for (int angle=-MAX_ANGLE_TO_GOAL; angle<=MAX_ANGLE_TO_GOAL; angle+=ANGLE_UNIT) {
            CGeoPoint candidate = GOAL + Utils::Polar2Vector(dist, (angle + 180)*PARAM::Math::PI/180);
            candidate = candidate + Utils::Polar2Vector(freekickPointBuf, PARAM::Math::PI / 2 * ((candidate.y() > 0) ? 1 : -1));
            if (Utils::InTheirPenaltyArea(candidate, FREE_KICK_PARAM::min2PenaltyDist))
                continue;
            if (candidate.dist(vision->ball().Pos()) < PARAM::Field::PITCH_LENGTH / 4) //防止离球过近
                continue;
            if (std::fabs(kickStartPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2 && candidate.y() * kickStartPos.y() > 0)
                continue;
            if (std::fabs(kickStartPos.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2 && std::fabs(candidate.y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2)
                continue;
            candidates.push_back(candidate);
        }
    }
    if(FREE_KICK_DEBUG) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("BUFDIST: %1").arg(freekickPointBuf).toLatin1(), COLOR_ORANGE);
    return candidates;
}

bool CPassPosEvaluate::passBack(CGeoPoint candidate,CGeoPoint leaderPos){
    return ((leaderPos.x() < PARAM::Field::PITCH_LENGTH/6 && candidate.x() < leaderPos.x())
            || (leaderPos.x() >= PARAM::Field::PITCH_LENGTH/6 && candidate.x() < PARAM::Field::PITCH_LENGTH/6));
}

bool CPassPosEvaluate::pass2lowThreat(CGeoPoint candidate,CGeoPoint leaderPos){
    return (leaderPos.x() > PARAM::Field::PITCH_LENGTH/4 && fabs(candidate.y()) > PARAM::Field::PITCH_WIDTH/3);
}

bool CPassPosEvaluate::passTooClose(CGeoPoint candidate, CGeoPoint leaderPos,bool selfPass){
    return((leaderPos.dist(candidate) <PASS_PARAM::minPassDist && !selfPass) || (leaderPos.dist(candidate) < PASS_PARAM::minSelfPassDist));
}
bool CPassPosEvaluate::chipTooClose(CGeoPoint candidate, CGeoPoint leaderPos){
     return((leaderPos.dist(candidate) <PASS_PARAM::minchipPassDist));
}
bool CPassPosEvaluate::validPass(CGeoPoint candidate, CGeoPoint leaderPos,bool flat){
    //flat pass
    if(flat&&passTooClose(candidate,leaderPos,false)) return false;
    //chip pass
    if(!flat&&chipTooClose(candidate,leaderPos)) return false;
    if(!flat&&!Utils::IsInField(candidate, 200)) return false;
    //common
    if(passBack(candidate,leaderPos)) return false;
    //if(pass2lowThreat(candidate,leaderPos)) return false;
    return true;
}
bool CPassPosEvaluate::validSelfPass(CGeoPoint candidate, CGeoPoint leaderPos){
    if(candidate.dist(leaderPos)> PARAM::Field::PITCH_LENGTH/6) return false;
    if(passTooClose(candidate,leaderPos,true)) return false;
    if(!Utils::IsInField(candidate, 500)) return false;
    if(leaderPos.x() < PARAM::Field::PITCH_LENGTH/6 && candidate.x() < leaderPos.x()) return false;
    return true;
}
