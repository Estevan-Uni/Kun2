#include <algorithm>
#include "CommandFactory.h"
#include "SmoothGoto.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "VisionModule.h"
#include "quadrotorTraj.h"
#include "KickStatus.h"
#include "utils.h"
#include "Factory.h"
#include "DribbleStatus.h"
#include "fmt/core.h"
#include "kickregulation.h"
CSmoothGoto::CSmoothGoto(){
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"CSmoothGoto/MaxSpeed",4000);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"CSmoothGoto/MaxAcc",6000);
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"CSmoothGoto/Debug",false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_VEL_RATIO,"CSmoothGoto/DebugVelRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ACC_RATIO,"CSmoothGoto/DebugAccRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DELTA_T,"CSmoothGoto/DeltaT",1/71.0);
    ZSS::ZParamManager::instance()->loadParam(CONVERT_RATIO,"CSmoothGoto/ConvertRatio",1000.0);
    bool isSimulation;
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if(isSimulation)
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Sim", 1520.0);
    else
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Real", 800.0);
    BALL_DEC = BALL_FRICTION / 2.0;

    double angle_p,angle_i,angle_d,MAX_ROT_SPEED;
    ZSS::ZParamManager::instance()->loadParam(angle_p, "CSmoothGoto/ANGLE_PID_P", 4.5);//5
    ZSS::ZParamManager::instance()->loadParam(angle_i, "CSmoothGoto/ANGLE_PID_I", 0.05);//0.05
    ZSS::ZParamManager::instance()->loadParam(angle_d, "CSmoothGoto/ANGLE_PID_D", 9);//8
    ZSS::ZParamManager::instance()->loadParam(MAX_ROT_SPEED, "CSmoothGoto/ANGLE_MAX_SPEED", 5);

    rotate_pid_controller.set_param(angle_p,angle_i,angle_d,-MAX_ROT_SPEED,MAX_ROT_SPEED);

    ZSS::ZParamManager::instance()->loadParam(PRECISION, "CSmoothGoto/PRECISION", 10);
    ZSS::ZParamManager::instance()->loadParam(USE_ZGET_DEGREE_MAX, "CSmoothGoto/USE_ZGET_DEGREE_BUFFER_MAX", 120);
    ZSS::ZParamManager::instance()->loadParam(USE_ZGET_DEGREE_MIN, "CSmoothGoto/USE_ZGET_DEGREE_BUFFER_MIN", 100);
}
/*
 * ds > 0
 * tb 球减速到0的时间
 * @1. vb < v0
 *      s0 t0 直接减速到vt
 *      s1 t1 加速到vmax再减速到vt
 * @2. vb > v0
 *      s1 t1 加速到vmax再减速到vt
 */
double chase_1d(double v_robot,double v_ball,double dist,double max_acc,double max_vel,double BALL_DEC,double& acc_time,double& dec_time,double& const_time, double& over_dec){
    double tb = v_ball/BALL_DEC;
    double t0 = tb < 2*1.0/PARAM::Vision::FRAME_RATE ? v_robot/max_acc : (v_robot-v_ball)/(max_acc - BALL_DEC);
    over_dec = max_acc;
    if(t0 > 0){
        double s0 = (v_robot - v_ball)*t0/2.0;
        double v0 = v_robot-v_ball;
        if(dist < s0){
            over_dec = v0*v0/(2*dist)+std::clamp((v_ball-100.0)/300.0,0.0,1.0)*BALL_DEC;
            acc_time = 0;
            dec_time = 2*dist/v0;
            const_time = 0;
            double final_vel = v_robot-dec_time*over_dec;
            return dec_time*(v_robot+final_vel)/2;
        }
    }
    double t1_1 = (max_vel - v_robot)/max_acc;
    double t1_2 = (2*max_vel - v_ball - v_robot)/(max_acc - BALL_DEC);
    double vt = v_ball - BALL_DEC*tb;
    double s1_1 = (v_robot - v_ball)*t1_1+(max_acc+BALL_DEC)*t1_1*t1_1/2.0;
    double s1_2 = (max_vel - v_ball + t1_1*BALL_DEC)*(t1_2 - t1_1)+(BALL_DEC - max_acc)*(t1_2 - t1_1)*(t1_2 - t1_1)/2.0;
    double s1 = s1_1 + s1_2;
    if(dist < s1){
        double v_start = v_robot - v_ball;
        double a1 = max_acc+BALL_DEC;
        double a2 = BALL_DEC - max_acc;
        double v_max = std::sqrt((2*a1*a2*dist + a2*v_start*v_start)/(a2-a1));
        acc_time = (v_max-v_start)/a1;
        dec_time = -v_max/a2;
        const_time = 0;
        double v_real_start = v_robot;
        double v_real_end = v_ball - BALL_DEC*dec_time;
        if(v_real_end < 0){
            dec_time = v_ball/BALL_DEC;
            v_real_end = 0;
        }
        double total_time = dec_time + acc_time;
        return dist + v_ball*total_time - BALL_DEC*total_time*total_time/2.0;
    }else{
        acc_time = t1_1;
        dec_time = t1_2;
        double B_div_2A = t1_2*(2*BALL_DEC+max_acc)/BALL_DEC;
        double C_div_A = (4*BALL_DEC+2*max_acc)*(dist-s1)/(BALL_DEC*(BALL_DEC+max_acc));
//        const_time = (dist - s1)/max_vel;
        const_time = -B_div_2A + std::sqrt(B_div_2A*B_div_2A - C_div_A);
        return acc_time*(v_robot+max_vel)/2 + const_time*max_vel + dec_time*max_vel - max_acc*dec_time*dec_time/2.0;
    }
    return 0;
}

