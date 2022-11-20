#include "GuardPosV2.h"
#include "GDebugEngine.h"
#include "Global.h"
#include "staticparams.h"
#include "SkillUtils.h"
#include <cmath>



namespace {
const CGeoPoint GOAL_MIDDLE = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, 0);
const CGeoPoint GOAL_LEFT = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::GOAL_WIDTH/2);
const CGeoPoint GOAL_RIGHT = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::GOAL_WIDTH/2);
const CGeoSegment GOAL_LINE = CGeoSegment(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::GOAL_WIDTH/2-200), CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::GOAL_WIDTH/2+200));
const double MIN_DIST_TO_PENALTY = PARAM::Vehicle::V2::PLAYER_SIZE*2;
const double MIN_DIST_TO_TEAMMATE = PARAM::Vehicle::V2::PLAYER_SIZE*2 + PARAM::Field::BALL_SIZE*2;
// 后卫的运动范围
CGeoPoint PENALTY_RIGHT_UP(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH + MIN_DIST_TO_PENALTY, -(PARAM::Field::PENALTY_AREA_WIDTH/2 + MIN_DIST_TO_PENALTY));
CGeoPoint PENALTY_RIGHT_DOWN(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH + MIN_DIST_TO_PENALTY, PARAM::Field::PENALTY_AREA_WIDTH/2 + MIN_DIST_TO_PENALTY);
CGeoPoint PENALTY_LEFT_UP(-PARAM::Field::PITCH_LENGTH/2, -(PARAM::Field::PENALTY_AREA_WIDTH/2 + MIN_DIST_TO_PENALTY));
CGeoPoint PENALTY_LEFT_DOWN(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2 + MIN_DIST_TO_PENALTY);
CGeoRectangle guardMoveRec(PENALTY_LEFT_UP, PENALTY_RIGHT_DOWN);
// 防守目标关键点
CGeoPoint LEFTBACK_CRITICAL_POINT = CGeoPoint(-(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - PARAM::Vehicle::V2::PLAYER_SIZE), -PARAM::Field::PITCH_WIDTH/2);
CGeoPoint RIGHTBACK_CRITICAL_POINT = CGeoPoint(-(PARAM::Field::PITCH_LENGTH/2 - PARAM::Field::PENALTY_AREA_DEPTH - PARAM::Vehicle::V2::PLAYER_SIZE), PARAM::Field::PITCH_WIDTH/2);
bool DEBUG_GUARD_POS = false;
const double VALID_THRESHOLD = 500;
bool DEBUG_ZBACK = false;
}


CGuardPosV2::CGuardPosV2()
{
    for(int i=0;i<PARAM::Field::MAX_PLAYER;i++){
        _priority[i] = -1;
        _backPos[i] = CGeoPoint(-9999,-9999);
        _defendNum[i] = -1;
        _backNum[i] = -1;
    }
    _cleanNum = -1;
    _state = 0;
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ZBACK, "Debug/ZBack", false);
}

void CGuardPosV2::setCleanNum(int cleanNum){
    _cleanNum = cleanNum;
}

int CGuardPosV2::CleanNum(){
    return _cleanNum;
}


// temperarily not used
void CGuardPosV2::guessEnemy(CGeoPoint & targetPos){
    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();
    const MobileVisionT& ball = vision->ball();
    targetPos = ball.Valid() ? ball.Pos():vision->theirPlayer(bestenemy).Pos();
    _state = 0;
    if(ball.Pos().dist(vision->theirPlayer(bestenemy).Pos()) > PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER+10 || abs((ball.Pos()-vision->theirPlayer(bestenemy).Pos()).dir())>M_PI/2.0) return;
    CGeoLine guessBallLine;
    if(!ball.Valid()) guessBallLine = CGeoLine(vision->theirPlayer(bestenemy).Pos(), vision->theirPlayer(bestenemy).Pos()+CVector(100*cos(vision->theirPlayer(bestenemy).Dir()), 100*sin(vision->theirPlayer(bestenemy).Dir())));
    else guessBallLine = CGeoLine(vision->theirPlayer(bestenemy).Pos(), ball.Pos());
    CGeoPoint tempPos;
    CGeoLineLineIntersection ball_goal(guessBallLine, CGeoLine(GOAL_LEFT, GOAL_RIGHT));
    if(!GOAL_LINE.IsPointOnLineOnSegment(ball_goal.IntersectPoint())){
        for(int i=0;i<PARAM::ROBOTNUM;i++){
            if(!vision->theirPlayer(i).Valid()) continue;
            tempPos = guessBallLine.projection(vision->theirPlayer(i).Pos());
            if(vision->theirPlayer(i).Pos().dist(tempPos)<PARAM::Vehicle::V2::PLAYER_SIZE*5){
                targetPos = vision->theirPlayer(i).Pos();
                _state = 1;
                break;
            }
        }
    }
    if(DEBUG_ZBACK){
        GDebugEngine::Instance()->gui_debug_x(targetPos);
        GDebugEngine::Instance()->gui_debug_msg(ball.Pos(), QString("Best Enemy: %1").arg(bestenemy).toLatin1());
        GDebugEngine::Instance()->gui_debug_line(vision->theirPlayer(bestenemy).Pos(), ball.Pos());
         GDebugEngine::Instance()->gui_debug_x(tempPos);
    }
    targetPos = CGeoPoint((targetPos.x() + vision->theirPlayer(bestenemy).Pos().x()) / 2.0,  (targetPos.y() + vision->theirPlayer(bestenemy).Pos().y()) / 2.0);
}

