#include <fmt/core.h>
#include "kickregulation.h"
#include "staticparams.h"
#include "Global.h"
#include "GDebugEngine.h"
#include "RobotSensor.h"
#include "parammanager.h"

namespace  {
double ROLL_FRICTION_RADIO[2] = {1.05, 1.28};
double HIGH_REGULATION_RADIO = 3.75;
double DRIBBLE_POWER_RADIO = 1;
double FLAT_KICK_MAX = 6300.0;
bool IS_SIMULATION = false;
bool KICK_DEBUG = true;
bool IS_RIGHT = false;
bool DEBUG_PRINT = false;
double coef4Robot = 0.0;
double coef4Ball = 0.0;
double coef4Chip = 0.8;
double chipDegree = 45.0;
double coef4RealVel = 0.3;
double coef4RealRotVel = 0.5;
const double DRIBBLE_CHIP_DIR = 50.0 * PARAM::Math::PI / 180.0;
double CHIP_POWER_PRECISION = 50;
double last_dirError = PARAM::Math::PI / 2;
}

CKickRegulation::CKickRegulation()
{
    ZSS::ZParamManager::instance()->loadParam(IS_SIMULATION,"Alert/IsSimulation",false);
    ZSS::ZParamManager::instance()->loadParam(KICK_DEBUG, "KickRegulation/Debug", true);
    ZSS::ZParamManager::instance()->loadParam(DEBUG_PRINT, "Debug/KickRegulation", false);
    ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[0], "KickRegulation/lowPowerRadio", 1.05);
    ZSS::ZParamManager::instance()->loadParam(ROLL_FRICTION_RADIO[1], "KickRegulation/HighPowerRadio", 1.28);
    ZSS::ZParamManager::instance()->loadParam(HIGH_REGULATION_RADIO, "KickRegulation/HighRadio4Vx/Vy", 3.75);
    ZSS::ZParamManager::instance()->loadParam(DRIBBLE_POWER_RADIO, "KickRegulation/dribblePowerRadio", 1.0);
    ZSS::ZParamManager::instance()->loadParam(FLAT_KICK_MAX, "Shoot/FlatKickMax", 6300.0);
    ZSS::ZParamManager::instance()->loadParam(IS_RIGHT, "ZAlert/IsRight", false);

    ZSS::ZParamManager::instance()->loadParam(coef4Robot, "KickRegulation/coef4Robot", 0.8);
    ZSS::ZParamManager::instance()->loadParam(coef4Ball, "KickRegulation/coef4Ball", 0.2);
    ZSS::ZParamManager::instance()->loadParam(coef4Chip, "KickRegulation/coef4Chip", 0.65);
    ZSS::ZParamManager::instance()->loadParam(coef4RealVel, "KickRegulation/coef4RealVel", 0.5);
    ZSS::ZParamManager::instance()->loadParam(coef4RealRotVel, "KickRegulation/coef4RealRotVel", 0.5);
    ZSS::ZParamManager::instance()->loadParam(chipDegree, "KickRegulation/chipDegree", 45.0);
    ZSS::ZParamManager::instance()->loadParam(CHIP_POWER_PRECISION, "KickRegulation/chipPowerPrecision", 50.0);//100mm

}
CVector CKickRegulation::getRobotSupportVel(int player){
    auto& me = vision->ourPlayer(player);
    const auto meDir = me.Dir();//my direction
    const auto ballVel = vision->ball().Vel();// ball velocity from vision
    const auto raw_ballVel = vision->ball().RawVel();
    //??? PLAYER_CENTER_TO_BALL_CENTER is not constant value 
    // const auto temp_rotateSupport = Utils::Polar2Vector(1,meDir)*((1-coef4RealRotVel)*me.RotVel()+coef4RealRotVel*me.RawRotVel())*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const auto temp_rotateSupport = Utils::Polar2Vector(1,meDir)*me.ImuRotateVel()*PARAM::Vehicle::V2::PLAYER_CENTER_TO_BALL_CENTER;
    const auto rotateSupport = CVector(-temp_rotateSupport.y(),temp_rotateSupport.x());
    //calculate ball rotate velocity contribute to robot, coeficent: coef4RealRotVel

    const auto meSupportVel = ((1-coef4RealVel)*me.Vel()+coef4RealVel*me.RawVel())+rotateSupport;
    //calculate ball flat velocity plus rotate velocity contribute to robot, coeficent: coef4RealVel
    
    const auto temp_meSupportVel = meSupportVel.rotate(-meDir);
    const auto ball_vel = vision->ball().Valid() ? ballVel : meSupportVel;
    const auto temp_ballVel = ball_vel.rotate(-meDir);
    if(DEBUG_PRINT){
        const auto drawStart1 = me.Pos()+CVector(-300,300);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*ballVel,COLOR_BLUE);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*rotateSupport,COLOR_GREEN);
        GDebugEngine::Instance()->gui_debug_line(drawStart1,drawStart1+0.2*meSupportVel,COLOR_PURPLE);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2400),QString("coef4RealRotVel:%1").arg(coef4RealRotVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2200),QString("coef4RealVel:%1").arg(coef4RealVel).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,2000),QString("meRotVel:%1").arg(me.RotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1800),QString("meRawRotVel:%1").arg(me.RawRotVel()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1600),QString("meVel:%1").arg(me.Vel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1400),QString("meRawVel:%1").arg(me.RawVel().mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1200),QString("ballvel:%1").arg(ballVel.mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1000),QString("rawballvel:%1").arg(raw_ballVel.mod()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,800),QString("meDir:%1").arg(meDir).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,600),QString("ball valid:%1").arg(vision->ball().Valid()).toLatin1());
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,100),QString("imurotatevel:%1").arg(me.ImuRotateVel()).toLatin1());
    }
    //??? temp_ballVel.x() is not used in the following code
    // return CVector(temp_meSupportVel.x()*coef4Robot,temp_ballVel.y()*coef4Ball+temp_meSupportVel.y()*coef4Robot).rotate(meDir);
    return CVector(temp_meSupportVel.x()*coef4Robot+temp_ballVel.x()*coef4Ball,temp_ballVel.y()*coef4Ball+temp_meSupportVel.y()*coef4Robot).rotate(meDir);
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

