#include "kickregulation.h"
#include "staticparams.h"
#include "Global.h"
#include "GDebugEngine.h"
#include "parammanager.h"

namespace  {
// double ROLL_FRICTION_RADIO[2] = {1.05, 1.28};
// double HIGH_REGULATION_RADIO = 3.75;
double DRIBBLE_POWER_RADIO = 1;
// double FLAT_KICK_MAX = 6300.0;
bool IS_SIMULATION = false;
bool KICK_DEBUG = true;
bool IS_RIGHT = false;
bool DEBUG_PRINT = false;
const double DRIBBLE_CHIP_DIR = 50.0 * PARAM::Math::PI / 180.0;
bool useImu = false;
bool DEBUG2022 = true;
bool DEBUGIMG2022 = true;
bool SWITCH2022 = true;
double TEMP2022 = 0;
double tolerance_factor = 1.0;
double side_tolerance_factor = 0.15;
double tolerancefactor = 1.0;
bool use_raw_dir = false;
bool use_rot_vel = false;
bool use_rot_vel_check = true;
double hightolerancefactor = 1.0;
}

CKickRegulation::CKickRegulation()
{
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(KICK_DEBUG, "KickRegulation/Debug", true);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_PRINT, "Debug/KickRegulation", true);
    ZSS::ZParamManager::instance()->loadParam(DEBUGIMG2022, "Debug/RegulationIMG2022", true);
    ZSS::ZParamManager::instance()->loadParam(tolerance_factor, "KickRegulation/tolerance_factor", 1.0);
    ZSS::ZParamManager::instance()->loadParam(side_tolerance_factor, "KickRegulation/side_tolerance_factor", 0.15);
    // ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[0], "KickRegulation/lowPowerRadio", 1.05);
    // ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[1], "KickRegulation/HighPowerRadio", 1.28);
    // ZSS::ZParamManager::instance()->loadParam(HIGH_REGULATION_RADIO, "KickRegulation/HighRadio4Vx/Vy", 3.75);
    ZSS::ZParamManager::instance()->loadParam(tolerancefactor, "KickRegulation/tolerancefactor", 1.0);
    ZSS::ZParamManager::instance()->loadParam(hightolerancefactor, "KickRegulation/hightolerancefactor", 1.0);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_POWER_RADIO, "KickRegulation/dribblePowerRadio", 1.0);
    // ZSS::ZParamManager::instance()->loadParam(FLAT_KICK_MAX, "Shoot/FlatKickMax", 6300.0);
    ZSS::ZParamManager::instance()->loadParam(IS_RIGHT, "ZAlert/IsRight", false);
    ZSS::ZParamManager::instance()->loadParam(useImu, "IMU/useIMU", false);
    ZSS::ZParamManager::instance()->loadParam(use_raw_dir, "KickRegulation/use_raw_dir", false);
    ZSS::ZParamManager::instance()->loadParam(use_rot_vel, "KickRegulation/use_rot_vel", false);
    ZSS::ZParamManager::instance()->loadParam(use_rot_vel_check, "KickRegulation/use_rot_vel_check", true);
}

bool CKickRegulation::regulate(int player, const CGeoPoint& target, double& needBallVel, double& playerDir, bool isChip) {
    auto& ball = vision->ball();
    auto& kicker = vision->ourPlayer(player);

    if (std::fabs(kicker.Dir() - playerDir) > PARAM::Math::PI / 2 ) {
        return false;
    }

    double originVel = needBallVel;
    double vel2targetDir;
    double tanVel2Target;
    double paralVel2Target;
    double ballRotVel;
//    if (ball.Valid()) {
//        vel2targetDir = Utils::Normalize(ball.RawVel().dir() - playerDir);
//        tanVel2Target = ball.RawVel().mod() * std::sin(vel2targetDir);
//        paralVel2Target = ball.RawVel().mod() * std::cos(vel2targetDir);
//        ballRotVel = 0;
//    } else {
        vel2targetDir = Utils::Normalize(kicker.RawVel().dir() - playerDir);
        tanVel2Target = kicker.RawVel().mod() * std::sin(vel2targetDir);//车相对于目标点的切向速度
        paralVel2Target = kicker.RawVel().mod() * std::cos(vel2targetDir);//车在与目标点连线上的速度
        ballRotVel = kicker.ImuRotateVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;//在吸球的情况下球的旋转线速度
//    }


    CVector originDirVector = CVector(needBallVel,0).rotate(playerDir);
    GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + originDirVector, COLOR_WHITE);
    //速度合成
    //1. 切向补偿
    double tanVelCompensate = (tanVel2Target + ballRotVel);// * std::cos(vel2targetDir));
    tanVelCompensate *= std::abs(kicker.ImuRotateVel()) / 1.5;
    //todo!!!! tanvel dir is wrong!!!
    //paralVel2Target -= ballRotVel * std::sin(vel2targetDir);
    if(false){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("kicker_vel: %1  ballrot_vel: %2").arg(kicker.RawVel().mod()).arg(ballRotVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -200), QString("tan_vel: %1  paral_vel: %2").arg(tanVelCompensate).arg(paralVel2Target).toLatin1());
    }
