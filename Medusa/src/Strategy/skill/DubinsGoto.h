#ifndef CDUBINSGOTO_H
#define CDUBINSGOTO_H
#include <skill/PlayerTask.h>

class CDubinsGoto:public CStatedTask
{
public:
    CDubinsGoto();
    void clearParams();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand * execute(const CVisionModule *pVision);
    virtual bool isEmpty() const {
        return false;
    }

private:
    int last_cycle;
    int state_t2p;
    int state_p2q;
    int state_cir1;
    int state_str;
    int state_cir2;
    CGeoPoint pcenter1_fixed;
    CGeoPoint pcenter2_fixed;
    CGeoPoint p1_fixed;
    CGeoPoint p2_fixed;
    int isAntiCircle1_fixed;
    int isAntiCircle2_fixed;
    CGeoPoint finalPos_fixed;
    CVector ball_fixed_vel;
    int kick_flag;
    int kick_cycle;
};

#endif // CDUBINSGOTO_H
