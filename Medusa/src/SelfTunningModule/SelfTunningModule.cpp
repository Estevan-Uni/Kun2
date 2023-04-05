#include "SelfTunningModule.h"
#include "VisionModule.h"
#include "staticparams.h"
#include "parammanager.h"
#include "GDebugEngine.h"
#include "selftunning_param_info.pb.h"
#include <thread>
#include <yaml-cpp/yaml.h>

namespace {
    const int PORT_OPT_BLUE = 1050;
    const int PORT_OPT_YELLOW = 1053;
    const int PORT_RECEIVE_BLUE = 1060;
    const int PORT_RECEIVE_YELLOW = 1065;
    const int PORT_INIT_BLUE = 1055;
    const int PORT_INIT_YELLOW = 1057;
    const QString sendAddress = "127.0.1.1";
}

SelfTunningModule::SelfTunningModule()
{
    ZSS::ZParamManager::instance()->loadParam(isYellow, "ZAlert/IsYellow");
    if(receiveSocket.bind(QHostAddress::AnyIPv4, isYellow ? PORT_RECEIVE_YELLOW : PORT_RECEIVE_BLUE, QUdpSocket::ShareAddress | QUdpSocket::ReuseAddressHint)) {
        receiveThread = new std::thread([ = ] {receiveParam();});
        receiveThread->detach();
    } else {
        std::cout << "Error in SelfTunningModule: UDP Bind!!!";
    }
    _pVision = nullptr;
    initFlag = false;
    ZSS::ZParamManager::instance()->loadParam(useSavedResult, "ParamAdjustment/UseSavedResult", false);
    if(useSavedResult)
    {
        YAML::Node result = YAML::LoadFile("./SelfTunningResult.yaml");
        for(YAML::const_iterator it = result.begin(); it != result.end(); it++)
        {
            std::string env = it->first.as<std::string>();
            YAML::Node params = result[env];
            for(YAML::const_iterator it = params.begin(); it != params.end(); it++)
            {
                std::string name = it->first.as<std::string>();
                float savedValue = it->second.as<float>();
                _param.insert(std::pair<std::string, SelfTunningParam>(name, SelfTunningParam(name, savedValue)));
            }
        }
    }
}

SelfTunningModule::~SelfTunningModule()
{
    sendSocket.disconnectFromHost();
    receiveSocket.disconnectFromHost();
}

void SelfTunningModule::setup(const CVisionModule* pVision)
{
    _pVision = pVision;
}

void SelfTunningModule::receiveParam()
{
    static QHostAddress address;
    while(true){
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        while (receiveSocket.state() == QUdpSocket::BoundState && receiveSocket.hasPendingDatagrams()) {
            rx.resize(receiveSocket.pendingDatagramSize());
            receiveSocket.readDatagram(rx.data(), rx.size(), &address);
            paramInfo info;
            info.ParseFromArray(rx, rx.size());
            // std::string env = info.environment();
            for(int i = 0; i < info.param_size(); i++){
                std::string name = info.param(i).name();
                float value = info.param(i).value();
                _param[name].set(value);
            }
            tunningParam.CopyFrom(info);
        }
    }
}

SelfTunningModule::SelfTunningParam& SelfTunningModule::registerParam(const std::string& name, const float& value)
{
    const auto it = _param.insert(std::pair<std::string, SelfTunningParam>(name, SelfTunningParam(name, value)));
    if(it.second && useSavedResult)
        warningMsg += name + " ";
    return it.first->second;
}

SelfTunningModule::SelfTunningParam& SelfTunningModule::registerParam(const std::string& name, const float& value, const float& l, const float& u)
{
    const auto it = _param.insert(std::pair<std::string, SelfTunningParam>(name, SelfTunningParam(name, value, l, u)));
    if(it.second && useSavedResult)
        warningMsg += name + " ";
    return it.first->second;
}

void SelfTunningModule::setTunningParam(const std::string& name, const float& value, const float& l, const float& u)
{
    const auto it = _param.insert(std::pair<std::string, SelfTunningParam>(name, SelfTunningParam(name, value, l, u)));
    if(!it.second)  //Overwrite saved result
        _param[name].set(value, l, u);
    Param* p = tunningParam.add_param();
    p->set_name(name);
    p->set_value(value);
    p->set_lowerlimit(l);
    p->set_upperlimit(u);
}

float SelfTunningModule::getParam(const std::string& name)
{
    return _param[name].get();
}

void SelfTunningModule::initiate(const std::string& env)
{
    tunningParam.set_environment(env);
    auto& socket = sendSocket;
    tx.resize(tunningParam.ByteSizeLong());
    tunningParam.SerializeToArray(tx.data(), tx.size());
    socket.writeDatagram(tx.data(), tx.size(), QHostAddress(sendAddress), isYellow ? PORT_INIT_YELLOW : PORT_INIT_BLUE);
    initFlag = true;
}

void SelfTunningModule::sendInfo()
{
    auto& socket = sendSocket;
    tx.resize(tunningParam.ByteSizeLong());
    tunningParam.SerializeToArray(tx.data(), tx.size());
    socket.writeDatagram(tx.data(), tx.size(), QHostAddress(sendAddress), isYellow ? PORT_OPT_YELLOW : PORT_OPT_BLUE);
    // socket.writeDatagram(tx.data(), tx.size(), QHostAddress(sendAddress), isYellow ? PORT_ENV_YELLOW : PORT_ENV_BLUE);
}

void SelfTunningModule::showDebugInfo() const
{
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 2200), "SelfTunningModule", COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 2000), ("Score: " + std::to_string(_currScore)).c_str(), COLOR_ORANGE);
    GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 1800), "Param", COLOR_ORANGE);
    for(int n = 0; n < tunningParam.param_size(); n++)
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-2000, 1600 - n * 200), (tunningParam.param(n).name() + ":" + std::to_string(tunningParam.param(n).value())).c_str(), COLOR_ORANGE);
    if(warningMsg != "")
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, -4700), ("Warning from SelfTunningModule: " + warningMsg + "can't be found in yaml file").c_str(), COLOR_ORANGE);
    if(errorMsg != "")
        GDebugEngine::Instance()->gui_debug_msg(CGeoPoint(-6000, -4900), ("Error in SelfTunningModule: " + errorMsg).c_str());
}