//    if (isChip && !IS_SIMULATION) {
//        tanVelCompensate *= 1;
//    }

    //2. 连线方向补偿
    if (IS_SIMULATION) {
        paralVel2Target = 0;
    } else {
        if (isChip) {
            needBallVel = std::sqrt(9800.0 * needBallVel/ (2 * std::tan(DRIBBLE_CHIP_DIR)));//挑球需要把距离换算为x方向速度
            needBallVel = (-paralVel2Target + std::sqrt(paralVel2Target * paralVel2Target + 2 * originVel * 9800.0 / std::tan(DRIBBLE_CHIP_DIR))) / 2;//利用补偿前后vy = vx*tan50不变来计算t，根据路程(originVel)计算补偿后的vx，一元二次方程中，两个根一正一负，取正值
        }
        else {//some trick
            needBallVel -= paralVel2Target;
//            if (needBallVel / std::fabs(tanVelCompensate) < HIGH_REGULATION_RADIO) {
//                needBallVel *= ROLL_FRICTION_RADIO[1];
//            } else {
//                needBallVel *= ROLL_FRICTION_RADIO[0];
//            }
        }
    }

    //3. 角度合成及调整
    double compensateDir = std::atan2(tanVelCompensate, needBallVel);
    playerDir -= compensateDir;

    //4. 力度合成及调整
    needBallVel = std::sqrt(std::pow(needBallVel, 2) + std::pow(tanVelCompensate, 2));
    if (!(IS_SIMULATION || isChip)) {
        needBallVel *= DRIBBLE_POWER_RADIO;
    }
    if (isChip) {
        needBallVel = 2 * std::pow(needBallVel, 2) * std::tan(DRIBBLE_CHIP_DIR) / 9800.0;
    }



//    needBallVel = needBallVel > 6000 ? 6000 : needBallVel;
//    //射门时力度特例
//    if (Utils::InTheirPenaltyArea(target, 0)) {
//        needBallVel = std::max(6500.0, needBallVel);
//    }

    if (KICK_DEBUG) {
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir()));
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir() + 3 * PARAM::Math::PI / 180), COLOR_GRAY);
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + CVector(5000,0).rotate(kicker.Dir() - 3 * PARAM::Math::PI / 180), COLOR_GRAY);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -3500) * (IS_RIGHT ? -1 : 1), QString("vy: %1  vx: %2  rotV: %3  v: %4").arg(paralVel2Target).arg(tanVel2Target).arg(kicker.RotVel()).arg(vel2targetDir).toLatin1(),COLOR_ORANGE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-5000, -3300) * (IS_RIGHT ? -1 : 1), QString("oV: %1   V: %2").arg(originVel).arg(needBallVel).toLatin1(),COLOR_ORANGE);
        CVector dirVector = CVector(needBallVel,0).rotate(playerDir);
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + dirVector, COLOR_YELLOW);//调整后角度方向
        CVector tanVel2TargetVector = CVector(tanVelCompensate,0).rotate(originDirVector.dir()-PARAM::Math::PI/2.0);// (target - kicker.Pos()).rotate(-PARAM::Math::PI/2.0) / (target - kicker.Pos()).mod() * tanVelCompensate;
        CVector paralVel2TargetVector = CVector(paralVel2Target,0).rotate(originDirVector.dir());// (target - kicker.Pos())/ (target - kicker.Pos()).mod() * paralVel2Target;
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + tanVel2TargetVector, COLOR_PURPLE);//切向补偿
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + paralVel2TargetVector, COLOR_GREEN);//连线方向补偿
        GDebugEngine::Instance()->gui_debug_line(kicker.Pos(), kicker.Pos() + kicker.RawVel(), COLOR_RED);
    }

    return true;
}