void CGuardPosV2::set_missingPos(int validNum){
    const MobileVisionT& ball = vision->ball();

    generatePos(this->_missingPos, validNum, ball.Valid()? ball.Pos() : ball.RawPos());
}

CGeoPoint CGuardPosV2::missingPos(int validNum, int index)
{
    return this->_missingPos[index % validNum];
}

/*
 * !!! pArr must have the size: PARAM::Field::MAX_PLAYER
 */
void CGuardPosV2::generatePos(CGeoPoint* pArr, int exec_CarNum, CGeoPoint defendTarget)
{
    if (exec_CarNum < 1) return;

//    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();

//    CGeoPoint defendTarget = ball.Valid() ? ball.RawPos() : vision->theirPlayer(bestenemy).Pos();
    // if ball is not seen, use predicted ball

//    CGeoPoint defendTarget = ball.Valid() ? ball.RawPos() : ball.Pos();
//    if(_state == 1) defendTarget = targetPos;
    if(DEBUG_ZBACK) GDebugEngine::Instance()->gui_debug_x(defendTarget, 5);
    if ((defendTarget - GOAL_MIDDLE).dir() > (RIGHTBACK_CRITICAL_POINT - GOAL_MIDDLE).dir())
        defendTarget = RIGHTBACK_CRITICAL_POINT;
    else if ((defendTarget - GOAL_MIDDLE).dir() < (LEFTBACK_CRITICAL_POINT - GOAL_MIDDLE).dir())
        defendTarget = LEFTBACK_CRITICAL_POINT;
    GDebugEngine::Instance()->gui_debug_msg(defendTarget, QString("target").toLatin1(), COLOR_CYAN);

    CGeoLine targetToMiddle(defendTarget, GOAL_MIDDLE);
    CGeoLine targetToLeft(defendTarget, GOAL_LEFT);
    CGeoLine targetToRight(defendTarget, GOAL_RIGHT);

    // 计算交点
    CGeoLineRectangleIntersection intersecMiddle(targetToMiddle, guardMoveRec);
    // Actually there will always be intersection?
    if (intersecMiddle.intersectant()){
        // 中后卫
        bool leftValid=true, rightValid=true;
        if (exec_CarNum%2 == 1){
            pArr[exec_CarNum/2] = intersecMiddle.point2().dist(GOAL_MIDDLE) < 1e-8 ? intersecMiddle.point1() : intersecMiddle.point2();
            for (int i = 0; i < exec_CarNum/2; i++) {
                leftValid = leftNextPos(pArr[exec_CarNum/2 - i], pArr[exec_CarNum/2 - i -1]);
                rightValid = rightNextPos(pArr[exec_CarNum/2 + i], pArr[exec_CarNum/2 + i +1]);
            }
        }
        else {
            CGeoPoint intersecPos = intersecMiddle.point2().dist(GOAL_MIDDLE) < 1e-8 ? intersecMiddle.point1() : intersecMiddle.point2();
            leftValid = leftNextPos(intersecPos, pArr[exec_CarNum/2-1], MIN_DIST_TO_TEAMMATE/2);
            rightValid = rightNextPos(intersecPos, pArr[exec_CarNum/2], MIN_DIST_TO_TEAMMATE/2);
            for (int i = 0; i < (exec_CarNum-2)/2; i++) {
                leftValid = leftNextPos(pArr[exec_CarNum/2-1-i], pArr[exec_CarNum/2-2-i]);
                rightValid = rightNextPos(pArr[exec_CarNum/2+i], pArr[exec_CarNum/2+1+i]);
            }
        }
        if (!leftValid){
            for (int i = 1; i < exec_CarNum; i++) {
                rightNextPos(pArr[i-1], pArr[i]);
            }
        }
        if (!rightValid){
            for (int i = 1; i < exec_CarNum; i++) {
                leftNextPos(pArr[exec_CarNum-i], pArr[exec_CarNum-i-1]);
            }
        }
    }
    else {
        qDebug() << "GUARDPOS: NO INTERSECTION!!!";
    }
    if(DEBUG_GUARD_POS){
        for (int i=0; i < exec_CarNum; i++) {
            GDebugEngine::Instance()->gui_debug_msg(pArr[i], QString::number(i, 16).toLatin1(), COLOR_CYAN);
        }
    }
}

