#ifndef _GOTO_POSITION_V2_H_
#define _GOTO_POSITION_V2_H_
#include <skill/PlayerTask.h>
#include <geometry.h>
/************************************************************************/
/*                     CGotoPositionV2 / 跑位                           */
/************************************************************************/

struct PlayerCapabilityT;

class pid_controller
{
public:
	pid_controller();
	pid_controller(double p, double i, double d, double max, double min);
    ~pid_controller(){};
	void update(double error);
	double get();
	void reset();
	void set_param(double p, double i, double d, double max, double min);
	void show_after(CGeoPoint pos);
	void show_before(CGeoPoint pos);
private:
	double _p;
	double _i;
	double _d;
	double _max;
	double _min;
	double _pre_error;
	double _integral;
	double _output;
};

class CGotoPositionV2 : public CPlayerTask{
public:
	CGotoPositionV2();
	virtual void plan(const CVisionModule* pVision);
	virtual CPlayerCommand* execute(const CVisionModule* pVision);
	virtual bool isEmpty() const { return false; }
	const CGeoPoint& reTarget() const { return _target; }
protected:
	virtual void toStream(std::ostream& os) const;
    PlayerCapabilityT setCapability(const CVisionModule* pVision);
    CGeoPoint avoidPenaltyArea(const CVisionModule* pVision, const CGeoPoint& startPos, const CGeoPoint& targetPos, const double avoidLength, const int vecNumber);

private:
	CGeoPoint _target;
    int playerFlag;
	pid_controller ang_pid;
};


#endif
