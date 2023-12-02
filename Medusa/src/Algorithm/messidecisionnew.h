#ifndef CMESSIDECISIONNEW_H
#define CMESSIDECISIONNEW_H

#include "VisionModule.h"
#include "geometry.h"
#include "staticparams.h"

enum MessiState {
    Nothing = 0,
    Attack,
    Defend,
    Fix
};

enum LeaderState {
    Nothing = 0,
    Shoot,
    Pass,
    Chip,
    Dribble
};

class CMessiDecisionNew
{
public:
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
    LeaderState getLeaderState() {
        return leaderState;
    }
    int getLeaderNum() {
        return leaderNum;
    }
    int getReceiverNum() {
        return receiverNum;
    }
    CGeoPoint getOtherPos(int i) {
        return otherPos[i - 1];
    }

private:
    void judgeState();
    void processGCCommand();
    void chooseLeader();
    void generateTarget();
    void judgeLeaderState();
    void showDebug();

    const CVisionModule* pVision;
    int cycle;
    CGeoPoint target;
    double passVel;
    MessiState messiState;
    MessiState lastMessiState;
    LeaderState leaderState;
    int leaderNum;
    int receiverNum;
    CGeoPoint otherPos[11];
    bool needSubstitute;

    CGeoPoint leaderPos;
    bool debugSwitch;
    bool useChipSolver;
    double fixRatio;
};

#endif // CMESSIDECISIONNEW_H