void CGuardPosV2::setBackPos(int index, CGeoPoint backPos){
    _backPos[index-1] = backPos;
}

void CGuardPosV2::reset_backPos(int guardNum, int guardEnemyNum, int defendNum, bool force){
    if (_cycle == vision->getCycle()
            && guardEnemyNum == this->_guardEnemyNum
            && guardNum == this->_guardNum
            && !force){
        return ;
    }

    guardNum = std::min(PARAM::Field::MAX_PLAYER, std::max(1, guardNum));
    _guardNum = guardNum;
    const MobileVisionT& ball = vision->ball();
    CGeoPoint ballPos = ball.Valid()? ball.Pos() : ball.RawPos() ;
    generatePos(this->_backPos, this->_guardNum, ballPos);

    guardEnemyNum = std::min(PARAM::Field::MAX_PLAYER, std::max(1, guardNum));
    _guardEnemyNum = guardEnemyNum;
    generateDefendPos(defendNum);
}

// The _backPos is only the function of ball pos or defendTarget pos; and guardNum.
// So please note when it is necessary to call backPos.
// It shouldn't be called multiple times in a cycle in theory.

// And plz also note, the matchPos of zback is generated by backPos actually. --Apr 24, update this line if required.
CGeoPoint CGuardPosV2::backPos(int guardNum, int guardEnemyNum, int index,
                             int defendNum/*the enemy car number to defend*/, int player/*Unused*/)
{
    int new_cycle = vision->getCycle();
    // Vision has been updated, or one of the guardNum is changed
    // (like when we need to re-generate pos because of "shiwei" cars)
    if (new_cycle != this->_cycle || guardNum != this->_guardNum || guardEnemyNum != this->_guardEnemyNum){
        this->_cycle = new_cycle;
        // 后卫数量限制
        this->reset_backPos(guardNum, guardEnemyNum, defendNum, true);
//        if(defendNum < 0 || !validdefendNum(index-1 ,defendNum)){
//            generatePos();
//        }
//        else{
//            generateDefendPos(defendNum);
//        }
    }

    if (defendNum >0){
        return _backPos_enemy[index-1];
    }
    else{
        return _backPos[index-1];
    }
}

CGeoPoint CGuardPosV2::backPos(int guardNum, int index) {
    if (guardNum != this->_guardNum) {
        qDebug() << "ZBack: the guardNum doesn't match the one at generation process!";
        return CGeoPoint(-PARAM::Field::PITCH_LENGTH + PARAM::Field::PENALTY_AREA_DEPTH, 0); //The middle line.
    }
    return _backPos[index - 1];
}

bool CGuardPosV2::checkGuardPos(CGeoPoint &guardPos, int realNum, int index, int defendNum) {
    for(int i = 0; i<_guardNum; i++){
        if(_backNum[i] < 0 || i!=index) continue;
        CGeoLine meToTarget(vision->ourPlayer(realNum).Pos(), _backPos[index]);
        if((guardPos.x() - vision->ourPlayer(_backNum[i]).Pos().x())*(vision->ourPlayer(realNum).Pos().x() - vision->ourPlayer(_backNum[i]).Pos().x()) < 0){
            _changeDefend[_backNum[i]] = 1;
            _defendNum[_backNum[i]] = defendNum;
        }
        else if((guardPos.y() - vision->ourPlayer(_backNum[i]).Pos().y())*(vision->ourPlayer(realNum).Pos().y() - vision->ourPlayer(_backNum[i]).Pos().y()) < 0){
            _changeDefend[_backNum[i]] = 1;
        }
    }
}

