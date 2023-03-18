#include "OpenSpeed.h"
#include "CommandFactory.h"
#include "DribbleStatus.h"
#include "GDebugEngine.h"
#include "VisionModule.h"
#include "robot_power.h"
#include "parammanager.h"
#include "kickregulation.h"
#include "KickStatus.h"
#include <cmath>
#include <fstream>
#include <iostream>

namespace  {
bool SAVE_DATA = false;
std::ofstream file;
const double maxAcc = 3000;
double SHOOT_ACCURACY;
}
COpenSpeed::COpenSpeed() {
    ZSS::ZParamManager::instance()->loadParam(SAVE_DATA, "ZAutoFit/TestSpeedConstant", false);
    ZSS::ZParamManager::instance()->loadParam(SHOOT_ACCURACY, "GetBall/ShootAccuracy", 5.0);
}

CPlayerCommand* COpenSpeed::execute(const CVisionModule* pVision) {
	int num = task().executor;
	double speedX = task().player.speed_x; // x方向平动速度
	double speedY = task().player.speed_y; // y方向平动速度
	double speedR = task().player.rotate_speed; // 转动速度
    double acc = task().player.max_acceleration; //expected acceleration
    double dribblePower = 0;
    CVector localVelocity = VisionModule::Instance()->previousLocalCommand(num, 1);
    CVector commandVelocity = pVision->ourPlayer(num).Vel();
    CVector Acc = CVector(speedX, speedY) - localVelocity;
    if (fabs(acc) > 1e-4) Acc = Acc.unit()*acc;
    if(Acc.mod() >= maxAcc/PARAM::Vision::FRAME_RATE) Acc = Acc.unit() *  maxAcc/PARAM::Vision::FRAME_RATE;
    else if(SAVE_DATA&&sqrt(speedX*speedX+speedY*speedY)>100&&pVision->ourPlayer(num).RawVel().mod()/sqrt(speedX*speedX+speedY*speedY)>0.75){
        std::ofstream file ("data/Speedconstant.txt",std::ios::app);
        if(file.is_open()){
            file<<" "<<num<<" "<<sqrt(speedX*speedX+speedY*speedY)<<" "<<pVision->ourPlayer(num).RawVel().mod()<<" "<<std::endl;
            file.close();
        }
        else {
            qDebug() << "file write error";
        }
    }
    CVector localcommand = localVelocity + Acc;
    speedX = localcommand.x();
    speedY = localcommand.y();
    if(task().player.flag & PlayerStatus::KICK){
        CGeoPoint targetPos = task().player.pos;
        double power = task().player.kickpower;
        qDebug()<<"power:"<<power;
        GDebugEngine::Instance()->gui_debug_x(targetPos);
        if(power > 6300) power = KickRegulation::instance()->regulateCheck(num, 6300, (targetPos-pVision->ourPlayer(num).Pos()).dir(), false, 5.0/180.0*M_PI);
        qDebug()<<"Regulation power:"<<power;
        KickStatus::Instance()->setKick(num, power);
    }
    if(task().player.flag & PlayerStatus::DRIBBLING || task().player.flag & PlayerStatus::DRIBBLE){
        dribblePower = 3;
    }
    return CmdFactory::Instance()->newCommand(CPlayerSpeedV2(num, speedX, speedY, speedR, task().player.use_dir, dribblePower));
}
