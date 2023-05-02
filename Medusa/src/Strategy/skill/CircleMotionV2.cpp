#include "CircleMotionV2.h"
#include "CommandFactory.h"
#include "VisionModule.h"
#include "WorldDefine.h"
#include "Factory.h"
#include "utils.h"
#include "GDebugEngine.h"
#include <math.h>
#include "Global.h"
#include <ControlModel.h>
#include "staticparams.h"
#include "CMmotion.h"
#include "parammanager.h"

namespace  {
    const double MAX_ACC = 4000;
    const double delt = 1/PARAM::Vision::FRAME_RATE;
    const double I_car = 700169*1e-3; //kg*mm^2
    const double m_car = 3.6;
    const double ffmax = 10*1000; //kg*mm/s^2  real = 10000
    const double vnmax = 1500;
    const double Kp_angle_c_sim = 2;
    const double Kp_dist_c_sim = 5;
    const double Kp_angle_l_sim = 5;
    const double Kp_dist_l_sim = 2;
    const double Kd_angle_l_sim = 30;
    const double Kp_angle_c_real = 3;
    const double Kp_dist_c_real = 8;
    const double Kp_angle_l_real = 10;
    const double Kd_angle_l_real = 10;
    const double Kp_dist_l_real = 5;
    const double Kd_dist_l_real = 5;
    const double dist_thread_small = 80;
    const bool show_CircleMotionV2_state = false;
    const bool show_CircleMotionV2_msg = false;
    const bool show_CircleMotionV2_plot = false;
    bool isSim = false;
    bool test_debug = false;
}

CCircleMotionV2::CCircleMotionV2()
{
    clearParam();
    lastcycle = 0;
    nextSpeed = CVector(0,0);
    rotVel = 0;
    ZSS::ZParamManager::instance()->loadParam(isSim, "Alert/IsSimulation", false);
}

void CCircleMotionV2::clearParam()
{
    state_c2l_s1 = 0;
    state_c2l_s2 = 0;
    state_c2c = 0;
    state_l2c = 0;
    radius_fixed_s1 = 0;
    radius_fixed_s2 = 0;
    radius_fixed_s3 = 0;
    radius_fixed_s4 = 0;
    center_fixed_s1 = CGeoPoint(0,0);
    center_fixed_s2 = CGeoPoint(0,0);
    center_fixed_s4 = CGeoPoint(0,0);
    me_fixed_angle = 0;
    angle_fixed_l = 9999;
    isAnti = 0;
    shiftstate = true;
    onlytrackline = false;
    stateline1 = 0;
    stateline2 = 0;
    stateline3 = 0;
    stateline4 = 0;
    state1_lock = false;
    vmax = 4000;
    wmax = 10;
    vclose = 1000;
    circleMode = 0;
    vx_offset = 0;
    circle_out_angle = 0;
    keep_danger = false;
    vn0_vec = CVector(0, 0);
    deltheta_l_0 = 0;
}

void CCircleMotionV2::plan(const CVisionModule *pVision){
    if (pVision->getCycle() - lastcycle > 10) {
        clearParam();
    }
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    if (keep_danger && !task().player.specify_path_plan_area)
    {
        if (show_CircleMotionV2_plot) GDebugEngine::Instance()->gui_debug_line(me.RawPos(), waitingPos);
        if (me.RawPos().dist(waitingPos) < 100 && me.Vel().mod()< 100) keep_danger = false;
        setSubTask(PlayerRole::makeItSmartGoto(vecNum, waitingPos, me.Dir(), task().player.flag));
        CStatedTask::plan(pVision);
    }
    else
    {
        waitingPos = predictDanger(pVision,task().player.flag);
        setSubTask(nullptr);
    }
}

