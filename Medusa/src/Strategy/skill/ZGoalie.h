#ifndef __Z_GOALIE_H__
#define __Z_GOALIE_H__
#include <skill/PlayerTask.h>
#include "pid_controller.h"

class CZGoalie : public CStatedTask{
public:
    CZGoalie();
    virtual void plan(const CVisionModule* pVision);
    virtual CPlayerCommand* execute(const CVisionModule* pVision);
    virtual bool isEmpty()const { return false; }
protected:
    virtual void toStream(std::ostream& os) const { os << "Goalie 2018"; }
private:
    bool checkDanger(const CVisionModule* pVision);
    int _lastCycle;
    enum STATE{
        NOTHING = 0,
        INTER,
        DANDER,
        CLEAR,
        CLOSER,
        NORMAL
    };
    STATE _state;
    STATE _laststate;
    int fraredOn;
    int fraredOff;
    bool lastNeedDribbleBack;
    CVector rushSpeed;
    double rushDir;
    pid_controller ang_pid;
//    bool judgeInterPoint(const CVisionModule*);
};

#endif // __Z_GOALIE_H_
