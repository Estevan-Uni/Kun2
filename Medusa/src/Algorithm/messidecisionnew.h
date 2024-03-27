#ifndef MESSIDECISIONNEW_H
#define MESSIDECISIONNEW_H
#include "VisionModule.h"
#include "geometry.h"
#include "staticparams.h"
#include "singleton.h"
#include "VisionModule.h"
#include "singleton.h"
#include "WorldModel.h"
#include "runpos.h"
#include "newrunpos.h"
#include "mullerrun.h"
#include "RefereeBoxIf.h"
#include <vector>
class CMessiDecisionNew
{
public:
    typedef enum {
        Init = 0,
        Attack,
        Defend,
        Fix
    }MessiStates;
    typedef int MessiState;

    typedef enum {
        None = 0,
        Shoot,
        Pass,
        Chip,
        Dribble
    }LeaderStates;
    typedef int LeaderState;
    typedef enum {
        NoAttack = 0,
        suppressiveAttack,//压制性进攻
        counterAttack,//防守反击
    }AttackStates;
    typedef int AttackState;

    CMessiDecisionNew();
    void registerVision(const CVisionModule* pVision) {
        this->pVision = pVision;
    }
    void generateAttackDecision();

    CGeoPoint getTarget() {
        return target;
    }
    double getPassVel() {
        return passVel;
    }
    MessiState getMessiState() {
        return messiState;
    }
    int getLeaderState() {
        return leaderState;
    }
    int getLeaderNum() {
        //std::cout << "LeaderNum" <<leaderNum - 2 << std::endl;
        return leaderNum;
    }
    int getReceiverNum() {
        return receiverNum;
    }
    CGeoPoint getOtherPos(int i) {
        return otherPos[i - 1];
    }
    bool canSelfPass(){
        return canDribble;
    }
    CGeoPoint getDribbleTarget() {
        return dribbleTarget;
    }
    bool getIsFlat(){                 //wangliejie add
        return isFlat;
    }
    bool getTransitionPass(){
        return transitionPass;
    }
    bool getThreateningPass(){
        return threateningPass;
    }
    bool canDirectKick();
    bool theyCanDirectKick();
    bool chipBallState();
    CGeoPoint chipPredictPos();
    CGeoPoint goaliePassPos();
    CGeoPoint freeKickWaitPos();
    CGeoPoint freeKickPos();
    void showDebug();
    CGeoPoint getFinalSelfPassPos(); //wanglijie add used by zattacknew
    int getSelfPassMode(){
        return selfPassMode;
    }
    // wang lijie add
    void fixedReceiver(bool flag) {
        fixedReceiverFlag = flag;
    }

private:
    void judgeState();
    void processGCCommand();
    void chooseLeader();
    void judgeAttackState(); // wang lijie add 2023.1.5 计算进攻的状态，压制性进攻还是防守反击
    void generateTarget();
    void judgeLeaderState();
    void generateReceiverAndPos();  //wang lijie add 
    void generateOtherRunPos();
    bool needRunPosUpdate();   
    bool needRunPos();
    double getPosSafeDist(CGeoPoint candidate);
    const CVisionModule* pVision;
    CGeoPoint target;
    double passVel;
    MessiState messiState;
    MessiState lastMessiState;
    LeaderState leaderState;
    LeaderState lastState;
    LeaderState State;
    AttackState attackState;//wanglijie add 判断进攻状态，压制性进攻or防守反击
    int leaderNum;
    int receiverNum;
    CGeoPoint otherPos[11];
    bool needSubstitute;
    CGeoPoint leaderPos;
    CGeoPoint receiverPos;
    bool DEBUG_SWITCH;
    bool USE_CHIP_SOLVER;
    bool CHIP_SOLVER_DEBUG;
    bool IS_RIGHT;
    double FIX_RATIO;
    bool canShoot; //wang lijie add 2023.1.5
    bool canPass;
    bool canDirectPass;
    bool canDribble;
    bool canKick;
    bool canKickNow;
    bool keepLeaderState;
    bool isFlat; 
    CGeoPoint directPassPos; //wang lijie add, direct pass
    CGeoPoint flatPassPos;   //wang lijie add normally pass
    CGeoPoint chipPassPos;
    CGeoPoint flatShootPos;  //wang lijie add shoot
    CGeoPoint chipShootPos;
    CGeoPoint dribbleTarget; //wang lijie add drilble pos
    double dribbleDistance;
    double shootVelLimit = 6300;  //射门球速上限
    int cycle;
    int lastRecomputeCycle;
    int lastCalculatePassCycle;
    int lastChangeReceiverCycle;
    int lastChangeLeaderCycle;
    int lastUpdateRunPosCycle;
    int inValidPassCnt;
    int inValidShootCnt;
    int lastReceiverNum;
    bool canKickReceiver;
    bool wallCollision; //撞墙配合   //wang lijie add，适用于直接传球的几种状态
    bool depthRunning; //深度跑位
    bool transitionPass;  //wang lijie add，cudamodule need to be modified to fit two passing mode
    bool threateningPass;
    vector<CGeoPoint> finalSelfPassPosCandidates;
    double buffer; //wanglijiea add 3.23 for finalselfpasspos
    int selfPassMode;
    bool fixedReceiverFlag;
};

typedef NormalSingleton<CMessiDecisionNew> MessiDecisionNew;
#endif // CMESSIDECISIONNEW_H