CGeoPoint CCircleMotionV2::predictDanger(const CVisionModule* pVision, const int flag)
{
    CGeoPoint waitPos(9999,9999);
    CGeoPoint myGoalPos(-PARAM::Field::PITCH_LENGTH/2, 0);
    CGeoPoint theirGoalPos(PARAM::Field::PITCH_LENGTH/2, 0);
    bool isDanger = false;
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    double buffer = 50;
    double cushion = 100;
    // emergency brake point
    double vx = me.Vel().rotate(-me.Dir()).x();
    double x_offset = vx > 0 ? pow(vx,2)/(2*0.9*MAX_ACC) : -pow(vx,2)/(2*0.9*MAX_ACC);
    CVector me2emergency = Utils::Polar2Vector(x_offset, me.Dir());
    CGeoPoint emergencyPos(me.RawPos()+me2emergency);
    if (!Utils::IsInFieldV2(emergencyPos, buffer))
    {
        isDanger = true;
        CGeoPoint leftTop(-PARAM::Field::PITCH_LENGTH/2+cushion, PARAM::Field::PITCH_WIDTH/2-cushion);
        CGeoPoint rightDown(PARAM::Field::PITCH_LENGTH/2-cushion, -PARAM::Field::PITCH_WIDTH/2+cushion);
        CGeoRectangle fieldRectangle(leftTop, rightDown);
        CGeoLine meLine(me.RawPos(), me.Dir());
        CGeoLineRectangleIntersection melineFieldIntersection(meLine, fieldRectangle);
        double dist1 = me.RawPos().dist(melineFieldIntersection.point1());
        double dist2 = me.RawPos().dist(melineFieldIntersection.point2());
        waitPos = dist1 < dist2 ? melineFieldIntersection.point1() : melineFieldIntersection.point2();
    }

    if (Utils::InOurPenaltyArea(emergencyPos, buffer))
    {
        isDanger = true;
        CGeoPoint leftTop(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+cushion);
        CGeoPoint rightDown(-PARAM::Field::PITCH_LENGTH/2+PARAM::Field::PENALTY_AREA_DEPTH+cushion, -PARAM::Field::PENALTY_AREA_WIDTH/2-cushion);
        CGeoRectangle ourPenaltyRectangle(leftTop, rightDown);
        CGeoLine me2myGoal(me.RawPos(), myGoalPos);
        CGeoLineRectangleIntersection melineOurPenaltyIntersection(me2myGoal, ourPenaltyRectangle);
        double dist1 = me.RawPos().dist(melineOurPenaltyIntersection.point1());
        double dist2 = me.RawPos().dist(melineOurPenaltyIntersection.point2());
        waitPos = dist1 < dist2 ? melineOurPenaltyIntersection.point1() : melineOurPenaltyIntersection.point2();
    }
    if (Utils::InTheirPenaltyArea(emergencyPos, buffer))
    {
        isDanger = true;
        CGeoPoint leftTop(PARAM::Field::PITCH_LENGTH/2-PARAM::Field::PENALTY_AREA_DEPTH-cushion, PARAM::Field::PENALTY_AREA_WIDTH/2+cushion);
        CGeoPoint rightDown(PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-cushion);
        CGeoRectangle theirPenaltyRectangle(leftTop, rightDown);
        CGeoLine me2theirGoal(me.RawPos(), theirGoalPos);
        CGeoLineRectangleIntersection melineTheirPenaltyIntersection(me2theirGoal, theirPenaltyRectangle);
        double dist1 = me.RawPos().dist(melineTheirPenaltyIntersection.point1());
        double dist2 = me.RawPos().dist(melineTheirPenaltyIntersection.point2());
        waitPos = dist1 < dist2 ? melineTheirPenaltyIntersection.point1() : melineTheirPenaltyIntersection.point2();
    }

    if (isDanger) keep_danger = true;

    if (show_CircleMotionV2_plot)
    {
        GDebugEngine::Instance()->gui_debug_x(emergencyPos);
        GDebugEngine::Instance()->gui_debug_msg(emergencyPos,"emergencyPos");
        if (isDanger) GDebugEngine::Instance()->gui_debug_x(waitPos, 2);
    }
    if (show_CircleMotionV2_state && isDanger) GDebugEngine::Instance()->gui_debug_msg(me.RawPos(),"CV2_danger!!!");
    return waitPos;
}

