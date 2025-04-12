#ifndef KICKREGULATION_H
#define KICKREGULATION_H

#include "singleton.hpp"
#include "geometry.h"
class CKickRegulation
{
public:
    CKickRegulation();
    bool regulate(int player, const CGeoPoint& target, double& needBallVel, double& playerDir, bool isChip = false);
    double regulateCheck(int player, double needBallVel, double needDir, bool isChip = false, double tolerance = 0.08, bool isTurnAroundBall = false);
    double predict(const int player,const double needBallVelMod,const bool isChip,double& predictDir);
    double getRegulateTouchPower(double needpower, double alpha, double beta, double inVel, double e, bool isChip);
    CVector predictWithKickPower(const int player,const double kickPower, const bool isChip=false);
    CVector getRegulateFlatVel(const int player, double needBallVel, double needDir);
private:
    CVector getRobotSupportVel(int player);
};
typedef Singleton<CKickRegulation> KickRegulation;
#endif // KICKREGULATION_H
