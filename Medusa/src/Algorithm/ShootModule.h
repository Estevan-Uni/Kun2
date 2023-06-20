#ifndef _SHOOT_MODULE_
#define _SHOOT_MODULE_

#include <VisionModule.h>

// #define NEW_COMPENSATE	false

class CShootModule{
public:
    CShootModule();
    // bool generateShootDir(const int player=-1);
    // bool generateBestTarget(const CVisionModule *pVision, CGeoPoint &bestTarget, const CGeoPoint &pos = CGeoPoint(0, 0), const bool findBest = true);
    // bool generateBestTarget(const CVisionModule *pVision, CGeoPoint &bestTarget, const int playerNum);
    // double generateBestTimeDiff(const CVisionModule *pVision, const CGeoPoint &bestTarget, const CGeoPoint &pos = CGeoPoint(0, 0));
//    bool  validShootPos(const CVisionModule* pVision, CGeoPoint shootPos, double ballVel, CGeoPoint target, double &interTime,
//                       const double responseTime = 0, double ignoreCloseEnemyDist = -9999, bool ignoreTheirGoalie = false,
//                       bool ignoreTheirGuard = false, bool DEBUG_MODE = false);
    // bool canShoot(const CVisionModule *pVision, CGeoPoint shootPos);
//---------内部接口-----------
//     bool getKickValid ()  {return _kick_valid;}
//     bool getCompensate () {return _is_compensated;}
//     double getRawKickDir () {return _raw_kick_dir;}
//     double getCompensateDir () {return _compensate_value;}
//     double getRealKickDir () {return _real_kick_dir;}
// //----------svm法计算补偿角度----------
//     double calCompensate(double x, double y);
// //----------对外接口----------
//     double getSpeed(){return _needBallVel;}
//     double getDir(){return _real_kick_dir;}

//	void getData(double shoot_vel, double shoot_dir, double outdir);

    void generateShootInfo(const CVisionModule *pVision);
    bool theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer=0.0);
    bool canShootFrom(const CVisionModule *pVision, const CGeoPoint &shootPos, double &interTime);
    bool canShoot(){
        return keepedCanShoot;
    }
    bool leaderCanShoot(){
        return _leaderCanShoot;
    }
    CGeoPoint getBestTarget(){
        return keepedBestTarget;
    }
    CGeoPoint leaderBestTarget(){
        return _leaderBestTarget;
    }

private:
    void reset();
    double calculateTime(const CVisionModule *pVision, const bool isLeader, const CGeoPoint &shootPos = CGeoPoint(-9999,-9999));

//----------避免一帧以内重复计算----
    // int lastCycle;
    // bool isCalculated;
    bool keepedCanShoot;
    bool _leaderCanShoot;
    double keepedTimeDiff;
    double _leaderTimeDiff;
    CGeoPoint keepedBestTarget;
    CGeoPoint _leaderBestTarget;

//     bool  _kick_valid;			// 判断能否踢球，即路线是否被完全封堵
//     CGeoPoint _kick_target;		// 需要踢到的点
//     double _raw_kick_dir;		// 希望球传出的角度，或者射门的最佳角度
// //----------补偿相关参数----------
//     bool  _is_compensated;		// 小车方向是否需要补偿
//     double _compensate_factor;  // 根据速度调整的补偿因子,预留讨论
//     double _compensate_value;	// 补偿角度

//     double rawdir;//原始待补偿的球速线和车到目标点的夹角
//     double shoot_speed;//原始速度
//     double shoot_dir;//原始角度
// //----------对外接口----------
//     double _real_kick_dir;		// 经过角度补偿，小车实际需要摆出的角度
//     double _needBallVel;        //经过角度补偿，小车实际需要射出的速度
//----------算法所需参数----------
    double tolerance;
    double minAngle;
    double stepSize;    //度数步长 弧度制
    double responseTime;
    double agressiveresponseTime;
};

typedef NormalSingleton< CShootModule > ShootModule;

#endif // _SHOOT_MODULE_
