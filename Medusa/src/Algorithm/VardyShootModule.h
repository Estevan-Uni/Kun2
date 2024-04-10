//wang lijie write
#ifndef _VARDYSHOOTMODULE_
#define _VARDYSHOOTMODULE_
#include <VisionModule.h>
#include "geometry.h"
#include "CUDAModule.h"
typedef enum {
    None = 0,
    longShoot,
    targetShoot,
    enemyShoot,
}ShootStates;

class VShootModule{
public:
    VShootModule();
    ~VShootModule();
    CGeoPoint getShootTarget(){return shootTarget;}
    void generateShootDecision(const CVisionModule *pVision, CGeoPoint leaderPos);
    void showDebug();
    bool theyCanShoot(const CVisionModule *pVision, const CGeoPoint &shootPos, const double &buffer=0.0);
    bool getCanShoot(){return canShoot;}
    bool getCanShootNow(){return canShootNow;};

private:  
    void generateCenterAndRadius(const CVisionModule *pVision, const CGeoPoint &leaderPos);     
    CGeoSector generateShootSector();  
    void JudgeCanShoot(const CVisionModule * pVision);
    CGeoPoint shootTarget;//射门的目标点         
    double MaxLongShootDistance;  
    double MinLongShootDistance;
    double LongShootBuffer;
    bool canShoot;
    bool canShootNow;
    ShootStates leaderShootState;
    
};

typedef NormalSingleton< VShootModule > VShootModule;
#endif 