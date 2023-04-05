#ifndef SELFTUNNINGMODULE_H
#define SELFTUNNINGMODULE_H

#include "singleton.h"
#include "VisionModule.h"
#include "selftunning_param_info.pb.h"
#include <QUdpSocket>
#include <thread>
#include <yaml-cpp/yaml.h>

class SelfTunningModule
{
    const CVisionModule* _pVision;
    bool isYellow;
    bool useSavedResult;
    bool initFlag;
    std::thread* receiveThread;
    QUdpSocket sendSocket;
    QUdpSocket receiveSocket;
    QByteArray tx;
    QByteArray rx;

    void receiveParam();
    void receiveCommand();

    std::string warningMsg;
    std::string errorMsg;
    double _currScore = 0;

    class SelfTunningParam
    {
        std::string name;
        std::atomic<float> param;
        float lowwerLimit;
        float upperLimit;
        bool errorFlag = false;
    public:
        SelfTunningParam(const std::string& n, const float& v, const float& l, const float& u){
            name = n;
            param.store(v);
            lowwerLimit = l;
            upperLimit = u;
        }
        SelfTunningParam(const std::string& n, const float& v){
            name = n;
            param.store(v);
        }
        SelfTunningParam(const SelfTunningParam& p){
            name = p.name;
            param.store(p.param.load());
            lowwerLimit = p.lowwerLimit;
            upperLimit = p.upperLimit;
        }
        SelfTunningParam(){
            errorFlag = true;
        }
        float get() const{
            return param.load();
        }
        Param getPbInfo() const{
            Param p;
            p.set_name(name);
            p.set_value(param.load());
            p.set_lowerlimit(lowwerLimit);
            p.set_upperlimit(upperLimit);
            return p;
        }
        void set(float value){
            param.store(value);
        }
        void set(float v, float l, float u){
            param.store(v);
            lowwerLimit = l;
            upperLimit = u;
        }
        bool getError() const{
            return errorFlag;
        }
    };
    std::map<std::string, SelfTunningParam> _param;
    paramInfo tunningParam;
public:
    SelfTunningModule();
    ~SelfTunningModule();
    void setup(const CVisionModule*);
    SelfTunningParam& registerParam(const std::string&, const float&);
    SelfTunningParam& registerParam(const std::string&, const float&, const float&, const float&);   //用于统一管理所有参数
    void setTunningParam(const std::string&, const float&, const float&, const float&); //从lua设置需要调整的参数
    float getParam(const std::string&);   //从lua获取参数的接口
    void showDebugInfo() const;
    void initiate(const std::string&);
    void sendInfo();
    void setScore(const double& score){
        _currScore = score;
        tunningParam.set_score(score);
        sendInfo();
    }
};

typedef NormalSingleton<SelfTunningModule> ZSelfTunningModule;

#endif // SELFTUNNINGMODULE_H