void CCircleMotionV2::driftTurn(const CGeoPoint targetPoint, const CVisionModule* pVision)
{
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    double target_vel = me.Vel().mod() < 500? 500 : me.Vel().mod();
//    if (fabs(me_dir.theta(targetPoint-me.RawPos())) < 0.3) {
//        target_vel = 1500;
//    }
    double acc = target_vel - VisionModule::Instance()->previousLocalCommand(task().executor,1).x();
    acc = std::copysign(std::fmin(std::abs(acc), 20), acc);
    target_vel = VisionModule::Instance()->previousLocalCommand(task().executor,1).x() + acc;
    vx_offset = std::fmin(target_vel, 500);
    if (vx_offset < 0) vx_offset = 0;
    circle_out_angle = (targetPoint-me.RawPos()).dir();
    circleMode = 1;
    double radius = PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    CVector me2step = Utils::Polar2Vector(radius, me.Dir());
    CGeoPoint center(me.RawPos() + me2step);
    trackCircle(center, radius, circleMode, pVision);
}

void CCircleMotionV2::trackCircle(const CGeoPoint& center, const double radius, const int circleMode, const CVisionModule *pVision)
{
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CVector me_dir = Utils::Polar2Vector(1, me.Dir());
    int isAntiCircle;
    CVector me2center = center-me.RawPos(); //4.21
    if (me_dir.theta(me2center)>0) isAntiCircle = -1;
    else isAntiCircle = 1;
    CGeoPoint mecirclecenter;
    double dotv2 = 0;
    double angle_dist = 0;

    if (circleMode == 0)
    {
        vt0 = me.Vel()*me_dir;
        dotv2 = (pow(ffmax/(0.9*m_car),2)-pow(vt0,4)/pow(radius,2))/(1+pow(I_car,2)/pow(m_car*radius,2)); //1.1
        double dotv = dotv2>=0 ? sqrt(dotv2) : 0;
        double vt1 = vt0 + delt*dotv;
        //vlim
        if (vt1 >= vmax)
        {
            vt1 = vmax;
        }
        vt0 = vt1;
        CVector tocenter = Utils::Polar2Vector(radius, me.Dir()+isAntiCircle*PARAM::Math::PI/2);
        mecirclecenter.fill(me.X()+tocenter.x(),me.Y()+tocenter.y());
        CVector vn1_vec = isSim ? (center-mecirclecenter)*Kp_dist_c_sim : (center-mecirclecenter)*Kp_dist_c_real;
        if (vn1_vec.mod() >= vnmax) vn1_vec = vn1_vec.unit()*vnmax;
        vn1_vec = vn1_vec.rotate(-me.Dir());
        vn1_vec.setVector(0,vn1_vec.y());
        rotVel = isAntiCircle*vt1/radius;
        CVector me2center = center-me.RawPos();
        CVector me_dir_target = me2center.rotate(-isAntiCircle*PARAM::Math::PI/2);
        angle_dist = me_dir_target.theta(me_dir);
        rotVel += isSim ? angle_dist*Kp_angle_c_sim : angle_dist*Kp_angle_c_real;
        nextSpeed = CVector(vt1,0) + vn1_vec;
    }
    else if (circleMode == 1) //rot around the center
    {
        angle_dist = Utils::Normalize(circle_out_angle - me.Dir());
        if (angle_dist>0) isAntiCircle = 1; //unused
        else isAntiCircle = -1;
        double dot_vw_2 = 0.9*pow(ffmax,2)/(m_car*radius*radius+I_car);
        double dot_vw = dot_vw_2>0? sqrt(dot_vw_2) : 0;
        double aw_real, time_acc, time_dec, time_flat, time_all;
        double acc_factor = isSim ? 3.5 : 3.0;  //if not overshoot ,acc_factor for sim should be 3.5
        compute_motion_1d(-angle_dist, rotVel, 0, dot_vw, dot_vw, wmax, acc_factor, 1.0, aw_real, time_all, time_acc, time_dec, time_flat, ROTATE);
        rotVel += aw_real*delt;
        if (fabs(angle_dist)<0.2) rotVel /= 2.0;
        nextSpeed = CVector(vx_offset, -rotVel*radius);
    }

    //debug
    if (show_CircleMotionV2_plot)
    {
        if (circleMode == 0) GDebugEngine::Instance()->gui_debug_arc(mecirclecenter,radius,0,360,1);
        GDebugEngine::Instance()->gui_debug_arc(center,radius,0,360,2);
    }
    if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2800),"Track Circle!!!");
    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2800),QString("isAntiCircle: %1").arg(isAntiCircle).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2600),QString("center.x: %1").arg(center.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2400),QString("center.y: %1").arg(center.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2200),QString("radius: %1").arg(radius).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2000),QString("angle_dist: %1").arg(angle_dist).toLatin1());
    }
}

