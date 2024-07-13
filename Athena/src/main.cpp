#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include "visionmodule.h"
#include "interaction.h"
#include "interaction4field.h"
#include "field.h"
#include "display.h"
#include "robotinfoviewer.h"
#include "parammanager.h"
#include "paraminterface.h"
#include "simulator.h"
#include "refereebox.h"
#include "gamecontrollerif.h"
#include "debugger.h"
#include "test.h"
#include "documenthandler.h"
#include "viewerinterface.h"
#include "messageinfo.h"
#include "log/log_slider.h"
#include "log/logeventlabel.h"
#include "rec_slider.h"
#include "chipsolver.h"
#include "zautoshootfit.h"
#include "gamepadmonitor.h"
#include "qsingleton.h"
#include <csignal>
#include <iostream>
#include <QProcess>
#include <QDebug>

// 全局指针，用于在 handleSignal 中访问
QQmlApplicationEngine *g_engine = nullptr;
namespace ZSS {
}
void handleSignal(int signal) {
    qDebug() << "Signal" << signal << "received. Handling...";

    if (g_engine) {
        QObject *rootObject = g_engine->rootObjects().first();
        // 查找 interaction 对象
        QObject *interaction = rootObject->findChild<QObject*>("interaction");
        if (interaction) {
            // 调用 controlMonitor(false) 关闭守护进程
            qDebug() << "Found interaction object. Calling controlMonitor(false)...";
            QMetaObject::invokeMethod(interaction, "controlMonitor", Q_ARG(bool, false));
        } else {
            qDebug() << "Interaction object not found!";
        }
    } else {
        qDebug() << "Global engine pointer is null!";
    }

    // 使用 pgrep 找到 ProcessAlive.sh 的 PID
    QProcess pgrepProcess;
    pgrepProcess.start("pgrep -f ProcessAlive.sh");
    if (!pgrepProcess.waitForStarted()) {
        qDebug() << "Failed to start pgrep process!";
        return;
    }

    if (!pgrepProcess.waitForFinished()) {
        qDebug() << "pgrep process did not finish properly!";
        return;
    }

    QByteArray pgrepOutput = pgrepProcess.readAllStandardOutput();
    if (pgrepOutput.isEmpty()) {
        qDebug() << "ProcessAlive.sh not found!";
        return;
    }

    QString pidString = QString(pgrepOutput).trimmed();
    qDebug() << "ProcessAlive.sh PID:" << pidString;

    // 使用 kill 命令终止 ProcessAlive.sh 进程
    int result = QProcess::execute("kill " + pidString);
    qDebug() << "Kill command result:" << result;

    // 退出程序
    std::exit(signal);
}

void qmlRegister() {
    qmlRegisterType<Field>("ZSS", 1, 0, "Field");
    qmlRegisterType<Display>("ZSS", 1, 0, "Display");
    qmlRegisterType<RobotInfoViewer>("ZSS", 1, 0, "InfoViewer");
    qmlRegisterType<Interaction>("ZSS", 1, 0, "Interaction");
    qmlRegisterType<Interaction4Field>("ZSS", 1, 0, "Interaction4Field");
    qmlRegisterType<RefBoxCommand>("ZSS", 1, 0, "RefBoxCommand");
    qmlRegisterType<GameState>("ZSS", 1, 0, "GameState");
//    qmlRegisterType<RefereeBox>("ZSS", 1, 0, "RefereeBox"); 
    qmlRegisterSingletonType<RefereeBox>("ZSS", 1, 0, "RefereeBoxInstance", &qinstance<RefereeBox>);
  
    qmlRegisterType<ParamInterface>("ZSS", 1, 0, "ParamModel");
    qmlRegisterType<DocumentHandler>("ZSSDocument", 1, 0, "DocumentHandler");
    qmlRegisterType<ViewerInterface>("ZSS", 1, 0, "ViewerInterface");
    qmlRegisterType<LogSlider>("ZSS", 1, 0, "LogSlider");
    qmlRegisterType<LogEventLabel>("ZSS", 1, 0, "LogEventLabel");
    //qmlRegisterType<Test>("ZSS", 1, 0, "Test");
    qmlRegisterSingletonType<MessageInfo>("ZSS", 1, 0, "MessageInfo", &MessageInfo::instance);
    qmlRegisterSingletonType<rec_slider>("ZSS", 1, 0, "RecSlider", &rec_slider::instance);
    ZCommunicator::instance();
    Simulator::instance();
    ZDebugger::instance();
    ZSS::LParamManager::instance()->clear();
    ChipSolver::instance();
    GameControllerInterface::instance();
    ZGamepadMonitor::instance();
//    AutoShootFit::instance();
}

int main(int argc, char *argv[]) {
    std::signal(SIGTERM, handleSignal);
    std::signal(SIGINT, handleSignal);
    std::signal(SIGABRT, handleSignal);
    std::signal(SIGSEGV, handleSignal);
    std::signal(SIGFPE, handleSignal);

    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QGuiApplication app(argc, argv);
    app.setOrganizationName("ZJUNLICT");
    app.setOrganizationDomain("zjunlict.com");
    qmlRegister();
    app.setFont(QFont("Microsoft YaHei", 9));
    QQmlApplicationEngine engine;

    g_engine = &engine; // 设置全局引擎指针
    
    engine.load(QUrl(QLatin1String("qrc:/src/qml/main.qml")));
    return app.exec();
}
