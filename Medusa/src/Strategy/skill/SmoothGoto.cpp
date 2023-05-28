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
}
void CSmoothGoto::plan(const CVisionModule* pVision){}
CPlayerCommand* CSmoothGoto::execute(const CVisionModule* pVision){
    const int executor = task().executor;
    const auto target_pos = task().player.pos;
    const auto target_vel = task().player.vel;
    const double target_dir = task().player.angle;

    const auto start_pos = pVision->ourPlayer(executor).Pos();
    const auto start_vel = pVision->ourPlayer(executor).Vel();
    const auto s_raw_vel = pVision->ourPlayer(executor).RawVel();
    const auto start_dir = pVision->ourPlayer(executor).Dir();
    
    // convert
    Eigen::VectorXd start_state = Eigen::VectorXd::Zero(6);
    Eigen::VectorXd target_state = Eigen::VectorXd::Zero(6);
    start_state.head(2) = Eigen::Vector2d{start_pos.x()/CONVERT_RATIO,start_pos.y()/CONVERT_RATIO};
    start_state.segment(3,2) = Eigen::Vector2d{start_vel.x()/CONVERT_RATIO,start_vel.y()/CONVERT_RATIO};
    target_state.head(2) = Eigen::Vector2d{target_pos.x()/CONVERT_RATIO,target_pos.y()/CONVERT_RATIO};
    target_state.segment(3,2) = Eigen::Vector2d{target_vel.x()/CONVERT_RATIO,target_vel.y()/CONVERT_RATIO};
    const double time_to_goal = quad::estimateTime(start_state,target_state);
    const std::vector<quad::Vector9d> traj = quad::computeTraj(start_state,target_state,time_to_goal,DELTA_T);
    CVector global_vel(traj[0](3)*CONVERT_RATIO,traj[0](4)*CONVERT_RATIO);
    CVector contr_vel = global_vel.rotate(-start_dir);

    if(DEBUG){
        GDebugEngine::Instance()->gui_debug_msg(start_pos,"start_pos",COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(target_pos,"target",COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(start_pos,target_pos,COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(start_pos,start_pos+start_vel,COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_line(target_pos,target_pos+target_vel,COLOR_CYAN);
        std::vector<CGeoPoint> traj_points;
        std::vector<CGeoPoint> vel_points;
        std::vector<CGeoPoint> acc_points;
        for(int i=0;i<traj.size();i++){
            traj_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
            if(i%15==0){
                vel_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
                acc_points.push_back(CGeoPoint(traj[i](0)*CONVERT_RATIO,traj[i](1)*CONVERT_RATIO));
                vel_points.push_back(CGeoPoint((traj[i](0)+traj[i](3)*DEBUG_VEL_RATIO)*CONVERT_RATIO,(traj[i](1)+traj[i](4)*DEBUG_VEL_RATIO)*CONVERT_RATIO));
                acc_points.push_back(CGeoPoint((traj[i](0)+traj[i](6)*DEBUG_ACC_RATIO)*CONVERT_RATIO,(traj[i](1)+traj[i](7)*DEBUG_ACC_RATIO)*CONVERT_RATIO));
            }
        }
        GDebugEngine::Instance()->gui_debug_lines(traj_points,LINE_CONTINUE,COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_lines(vel_points,LINE_STRIP,COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_lines(acc_points,LINE_STRIP,COLOR_RED);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-100),fmt::format(" time : {:.2f}",time_to_goal).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-200),fmt::format(" lVel : {:.2f}",start_vel.mod()).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-300),fmt::format(" rVel : {:.2f}",s_raw_vel.mod()).c_str(),COLOR_CYAN);
        GDebugEngine::Instance()->gui_debug_msg(start_pos+CVector(0,-400),fmt::format(" xVel : {:.0f},{:.0f}",contr_vel.x(),contr_vel.y()).c_str(),COLOR_CYAN);
    }
    double d_angle = Utils::Normalize(target_dir - start_dir);
    int rotate_dir = d_angle>0?1:-1;
    double rotate_speed = rotate_dir*std::sqrt(std::fabs(d_angle)*2*10);//sqrt(2al)
    KickStatus::Instance()->setKick(executor, 4000);
    return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(executor,contr_vel.x(),contr_vel.y(),rotate_speed,false,0/*DRIBBLE_DISABLED*/));
}
void CSmoothGoto::toStream(std::ostream& os) const{}
