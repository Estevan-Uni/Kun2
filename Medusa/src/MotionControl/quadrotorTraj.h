#ifndef __QUADROTOR_TRAJ_H__
#define __QUADROTOR_TRAJ_H__
#include <Eigen/Eigen>
#include <vector>
double estimateTime(Eigen::VectorXd x1, Eigen::VectorXd x2);
bool computeTraj(Eigen::VectorXd state1, Eigen::VectorXd state2, double time_to_goal);
std::vector<double> cubic(double a, double b, double c, double d);
std::vector<double> quartic(double a, double b, double c, double d, double e);
#endif // __QUADROTOR_TRAJ_H__
