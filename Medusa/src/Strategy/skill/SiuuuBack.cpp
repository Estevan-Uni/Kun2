#include "SiuuuBack.h"
#include "GuardPosV2.h"
#include "GuardPosV3.h"
#include "skill/Factory.h"
#include "SkillUtils.h"
#include "KickStatus.h"
#include "TaskMediator.h"
#include "CircleMotionV2.h"
#include "Global.h"
namespace {
    const double BUFFER = PARAM::Field::BALL_SIZE+PARAM::Vehicle::V2::PLAYER_SIZE*0.5;
    CGeoPoint PENALTY_RIGHT_UP(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
    CGeoPoint PENALTY_RIGHT_DOWN(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH+BUFFER, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);
    CGeoPoint PENALTY_LEFT_UP(-PARAM::Field::PITCH_LENGTH/2, PARAM::Field::PENALTY_AREA_WIDTH/2+BUFFER);
    CGeoPoint PENALTY_LEFT_DOWN(-PARAM::Field::PITCH_LENGTH/2, -PARAM::Field::PENALTY_AREA_WIDTH/2-BUFFER);

    bool useBackShift;
    const int too_left_shift = 1000;
    const int too_mid_shift = 400;
    const int too_right_shift = 1300;
    const int too_close_shift = 500;
    std::array<std::string, PARAM::Field::MAX_PLAYER> lastTask = {};
}

SiuuuBack::SiuuuBack()
{
    ZSS::ZParamManager::instance()->loadParam(useBackShift, "SiuuuBack/useBackShift", true);
}

void SiuuuBack::plan(const CVisionModule* pVision) {
    int player = task().executor;
    int guardNum = task().player.kick_flag;
    bool defendzzx = messinew->getdefendzzx();
    const MobileVisionT& ball = pVision->ball();
    const PlayerVisionT& me = pVision->ourPlayer(player);
    int bestenemy = ZSkillUtils::instance()->getTheirBestPlayer();
    int holdenemy = ZSkillUtils::instance()->getTheirHoldingPlayer();
    CGeoPoint shootPos = ball.Valid() ? ball.Pos() : holdenemy == -1 ? pVision->theirPlayer(bestenemy).Pos() : pVision->theirPlayer(holdenemy).Pos();
    if(!Utils::IsInField(shootPos)) shootPos = CGeoPoint(0, 0);
    bool is_ball_in_penalty = PENALTY_LEFT_UP.x()<shootPos.x() && shootPos.x()<PENALTY_RIGHT_UP.x() && PENALTY_LEFT_UP.y()>shootPos.y() && shootPos.y()>PENALTY_LEFT_DOWN.y();

    CGeoLine ballLine(ball.Pos(), ball.Vel().dir());
    CGeoPoint ballLineProjection = ballLine.projection(me.RawPos());
    CVector pro2me = me.RawPos() - ballLineProjection;
    CVector ball2me = me.RawPos() - ball.Pos();
    bool force_stop = false;
    if (is_ball_in_penalty && pro2me.mod() < PARAM::Vehicle::V2::PLAYER_SIZE && fabs(Utils::Normalize(ball2me.dir() - ball.Vel().dir())) < PARAM::Math::PI / 2) { 
        force_stop = true;
    }

    TaskT GuardTask(task());
    GuardPosV2::Instance()->updateVision(pVision, guardNum);
    GuardPosV3::Instance()->updateVision(pVision, guardNum);
    CGeoPoint targetPos;
    if(defendzzx) {
        targetPos = GuardPosV3::Instance()->backPosVec(player);
    }
    else {
        targetPos = GuardPosV2::Instance()->backPosVec(player);
    }
    if(!Utils::InOurPenaltyArea(me.Pos(), 1000)) GuardTask.player.flag |= PlayerStatus::ALLOW_DSS;
//    TaskMediator::Instance()->setRoleInLua(player, "back");

    GuardTask.player.angle = !is_ball_in_penalty? (shootPos - me.Pos()).dir() : (me.Pos() - shootPos).dir() ;
    GuardTask.player.pos = targetPos;
    GuardTask.player.flag |= PlayerStatus::USE_DIR; // 使用角度PID
    double dirgoal = atan2(me.Pos().y(), me.Pos().x()+4500); 
    if(me.RawDir()<M_PI/3.0 && me.RawDir()>-M_PI/3.0)
        KickStatus::Instance()->setChipKick(player, 2700);
    else if(me.RawDir()<(dirgoal+M_PI/6.0) && me.RawDir()>(dirgoal-M_PI/6.0))
        KickStatus::Instance()->setKick(player, 800);
    if(guardNum == 2){
        if(me.Pos().dist(targetPos) > PARAM::Vehicle::V2::PLAYER_SIZE * 4 && Utils::InOurPenaltyArea(me.Pos(), 500) && holdenemy == -1) {
            if(abs(me.Pos().y()) < PARAM::Field::PENALTY_AREA_WIDTH / 2.0) {
                // GuardTask.player.vel = CVector(0, fmin(ball.VelY()*0.5, 1000));
                GuardTask.player.vel = CVector(fmin(ball.VelX()*2, 5000), fmin(ball.VelY()*2, 5000));
            }
        }
    }

    if(useBackShift) {
        // GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(1000, 1000), QString("me_y: %1, target_y: %2").arg(me.Pos().y()).arg(targetPos.y()).toLatin1());
        /**
         * map: 
         *   1
         * ---------\
         *          |
         *          |2
         *          |
         *          |-------
         *          |
         *          |3
         *          |
         * -------- /
         *   4
         */
        GDebugEngine::Instance()->gui_debug_line(
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH - too_left_shift, PARAM::Field::PITCH_WIDTH / 2), 
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH - too_left_shift, PARAM::Field::PENALTY_AREA_WIDTH / 2),
            COLOR_YELLOW
        );  // too left line
        GDebugEngine::Instance()->gui_debug_line(
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH - too_left_shift, -PARAM::Field::PITCH_WIDTH / 2), 
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH - too_left_shift, -PARAM::Field::PENALTY_AREA_WIDTH / 2),
            COLOR_YELLOW
        );  // too left line 2
    
        GDebugEngine::Instance()->gui_debug_line(
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, too_mid_shift), 
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH + too_right_shift, too_mid_shift),
            COLOR_YELLOW
        );  // too mid line(+)
        GDebugEngine::Instance()->gui_debug_line(
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH, -too_mid_shift), 
            CGeoPoint(-PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH + too_right_shift, -too_mid_shift),
            COLOR_YELLOW
        );  // too mid line(-)
        if(
            me.Pos().x() > -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH + too_right_shift   // 太靠右了
        ) { 
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "too right: SmartGoto");
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
            lastTask[player] = "SmartGotoPosition";
        }
        else if (
            Utils::InOurPenaltyArea(me.Pos(), 0)    // 在禁区内
        ) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "in penalty: SmartGoto");
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
            lastTask[player] = "SmartGotoPosition";
        }
        else if (
            fabs(me.Pos().y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2
            and 
            fabs(targetPos.y()) > PARAM::Field::PENALTY_AREA_WIDTH / 2
            and 
            me.Pos().y() * targetPos.y() < 0
        ) {// 要同时跨两个禁区角点, 1 -> 4的情况
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "cross two penalty corner: SmartGoto");
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
            lastTask[player] = "SmartGotoPosition";
        }
        // else if (
        //     fabs(me.Pos().y()) > too_mid_shift 
        //     and 
        //     me.Pos().y() * targetPos.y() < 0    // 太远了, 目标在另一侧, 2 -> 4, 1 -> 3的情况 
        // ) {
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "too far: SmartGoto");
        //     setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
        //     lastTask[player] = "SmartGotoPosition";
        // }
        // else if (
        //     targetPos.x() > -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH
        //     and
        //     me.Pos().x() < -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH  - too_left_shift   // 1->2, 太靠左了, 要加速
        // ) {
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "too left: SmartGoto");
        //     setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
        // }
        // else if (
        //     targetPos.x() < -PARAM::Field::PITCH_LENGTH/2 + PARAM::Field::PENALTY_AREA_DEPTH
        //     and
        //     fabs(me.Pos().y()) < too_mid_shift // 2->1, 太靠中线了, 要加速
        // ) {
        //     GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "too mid: SmartGoto");
        //     setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
        // }
        else if (
            lastTask[player] == "SmartGotoPosition"
            and
            me.RawVel().mod() > 800  // 太快了, 直线突然转圆弧运动容易失控
        ) {
            GDebugEngine::Instance()->gui_debug_msg(me.Pos(), "too fast: SmartGoto");
            setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
            lastTask[player] = "SmartGotoPosition";
        }
        else {
            GuardTask.player.style = BackShift;
            // GuardTask.player.max_speed = 4000; 
            setSubTask(TaskFactoryV2::Instance()->CircleMoveV2(GuardTask));
            lastTask[player] = "CircleMoveV2";
        }
    }
    else if(force_stop){
        // setSubTask(PlayerRole::makeItSimpleGoto(player, ballLineProjection, GuardTask.player.angle, Utils::Polar2Vector(0,0), 0, GuardTask.player.flag));
        setSubTask(TaskFactoryV2::Instance()->StopRobot(GuardTask));
    }
    else{
        setSubTask(TaskFactoryV2::Instance()->SmartGotoPosition(GuardTask));
    }

    CStatedTask::plan(pVision);
}

CPlayerCommand* SiuuuBack::execute(const CVisionModule *pVision)
{
    if(subTask()) return subTask()->execute(pVision);
    return nullptr;
}