/*

double CKickRegulation::regulateCheck(int player, double needBallVel, double needDir, bool isChip, double tolerance, int tolerance_flag) {
    DEBUG2022 = DEBUG_PRINT;
    double param_ball = 1.5; // 参数
    auto& kicker = VisionModule::Instance()->ourPlayer(player);
    auto& ball = vision->ball();
    CVector car2ball = ball.Pos()-kicker.Pos();
    double vel2targetDir, needTanVel, needParalVel;
    double vel2faceDir, tanVel, paralVel, temp_ballRotVel, now_ballRotVel;//旋转线速度
    double vel2targetDir_img, needTanVel_img, needParalVel_img, paralVel_img;
    double imu_rovel;



    if (DEBUGIMG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-150), QString("need dir: %1").arg(needDir).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-250), QString("car  dir: %1").arg(kicker.Dir()).toLatin1(), 4);
    }

    if (!IS_SIMULATION and true == usedir) {
        imu_rovel = kicker.ImuRotateVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    }
    else {
        imu_rovel = kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    }
    if (imu_rovel < 330) {
        param_ball = 1.5;
    }
    else if (imu_rovel < 550) {
        param_ball = 1.4;
    }
    else {
        param_ball = 1.5;
    }
//    double real_kickerDir = Utils::Normalize(kicker.ImuDir());
//    double kickerDir = Utils::Normalize(kicker.ImuDir());
//    if (std::abs(imu_rovel) < 530.0) {
//        kickerDir = real_kickerDir;
//    }
//    else if (std::abs(imu_rovel) < 700.0) {
//        kickerDir = real_kickerDir + imu_rovel * 1 / 6000;
//    }
//    else {
//        kickerDir = real_kickerDir + imu_rovel * 2 / 6000;
//    }
    // debug 2022.11.2
    // if(isChip) {
    //     needBallVel = std::sqrt(9800.0 * needBallVel / (2 * std::tan(DRIBBLE_CHIP_DIR)));
    // }
    if (SWITCH2022) {
        if(!IS_SIMULATION and true == usedir) {
            vel2targetDir = Utils::Normalize(needDir - kicker.ImuDir());
            vel2targetDir_img = Utils::Normalize(needDir - kicker.RawDir());
        }
        else {
            vel2targetDir = Utils::Normalize(needDir - kicker.RawDir());
            vel2targetDir_img = Utils::Normalize(needDir - kicker.RawDir());
        }
    } else
    if(!IS_SIMULATION and true == usedir) {
        vel2targetDir = Utils::Normalize(needDir - kicker.ImuDir());
        vel2targetDir_img = Utils::Normalize(needDir - kicker.Dir());
    }
    else {
        vel2targetDir = Utils::Normalize(needDir - kicker.Dir());
        vel2targetDir_img = Utils::Normalize(needDir - kicker.Dir());
    }
    //////
    if (DEBUGIMG2022){
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(kicker.RawDir()), kicker.RawPos().y() + 1000*sin(kicker.RawDir())), COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(ball.Vel().dir()), kicker.RawPos().y() + 1000*sin(ball.Vel().dir())), COLOR_GRAY);
//        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(car2ball.dir()), kicker.RawPos().y() + 1000*sin(car2ball.dir())), COLOR_YELLOW);
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(needDir), kicker.RawPos().y() + 1000*sin(needDir)), 10, 255255255);
    }
    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -300),QString("vel2targetDir:%1").arg(vel2targetDir).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -450),QString("kicker.RawDir():%1").arg(kicker.RawDir()).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -900),QString("needDir:%1").arg(needDir).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -750),QString("ball.Vel().dir():%1 ; ball.Vel().mod():%2").arg(ball.Vel().dir()).arg(ball.Vel().mod()).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -600),QString("car2ball():%1").arg((ball.RawPos()-kicker.RawPos()).dir()).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_x(ball.Pos(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, 0), "Now in regulateCheck", 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -150),
                                                QString("double CKickRegulation::regulateCheck(player %1, needBallVel %2, needDir %3, isChip %4, tolerance %5, tolerance_flag %6)")
                                                .arg(player).arg(needBallVel).arg(needDir).arg(isChip).arg(tolerance).arg(tolerance_flag).toLatin1(),
                                                4);
    }
    needTanVel = needBallVel * std::sin(vel2targetDir);//切向速度
    needParalVel = needBallVel * std::cos(vel2targetDir);//法向速度
    needTanVel_img = needBallVel * std::sin(vel2targetDir_img);
    needParalVel_img = needBallVel * std::cos(vel2targetDir_img);
    double vel2faceDir_img, tanVel_img;
//    double temp_tanVel, temp_tanVel_img;

    // if rotacc is large, wait for other time
//    if (SWITCH2022) {
//        //take this as last some kicker.RotVel()
//        int D1 = std::abs(XboxControl::Instance()->XBox_GetFlag(52) - XboxControl::Instance()->XBox_GetFlag(51));
//        int D2 = std::abs(XboxControl::Instance()->XBox_GetFlag(53) - XboxControl::Instance()->XBox_GetFlag(52));
//        int D3 = std::abs(XboxControl::Instance()->XBox_GetFlag(54) - XboxControl::Instance()->XBox_GetFlag(53));
//        int D4 = std::abs(round(1000*kicker.RotVel() - XboxControl::Instance()->XBox_GetFlag(54)));
//        XboxControl::Instance()->XBox_SetFlag(51, XboxControl::Instance()->XBox_GetFlag(52));
//        XboxControl::Instance()->XBox_SetFlag(52, XboxControl::Instance()->XBox_GetFlag(53));
//        XboxControl::Instance()->XBox_SetFlag(53, XboxControl::Instance()->XBox_GetFlag(54));
//        XboxControl::Instance()->XBox_SetFlag(54, round(1000*kicker.RotVel()));
//        if (DEBUG2022) {
//            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -3000),QString("D %1 %2 %3 %4").arg(D1).arg(D2).arg(D3).arg(D4).toLatin1(), 4);
//        }
//        if (D3 > 600 || D4 > 600){
//            if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
//            return 0.0;
//        }
//    }

    // when car nearly static and face to target
    if (SWITCH2022) {
        if (kicker.RawVel().mod()*std::abs(std::sin(vel2targetDir)) < 100 && kicker.RawVel().mod() < 700 && std::abs(kicker.RotVel()) < 0.35 && std::abs(vel2targetDir) < 0.02) {
            if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(needBallVel).toLatin1(), 4);
            return needBallVel;
        }
        if (DEBUG2022) {
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -3150),QString("kicker.RawVel().mod():%1").arg(kicker.RawVel().mod()).toLatin1(), 4);
        }
    }
    if (SWITCH2022) {
        if(!IS_SIMULATION and true == usedir){
            vel2faceDir = Utils::Normalize(kicker.RawVel().dir() - kicker.ImuDir());
            vel2faceDir_img = Utils::Normalize(kicker.RawVel().dir() - kicker.RawDir());
        }
        else {
            vel2faceDir = vel2faceDir_img = Utils::Normalize(kicker.RawVel().dir() - kicker.RawDir());
        }
    } else
    if(!IS_SIMULATION and true == usedir){
        vel2faceDir = Utils::Normalize(kicker.RawVel().dir() - kicker.ImuDir());
        vel2faceDir_img = Utils::Normalize(kicker.RawVel().dir() - kicker.Dir());
    }
    else {
        vel2faceDir = vel2faceDir_img = Utils::Normalize(kicker.RawVel().dir() - kicker.Dir());
    }
    paralVel = kicker.RawVel().mod() * std::cos(vel2faceDir);
    paralVel_img = kicker.RawVel().mod() * std::cos(vel2faceDir_img);
    if(!IS_SIMULATION and true == usedir) {
        temp_ballRotVel = kicker.ImuRotateVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
        now_ballRotVel = kicker.ImuRotateVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    }
    else {
        temp_ballRotVel = kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
        now_ballRotVel = kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    }

    if (SWITCH2022) {
        now_ballRotVel *= 1.8;
//        now_ballRotVel *= std::abs(kicker.RotVel()) / 2.2;
    } else
    if(!IS_SIMULATION and true == usedir) {
        now_ballRotVel *= std::abs(kicker.ImuRotateVel()) / param_ball;
    }
    else {
        now_ballRotVel *= std::abs(kicker.RotVel()) / param_ball;
    }

    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1050), QString("ballRotVel 0: %1").arg(kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1200), QString("ballRotVel 1: %1").arg(now_ballRotVel).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1350), QString("std::abs(kicker.RotVel()): %1").arg(std::abs(kicker.RotVel())).toLatin1(), 4);
    }
//    if(SWITCH2022) now_ballRotVel = kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;

//    temp_tanVel = kicker.RawVel().mod() * std::sin(vel2faceDir) + temp_ballRotVel;
//    temp_tanVel_img = kicker.RawVel().mod() * std::sin(vel2faceDir_img) + temp_ballRotVel;
    tanVel = kicker.RawVel().mod() * std::sin(vel2faceDir) + now_ballRotVel;
    tanVel_img = kicker.RawVel().mod() * std::sin(vel2faceDir_img) + now_ballRotVel;
    double now_rot2vell = std::asin(tanVel / needBallVel);
//    double act_rot2vell = std::asin(temp_tanVel / needBallVel);
//    double big_rot2vell = 0.42 * std::atan2(temp_tanVel * temp_tanVel, std::sqrt(needBallVel*needBallVel-temp_tanVel*temp_tanVel+temp_tanVel*temp_tanVel*temp_tanVel*temp_tanVel));
//    double act_ball2car = std::asin(needTanVel / needBallVel);
    double act_ball2car;
    if(!IS_SIMULATION) {
        act_ball2car = vel2targetDir;
    }
    else {
        act_ball2car = vel2targetDir - imu_rovel / 250;
    }
//    double fit_ball2car = big_rot2vell * imu_rovel / std::abs(imu_rovel);
//    double old_fit = 19.190577857534688*act_rot2vell*act_rot2vell*act_rot2vell+-0.2924188081034752*act_rot2vell*act_rot2vell+-0.8329685836993624*act_rot2vell;
//    double fit_ball2car = 0.27734032759846383*big_rot2vell*big_rot2vell*big_rot2vell+-0.043449314014431195*big_rot2vell*big_rot2vell;
//    double fit_ball2car = param*(19.190577857534688*act_rot2vell*act_rot2vell*act_rot2vell-0.2924188081034752*act_rot2vell*act_rot2vell+0.3329685836993624*act_rot2vell);
//    double fit_ball2car = param*(30.190577857534688*act_rot2vell*act_rot2vell*act_rot2vell+-0.2924188081034752*act_rot2vell*act_rot2vell+-0.8329685836993624*act_rot2vell);
//    double fit_ball2car = 0.42*(19.190577857534688*big_rot2vell*big_rot2vell*big_rot2vell+-0.2924188081034752*big_rot2vell*big_rot2vell+-0.8329685836993624*big_rot2vell);
//    double error_temp = std::abs(Utils::Normalize(act_ball2car - fit_ball2car));
    double error_imu = std::abs(Utils::Normalize(act_ball2car - now_rot2vell));
//    double error_temp_img = std::abs(Utils::Normalize(std::asin(needTanVel_img / needBallVel) - std::asin(temp_tanVel_img / needBallVel)));
    double error_img = std::abs(Utils::Normalize(std::asin(needTanVel_img / needBallVel) - std::asin(tanVel_img / needBallVel)));
//    if (std::abs(imu_rovel) > 500.0 && !IS_SIMULATION) {
//    if (!IS_SIMULATION) {
    tolerance = tolerance * std::abs(imu_rovel) / 1500;
//    }
    if(SWITCH2022){
        TEMP2022 = tolerance;
    }
    if (tolerance < 0.05) {
        tolerance = 0.05;
    }
    if(SWITCH2022){
        tolerance = TEMP2022 < 0.03 ? 0.03 : TEMP2022;
    }
//    if (IS_SIMULATION) {
//        error_imu = act_ball2car;
//        tolerance = tolerance / 3;
//    }
//    if (imu_rovel > 800) {
//        tolerance = 5 * tolerance;
//    }
    if(DEBUG_PRINT){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,1600), QString("tolerance_flag: %1").arg(tolerance_flag).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,1400), QString("real_kickerDir: %1 kickerDir: %2").arg(real_kickerDir).arg(kickerDir).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,1200), QString("old_fit: %1 temp_ballRotVel: %2").arg(old_fit).arg(temp_ballRotVel).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,1000), QString("KickerVel: %1 temp_ballRotVel: %2").arg(kicker.RawVel().mod() * std::sin(vel2faceDir)).arg(temp_ballRotVel).toLatin1(),COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,800), QString("needDir: %1 kickerDir_img: %2").arg(needDir).arg(kicker.Dir()).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,600), QString("temp_tanVel: %1 needBallVel: %2").arg(temp_tanVel).arg(needBallVel).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,400), QString("error_temp: %1 error_imu: %2").arg(error_temp).arg(error_imu).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,200), QString("big_rot2vell: %1 error_imu: %2").arg(big_rot2vell).arg(error_imu).toLatin1(),COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,0), QString("act_ball2car: %1 now_rot2vell: %2").arg(act_ball2car).arg(now_rot2vell).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-200), QString("fit_ball2car: %1 act_rot2vell: %2").arg(fit_ball2car).arg(act_rot2vell).toLatin1(),COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-400), QString("imu_rovel: %1 tolerance: %2").arg(imu_rovel).arg(tolerance).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-600), QString("error_temp_img: %1 error_img: %2").arg(error_temp_img).arg(error_img).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-800), QString("needDir: %1  kickerDir: %2 velDir: %3").arg(needDir).arg(kickerDir).arg(kicker.RawVel().dir()).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-1000), QString("needvp: %1  needvt: %2 2targetdir: %3").arg(needParalVel).arg(needTanVel).arg(vel2targetDir).toLatin1(),COLOR_GREEN);
//        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-1200), QString("realvp: %1   realvt: %2 2veldir:%3").arg(paralVel).arg(tanVel).arg(vel2faceDir).toLatin1(),COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-1400), QString("ballrot: %1 error_imu: %2 error_img: %3").arg(now_ballRotVel).arg(error_imu).arg(error_img).toLatin1(),COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0,-1600), QString("ImuRotateVel: %1 ImuDir: %2 RawRotVel: %3 RotVel: %4 Dir: %5").arg(kicker.ImuRotateVel()).arg(Utils::Normalize(kicker.ImuDir())).arg(kicker.RawRotVel()).arg(kicker.RotVel()).arg(kicker.Dir()).toLatin1(),COLOR_GREEN);
    }

    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1800), QString("tolerance[%1]:%2").arg(player).arg(tolerance).toLatin1(), 4);
    }

    if(SWITCH2022){
        if(tolerance_flag == 1) {
            if(Utils::Normalize(act_ball2car - now_rot2vell) < -1 * tolerance / 5) {
                if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
                return 0.0;
            }
        }
        else if(tolerance_flag == -1) {
            if(Utils::Normalize(act_ball2car - now_rot2vell) > tolerance / 5) {
                if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
                return 0.0;
            }
        }
    }else
    if(tolerance_flag == 1) {
        if(Utils::Normalize(act_ball2car - now_rot2vell) < -1 * tolerance / 3) {
            if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
            return 0.0;
        }
    }
    else if(tolerance_flag == -1) {
        if(Utils::Normalize(act_ball2car - now_rot2vell) > tolerance / 3) {
            if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
            return 0.0;
        }
    }
    else {

    }

    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1950), QString("tolerance_flag checked").toLatin1(), 4);
    }
//    double tolerance_img = 2 * tolerance;
    double tolerance_img = 5.0 / 180.0 * 3.14;

    if(SWITCH2022){
        tolerance_img *= 0.2 * tolerancefactor;
        if (kicker.RotVel() > 2) tolerance_img *= 0.4 * hightolerancefactor;
    }
    
    if (abs(vel2targetDir_img) > M_PI / 2 || abs(vel2targetDir) > M_PI / 2){
        if (DEBUG_PRINT){
            GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, -800), QString("0 power:angle err").toLatin1(), COLOR_GREEN);
        }
        if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
        return 0.0;
    }

    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2100), QString("angel checked").toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2250), QString("usedir %1 error_imu %2 imu_rovel %3 act_ball2car %4 error_img %5 tolerance_img %6").arg(usedir).arg(error_imu).arg(imu_rovel).arg(act_ball2car).arg(error_img).arg(tolerance_img).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2400), QString("error_imu > tolerance: %1").arg(error_imu > tolerance).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2550), QString("abs(imu_rovel) > 200.0: %1").arg(abs(imu_rovel) > 200.0).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2700), QString("act_ball2car * imu_rovel < 0: %1").arg(act_ball2car * imu_rovel < 0).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -2850), QString("error_img > tolerance_img: %1").arg(error_img > tolerance_img).toLatin1(), 4);
    }
    if (DEBUGIMG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(error_img).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()+250), QString("error_img: %1").arg(error_img).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()+100), QString("tolerance_img: %1").arg(tolerance_img).toLatin1(), 4);
    }

    if(SWITCH2022 && error_img > tolerance_img){
        if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
        return 0.0;
    }

    if (!SWITCH2022)
    if((usedir && (error_imu > tolerance || (abs(imu_rovel) > 200.0 && act_ball2car * imu_rovel < 0))) || error_img > tolerance_img) {
        if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(0.0).toLatin1(), 4);
        return 0.0;
    }
    // debug 2022.11.2
    // if(isChip) {
    //     if(IS_SIMULATION) {
    //         return (2 * std::pow(needBallVel, 2) * std::tan(DRIBBLE_CHIP_DIR) / 9800.0);
    //     }
    //     needBallVel = (-paralVel + std::sqrt(paralVel * paralVel + 2 * needParalVel * 9800.0 / std::tan(DRIBBLE_CHIP_DIR))) / 2;
    //     return (2 * std::pow(needBallVel, 2) * std::tan(DRIBBLE_CHIP_DIR) / 9800.0);
    // }
    if (DEBUG2022){
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1500), QString("return value: %1").arg(std::sqrt(needBallVel * needBallVel - tanVel * tanVel)).toLatin1(), 4);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4000, -1650), QString("tanVel: %1").arg(tanVel).toLatin1(), 4);
    }
    if(IS_SIMULATION) {
        if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(std::sqrt(needBallVel * needBallVel - tanVel * tanVel)).toLatin1(), 4);
        return std::sqrt(needBallVel * needBallVel - tanVel * tanVel);
    }
    if(needBallVel < 1100) {
        if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(std::sqrt(needBallVel * needBallVel - tanVel * tanVel)).toLatin1(), 4);
        return std::sqrt(needBallVel * needBallVel - tanVel * tanVel);
    }
    if (DEBUGIMG2022) GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(kicker.RawPos().x(),kicker.RawPos().y()-50), QString("regulatePower: %1").arg(std::sqrt(needBallVel * needBallVel - tanVel * tanVel) - paralVel).toLatin1(), 4);
    return std::sqrt(needBallVel * needBallVel - tanVel * tanVel) - paralVel;//needParalVel - paralVel;
}

// */



