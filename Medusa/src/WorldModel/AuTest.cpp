#include "AuTest.h"
#include "RobotSensor.h"
#include "messidecision.h"

AuTest::AuTest()
{
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(PORT);
    servaddr.sin_addr.s_addr = inet_addr(IP.c_str());
}

AuTest::~AuTest()
{

}


void AuTest::H_Send_String(char* str){
    std::string message = str;
    strcpy(buffer, message.c_str());
    sendto(sockfd, buffer, strlen(buffer), 0, (const struct sockaddr*) &servaddr, sizeof(servaddr));
    return;
}


void AuTest::H_Switch_SIDE(){
    bool isyellow = ZSS::ZParamManager::instance()->value("ZAlert/IsYellow").toBool();
    bool isright = ZSS::ZParamManager::instance()->value("ZAlert/IsRight").toBool();
    ZSS::ZParamManager::instance()->changeParam("ZAlert/IsYellow", !isyellow);
    ZSS::ZParamManager::instance()->changeParam("ZAlert/IsRight", !isright);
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
