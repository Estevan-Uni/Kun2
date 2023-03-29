#include "AuTest.h"
#include "RobotSensor.h"
#include "messidecision.h"

AuTest::AuTest()
{

}

AuTest::~AuTest()
{

}


void AuTest::set_flag(int num, bool value){
    if (num >= 100) {
        std::cout << "[autest] err in set_flag, num larger than 100" << std::endl;
    } else {
        flags[num] = value;
    }
}
void AuTest::set_int(int num, int value){
    if (num >= 100) {
        std::cout << "[autest] err in set_int, num larger than 100" << std::endl;
    } else {
        ints[num] = value;
    }
}
void AuTest::set_double(int num, double value){
    if (num >= 100) {
        std::cout << "[autest] err in set_double, num larger than 100" << std::endl;
    } else {
        doubles[num] = value;
    }
}
bool AuTest::get_flag(int num){
    if (num >= 100) {
        std::cout << "[autest] err in get_flag, num larger than 100" << std::endl;
        return false;
    } else {
        return flags[num];
    }
}
int AuTest::get_int(int num){
    if (num >= 100) {
        std::cout << "[autest] err in get_int, num larger than 100" << std::endl;
        return -1;
    } else {
        return ints[num];
    }
}
double AuTest::get_double(int num){
    if (num >= 100) {
        std::cout << "[autest] err in get_double, num larger than 100" << std::endl;
        return -1;
    } else {
        return doubles[num];
    }
}

bool AuTest::C_LeaderHaveFrare()
{
//    const CVisionModule* vision = VisionModule::Instance();
//    const PlayerVisionT& Leader = vision->ourPlayer(MessiDecision::Instance()->leaderNum());
    int leader = MessiDecision::Instance()->leaderNum();
    bool frared = RobotSensor::Instance()->IsInfraredOn(leader);
    return frared;
}