CVector CKickRegulation::predictWithKickPower(const int player,const double kickPower, const bool isChip){
    auto& me = vision->ourPlayer(player);
    const auto meSupportVel = getRobotSupportVel(player);
    if(!isChip){
        return meSupportVel+Utils::Polar2Vector(kickPower,me.Dir());
    }
    const auto RkickVx = std::sqrt(kickPower*coef4Chip*PARAM::Physics::G*1000/(2*std::tan(chipDegree/180.0*M_PI)));
    const auto RkickVz = RkickVx*std::tan(chipDegree/180.0*M_PI);
    const auto floatTime = 2*RkickVz/(PARAM::Physics::G*1000);
    const auto float2d = (meSupportVel+Utils::Polar2Vector(RkickVx,me.Dir()))*floatTime;
    return float2d*(1/coef4Chip);
}

double CKickRegulation::predict(const int player,const double needBallVelMod,const bool isChip,double& predictDir){
    if(!RobotSensor::Instance()->IsInfraredOn(player)){
        return 0.0;
    }
    auto& me = vision->ourPlayer(player);
    const auto meSupportVel = getRobotSupportVel(player);
    if(!isChip){
        const auto ballVel = vision->ball().Vel();
        const auto belta = std::abs(Utils::Normalize(ballVel.dir()-me.Dir()));
        const double a = meSupportVel.mod();
        const double b = needBallVelMod;
        const auto cos_belta = std::cos(belta);
        const auto realKickMod = 2*(a*cos_belta+std::sqrt(std::max(0.0,a*a*cos_belta*cos_belta+b*b-a*a)));//c^2 = a^2 + b^2 - 2ab*cos_belta
        const auto predictVel = meSupportVel+Utils::Polar2Vector(realKickMod,me.Dir());
        predictDir = predictVel.dir();
        return realKickMod;
    }
    return 0.0;
}

CVector CKickRegulation::getRegulateFlatVel(const int player, double needBallVel, double needDir) {
    auto& me = vision->ourPlayer(player);
    const auto ballVel = vision->ball().Vel();
    const double needVel = needBallVel;
    const CVector originBallVelNeed = Utils::Polar2Vector(needVel,needDir);
    const auto meDir = me.Dir();
    CVector meSupportVel = getRobotSupportVel(player);
    CVector kickVel = originBallVelNeed + (-meSupportVel);//希望的射球速度
    return kickVel;
}