void CSmoothGoto::plan(const CVisionModule* pVision){
    if(lastCycle == pVision->getCycle()){
        return;
    }
    if(pVision->getCycle() - lastCycle > 10){
        _status = SmoothGotoStatus::DEFAULT;
    }
    lastCycle = pVision->getCycle();
    const int executor = task().executor;
    const auto target_pos = task().player.pos;

    const auto start_pos = pVision->ourPlayer(executor).Pos();
    const auto start_vel = pVision->ourPlayer(executor).Vel();
    const auto s_raw_vel = pVision->ourPlayer(executor).RawVel();
    const auto start_dir = pVision->ourPlayer(executor).Dir();

    const auto ball = pVision->ball();
    const auto ball_pos = ball.Pos();
    const auto ball_vel = ball.Vel();

    const double _p_ = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const double _dp_ = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER - PARAM::Vehicle::V2::PLAYER_FRONT_TO_CENTER;
    const auto robot_mouse_center = start_pos + Utils::Polar2Vector(_p_,start_dir);

    const auto me2ball = (ball_pos - robot_mouse_center);

    // bufferdist
    const auto projection = CGeoSegment(ball_pos,ball_pos+Utils::Polar2Vector(1000,ball_vel.dir())).projection(robot_mouse_center);
    const auto proj2ball = (ball_pos - projection);
    const auto dirdiff = std::abs(Utils::Normalize(proj2ball.dir() - ball_vel.dir())) < M_PI/2 || ball_vel.mod() < 500  ? 1.0 : -1.0;
    const double _ratio_ = 0.1;
    const double bufferdist = std::clamp(std::copysign(proj2ball.mod(),dirdiff)*_ratio_,-10.0,_dp_);
    GDebugEngine::Instance()->gui_debug_line(projection,ball_pos,COLOR_RED);
    GDebugEngine::Instance()->gui_debug_x(projection,COLOR_RED);

    const double buffer2ball = _p_+bufferdist;
    const CVector rotateVel = start_vel.rotate(-ball_vel.dir());
    double acc_time = 0,dec_time = 0,const_time = 0,overdec = 0;
    double run_dist = chase_1d(rotateVel.x(),ball_vel.mod(),dirdiff > 0 ? proj2ball.mod() : 0,MAX_ACC,MAX_VEL,BALL_DEC,acc_time,dec_time,const_time,overdec);
    const CGeoPoint chase_ball_pos = ball_pos + Utils::Polar2Vector(std::max(0.0,run_dist-proj2ball.mod()),ball_vel.dir());
    const double origin_target_dir = (target_pos-ball.Pos()).dir();
    const CVector ball_need_vel = Utils::Polar2Vector(task().player.kickpower,origin_target_dir);
    auto temp_vel = ball_vel.rotate(-ball_need_vel.dir());
    auto temp_robot_vel = s_raw_vel.rotate(-ball_need_vel.dir());
    temp_vel.setVector(std::max(temp_robot_vel.x(),temp_vel.x()),temp_vel.y());
    const CVector ball_kick_vel = ball_need_vel - temp_vel.rotate(ball_need_vel.dir());
    const auto chase_target_pos = chase_ball_pos + Utils::Polar2Vector(buffer2ball,M_PI+ball_kick_vel.dir());
    const auto me2target_pos = chase_target_pos - start_pos;
    // store for parent planner task to check
    _predictedTargetPos = chase_target_pos;
    _predictedTargetVel = ball.Vel();
    double control_vel_mod = start_vel.mod();
    if(acc_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*DELTA_T;
    }else if(const_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*acc_time;
    }else if(dec_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + overdec*acc_time - MAX_ACC*(DELTA_T-const_time-acc_time);
    }
    CVector contr_vel = me2target_pos.unit() * std::max(0.0,control_vel_mod);
//    const CVector d_vel = contr_vel - start_vel;
//    const double d_vel_mod2 = d_vel.mod2();
//    const double d_vel_mod_max = 2*DELTA_T*MAX_ACC;
//    if(d_vel.mod() > d_vel_mod_max){
//        const double belta = std::abs(Utils::Normalize(me2target_pos.dir()-start_vel.dir()));
//        const double condition = d_vel_mod2 - start_vel.mod2()*std::sin(belta)*std::sin(belta); // b^2-4ac
//        if(condition <= 0){ // no solution, give min acc vel for same dir
//            control_vel_mod = start_vel.mod()*std::cos(belta);
//        }else{
//            control_vel_mod = start_vel.mod()*std::cos(belta) + std::copysign(std::sqrt(condition),contr_vel*d_vel);
//        }
//    }
    contr_vel = me2target_pos.unit() * std::max(0.0,control_vel_mod);
    contr_vel = contr_vel.rotate(-start_dir);
    const int kick_flag = task().player.kick_flag;
    const double rotate_error = Utils::Normalize(ball_kick_vel.dir() - start_dir);
    double rotate_speed = rotate_pid_controller.control(rotate_error);

    if((kick_flag & kick_flag&PlayerStatus::KICK) || (kick_flag&PlayerStatus::CHIP)){
        double power = KickRegulation::instance()->regulateCheck(executor,ball_need_vel.mod(),ball_need_vel.dir(),kick_flag&PlayerStatus::CHIP,PRECISION*M_PI/180);
        if(power > 0.01){
            if(kick_flag&PlayerStatus::KICK){
                KickStatus::Instance()->setKick(executor, power);
            }else{
                KickStatus::Instance()->setChipKick(executor, power);
            }
        }
    }
    const int PENALTY_DIST = 500;
    const auto rush_angle_error = std::abs(Utils::Normalize(ball_kick_vel.dir() - me2target_pos.dir()));
    const auto get_ball_angle_err = std::abs(Utils::Normalize(me2target_pos.dir() - ball_vel.dir()));
    if(me2target_pos.mod() <= PENALTY_DIST ||
        (rush_angle_error < USE_ZGET_DEGREE_MAX*M_PI/180 && rush_angle_error>USE_ZGET_DEGREE_MIN*M_PI/180
          && get_ball_angle_err < USE_ZGET_DEGREE_MAX*M_PI/180 && get_ball_angle_err>USE_ZGET_DEGREE_MIN*M_PI/180)){ // keep orogin state
        if(_status == SmoothGotoStatus::ZGET_RUSH){
            setSubTask(PlayerRole::makeItGetBallV4(executor,kick_flag,target_pos,CGeoPoint(-99999,-99999),task().player.kickpower,-1));
            CPlayerTask::plan(pVision);
        }
    }else if(rush_angle_error > USE_ZGET_DEGREE_MAX*M_PI/180 || get_ball_angle_err > USE_ZGET_DEGREE_MAX*M_PI/180){
        _status = SmoothGotoStatus::ZGET_RUSH;
        setSubTask(PlayerRole::makeItGetBallV4(executor,kick_flag,target_pos,CGeoPoint(-99999,-99999),task().player.kickpower,-1));
        CPlayerTask::plan(pVision);
    }else{
        _status = SmoothGotoStatus::DEFAULT;
    }
    GDebugEngine::Instance()->gui_debug_line(start_pos,chase_target_pos,COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_x(chase_target_pos,COLOR_CYAN);
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(chase_target_pos,"target",COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-100),fmt::format(" acc : {:.2f}",acc_time).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-200),fmt::format(" dec : {:.2f}",dec_time).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-300),fmt::format(" const : {:.2f}",const_time).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-400),fmt::format(" meVel : {:.0f}, ctVel : {:.0f}",start_vel.mod(),contr_vel.mod()).c_str(),COLOR_CYAN);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_kick_vel,COLOR_WHITE);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_vel,COLOR_WHITE);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+ball_need_vel,COLOR_RED);
//        GDebugEngine::Instance()->gui_debug_line(start_pos+CVector(400,400),start_pos+CVector(400,400)+Utils::Polar2Vector(start_dir,1000),COLOR_BLUE);
//        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(400,400),fmt::format("rErr:{:.1f}°",(rotate_error/M_PI*180)).c_str(),COLOR_BLUE);
    }
    DribbleStatus::Instance()->setDribbleCommand(executor, 3);
    GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(-200,-200),fmt::format("{},{:.0f}",_status==SmoothGotoStatus::DEFAULT?"Smooth":"Sm->ZGet",rush_angle_error/M_PI*180).c_str(),COLOR_GREEN);
    _vx = contr_vel.x();
    _vy = contr_vel.y();
    _vr = rotate_speed;
}
CPlayerCommand* CSmoothGoto::execute(const CVisionModule* pVision){
    GDebugEngine::Instance()->gui_debug_msg(pVision->ourPlayer(task().executor).Pos()+CVector(-200,-300),fmt::format("{}",_status==SmoothGotoStatus::DEFAULT?"Smooth":"Sm->ZGet").c_str(),COLOR_GREEN);
    switch(_status){
    case SmoothGotoStatus::DEFAULT:
        return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(task().executor,_vx,_vy,_vr,false,3));
        break;
    default:
        break;
    }
    if (subTask()) return subTask()->execute(pVision);
    return nullptr;
}
void CSmoothGoto::toStream(std::ostream& os) const{}
