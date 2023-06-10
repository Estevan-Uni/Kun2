#include "pid_controller.h"
pid_controller::pid_controller():pid_controller(0,0,0,0,0){}

pid_controller::pid_controller(double p, double i, double d, double _min, double _max){
    set_param(p,i,d,_min,_max);
    _pre_error = 0;
    _integral = 0;
    _output = 0;
}

double pid_controller::control(double error){
    double pout = _p * error;
    double iout = _i * _integral;
    double dout = _d * (error - _pre_error);
    double output = pout + iout + dout;
    if(output > _max) output = _max;
    else if(output < _min) output = _min;
    _pre_error = error;
    _integral += error;
    _integral *= 0.9;
    if (_integral > _max) _integral = _max;
    else if (_integral < _min) _integral = _min;
    _output = output;
    return _output;
}

void pid_controller::set_param(double p, double i, double d, double _min, double _max){
    this->_p = p;
    this->_i = i;
    this->_d = d;
    this->_max = _max;
    this->_min = _min;
}

void pid_controller::reset(){
    _pre_error = 0;
    _integral = 0;
    _output = 0;
}

// void pid_controller::show_before(CGeoPoint pos)
// {
//     GDebugEngine::Instance()->gui_debug_msg(pos+ CVector(-1000, 1100), QString("I:%1, pre_e:%2").arg(_integral).arg(_pre_error).toLatin1());
// }

// void pid_controller::show_after(CGeoPoint pos)
// {
//     GDebugEngine::Instance()->gui_debug_msg(pos+ CVector(-1000, 1200), QString("e:%1, out:%2").arg(_pre_error).arg(_output).toLatin1());
// }
