#include "communicator.h"
#include "staticparams.h"
#include <QNetworkInterface>
#include "zss_cmd.pb.h"
#include "actionmodule.h"
#include "simmodule.h"
#include "parammanager.h"
#include "globaldata.h"
#include "globalsettings.h"
#include <mutex>
#include <thread>
#include "zautoshootfit.h"
namespace {
int fps[2] = {0, 0};
std::mutex m_fps;
std::thread* receiveThread[PARAM::TEAMS];
}
int Communicator::getFPS(int t) {
    int res = 0;
    m_fps.lock();
    res = fps[t];
    fps[t] = 0;
    m_fps.unlock();
    return res;
}

Communicator::Communicator(QObject *parent) : QObject(parent) {
    QObject::connect(ZSS::ZSimModule::instance(), SIGNAL(receiveSimInfo(int, int)), this, SLOT(sendCommand(int, int)));
    QObject::connect(ZSS::ZActionModule::instance(), SIGNAL(receiveRobotInfo(int, int)), this, SLOT(sendCommand(int, int)));
    for(int i = 0; i < PARAM::TEAMS; i++) {
        if(connectMedusa(i)) {
            receiveThread[i] = new std::thread([ = ] {receiveCommand(i);});
            receiveThread[i]->detach();
        }
    }
}
Communicator::~Communicator() {
    sendSockets.disconnectFromHost();
    for(int i = 0; i < PARAM::TEAMS; i++) {
        receiveSocket[i].abort();

        // avoid memory leak
        if(receiveThread[i]) {
            receiveThread[i]->join();
            delete receiveThread[i];
            receiveThread[i] = nullptr;
        }
    }
}
bool Communicator::connectMedusa(int t) {
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    if (receiveSocket[t].bind(QHostAddress::AnyIPv4, ZSS::Athena::CONTROL_SEND[t], QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        return true;
    }
    qDebug() << "Bind ERROR";
    disconnectMedusa(t);
    return false;
}
bool Communicator::disconnectMedusa(int t) {
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
    receiveSocket[t].disconnectFromHost();
    return true;
}

void Communicator::reloadSimulation(){
    ZSS::ZParamManager::instance()->loadParam(isSimulation, "Alert/IsSimulation", false);
}

void Communicator::receiveCommand(int t) {
    QByteArray datagram;
    ZSS::New::Robots_Command commands;
    while(true) {
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
        if (receiveSocket[t].state() == QUdpSocket::BoundState && receiveSocket[t].hasPendingDatagrams()) {
            m_fps.lock();
            fps[t]++;
            m_fps.unlock();
            datagram.resize(receiveSocket[t].pendingDatagramSize());
            receiveSocket[t].readDatagram(datagram.data(), datagram.size());
            commands.ParseFromArray(datagram, datagram.size());
            commandBuffer[t].valid = true;
            for(int i = 0; i < commands.command_size(); i++) {
                auto& command = commands.command(i);
                if (command.cmd_type() == ZSS::New::Robot_Command_CmdType_CMD_VEL) {
                    RobotSpeed rs(command.cmd_vel().velocity_x(), command.cmd_vel().velocity_y(), command.cmd_vel().velocity_r(), command.cmd_vel().use_imu());
                    commandBuffer[t].robotSpeed[command.robot_id()] = rs;
                }else{
                    // TODO fix for other type cmd
                    qDebug() << "communicator : Not RobotSpeed type cmd";
                }
            }
            if(isSimulation) {
                ZSS::ZSimModule::instance()->sendSim(t, commands);
            }
            else {
                receiveMutex.lock();
                ZSS::ZActionModule::instance()->sendLegacy(t, commands);
                receiveMutex.unlock();
            }
        }
    }
}

void Communicator::sendCommand(int team, int id) {
    GlobalData::instance()->robotInfoMutex.lock();
    bool infrared = GlobalData::instance()->robotInformation[team][id].infrared;
    bool flat = GlobalData::instance()->robotInformation[team][id].flat;
    bool chip = GlobalData::instance()->robotInformation[team][id].chip;
    GlobalData::instance()->robotInfoMutex.unlock();
    if (flat || chip) {
        AutoShootFit::instance()->getKickerMes(team, id, chip);
    }
    ZSS::New::Robot_Status robot_status;
    robot_status.set_robot_id(id);
    robot_status.set_infrared(infrared);
    robot_status.set_flat_kick(flat);
    robot_status.set_chip_kick(chip);
//    qDebug() << "SENDCMD FLAT:" << flat <<" team:" << team << " id:" << id;
    int size = robot_status.ByteSize();
    QByteArray datagram(size, 0);
    robot_status.SerializeToArray(datagram.data(), size);
    sendSockets.writeDatagram(datagram.data(), size, QHostAddress(ZSS::LOCAL_ADDRESS), ZSS::Athena::CONTROL_BACK_RECEIVE[team]);
}
