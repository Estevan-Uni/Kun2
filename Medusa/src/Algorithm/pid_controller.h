#ifndef __PID_CONTROLLER_H__
#define __PID_CONTROLLER_H__
#include "geometry.h"
class pid_controller{
public:
	pid_controller();
	pid_controller(double p, double i, double d, double, double);
    ~pid_controller(){};
	double control(double error);
	void reset();
	void set_param(double p, double i, double d, double, double);
	// void show_after(const CGeoPoint& pos);
	// void show_before(const CGeoPoint& pos);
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
#endif // __PID_CONTROLLER_H__