double CKickRegulation::regulateCheck(int player, double needBallVel, double needDir, bool isChip, double tolerance, bool isTurnAroundBall) {
    auto& me = vision->ourPlayer(player);
    if (std::fabs(Utils::Normalize(me.Dir() - needDir)) > PARAM::Math::PI / 2) {
        if(DEBUG_PRINT) {
            const auto drawStart = me.Pos() + CVector(300, 500);
            GDebugEngine::Instance()->gui_debug_msg(drawStart, "Kr:incorrect direction", COLOR_GREEN);
        }
        return 0.0;
    }
    if(!isChip){
        const auto ballVel = vision->ball().Vel();
        const double needVel = needBallVel;
        const CVector originBallVelNeed = Utils::Polar2Vector(needVel,needDir);
        const auto meDir = me.Dir();
        // //calculate ball velocity by vision data and robot data
        CVector meSupportVel = getRobotSupportVel(player);
        // // if (isTurnAroundBall) meSupportVel = CVector(0,0); // should not use -- 2023.7.9 France
        // const CVector kickVel = originBallVelNeed + (-meSupportVel);//希望的射球速度
        const CVector kickVel = getRegulateFlatVel(player, needBallVel, needDir); // == originBallVelNeed - meSupportVel

        const CVector kickVel_real = Utils::Polar2Vector(kickVel.mod(), meDir);//实际的射球速度
        const CVector calculateBallVel = kickVel_real + meSupportVel;//出球后加上惯性的球速
        // const double dirError = Utils::Normalize(calculateBallVel.dir() - originBallVelNeed.dir());
        // const double dirError = Utils::Normalize(meDir - kickVel.dir());
        const double dirError = std::abs(Utils::Normalize(meDir - kickVel.dir()));
        if(DEBUG_PRINT){
            const auto drawStart = me.Pos()+CVector(300,300);
            GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*kickVel,COLOR_BLUE);
            GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*meSupportVel,COLOR_GREEN);
            GDebugEngine::Instance()->gui_debug_line(drawStart,drawStart+0.2*originBallVelNeed,COLOR_PURPLE);
            GDebugEngine::Instance()->gui_debug_msg(drawStart,fmt::format("KrE:{:.1f}°",dirError/M_PI*180).c_str(),COLOR_GREEN);
        }
        const bool in_tolerance = std::abs(dirError)<tolerance || (std::abs(dirError) < 1.2*tolerance && std::abs(last_dirError) < 1.2*tolerance );
        if(DEBUG_PRINT) {
            const auto drawStart = me.Pos() + CVector(300, 500);
            GDebugEngine::Instance()->gui_debug_msg(drawStart, QString("Kr tolarance:%1 %2").arg(tolerance).arg(in_tolerance).toLatin1(), COLOR_GREEN);
        }
        last_dirError = dirError;
        if(in_tolerance){ 
            //GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-3500,1200),QString("tolerance:%1").arg(tolerance).toLatin1());
            // std::cout << "dirError:" << dirError << "\n" << "last_dirError" << last_dirError << " \ntolerance:" << tolerance << endl ;
            if(kickVel.mod() > 1.2 * needBallVel)
                return 1.2 * needBallVel;
            else if(kickVel.mod() < 0.8 * needBallVel)
                return 0.8 * needBallVel;
            return kickVel.mod();
        }
        return 0.0;
    }
    // dichotomy to find the best kick power
    double power_min = needBallVel*0.8;
    double power_max = std::min(1.2*4300.0,needBallVel*1.2);

    double best_power = 0.0;
    double best_dir_err = M_PI;
    for(double power = power_min; power < power_max; power += CHIP_POWER_PRECISION) {
        auto predictVel = predictWithKickPower(player,power,true);
        double dirErr = std::abs(Utils::Normalize(needDir - predictVel.dir()));
        if(dirErr < best_dir_err && dirErr < tolerance) {
            best_power = power;
            best_dir_err = dirErr;
        }
    }
    return best_power;
}

double CKickRegulation::getRegulateTouchPower(double needpower, double alpha, double beta, double inVel, double e, bool isChip) {
    double touch_power = needpower;
    double inVel_t = inVel * sin(beta-alpha);
    double inVel_n = inVel * cos(beta-alpha);
    double ball_m = 0.046;
    if(!isChip){
        double outVel_t = e * inVel_t;
        double outVel_n = 0 * inVel_n;
        double outVel_pow = std::pow(outVel_t, 2) + std::pow(outVel_n, 2);
        double ball_E = ball_m * outVel_pow / 2;
        double ball_needE = ball_m * std::pow(needpower, 2) / 2;
        double touch_W = ball_needE - ball_E;
        touch_power = std::sqrt(2 * touch_W / ball_m);
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000,1000),QString("touch:%1 %2 %3").arg(ball_E).arg(ball_needE).arg(touch_W).toLatin1(),COLOR_YELLOW);
    }
    // touch_power *=0.98;
    return touch_power;
}