bool CGuardPosV2::validdefendNum(int index, int defendNum){
    for(int i=0;i<_guardNum;i++){
        if(i != index && defendNum == _defendNum[i]) return false;
    }
    return true;
}

void CGuardPosV2::generateDefendPos(int defendNum) {
    CVector defendLine1 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::GOAL_WIDTH/2) - vision->theirPlayer(defendNum).Pos();
    CVector defendLine2 = CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::GOAL_WIDTH/2) - vision->theirPlayer(defendNum).Pos();
    CVector final = defendLine1.unit() + defendLine2.unit();
    CGeoLine defendLine(vision->theirPlayer(defendNum).Pos(), vision->theirPlayer(defendNum).Pos() + final);

    if (!(defendNum >= 0 && defendNum < PARAM::Field::MAX_PLAYER)){
        return;
    }

    const PlayerVisionT& defendEnemy = vision->theirPlayer(defendNum);
    CGeoPoint guardPos;
    double y = defendEnemy.Pos().y()>0 ?  PARAM::Field::PENALTY_AREA_WIDTH / 2 + MIN_DIST_TO_PENALTY: -PARAM::Field::PENALTY_AREA_WIDTH / 2 - MIN_DIST_TO_PENALTY;

    CGeoLine penaltyhead(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, y), CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, -y));
    CGeoLine penaltyside(CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, y), CGeoPoint(-PARAM::Field::PITCH_LENGTH/2, y));
    CGeoPoint touchPoint1 = CGeoLineLineIntersection(defendLine, penaltyhead).IntersectPoint() + CVector(MIN_DIST_TO_PENALTY, 0);
    CGeoPoint touchPoint2 = CGeoLineLineIntersection(defendLine, penaltyside).IntersectPoint();
    guardPos = touchPoint1;
    if(touchPoint1.y()>PARAM::Field::PENALTY_AREA_WIDTH / 2 || touchPoint1.y()< -PARAM::Field::PENALTY_AREA_WIDTH / 2){
        guardPos = touchPoint2;
    }

    bool leftValid=true, rightValid=true;
    if (_guardEnemyNum%2 == 1){
        _backPos_enemy[_guardEnemyNum/2] = guardPos;
        for (int i = 0; i < _guardEnemyNum/2; i++) {
            leftValid = leftNextPos(_backPos_enemy[_guardEnemyNum/2 - i], _backPos_enemy[_guardEnemyNum/2 - i -1]);
            rightValid = rightNextPos(_backPos_enemy[_guardEnemyNum/2 + i], _backPos_enemy[_guardEnemyNum/2 + i +1]);
        }
    }
    else {
        leftValid = leftNextPos(guardPos, _backPos_enemy[_guardEnemyNum/2-1], MIN_DIST_TO_TEAMMATE/2);
        rightValid = rightNextPos(guardPos, _backPos_enemy[_guardEnemyNum/2], MIN_DIST_TO_TEAMMATE/2);
        for (int i = 0; i < (_guardEnemyNum-2)/2; i++) {
            leftValid = leftNextPos(_backPos_enemy[_guardEnemyNum/2-1-i], _backPos_enemy[_guardEnemyNum/2-2-i]);
            rightValid = rightNextPos(_backPos_enemy[_guardEnemyNum/2+i], _backPos_enemy[_guardEnemyNum/2+1+i]);
        }
    }
    if (!leftValid){
        for (int i = 1; i < _guardEnemyNum; i++) {
            rightNextPos(_backPos_enemy[i-1], _backPos_enemy[i]);
        }
    }
    if (!rightValid){
        for (int i = 1; i < _guardEnemyNum; i++) {
            leftNextPos(_backPos_enemy[_guardEnemyNum-i], _backPos_enemy[_guardEnemyNum-i-1]);
        }
    }
}

void CGuardPosV2::setBackNum(int realNum, int index)
{
    if (index < 1 || index > PARAM::Field::MAX_PLAYER){
        qDebug() << "ERROR in GuardPos: back num out of range";
        return;
    }
    _backNum[index-1] = realNum;
//    qDebug() << "backNum" << realNum << index;
}