// // bool use_raw_dir = false;
// // bool use_rot_vel = false;
// // bool use_rot_vel_check = true;


double CKickRegulation::regulateCheck(int player, double needBallVel, double needDir, bool isChip, double tolerance, int tolerance_flag) {
    // do not use isChip in the old version regulateCheck when I write this new one... --chh

    // two model can get vel0 of ball
    // one is just use ball_vel
    // another is car_vel+R*rot_vel*polar2vec(1, car_dir+pi/2)

    auto& kicker = VisionModule::Instance()->ourPlayer(player);
    auto& ball = vision->ball();

    double car_dir = kicker.Dir();
    if (use_raw_dir) car_dir = kicker.RawDir();

    // config tolerance
    tolerance = tolerance_factor * tolerance;
    if (isChip)
        tolerance *= 0.8;

    // return value
    double KickVel = 0.0;

    // factor for calculate the vel car pass to ball, not all of the vel can be passed
    // double factor = 0.6;
    // CVector ballVel2 = kicker.Vel() + kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER * Utils::Polar2Vector(1, car_dir);
    CVector ballVel2 = kicker.Vel() + kicker.RotVel() * PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER * Utils::Polar2Vector(kicker.RotVel() > 0 ? 1 : -1, car_dir + M_PI / 2);
    // ballVel2 = factor * ballVel2;

    // if car_dir is not possible for kick at all
    if ( abs(Utils::Normalize(car_dir-needDir)) > M_PI / 2 ){
        return 0.0;
    }

    // vel if just kick with needBallVel
    CVector direct_vel = ball.Vel() + Utils::Polar2Vector(needBallVel, car_dir);
    CVector direct_vel2 = ballVel2 + Utils::Polar2Vector(needBallVel, car_dir);
    
    double bias = Utils::Normalize(direct_vel.dir()-needDir);
    double bias2 = Utils::Normalize(direct_vel2.dir()-needDir);

    // sometimes ball can't been seen, just use car data
    // else car data just use for check
    bool canKick = false;
    if (ball.Valid() && !use_rot_vel) {
        if ( tolerance_flag == -1 && bias < tolerance && bias > -tolerance * side_tolerance_factor ) {
            // KickVel = needBallVel;
            canKick = true;
        }
        else if ( tolerance_flag == 1 && bias > -tolerance && bias < tolerance * side_tolerance_factor ){
            // KickVel = needBallVel;
            canKick = true;
        }
        else if ( tolerance_flag == 0 && abs(bias) < tolerance ) {
            // KickVel = needBallVel;
            canKick = true;
        }
        if (use_rot_vel_check) {
            // if ( tolerance_flag == -1 && !(bias2 < tolerance && bias2 > -tolerance * side_tolerance_factor) ) KickVel = 0;
            // else if ( tolerance_flag == 1 && !(bias2 > -tolerance && bias2 < tolerance * side_tolerance_factor) ) KickVel = 0;
            // else if ( tolerance_flag == 0 && !(abs(bias2) < tolerance) ) KickVel = 0;
            if (!((tolerance_flag == -1 && !(bias2 < tolerance && bias2 > -tolerance * side_tolerance_factor))
            ||(tolerance_flag == 1 && !(bias2 > -tolerance && bias2 < tolerance * side_tolerance_factor))
            ||(tolerance_flag == 0 && !(abs(bias2) < tolerance)))) canKick = true;
        }
    } else {
        if ( tolerance_flag == -1 && bias2 < tolerance && bias2 > -tolerance * side_tolerance_factor ) {
            // KickVel = needBallVel;
            canKick = true;
        }
        else if ( tolerance_flag == 1 && bias2 > -tolerance && bias2 < tolerance * side_tolerance_factor ){
            // KickVel = needBallVel;
            canKick = true;
        }
        else if ( tolerance_flag == 0 && abs(bias2) < tolerance ) {
            // KickVel = needBallVel;
            canKick = true;
        }
    }


    // CVector end_vector = Utils::Polar2Vector(KickVel, needDir);
    // // CVector kick_vector = end_vector - ball.Vel();
    // CVector kick_vector = end_vector - ball.Valid() ? ball.Vel() : ballVel2;

    // double kick_power = KickVel;
    // if (KickVel > needBallVel / 3) {
    //     kick_power = kick_vector.mod();
    // }
    CVector target = Utils::Polar2Vector(needBallVel, needDir);
    CVector kickVect = ball.Valid() ? target - ball.Vel() : target - ballVel2;
    double kickPower = canKick ? kickVect.mod() : 0.0;

    if (DEBUG_PRINT) {
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(car_dir), kicker.RawPos().y() + 1000*sin(car_dir)), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(needDir), kicker.RawPos().y() + 1000*sin(needDir)), 10, 255255255);
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(direct_vel.dir()), kicker.RawPos().y() + 1000*sin(direct_vel.dir())), COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(kicker.RawPos(), CGeoPoint(kicker.RawPos().x() + 1000*cos(direct_vel2.dir()), kicker.RawPos().y() + 1000*sin(direct_vel2.dir())), COLOR_PURPLE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000), QString("flag: %1 tolerance %2").arg(tolerance_flag).arg(tolerance).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000-150), QString("bias: %1 power: %2").arg(bias).arg(kickPower).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000-300), QString("ball_vel(%1,%2)").arg(ball.Vel().x()).arg(ball.Vel().y()).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000-450), QString("direct_vel(%1,%2)").arg(direct_vel.x()).arg(direct_vel.y()).toLatin1(), COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-4500, -1000-600), QString("direct_vel2(%1,%2)").arg(direct_vel2.x()).arg(direct_vel2.y()).toLatin1(), COLOR_GREEN);
    }

    return kickPower;

    
//    CVector CalcBallVel = ball.Vel();
//    CVector end_vel1 = ball.Vel() + Utils::Polar2Vector(CalcBallVel, kicker.Dir());
//    double bias = 0;
//    if (bias < tolerance) {}

    // CVector end_vel2 = ball.Vel() + Utils::Polar2Vector(needBallVel, kicker.Dir());
}