void CCircleMotionV2::trackLine(const CGeoPoint& contact_l, const double angle_l, const double v_closetarget, const CVisionModule *pVision)
{
    const int vecNum = task().executor;
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    //calculate rotVel
    double target_angle_l = angle_l;
    CVector me_dir = Utils::Polar2Vector(1,me.Dir());
    CVector target_dir = Utils::Polar2Vector(1,target_angle_l);
    double theta_me2target = (contact_l-me.RawPos()).theta(target_dir); //4.21
    double deltheta_l = target_dir.theta(me_dir);
    double D_theta = deltheta_l - deltheta_l_0;
//    if (D_theta*deltheta_l > 0) D_theta/= 2.0;
    if (fabs(deltheta_l_0) < 1e-4) D_theta = 0;
    if (isSim) rotVel = deltheta_l*Kp_angle_l_sim + D_theta*Kd_angle_l_sim;
    else rotVel = deltheta_l*Kp_angle_l_real + D_theta*Kd_angle_l_real;
    deltheta_l_0 = deltheta_l;
    //calculate vy compensate
    CGeoLine targetline_l(contact_l,target_angle_l);
    CGeoPoint mepro_l = targetline_l.projection(me.RawPos());
    CVector vn1_vec = mepro_l-me.RawPos();
    CVector D_vn = vn1_vec - vn0_vec;
//    if (vn1_vec*D_vn > 0) D_vn = D_vn*0.1;
    if (vn0_vec.mod() < 1e-4) D_vn = CVector(0,0);
    CVector vn_vec = isSim ? (mepro_l-me.RawPos())*Kp_dist_l_sim : vn1_vec*Kp_dist_l_real + D_vn*Kd_dist_l_real;
    vn0_vec = vn1_vec;
    if (vn_vec.mod()>= vnmax) vn_vec = vn_vec.unit()*vnmax;
    //calculate vx
    double a_factor = 1.5, vel_factor = 1.5; //vel_factor used to be 2.8
    double aw_real, time_acc, time_dec, time_flat, time_all;
    compute_motion_1d(-me.RawPos().dist(contact_l)*fabs(cos(theta_me2target)), me.Vel()*target_dir.unit(), v_closetarget, MAX_ACC, MAX_ACC, vmax, a_factor, vel_factor, aw_real, time_all, time_acc, time_dec, time_flat, MOVE_X); //4.21
    double v_alongline;
    if (decelerateMode == 1) v_alongline = std::fmax(me.Vel()*target_dir.unit()-MAX_ACC*delt, 0); //decelerateMode
    else v_alongline = me.Vel()*target_dir.unit()+aw_real*delt; //normal state
    CVector v_alongline_vec = Utils::Polar2Vector(v_alongline, target_angle_l);
    CVector v_along_local_vec = v_alongline_vec.rotate(-(me.Dir()+rotVel * delt));
    vn_vec = vn_vec.rotate(-(me.Dir()+rotVel * delt));
    // compose nextSpeed
    nextSpeed = v_along_local_vec + vn_vec;

    //debug
    if (show_CircleMotionV2_state)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2800),"Track Line!!!");
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),QString("decelerateMode: %1").arg(decelerateMode).toLatin1());
    }
    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2800),QString("contact.x: %1").arg(contact_l.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2600),QString("contact.y: %1").arg(contact_l.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2400),QString("target_angle_l: %1").arg(target_angle_l).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2500,2200),QString("deltheta_l: %1").arg(deltheta_l).toLatin1());
    }
    if (show_CircleMotionV2_plot)
    {
        CGeoPoint st1(-3000,-1600);
        CGeoPoint st2(-3000,-2000);
        GDebugEngine::Instance()->gui_debug_msg(st1,QString("kp(%1, %2)").arg((vn1_vec*Kp_dist_l_real).x()).arg((vn1_vec*Kp_dist_l_real).y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(st2,QString("kd(%1, %2)").arg((D_vn*Kd_dist_l_real).x()).arg((D_vn*Kd_dist_l_real).y()).toLatin1());

//        GDebugEngine::Instance()->gui_debug_line(st1, CGeoPoint(st1.x()+(vn1_vec*Kp_dist_l_real).x(), st1.y()+(vn1_vec*Kp_dist_l_real).y()));
//        GDebugEngine::Instance()->gui_debug_line(st2, CGeoPoint(st1.x()+(D_vn*Kd_dist_l_real).x(), st2.y()+(D_vn*Kd_dist_l_real).y()));
    }
}

CPlayerCommand* CCircleMotionV2::execute(const CVisionModule *pVision){
    if (subTask()) return subTask()->execute(pVision);

    lastcycle = pVision->getCycle();
    //receive task
    const int vecNum = task().executor;
    const bool usedir = task().player.ispass;
    style = task().player.flag;
    vclose = task().player.max_speed;
    if (task().player.max_acceleration != 0) vmax = task().player.max_acceleration;
    if (task().player.max_deceleration != 0) wmax = task().player.max_deceleration;
    decelerateMode = task().player.rotdir;
    int dribble_power = task().player.kick_flag;
    vx_offset = task().player.speed_x;
    circle_out_angle = task().player.max_rot_speed;

    //define
    const PlayerVisionT& me = pVision->ourPlayer(vecNum);
    CCommandFactory* pCmdFactory = CmdFactory::Instance();
    CGeoPoint contact_l;

    //choose circleMode
    if (style == 0 || style == 1) circleMode = 0;
    else if (style == 2 || style == 3) circleMode = 1;

    if (style == 0 || style == 2)  //circle track
    {
        const CGeoPoint target_point_c = task().player.pos;
        const double radius_c = task().player.angle;
        trackCircle(target_point_c, radius_c, circleMode, pVision);
    }
    else if (style == 1 || style ==3) //line track
    {
        const CGeoPoint target_cutpoint_l = task().player.pos; //red
        const double target_angle_l = task().player.angle;
        CGeoLine targetline_l(target_cutpoint_l,target_angle_l); // can change
        double me_angle_l = Utils::Normalize(me.Dir());
        CVector me_dir = Utils::Polar2Vector(10,me.Dir());
        CVector target_dir = Utils::Polar2Vector(10,target_angle_l);
        double deltheta_l = me_dir.theta(target_dir);
        if (me_fixed_angle==0) me_fixed_angle = me_angle_l;
        if (me_fixed_point == CGeoPoint(0,0)) me_fixed_point = me.RawPos(); //4.21
        CGeoLine meline_l(me.RawPos(),me.Dir()); //4.21
        CGeoLine meline_fixed_l(me_fixed_point,me_fixed_angle);
        CGeoPoint intersect_point_l = targetline_l.Intersection(meline_l);  //black (can change)
        CGeoLine tocenter_l1(me.RawPos(), me.Dir()-PARAM::Math::PI/2); //4.21
        CGeoLine tocenter_l2(intersect_point_l, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
        CGeoPoint cen_l = tocenter_l1.Intersection(tocenter_l2);
        CGeoPoint cal_cut_l = targetline_l.projection(cen_l); //white
        CGeoPoint me_project_line  = targetline_l.projection(me.RawPos()); //4.21

        if (test_debug)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4400,1200), QString("me.RawPos(%1,%2)").arg(me.RawPos().x()).arg(me.RawPos().y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4400,1000), QString("intersect_p(%1,%2)").arg(intersect_point_l.x()).arg(intersect_point_l.y()).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4400,800), QString("cal_cut_l(%1,%2)").arg(cal_cut_l.x()).arg(cal_cut_l.y()).toLatin1());
            double why = (intersect_point_l-cal_cut_l)*(target_cutpoint_l-cal_cut_l);
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4400,600), QString("*:%1").arg(why).toLatin1());
        }

        if (state1_lock) shiftstate = false;
        if(me.RawPos().dist(me_project_line)<= dist_thread_small || decelerateMode == 2) onlytrackline = true; //4.21
        else onlytrackline = false;

        //judge the state(4)
        if (shiftstate)
        {
            if ((intersect_point_l-cal_cut_l)*(target_cutpoint_l-cal_cut_l)<0) //state 1
            {
                stateline1 = 1;
                stateline2 = 0;
                stateline3 = 0;
                state1_lock = true;
            }
            else if ((intersect_point_l-target_cutpoint_l)*(cal_cut_l-target_cutpoint_l)<0) //state 2
            {
                stateline1 = 0;
                stateline2 = 1;
                stateline3 = 0;
            }

            else if ((target_cutpoint_l-intersect_point_l)*(cal_cut_l-intersect_point_l)<0) //state 3
            {
                stateline1 = 0;
                stateline2 = 0;
                stateline3 = 1;
            }
        }

        if(me_dir*(intersect_point_l-me.RawPos())<0) //4.21
        {
            stateline1 = 0;
            stateline2 = 0;
            stateline3 = 0;
            stateline4 = 1;
        }

        if(onlytrackline)
        {
            trackLine(target_cutpoint_l, target_angle_l, vclose, pVision);
            stateline1 = 0;
            stateline2 = 0;
            stateline3 = 0;
            stateline4 = 0;
        }

        //debug
        if (show_CircleMotionV2_state)
        {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2800),QString("state1_lock: %1").arg(state1_lock).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2600),QString("stateline1: %1").arg(stateline1).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2400),QString("stateline2: %1").arg(stateline2).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2200),QString("stateline3: %1").arg(stateline3).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1900),QString("stateline4: %1").arg(stateline4).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1700),QString("shift: %1").arg(shiftstate).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1500),QString("onlytrackline: %1").arg(onlytrackline).toLatin1());
        }
        if (show_CircleMotionV2_plot)
        {
            GDebugEngine::Instance()->gui_debug_x(target_cutpoint_l, 2);
            GDebugEngine::Instance()->gui_debug_line(target_cutpoint_l,CGeoPoint(target_cutpoint_l.x()+1000*cos(target_angle_l), target_cutpoint_l.y()+1000*sin(target_angle_l)), 2);
        }

        //don't enter below
        //state execute
        if (stateline1 && !(stateline2 || stateline3)) //state 1
        {
            CGeoPoint intersect_point_s1 = targetline_l.Intersection(meline_l);
            CGeoLine tocenter_l1_s1(me.RawPos(), me.Dir()+PARAM::Math::PI/2); //4.21
            CGeoLine tocenter_l2_s1(intersect_point_s1, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
            CGeoPoint center_s1 = tocenter_l1_s1.Intersection(tocenter_l2_s1);
            double radius_s1 = center_s1.dist(target_cutpoint_l);
//            if (radius_s1 <= 50) radius_s1 = 150;
            if (radius_fixed_s1 == 0) radius_fixed_s1 = radius_s1;
            if (center_fixed_s1 == CGeoPoint(0,0)) center_fixed_s1 = center_s1;
            CGeoPoint contact_s1 = targetline_l.projection(center_fixed_s1);

            //circle2line
            CGeoPoint melast_s1 = pVision->ourPlayer(pVision->getCycle()-2,vecNum).Pos();
            CGeoLine cutline_s1(contact_s1,CGeoPoint(contact_s1.x()+5000*cos(target_angle_l+PARAM::Math::PI/2), contact_s1.y()+5000*sin(target_angle_l+PARAM::Math::PI/2)));
            CVector centers1_me_vec = me.RawPos()-center_fixed_s1; //4.21
            CVector centers1_contact1_vec = contact_s1-center_fixed_s1;
            if (( (melast_s1.x()*cutline_s1.a()+melast_s1.y()*cutline_s1.b()+cutline_s1.c()) * (me.X()*cutline_s1.a()+me.Y()*cutline_s1.b()+cutline_s1.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers1_me_vec*centers1_contact1_vec>0)
            {
                state_c2l_s1 = 1;
            }

            if (state_c2l_s1 == 1)
            {
                trackLine(target_cutpoint_l, target_angle_l, vclose, pVision);
            }
            else if (state_c2l_s1 == 0)
            {
                if (radius_fixed_s1 < 100) driftTurn(target_cutpoint_l, pVision);
                else trackCircle(center_fixed_s1, radius_fixed_s1, circleMode, pVision);
            }
            if (show_CircleMotionV2_state)
                GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State1!!!");
        }
        else if (stateline2 && !(stateline1 || stateline3)) //state 2
        {
            CGeoPoint contact_s2 = target_cutpoint_l;
            CGeoPoint melast_s2 = pVision->ourPlayer(pVision->getCycle()-2,vecNum).Pos();
            CVector oppo_inter2me = (me.RawPos()-intersect_point_l).unit()*(intersect_point_l.dist(target_cutpoint_l)); //4.21
            CGeoPoint meStart(intersect_point_l.x()+oppo_inter2me.x(), intersect_point_l.y()+oppo_inter2me.y());

            if (angle_fixed_l == 9999) angle_fixed_l = (meStart-me_fixed_point).dir();

            CGeoLine cutline_s2_l2c(meStart, me.Dir()+PARAM::Math::PI/2);
            CGeoPoint intersect_point_s2 = targetline_l.Intersection(meline_l);
            CGeoLine tocenter_l1_s2(target_cutpoint_l, target_angle_l+PARAM::Math::PI/2);
            CGeoLine tocenter_l2_s2(intersect_point_s2, target_angle_l-(PARAM::Math::PI-deltheta_l)/2);
            CGeoPoint center_s2 = tocenter_l1_s2.Intersection(tocenter_l2_s2);
            double radius_s2 = center_s2.dist(target_cutpoint_l);
//            if (radius_s2 <= 100) radius_s2 = 150;
            if (radius_fixed_s2 ==0) radius_fixed_s2 = radius_s2;
            if (center_fixed_s2 == CGeoPoint(0,0)) center_fixed_s2 = center_s2;
            CGeoLine cutline_s2_c2l(contact_s2, target_angle_l+PARAM::Math::PI/2);
            CVector centers2_me_vec = me.RawPos()-center_fixed_s2; //4.21
            CVector centers2_mestart_vec = meStart-center_fixed_s2;
            CVector centers2_contact2_vec = contact_s2-center_fixed_s2;

            if (((melast_s2.x()*cutline_s2_l2c.a()+melast_s2.y()*cutline_s2_l2c.b()+cutline_s2_l2c.c()) * (me.X()*cutline_s2_l2c.a()+me.Y()*cutline_s2_l2c.b()+cutline_s2_l2c.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers2_me_vec*centers2_mestart_vec>0)
            {
                state_l2c = 1;
                if (show_CircleMotionV2_state)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),"Line2Circle!!!");
            }
            if (state_l2c == 0)
            {
                double vlim_tocircle = radius_s2<100? 1000 : sqrt(ffmax*radius_s2/(4*m_car));
                trackLine(meStart, (intersect_point_l-me.RawPos()).dir(), vlim_tocircle, pVision); //4.21
            }

            if ( ((melast_s2.x()*cutline_s2_c2l.a()+melast_s2.y()*cutline_s2_c2l.b()+cutline_s2_c2l.c()) * (me.X()*cutline_s2_c2l.a()+me.Y()*cutline_s2_c2l.b()+cutline_s2_c2l.c()) < 0 ) &&  pVision->ourPlayer(pVision->getCycle()-2,vecNum).Valid() && centers2_me_vec*centers2_contact2_vec>0)
            {
                state_c2l_s2 = 1;
                if (show_CircleMotionV2_state)
                    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2400),"Circle2Line!!!");
            }
            if (state_c2l_s2 == 1 && state_l2c ==1) trackLine(contact_s2, target_angle_l, vclose, pVision);
            else if (state_c2l_s2 == 0 && state_l2c ==1)
            {
                if (radius_fixed_s2 < 100) driftTurn(target_cutpoint_l, pVision);
                else trackCircle(center_s2, radius_s2, circleMode, pVision);
            }

            //debug
            if (show_CircleMotionV2_plot)
            {
                GDebugEngine::Instance()->gui_debug_line(meStart,CGeoPoint(meStart.x()+1000*cos(me.Dir()+PARAM::Math::PI/2), meStart.y()+1000*sin(me.Dir()+PARAM::Math::PI/2)));
                GDebugEngine::Instance()->gui_debug_line(contact_s2, CGeoPoint(contact_s2.x()+1000*cos(target_angle_l+PARAM::Math::PI/2), contact_s2.y()+1000*sin(target_angle_l+PARAM::Math::PI/2)));

            }
            if (show_CircleMotionV2_state)
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2200),QString("state_l2c: %1").arg(state_l2c).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2000),QString("state_c2l_s2: %1").arg(state_c2l_s2).toLatin1());
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State2!!!");

        }
        else if (stateline3 && !(stateline2 || stateline1)) //state 3
        {
//            CVector me2contact_vec = target_cutpoint_l-me.RawPos(); //4.21
//            double deltheta_s3 = me_dir.theta(me2contact_vec);
//            deltheta_s3 = deltheta_s3+(PARAM::Math::PI/6)*(deltheta_s3/fabs(deltheta_s3));
//            nextSpeed.setVector(nextSpeed.x(),nextSpeed.y());
//            rotVel = -deltheta_s3*Kp_angle_l_real*2;
            driftTurn(target_cutpoint_l, pVision);

            //clear
            clearParam();
            //debug
            if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State3!!!");
        }

        else if(stateline4) //state 4
        {
//            CGeoPoint center_s4;
//            double radius_s4 = pow(nextSpeed.x(),2)*m_car/ffmax;
//            if (radius_s4 < 50) radius_s4 = 150;
//            if (radius_fixed_s4==0) radius_fixed_s4 = radius_s4;
//            CVector me_verti1_vec = Utils::Polar2Vector(1,me.Dir()+PARAM::Math::PI/2);
//            if (target_dir*me_verti1_vec>0)
//            {
//                center_s4 = CGeoPoint(me.X()+radius_fixed_s4*cos(me.Dir()+PARAM::Math::PI/2), me.Y()+radius_fixed_s4*sin(me.Dir()+PARAM::Math::PI/2));
//            }
//            else center_s4 = CGeoPoint(me.X()+radius_fixed_s4*cos(me.Dir()-PARAM::Math::PI/2), me.Y()+radius_fixed_s4*sin(me.Dir()-PARAM::Math::PI/2));
//            if(center_fixed_s4==CGeoPoint(0,0)) center_fixed_s4 = center_s4;
//            trackCircle(center_fixed_s4, radius_fixed_s4, circleMode, pVision);
            driftTurn(target_cutpoint_l, pVision);

            //clear
            clearParam();
            //debug
            if (show_CircleMotionV2_state) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,-2600),"State4!!!");
        }
    }

    if (show_CircleMotionV2_msg)
    {
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2700),QString("vmax: %1").arg(vmax).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-2900),QString("style: %1").arg(task().player.flag).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3100),QString("target_cutpoint_l.x: %1").arg(task().player.pos.x()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3300),QString("target_cutpoint_l.y: %1").arg(task().player.pos.y()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(2400,-3500),QString("target_angle_l: %1").arg(task().player.angle).toLatin1());
    }
    if(me.RawPos().dist(task().player.pos)<1e-4)
    {
        nextSpeed = CVector(0,0);
        rotVel = 0;
    }
    //limit rotvel
    rotVel = fmax(rotVel, -wmax);
    rotVel = fmin(rotVel, wmax);

    if (isSim) dribble_power = 2;
//    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNum, 0, 0, 0, usedir, dribble_power));
    return pCmdFactory->newCommand(CPlayerSpeedV2(vecNum, nextSpeed.x(), nextSpeed.y(), rotVel, usedir, dribble_power));
}

