#ifndef __SMOOTH_GOTO_H__
#define __SMOOTH_GOTO_H__
// create in 2023.5.26 
// use algorithm in fast-planner(https://github.com/HKUST-Aerial-Robotics/Fast-Planner)
#include <skill/PlayerTask.h>
class CSmoothGoto : public CPlayerTask{
public:
	CSmoothGoto();
	virtual void plan(const CVisionModule* pVision);
	virtual CPlayerCommand* execute(const CVisionModule* pVision);
	virtual bool isEmpty() const { return false; }
protected:
	virtual void toStream(std::ostream& os) const;
    double MAX_VEL;
    double MAX_ACC;
	bool DEBUG;
	double DELTA_T;
	double DEBUG_VEL_RATIO;
	double DEBUG_ACC_RATIO;
	double CONVERT_RATIO;
	
	// use in chase ball
	double BALL_FRICTION;
	double BALL_DEC;
};
#endif // __SMOOTH_GOTO_H__