#include <algorithm>
#include "CommandFactory.h"
#include "SmoothGoto.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "VisionModule.h"
#include "quadrotorTraj.h"
#include "KickStatus.h"
#include "utils.h"
#include "fmt/core.h"
CSmoothGoto::CSmoothGoto(){
    ZSS::ZParamManager::instance()->loadParam(MAX_VEL,"CSmoothGoto/MaxSpeed",4000);
    ZSS::ZParamManager::instance()->loadParam(MAX_ACC,"CSmoothGoto/MaxAcc",6000);
    ZSS::ZParamManager::instance()->loadParam(DEBUG,"CSmoothGoto/Debug",false);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_VEL_RATIO,"CSmoothGoto/DebugVelRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_ACC_RATIO,"CSmoothGoto/DebugAccRatio",0.1);
    ZSS::ZParamManager::instance()->loadParam(DELTA_T,"CSmoothGoto/DeltaT",0.013);
    ZSS::ZParamManager::instance()->loadParam(CONVERT_RATIO,"CSmoothGoto/ConvertRatio",1000.0);
    bool isSimulation;
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if(isSimulation)
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Sim", 1520.0);
    else
        ZSS::ZParamManager::instance()->loadParam(BALL_FRICTION, "AlertParam/Friction4Real", 800.0);
    BALL_DEC = BALL_FRICTION / 2.0;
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
            return dist;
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
        const_time = (dist - s1)/max_vel;
        return s1 + max_vel*const_time;
    }
    return 0;
}

