#ifndef GUARDPOSV2_H
#define GUARDPOSV2_H

#include "VisionModule.h"
#include "singleton.h"
#include <vector>

class CGuardPosV2
{
public:
    CGuardPosV2();
    void reset_backPos(int guardNum, int guardEnemyNum, int defendNum, bool force = true);
    void set_missingPos(int validNum);
    CGeoPoint missingPos(int validNum, int index);
    CGeoPoint backPos(int guardNum, int guardEnemyNum, int index, int realNum ,int defendNum);
    CGeoPoint backPos(int guardNum, int index);
    void setBackNum(int realNum, int index);
    int checkValidNum(int guardNum, int check_type = 1);
    void setBackPos(int index, CGeoPoint backPos);
    bool validBackPos(CGeoPoint backPos, int realNum);
    int missingBackIndex(int i);
    int CleanNum();
    void setCleanNum(int cleanNum);
    CGeoPoint goaliePos();

private:
    void generatePos(CGeoPoint* pArr, int exec_CarNum, CGeoPoint defendTarget);

    void generatePos_spare(CGeoPoint* pArr, int exec_CarNum, CGeoPoint defendTarget);
    double CalFeasibleRadius(CGeoPoint defendTarget);

    void generateDefendPos(int defendNum);
    void guessEnemy(CGeoPoint&);
    bool leftNextPos(CGeoPoint basePos, CGeoPoint& nextPos, double dist=-9999);
    bool rightNextPos(CGeoPoint basePos, CGeoPoint& nextPos, double dist=-9999);
    bool validdefendNum(int index, int defendNum);
    bool checkGuardPos(CGeoPoint &guardPos, int realNum, int index, int defendNum);

/*
*   The idea of decoupling car defense and ball defense is that the tasks are different in essence.
*   An obvious fact is that the number of defense car to defende enemy is different from the number to defende the ball.
*   Thus it's better to give different space to store them,
*   so that the calculation time in one cycle can be greatly reduced.
*/
    CGeoPoint _backPos[PARAM::Field::MAX_PLAYER];       // Pos to go when not defending cars
    int _backNum[PARAM::Field::MAX_PLAYER];             // the defense car number for respective _backPos. The index is aligned.
    CGeoPoint _backPos_enemy[PARAM::Field::MAX_PLAYER]; // Pos to go when defending cars
    int _backNum_enemy[PARAM::Field::MAX_PLAYER];       // defense car number for respective _backNum_enemy
    CGeoPoint _missingPos[PARAM::Field::MAX_PLAYER];    // Pos to go when there's missing car
    int _defendNum[PARAM::Field::MAX_PLAYER];
    int _missingBack[PARAM::Field::MAX_PLAYER];
    int _priority[PARAM::Field::MAX_PLAYER];
    int _changeDefend[PARAM::Field::MAX_PLAYER];
    int _guardNum;                                      // guardNum for ball defense
    int _guardEnemyNum;                                // guardNum for enemy defense
    int _cleanNum;
    int _state;
    int _cycle;                                         // supposed to be the current cycle of vision, remember to set.
};

typedef NormalSingleton<CGuardPosV2> GuardPosV2;

#endif // GUARDPOSV2_H