int CGuardPosV2::checkValidNum(int guardNum, int check_type)
{
    int validCnt = 0;
    int missingCnt = 0;
    switch (check_type){
        case 1:{ // guard ball
            for (int i = 0; i < guardNum; ++i) {
        //        GDebugEngine::Instance()->gui_debug_msg(vision->OurPlayer(i).Pos(), QString::number(i, 16).toLatin1(), COLOR_RED);
                if (validBackPos(_backPos[i], _backNum[i]))
                    validCnt++;
                else {
                    _missingBack[missingCnt] = i + 1;
                    missingCnt++;
                }
            }
            break;
        }
        // case 2: ... //TODO
    }

    return validCnt;
}

bool CGuardPosV2::validBackPos(CGeoPoint backPos, int realNum)
{
    return vision->ourPlayer(realNum).Pos().dist(backPos) <= VALID_THRESHOLD;
}

int CGuardPosV2::missingBackIndex(int i)
{
    if (i < 1 || i > PARAM::Field::MAX_PLAYER){
        qDebug() << "ERROR in GuardPos: missing back out of range";
        i = std::min(PARAM::Field::MAX_PLAYER, std::max(1, i));
    }
    return _missingBack[i-1];
}

bool CGuardPosV2::leftNextPos(CGeoPoint basePos, CGeoPoint& nextPos, double dist)
{
    if (dist < 0) dist = MIN_DIST_TO_TEAMMATE;
    if (basePos.y() >= PENALTY_RIGHT_UP.y() + dist && fabs(basePos.x() - PENALTY_RIGHT_DOWN.x()) < 1e-8){
        nextPos = basePos + CVector(0, -dist);
    }
    else if (basePos.y() < PENALTY_RIGHT_UP.y() + dist) {
        if (fabs(basePos.x() - PENALTY_RIGHT_UP.x()) < 1e-8) {
            nextPos = PENALTY_RIGHT_UP + CVector(-sqrt(pow(dist, 2) - pow(basePos.y() - PENALTY_RIGHT_UP.y(), 2)), 0);
        }
        else if (fabs(basePos.x() - PENALTY_LEFT_UP.x()) >= dist) {
            nextPos = basePos + CVector(-dist, 0);
        }
        else {
            nextPos = PENALTY_LEFT_UP;
            return false;
        }
    }
    else {
        if (fabs(basePos.x() - PENALTY_RIGHT_DOWN.x()) <= dist) {
            nextPos = PENALTY_RIGHT_DOWN + CVector(0, -sqrt(pow(dist, 2) - pow(basePos.x() - PENALTY_RIGHT_DOWN.x(), 2)));
        }
        else {
            nextPos = basePos + CVector(dist, 0);
        }
    }
    return true;
}

bool CGuardPosV2::rightNextPos(CGeoPoint basePos, CGeoPoint &nextPos, double dist)
{
    if (dist < 0) dist = MIN_DIST_TO_TEAMMATE;
    if (basePos.y() <= PENALTY_RIGHT_DOWN.y() - dist && fabs(basePos.x() - PENALTY_RIGHT_UP.x()) < 1e-8){
        nextPos = basePos + CVector(0, dist);
    }
    else if (basePos.y() > PENALTY_RIGHT_DOWN.y() - dist) {
        if (fabs(basePos.x() - PENALTY_RIGHT_DOWN.x()) < 1e-8) {
            nextPos = PENALTY_RIGHT_DOWN + CVector(-sqrt(pow(dist, 2) - pow(basePos.y() - PENALTY_RIGHT_DOWN.y(), 2)), 0);
        }
        else if (fabs(basePos.x() - PENALTY_LEFT_DOWN.x()) >= dist) {
            nextPos = basePos + CVector(-dist, 0);
        }
        else {
            nextPos = PENALTY_LEFT_DOWN;
            return false;
        }
    }
    else {
        if (fabs(basePos.x() - PENALTY_RIGHT_UP.x()) <= dist) {
            nextPos = PENALTY_RIGHT_UP + CVector(0, sqrt(pow(dist, 2) - pow(basePos.x() - PENALTY_RIGHT_UP.x(), 2)));
        }
        else {
            nextPos = basePos + CVector(dist, 0);
        }
    }
    return true;
}
