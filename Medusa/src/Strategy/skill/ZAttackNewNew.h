#ifndef CZATTACKNEWNEW_H
#define CZATTACKNEWNEW_H
// header files
#include <skill/PlayerTask.h>
#include <iostream>
// #include <map>

/* 
 * ZAttackNew：进攻Skill
 * added by Wu Zifei in 2024/03/19
 */
class CZAttackNewNew : public CStatedTask {
public:
    CZAttackNewNew();
    virtual void plan(const CVisionModule* pVision);
    virtual bool isEmpty() const { return false; }
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    bool canInterTouchCheck(const CVisionModule* pVision,CGeoPoint selfPassPos);
    bool canSelfPassCheck(const CVisionModule* pVision, CGeoPoint selfPass_nextPos, double selfPass_nextQ);
    bool canSelfPassCheckV2(const CVisionModule* pVision);
    bool judgeMiniSelfPass(const CVisionModule* pVision);
    double me2interTimeCal(const CVisionModule* pVision, CGeoPoint interPos);
    double enemy2interTimeCal(CGeoPoint enemyPos, CVector enemyVel, CGeoPoint interPos);
    double closeOffsetTime(const CVisionModule* pVision, int robotNum, int bestEnemyNum);
protected:
    virtual void toStream(std::ostream& os) const { os << "Skill: ZAttack\n" << std::endl; }
private:
    int _lastCycle;
    int fraredOn;
    int selfpassLastCycle;
    int keep_theirBall;
    int lastRobotNum;
    double Q_thread;
    CGeoPoint CrossOverPos;
    CGeoPoint testPosLeftDown;
    CGeoPoint testPosRightUp;
    CGeoPoint bestStepPos;
    CGeoPoint lastBestStepPos;
    CGeoPoint miniSelfPassPos;
    bool IS_SIMULATION;
    bool haveStepped;
    bool StopSelfPass;
    // std::map<CGeoPoint, int> stepCanditates;
    bool teammateBlock(const CVisionModule* pVision, const CGeoPoint &start, const CGeoPoint &target, const float &threshold) const;
    int needBlockEnemy(const CVisionModule* pVision, const int &num) const;
    CGeoPoint FinalSelfPassPos(const CVisionModule* pVision);
    double PosSafeDist(const CVisionModule* pVision, CGeoPoint& candidate);
};

#endif // CZATTACKNEWNEW_H