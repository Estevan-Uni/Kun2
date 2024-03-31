#ifndef _VARDYSHOOTMODULE_
#define _VARDYSHOOTMODULE_

#include <VisionModule.h>

// #define NEW_COMPENSATE	false

class CShootModule{
public:
    CShootModule();
    
    void generateShootInfo(const CVisionModule *pVision);
    bool theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer=0.0);
    bool canShootFrom(const CVisionModule *pVision, const CGeoPoint &shootPos, double &interTime);
    //返回最佳射门点，无论是否能射门
    CGeoPoint getCurrentShootPos(const CVisionModule *pVision, const CGeoPoint &pos, const int playerNum = -1);
    //判断以当前球员状态直接射门是否可行, 传入power为期望球速，传出power为应该踢出的球速
    bool canShootNow(const CVisionModule *pVision, const int &playerNum, double &power, CGeoPoint &target);
    //从球的位置能否射门
    bool canShoot(){
        return keepedCanShoot;
    }
    //从leader的位置能否射门
    bool leaderCanShoot(){
        return _leaderCanShoot;
    }
    //返回从球的位置的最佳射门点
    CGeoPoint getBestTarget(){
        return keepedBestTarget;
    }
    //返回从leader的位置的最佳射门点
    CGeoPoint leaderBestTarget(){
        return _leaderBestTarget;
    }
    //wang lijie add 2023/12/9
    bool canLongShoot(const CVisionModule *pVision){
        return FunctionalLongShoot;
    }
    bool ExecuteFollowupShoot(const CVisionModule *pVision){
        return FollowupShoot;
    }
    CGeoPoint generateLongShootTarget(const CVisionModule *pVision){
        return LongShootTarget;
    }

private:
    void reset();
    double calculateTime(const CVisionModule *pVision, const bool isLeader, const CGeoPoint &shootPos = CGeoPoint(-9999,-9999));
    bool isBlocked(const CVisionModule *pVision, const CGeoPoint &shootPos, const CGeoPoint &target, double &buffer);
    bool inHalfCirque(double roundedAngle,double maxRadius, double minRadius, CGeoPoint center, CGeoPoint PointToCheck);//wang lijie add 判断一个点在不在另一个点为中心的圆环内
//----------避免一帧以内重复计算----
    // int lastCycle;
    // bool isCalculated;
    bool keepedCanShoot;
    bool _leaderCanShoot;
    double keepedTimeDiff;
    double _leaderTimeDiff;
    CGeoPoint keepedBestTarget;
    CGeoPoint _leaderBestTarget;

//----------算法所需参数----------
    double tolerance;
    double minAngle;
    double stepSize;    //度数步长 弧度制
    double responseTime;
    double agressiveresponseTime;
    double suddenShootTime;
    //wanglijie add 2023/12/9
    double MaxLongShootDistance;
    double MinLongShootDistance;
    bool FunctionalLongShoot;//wang lijie add 有目的的功能性远射
    bool FollowupShoot; //跟进的补射,希望远射后有车辆进行跟进的补射
    double PouncedMaxRadius; //远射后对方守门员将球扑出球落点范围的半径
    double PouncedMinRadius; //我们将远射后的球的可能落点区域建模为一个以对方第一触球人为圆心的圆环的一部分
    double RoundedAngle; //该部分圆环圆心角的大小
    CGeoPoint LongShootTarget;//远射的目标点
    double step = 200;//远射点与敌方车的距离，用于控制射门的力度
};

typedef NormalSingleton< CShootModule > ShootModule;

#endif // _SHOOT_MODULE_