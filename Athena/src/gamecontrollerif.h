#ifndef GAMECONTROLLERIF_H
#define GAMECONTROLLERIF_H
#include <QTcpSocket>
#include <QUdpSocket>
#include "singleton.hpp"
#include "ssl_gc_rcon_team.pb.h"
#include "google/protobuf/util/delimited_message_util.h"
class CGameControllerInterface {
  public:
    CGameControllerInterface();
    ~CGameControllerInterface();
  private:
    QTcpSocket* client;
    void run();
    bool connectTcp(QHostAddress address, quint16 port);
    bool disconnectTCP();
    bool receiveControllerReply();
    bool registerTeam();
    bool pingSuccess();
    // below are functions for test
    bool requestKeeper(int keeper_num);
    bool advantageChoice(bool _stop);

    ControllerToTeam lastMessage;
    bool connected;
    // record the last time we receive message from GameController
    // if the time is too long, we should reconnect
    std::chrono::time_point<std::chrono::system_clock> lastReceiveTime;
};
typedef Singleton <CGameControllerInterface> GameControllerInterface;
#endif // GAMECONTROLLERIF_H
