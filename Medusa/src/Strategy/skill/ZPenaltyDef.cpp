#include "ZPenaltyDef.h"
#include "GDebugEngine.h"
#include <VisionModule.h>
#include "RobotSensor.h"
#include "skill/Factory.h"
#include "ControlModel.h"
#include <utils.h>
#include <DribbleStatus.h>
#include <ControlModel.h>
#include "TaskMediator.h"
#include "SkillUtils.h"
#include "WorldModel.h"
#include "ShootModule.h"
#include "CUDAModule/CUDAModule.h"
#include "kickregulation.h"
#include "messidecisionnew.h"
#include <fstream>
#include <cmath>
CZPenaltyDef::CZPenaltyDef()
{

}


void CZPenaltyDef::plan(const CVisionModule* pVision){
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(0, 0), QString("zpenaltyDef").toLatin1(), COLOR_GREEN);


    CStatedTask::plan(pVision);

}


CPlayerCommand* CZPenaltyDef::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}