void CSmoothGoto::plan(const CVisionModule* pVision){}
CPlayerCommand* CSmoothGoto::execute(const CVisionModule* pVision){
    const int executor = task().executor;
    const auto target_pos = task().player.pos;
    const auto target_vel = task().player.vel;
    const double target_dir = task().player.angle;

    const auto start_pos = pVision->ourPlayer(executor).RawPos();
    const auto start_vel = pVision->ourPlayer(executor).Vel();
    const auto s_raw_vel = pVision->ourPlayer(executor).RawVel();
    const auto start_dir = pVision->ourPlayer(executor).Dir();

    const auto ball = pVision->ball();
    const auto ball_pos = ball.Pos();
    const auto ball_vel = ball.Vel();
    const auto me2ball = (ball_pos - start_pos);
    
    //// TRY METHOD 1 : use quadrotor traj
    // convert
    // Eigen::VectorXd start_state = Eigen::VectorXd::Zero(6);
    // Eigen::VectorXd target_state = Eigen::VectorXd::Zero(6);
    // start_state.head(2) = Eigen::Vector2d{start_pos.x()/CONVERT_RATIO,start_pos.y()/CONVERT_RATIO};
    // start_state.segment(3,2) = Eigen::Vector2d{start_vel.x()/CONVERT_RATIO,start_vel.y()/CONVERT_RATIO};
    // target_state.head(2) = Eigen::Vector2d{target_pos.x()/CONVERT_RATIO,target_pos.y()/CONVERT_RATIO};
    // target_state.segment(3,2) = Eigen::Vector2d{target_vel.x()/CONVERT_RATIO,target_vel.y()/CONVERT_RATIO};
    // const double time_to_goal = quad::estimateTime(start_state,target_state);
    // const std::vector<quad::Vector9d> traj = quad::computeTraj(start_state,target_state,time_to_goal,DELTA_T);
    // CVector global_vel(traj[0](3)*CONVERT_RATIO,traj[0](4)*CONVERT_RATIO);
    // CVector contr_vel = global_vel.rotate(-start_dir);

    // if(DEBUG){
    //     GDebugEngine::Instance()->gui_debug_msg(start_pos,"start_pos",COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_msg(target_pos,"target",COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_line(start_pos,target_pos,COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_line(start_pos,start_pos+start_vel,COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_line(target_pos,target_pos+target_vel,COLOR_CYAN);
    //     std::vector<CGeoPoint> traj_points;
    //     std::vector<CGeoPoint> vel_points;
    //     std::vector<CGeoPoint> acc_points;
    //     for(int i=0;i<traj.size();i++){
    //         traj_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
    //         if(i%15==0){
    //             vel_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
    //             acc_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
    //             vel_points.push_back(CGeoPoint((traj[i](0)+traj[i](3)*DEBUG_VEL_RATIO)*CONVERT_RATIO,(traj[i](1)+traj[i](4)*DEBUG_VEL_RATIO)*CONVERT_RATIO));
    //             acc_points.push_back(CGeoPoint((traj[i](0)+traj[i](6)*DEBUG_ACC_RATIO)*CONVERT_RATIO,(traj[i](1)+traj[i](7)*DEBUG_ACC_RATIO)*CONVERT_RATIO));
    //         }
    //     }
    //     GDebugEngine::Instance()->gui_debug_lines(traj_points,LINE_CONTINUE,COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_lines(vel_points,LINE_STRIP,COLOR_GREEN);
    //     GDebugEngine::Instance()->gui_debug_lines(acc_points,LINE_STRIP,COLOR_RED);
    //     GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-100),fmt::format(" time : {:.2f}",time_to_goal).c_str(),COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-200),fmt::format(" lVel : {:.2f}",start_vel.mod()).c_str(),COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-300),fmt::format(" rVel : {:.2f}",s_raw_vel.mod()).c_str(),COLOR_CYAN);
    //     GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-400),fmt::format(" xVel : {:.0f},{:.0f}",contr_vel.x(),contr_vel.y()).c_str(),COLOR_CYAN);
    // }
    // double chase_1d(double v_robot,double v_ball,double dist,double max_acc,double max_vel,double& acc_time,double& dec_time,double& const_time){
    //// TRY METHOD 2 : bangbang control
    const double _p_ = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;

    // bufferdist
    const auto projection = CGeoSegment(ball_pos,ball_pos+Utils::Polar2Vector(1000,ball_vel.dir())).projection(start_pos);
    const auto proj2ball = (ball_pos - projection);
    const auto dirdiff = std::abs(Utils::Normalize(proj2ball.dir() - ball_vel.dir())) < M_PI/2 || ball_vel.mod() < 300  ? 1.0 : -1.0;
    const double bufferdist = std::clamp(std::copysign(proj2ball.mod(),dirdiff),-10.0,_p_*2.5)*0.4;
    GDebugEngine::Instance()->gui_debug_line(projection,ball_pos,COLOR_RED);
    GDebugEngine::Instance()->gui_debug_x(projection,COLOR_RED);
    
    const double buffer2ball = _p_+bufferdist;

    double acc_time = 0,dec_time = 0,const_time = 0,overdec = 0;
    double run_dist = chase_1d(start_vel.mod(),ball_vel.mod(),dirdiff > 0 ? proj2ball.mod() : 0,MAX_ACC,MAX_VEL,BALL_DEC,acc_time,dec_time,const_time,overdec);
    const CGeoPoint chase_ball_pos = ball_pos + Utils::Polar2Vector(std::max(0.0,run_dist-me2ball.mod()),ball_vel.dir());
    
    const auto chase_target_pos = chase_ball_pos + Utils::Polar2Vector(buffer2ball,M_PI+target_dir);
    const auto me2target_pos = chase_target_pos - start_pos;
    double control_vel_mod = start_vel.mod();
    if(acc_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*DELTA_T;
    }else if(const_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*acc_time;
    }else if(dec_time >= DELTA_T){
        control_vel_mod = start_vel.mod() + MAX_ACC*acc_time - MAX_ACC*(DELTA_T-const_time-acc_time);
    }
    CVector contr_vel = me2target_pos.unit() * std::max(0.0,control_vel_mod);
    contr_vel = contr_vel.rotate(-start_dir);
    
    GDebugEngine::Instance()->gui_debug_msg(chase_target_pos,"target",COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_line(start_pos,chase_target_pos,COLOR_CYAN);
    GDebugEngine::Instance()->gui_debug_x(chase_target_pos,COLOR_CYAN);
    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-100),fmt::format(" acc : {:.2f}",acc_time).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-200),fmt::format(" dec : {:.2f}",dec_time).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-300),fmt::format(" const : {:.2f}",const_time).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-400),fmt::format(" meVel : {:.0f}, ctVel : {:.0f}",start_vel.mod(),contr_vel.mod()).c_str(),COLOR_CYAN);
    }
    double d_angle = Utils::Normalize(target_dir - start_dir);
    int rotate_dir = d_angle>0?1:-1;
    double rotate_speed = rotate_dir*std::sqrt(std::fabs(d_angle)*2*10)*0.7;//sqrt(2al)
    KickStatus::Instance()->setKick(executor, 3000);
    return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(executor,contr_vel.x(),contr_vel.y(),rotate_speed,false,0/*DRIBBLE_DISABLED*/));
}
void CSmoothGoto::toStream(std::ostream& os) const{}
