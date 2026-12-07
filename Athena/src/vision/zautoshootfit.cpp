#include "zautoshootfit.h"
#include "visionmodule.h"
#include "globaldata.h"
#include <Eigen/Core>
#include <Eigen/Dense>
#include <Eigen/Geometry>
#include <Eigen/Eigenvalues>
#include <thread>
#include "parammanager.h"
#include <QIODevice>
#include <QFile>
#include "zss_kickparam.pb.h"
#include "staticparams.h"
#include <thread>
#include "chipsolver.h"
#include "globaldata.h"
#include "maintain.h"
#include "debugengine.h"
#include "ballstate.h"
#include <fstream>
#include <fmt/format.h>
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <limits>
#include <mutex>
#include <vector>
namespace  {
    auto zpm = ZSS::ZParamManager::instance();
    //udpsend param
    bool send = false;
    bool sendAll = false;
    int team;
    int id;
    //test mode
    double send_power;
    //kick param
    bool flatparamtest;
    bool chipparamtest;
    bool isWaiting = true;
    bool isGettingVel = false;
    bool isGettingDist = false;
    double max_vel[3];
    int cycle_cnt = 0;
    int power;
    int kicker_team;
    bool mode;
    int i;
    int time_after_kick = 100;
    CGeoPoint chip_robot_pos;
    double vel = 0;
    bool online_fit = false;
    bool online_collect = false;
    int index_of_batch = 0;
}

class KickAdaptation
{
public:
    KickAdaptation()
        : settings_(settingsPath(), QSettings::IniFormat)
    {
        enabled_ = settings_.value("OnlineAdaptation/Enabled", false).toBool();
        shadowMode_ = settings_.value("OnlineAdaptation/ShadowMode", true).toBool();
        windowSize_ = std::max(1, settings_.value("OnlineAdaptation/WindowSize", 5).toInt());
        anomaliesRequired_ = std::clamp(
            settings_.value("OnlineAdaptation/AnomaliesRequired", 3).toInt(), 1, windowSize_);
        anomalyThreshold_ = settings_.value("OnlineAdaptation/AnomalyThreshold", 0.12).toDouble();
        learningRate_ = settings_.value("OnlineAdaptation/LearningRate", 0.20).toDouble();
        maxScaleStep_ = settings_.value("OnlineAdaptation/MaxScaleStep", 0.04).toDouble();
        minScale_ = settings_.value("OnlineAdaptation/MinScale", 0.90).toDouble();
        maxScale_ = settings_.value("OnlineAdaptation/MaxScale", 1.10).toDouble();
        if (!std::isfinite(minScale_) || !std::isfinite(maxScale_) ||
            minScale_ <= 0 || maxScale_ < minScale_) {
            minScale_ = 0.90;
            maxScale_ = 1.10;
        }
        minFlatTarget_ = settings_.value("OnlineAdaptation/MinFlatTarget", 1000.0).toDouble();
        maxFlatTarget_ = settings_.value("OnlineAdaptation/MaxFlatTarget", 7000.0).toDouble();
        minChipTarget_ = settings_.value("OnlineAdaptation/MinChipTarget", 1000.0).toDouble();
        maxChipTarget_ = settings_.value("OnlineAdaptation/MaxChipTarget", 5500.0).toDouble();
        minFlatObservation_ = settings_.value("OnlineAdaptation/MinFlatObservation", 500.0).toDouble();
        maxRobotSpeed_ = settings_.value("OnlineAdaptation/MaxRobotSpeed", 500.0).toDouble();
        flatObservationFrames_ = std::max(3, settings_.value("OnlineAdaptation/FlatObservationFrames", 12).toInt());
        chipStableFrames_ = std::max(2, settings_.value("OnlineAdaptation/ChipStableFrames", 3).toInt());
        chipStableTolerance_ = settings_.value("OnlineAdaptation/ChipStableTolerance", 80.0).toDouble();
        chipTimeoutFrames_ = std::max(20, settings_.value("OnlineAdaptation/ChipTimeoutFrames", 120).toInt());
        if (!std::isfinite(anomalyThreshold_) || anomalyThreshold_ <= 0 || anomalyThreshold_ >= 1) {
            anomalyThreshold_ = 0.12;
        }
        if (!std::isfinite(learningRate_)) {
            learningRate_ = 0.20;
        }
        learningRate_ = std::clamp(learningRate_, 0.0, 1.0);
        if (!std::isfinite(maxScaleStep_) || maxScaleStep_ <= 0 || maxScaleStep_ >= 1) {
            maxScaleStep_ = 0.04;
        }
        if (!std::isfinite(minFlatTarget_) || !std::isfinite(maxFlatTarget_) ||
            maxFlatTarget_ <= minFlatTarget_) {
            minFlatTarget_ = 1000.0;
            maxFlatTarget_ = 7000.0;
        }
        if (!std::isfinite(minChipTarget_) || !std::isfinite(maxChipTarget_) ||
            maxChipTarget_ <= minChipTarget_) {
            minChipTarget_ = 1000.0;
            maxChipTarget_ = 5500.0;
        }
        if (!std::isfinite(minFlatObservation_) || minFlatObservation_ <= 0) {
            minFlatObservation_ = 500.0;
        }
        if (!std::isfinite(maxRobotSpeed_) || maxRobotSpeed_ < 0) {
            maxRobotSpeed_ = 500.0;
        }
        if (!std::isfinite(chipStableTolerance_) || chipStableTolerance_ <= 0) {
            chipStableTolerance_ = 80.0;
        }
        settings_.sync();

        logPath_ = settings_.value("OnlineAdaptation/LogFile",
                                   "data/level_of_kick/online_adaptation.csv").toString();
        resolveLogPath();

        for (int robot = 0; robot < PARAM::ROBOTNUM; ++robot) {
            const QString section = QString("Robot%1/").arg(robot);
            for (int chip = 0; chip < 2; ++chip) {
                const QString mode = chip ? "CHIP" : "FLAT";
                auto& correction = corrections_[correctionIndex(robot, chip != 0)];
                correction.applied = safeScale(settings_.value(section + mode + "_SCALE", 1.0).toDouble());
                correction.proposed = safeScale(settings_.value(section + mode + "_PROPOSED_SCALE",
                                                                  correction.applied).toDouble());
            }
        }
        refreshRuntimeConfig();
    }

    double adjustTarget(int team, int robot, bool chip, double target)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        refreshRuntimeConfig();
        if (!runtimeAllowed(team) || robot < 0 || robot >= PARAM::ROBOTNUM ||
            !targetInRange(chip, target) || shadowMode_) {
            return target;
        }
        return std::clamp(target * corrections_[correctionIndex(robot, chip)].applied,
                          chip ? minChipTarget_ : minFlatTarget_,
                          chip ? maxChipTarget_ : maxFlatTarget_);
    }

    void recordCommand(int team, int robot, bool chip, double target,
                       double adjustedTarget, double sentField, bool clipped)
    {
        std::lock_guard<std::mutex> lock(mutex_);
        refreshRuntimeConfig();
        if (!runtimeAllowed(team) || robot < 0 || robot >= PARAM::ROBOTNUM) {
            return;
        }
        auto& command = pending_[trackIndex(team, robot)];
        command.valid = true;
        command.chip = chip;
        command.target = target;
        command.adjustedTarget = adjustedTarget;
        command.sentField = sentField;
        command.clipped = clipped;
        command.timestamp = QDateTime::currentMSecsSinceEpoch();
    }

    void updateKickStatus(int team, int robot, bool flat, bool chip)
    {
        if (robot < 0 || robot >= PARAM::ROBOTNUM || team < 0 || team >= PARAM::TEAMS) {
            return;
        }
        std::lock_guard<std::mutex> lock(mutex_);
        if (!runtimeAllowed(team)) {
            return;
        }

        auto& track = tracks_[trackIndex(team, robot)];
        if (!track.statusInitialized) {
            track.lastFlat = flat;
            track.lastChip = chip;
            track.statusInitialized = true;
            return;
        }
        const bool flatStarted = flat && !track.lastFlat;
        const bool chipStarted = chip && !track.lastChip;
        track.lastFlat = flat;
        track.lastChip = chip;
        if (!flatStarted && !chipStarted) {
            return;
        }
        track.statusEventPending = true;
        track.ambiguousModePending = false;
        track.statusCommandValid = false;
        auto& command = pending_[trackIndex(team, robot)];
        if (flatStarted && chipStarted) {
            track.ambiguousModePending = true;
            command.valid = false;
        } else {
            track.statusEventChip = chipStarted;
            track.statusCommand = command;
            track.statusCommandValid = command.valid;
            command.valid = false;
        }
    }

    void run()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        refreshRuntimeConfig();
        if (!enabled_ || isSimulation_ || isTestMode_) {
            return;
        }
        for (int team = 0; team < PARAM::TEAMS; ++team) {
            if (team != ourTeam_) {
                continue;
            }
            for (int robot = 0; robot < PARAM::ROBOTNUM; ++robot) {
                auto& track = tracks_[trackIndex(team, robot)];
                if (track.statusEventPending) {
                    track.statusEventPending = false;
                    if (track.ambiguousModePending) {
                        track.ambiguousModePending = false;
                        logRejected(team, robot, false, 0, 0, 0, "ambiguous_kick_mode");
                    } else if (!track.statusCommandValid) {
                        logRejected(team, robot, track.statusEventChip, 0, 0, 0,
                                    "kick_command_not_matched");
                    } else {
                        startObservation(team, robot, track.statusEventChip, track.statusCommand);
                    }
                    track.statusCommandValid = false;
                }
                if (!track.active) {
                    continue;
                }
                updateObservation(team, robot, track);
            }
        }
    }

private:
    struct PendingCommand {
        bool valid = false;
        bool chip = false;
        double target = 0;
        double adjustedTarget = 0;
        double sentField = 0;
        bool clipped = false;
        qint64 timestamp = 0;
    };

    struct Sample {
        double target = 0;
        double adjustedTarget = 0;
        double observed = 0;
        double sentField = 0;
        double error = 0;
        bool anomaly = false;
    };

    struct Correction {
        double applied = 1.0;
        double proposed = 1.0;
        std::vector<Sample> batch;
    };

    struct Track {
        bool statusInitialized = false;
        bool lastFlat = false;
        bool lastChip = false;
        bool statusEventPending = false;
        bool statusEventChip = false;
        bool ambiguousModePending = false;
        bool statusCommandValid = false;
        PendingCommand statusCommand;
        bool active = false;
        bool chip = false;
        bool flatPassConfirmed = false;
        int frames = 0;
        int stablePredictionFrames = 0;
        double target = 0;
        double adjustedTarget = 0;
        double sentField = 0;
        double maxVelocity = 0;
        CGeoPoint robotOrigin;
        CGeoPoint lastPrediction;
        bool hasLastPrediction = false;
    };

    static QString settingsPath()
    {
        const std::array<QString, 2> roots = {
            QDir::currentPath(), QCoreApplication::applicationDirPath()
        };
        for (const auto& root : roots) {
            QDir directory(root);
            for (int depth = 0; depth < 6; ++depth) {
                const QString directPath = directory.filePath("kick_adaptive.ini");
                if (QFileInfo::exists(directPath)) {
                    return directPath;
                }
                const QString zbinPath = directory.filePath("ZBin/kick_adaptive.ini");
                if (QFileInfo::exists(zbinPath)) {
                    return zbinPath;
                }
                if (!directory.cdUp()) {
                    break;
                }
            }
        }
        return QDir(QCoreApplication::applicationDirPath()).filePath("kick_adaptive.ini");
    }

    void resolveLogPath()
    {
        if (QDir::isAbsolutePath(logPath_)) {
            return;
        }
        if (QDir(QFileInfo(logPath_).path()).exists()) {
            return;
        }
        const QString zbinPath = QDir("ZBin").filePath(logPath_);
        if (QDir(QFileInfo(zbinPath).path()).exists()) {
            logPath_ = zbinPath;
            return;
        }
        logPath_ = QDir(QCoreApplication::applicationDirPath()).filePath(logPath_);
    }

    static int trackIndex(int team, int robot)
    {
        return team * PARAM::ROBOTNUM + robot;
    }

    static int correctionIndex(int robot, bool chip)
    {
        return robot * 2 + (chip ? 1 : 0);
    }

    bool runtimeAllowed(int team) const
    {
        return enabled_ && !isSimulation_ && !isTestMode_ && team == ourTeam_;
    }

    bool targetInRange(bool chip, double target) const
    {
        if (!std::isfinite(target)) {
            return false;
        }
        return target >= (chip ? minChipTarget_ : minFlatTarget_) &&
               target <= (chip ? maxChipTarget_ : maxFlatTarget_);
    }

    double safeScale(double scale) const
    {
        if (!std::isfinite(scale) || scale <= 0) {
            return 1.0;
        }
        return std::clamp(scale, minScale_, maxScale_);
    }

    void refreshRuntimeConfig()
    {
        bool isSimulation = false;
        bool isTestMode = false;
        bool isYellow = false;
        zpm->loadParam(isSimulation, "Alert/IsSimulation", false);
        zpm->loadParam(isTestMode, "ZAlert/IsTestMode", false);
        zpm->loadParam(isYellow, "ZAlert/IsYellow", false);

        const int ourTeam = isYellow ? PARAM::YELLOW : PARAM::BLUE;
        if (isSimulation != isSimulation_ || isTestMode != isTestMode_ || ourTeam != ourTeam_) {
            pending_.fill(PendingCommand{});
            tracks_.fill(Track{});
            for (auto& correction : corrections_) {
                correction.batch.clear();
            }
        }
        isSimulation_ = isSimulation;
        isTestMode_ = isTestMode;
        ourTeam_ = ourTeam;
    }

    void startObservation(int team, int robot, bool chip, const PendingCommand& command)
    {
        const qint64 now = QDateTime::currentMSecsSinceEpoch();
        if (command.chip != chip || now - command.timestamp > 1000) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "kick_command_not_matched");
            return;
        }
        if (command.clipped) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "transport_field_clipped");
            return;
        }
        if (!targetInRange(chip, command.target)) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "target_outside_calibrated_range");
            return;
        }

        const auto& vision = GlobalData::instance()->maintain[0];
        if (!vision.isBallValid) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "ball_position_unavailable");
            return;
        }
        const auto& kicker = vision.robot[team][robot];
        if (!kicker.valid) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "kicker_position_unavailable");
            return;
        }
        if (kicker.velocity.mod() > maxRobotSpeed_) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "kicker_moving");
            return;
        }
        const double ballDistance = std::hypot(vision.ball[0].pos.x() - kicker.pos.x(),
                                               vision.ball[0].pos.y() - kicker.pos.y());
        if (ballDistance > 450.0) {
            logRejected(team, robot, chip, command.target, command.adjustedTarget,
                        command.sentField, "ball_not_near_kicker");
            return;
        }

        auto& track = tracks_[trackIndex(team, robot)];
        track.active = true;
        track.chip = chip;
        track.flatPassConfirmed = false;
        track.frames = 0;
        track.stablePredictionFrames = 0;
        track.target = command.target;
        track.adjustedTarget = command.adjustedTarget;
        track.sentField = command.sentField;
        track.maxVelocity = 0;
        track.robotOrigin = kicker.pos;
        track.hasLastPrediction = false;
    }

    void updateObservation(int team, int robot, Track& track)
    {
        const auto& vision = GlobalData::instance()->maintain[0];
        ++track.frames;
        if (!track.chip) {
            if (vision.isBallValid) {
                track.flatPassConfirmed = track.flatPassConfirmed ||
                                          vision.ball[0].ball_state_machine == State::_flat_pass;
                if (track.frames >= 2) {
                    track.maxVelocity = std::max(track.maxVelocity, vision.ball[0].velocity.mod());
                }
            }
            if (track.frames >= flatObservationFrames_) {
                if (!track.flatPassConfirmed) {
                    finishRejected(team, robot, track, "flat_ball_path_not_confirmed");
                } else if (track.maxVelocity < minFlatObservation_) {
                    finishRejected(team, robot, track, "flat_speed_unreliable");
                } else {
                    finishObservation(team, robot, track, track.maxVelocity);
                }
            }
            return;
        }

        if (vision.isBallValid && vision.ball[0].ball_state_machine == State::_chip_pass) {
            const CGeoPoint prediction = vision.ball[0].best_predict_pos;
            if (std::fabs(prediction.x()) < 6000 && std::fabs(prediction.y()) < 4500) {
                if (track.hasLastPrediction &&
                    std::hypot(prediction.x() - track.lastPrediction.x(),
                               prediction.y() - track.lastPrediction.y()) <= chipStableTolerance_) {
                    ++track.stablePredictionFrames;
                } else {
                    track.stablePredictionFrames = 1;
                }
                track.lastPrediction = prediction;
                track.hasLastPrediction = true;
                if (track.stablePredictionFrames >= chipStableFrames_) {
                    const double landingDistance = std::hypot(prediction.x() - track.robotOrigin.x(),
                                                              prediction.y() - track.robotOrigin.y());
                    finishObservation(team, robot, track, landingDistance);
                    return;
                }
            }
        }
        if (track.frames >= chipTimeoutFrames_) {
            finishRejected(team, robot, track, "chip_landing_unreliable");
        }
    }

    void finishRejected(int team, int robot, Track& track, const QString& reason)
    {
        logRejected(team, robot, track.chip, track.target, track.adjustedTarget,
                    track.sentField, reason);
        track.active = false;
    }

    void finishObservation(int team, int robot, Track& track, double observed)
    {
        const bool chip = track.chip;
        const double target = track.target;
        if (!std::isfinite(observed) || observed <= 0 || (chip && observed > 8000)) {
            finishRejected(team, robot, track, "observation_out_of_range");
            return;
        }

        const double error = std::log(observed / target);
        if (!std::isfinite(error)) {
            finishRejected(team, robot, track, "non_finite_error");
            return;
        }
        const bool anomaly = std::fabs(observed - target) / target > anomalyThreshold_;
        auto& correction = corrections_[correctionIndex(robot, chip)];
        correction.batch.push_back({target, track.adjustedTarget, observed, track.sentField,
                                    error, anomaly});
        logSample(team, robot, chip, correction.batch.back(),
                  static_cast<int>(correction.batch.size()), "pending", QString());
        track.active = false;

        if (static_cast<int>(correction.batch.size()) < windowSize_) {
            return;
        }

        int anomalyCount = 0;
        std::vector<double> anomalyErrors;
        for (const auto& sample : correction.batch) {
            if (sample.anomaly) {
                ++anomalyCount;
                anomalyErrors.push_back(sample.error);
            }
        }
        const double oldScale = shadowMode_ ? correction.proposed : correction.applied;
        double nextScale = oldScale;
        QString decision = "hold";
        if (anomalyCount >= anomaliesRequired_) {
            std::sort(anomalyErrors.begin(), anomalyErrors.end());
            const auto middle = anomalyErrors.size() / 2;
            const double medianError = anomalyErrors.size() % 2 == 0
                                           ? (anomalyErrors[middle - 1] + anomalyErrors[middle]) / 2.0
                                           : anomalyErrors[middle];
            const double updateFactor = std::clamp(std::exp(-learningRate_ * medianError),
                                                   1.0 - maxScaleStep_, 1.0 + maxScaleStep_);
            nextScale = std::clamp(oldScale * updateFactor,
                                   minScale_, maxScale_);
            if (shadowMode_) {
                correction.proposed = nextScale;
                decision = "shadow_proposal";
            } else {
                correction.applied = nextScale;
                correction.proposed = nextScale;
                decision = "applied";
            }
            persistScale(robot, chip, correction);
        }
        logBatchDecision(team, robot, chip, anomalyCount,
                         static_cast<int>(correction.batch.size()), oldScale, nextScale, decision);
        correction.batch.clear();
    }

    void persistScale(int robot, bool chip, const Correction& correction)
    {
        const QString section = QString("Robot%1/").arg(robot);
        const QString mode = chip ? "CHIP" : "FLAT";
        settings_.setValue(section + mode + "_SCALE", correction.applied);
        settings_.setValue(section + mode + "_PROPOSED_SCALE", correction.proposed);
        settings_.sync();
    }

    void ensureLog()
    {
        const QFileInfo fileInfo(logPath_);
        QDir().mkpath(fileInfo.absolutePath());
        const bool needsHeader = !fileInfo.exists() || fileInfo.size() == 0;
        std::ofstream output(logPath_.toStdString(), std::ios::app);
        if (needsHeader && output.is_open()) {
            output << "event,timestamp,team,robot,mode,target,adjusted_target,observed,log_ratio,anomaly,"
                      "applied_scale,proposed_scale,shadow,batch_size,anomaly_count,decision,reason,sent_field\n";
        }
    }

    void logRow(const QString& event, int team, int robot, bool chip, double target,
                double adjustedTarget, double observed, double error, bool anomaly,
                int batchSize, int anomalyCount, const QString& decision, const QString& reason,
                double sentField)
    {
        ensureLog();
        const auto& correction = corrections_[correctionIndex(robot, chip)];
        std::ofstream output(logPath_.toStdString(), std::ios::app);
        if (!output.is_open()) {
            return;
        }
        output << event.toStdString() << ','
               << QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs).toStdString() << ','
               << team << ',' << robot << ',' << (chip ? "chip" : "flat") << ','
               << std::setprecision(10) << target << ',' << adjustedTarget << ',' << observed << ','
               << error << ',' << (anomaly ? 1 : 0) << ',' << correction.applied << ','
               << correction.proposed << ',' << (shadowMode_ ? 1 : 0) << ','
               << batchSize << ',' << anomalyCount << ',' << decision.toStdString() << ','
               << reason.toStdString() << ',' << sentField << '\n';
    }

    void logRejected(int team, int robot, bool chip, double target,
                     double adjustedTarget, double sentField, const QString& reason)
    {
        if (robot < 0 || robot >= PARAM::ROBOTNUM) {
            return;
        }
        logRow("rejected", team, robot, chip, target, adjustedTarget, 0, 0, false,
               0, 0, "discarded", reason, sentField);
    }

    void logSample(int team, int robot, bool chip, const Sample& sample,
                   int batchSize, const QString& decision, const QString& reason)
    {
        logRow("sample", team, robot, chip, sample.target, sample.adjustedTarget,
               sample.observed, sample.error, sample.anomaly, batchSize, 0,
               decision, reason, sample.sentField);
    }

    void logBatchDecision(int team, int robot, bool chip, int anomalyCount,
                          int batchSize, double oldScale, double nextScale,
                          const QString& decision)
    {
        const QString scales = QString("old_scale=%1;next_scale=%2")
                                   .arg(oldScale, 0, 'f', 6)
                                   .arg(nextScale, 0, 'f', 6);
        logRow("batch", team, robot, chip, 0, 0, 0, 0, false,
               batchSize, anomalyCount, decision, scales, 0);
    }

    mutable std::mutex mutex_;
    QSettings settings_;
    std::array<PendingCommand, PARAM::TEAMS * PARAM::ROBOTNUM> pending_;
    std::array<Track, PARAM::TEAMS * PARAM::ROBOTNUM> tracks_;
    std::array<Correction, PARAM::ROBOTNUM * 2> corrections_;
    QString logPath_;
    bool enabled_ = false;
    bool shadowMode_ = true;
    bool isSimulation_ = false;
    bool isTestMode_ = false;
    int ourTeam_ = 0;
    int windowSize_ = 5;
    int anomaliesRequired_ = 3;
    int flatObservationFrames_ = 12;
    int chipStableFrames_ = 3;
    int chipTimeoutFrames_ = 120;
    double anomalyThreshold_ = 0.12;
    double learningRate_ = 0.20;
    double maxScaleStep_ = 0.04;
    double minScale_ = 0.90;
    double maxScale_ = 1.10;
    double minFlatTarget_ = 1000.0;
    double maxFlatTarget_ = 7000.0;
    double minChipTarget_ = 1000.0;
    double maxChipTarget_ = 5500.0;
    double minFlatObservation_ = 500.0;
    double maxRobotSpeed_ = 500.0;
    double chipStableTolerance_ = 80.0;
};

CAutoShootFit::CAutoShootFit()
{
    zpm->loadParam(_isrun,"ZAutoFit/isrun",false);
    zpm->loadParam(flatparamtest, "ZAutoFit/flatparamtest", false);
    zpm->loadParam(chipparamtest, "ZAutoFit/chipparamtest", false);
    zpm->loadParam(send, "ZAutoFit/send", false);
    zpm->loadParam(sendAll, "ZAutoFit/sendAll", false);
    zpm->loadParam(team, "ZAutoFit/team", 0);
    zpm->loadParam(id, "ZAutoFit/id", 0);
    zpm->loadParam(online_fit, "ZAutoFit/online_fit", false);
    zpm->loadParam(online_collect, "ZAutoFit/online_collect", false);
    kickAdaptation = std::make_unique<KickAdaptation>();
    chip_oldvel = -1.0;
    my_maxvel = -1.0;
    my_oldid = -1;
    sendSocket.setSocketOption(QAbstractSocket::MulticastTtlOption, 1);
}

CAutoShootFit::~CAutoShootFit() {
    sendSocket.disconnectFromHost();
    receiveSocket.disconnectFromHost();
}

void CAutoShootFit::run() {
    if (kickAdaptation) {
        kickAdaptation->run();
    }
    if (flatparamtest && !chipparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("FlatPARAMTEST is running").toLatin1(),COLOR_RED,300,200);
        flatParamTest();
    }
    else if (chipparamtest && !flatparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,1000),QString("ChipPARAMTEST is running").toLatin1(),COLOR_RED,300,200);
        chipParamTest();
    }
    else if (flatparamtest && chipparamtest) {
        GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("Flip222Chip").toLatin1(),COLOR_RED);
    }
    // if(true == online_collect){
    //     flatParamTest();
    //     chipParamTest();
    // }
}

double CAutoShootFit::adjustKickTarget(int team, int robot, bool chip, double target) {
    return kickAdaptation ? kickAdaptation->adjustTarget(team, robot, chip, target) : target;
}

void CAutoShootFit::recordKickCommand(int team, int robot, bool chip, double target,
                                      double adjustedTarget, double sentField, bool clipped) {
    if (kickAdaptation) {
        kickAdaptation->recordCommand(team, robot, chip, target, adjustedTarget, sentField, clipped);
    }
}

void CAutoShootFit::getKickStatus(int team, int robot, bool flat, bool chip) {
    if (flat || chip) {
        getKickerMes(team, robot, chip);
    }
    if (kickAdaptation) {
        kickAdaptation->updateKickStatus(team, robot, flat, chip);
    }
}

void CAutoShootFit::reset() {
    isWaiting = true;
    isGettingVel = false;
    isGettingDist = false;
    // power = -1;
    cycle_cnt = 0;
    kicker_team = -1;
    i = -1;
    time_after_kick = 100;
    vel = 0;
}

void CAutoShootFit::flatParamTest() {
    //power才是那个分档的数，sendpower是那个7000的
    if(!isWaiting && GlobalData::instance()->robotInformation[kicker_team][i].flat) {
        isGettingVel = true;
        isWaiting = false;
        time_after_kick = 0;
    }
    if (isGettingVel) {
        if(time_after_kick > 4){
            if(GlobalData::instance()->maintain[0].ball->velocity.mod() > vel)
                vel = GlobalData::instance()->maintain[0].ball->velocity.mod();
            else{
                recordFlatData(i, power, send_power);
                reset();
            }
        }
        else{
            time_after_kick++;
        }
        // if(time_after_kick>6.1 and time_after_kick<11.9){
        //     vel += GlobalData::instance()->maintain[0].ball->velocity.mod();
        //     time_after_kick++;
        // }
        // else if(time_after_kick>11.1){
        //     vel = vel/5;
        //     recordFlatData(i, power, send_power);//send power:0-7000,power 0-127
        //     if(true == online_fit){
        //         BayesShootFit(i, vel, power,1);
        //     }
        //     reset();
        // }
        // else{
        //     time_after_kick++;
        // }
        // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("time_after_kick:%1").arg(time_after_kick).toLatin1(),COLOR_RED);
        // double vel = recordFlatData(i, power, send_power);
        // if (vel > 0) { reset(); }
    }
}

void CAutoShootFit::chipParamTest() {
    if (!isWaiting && GlobalData::instance()->robotInformation[kicker_team][i].chip) {
        isGettingDist = true;
        isWaiting = false;
        const OriginMessage &robot_vision = GlobalData::instance()->processRobot[0];
        chip_robot_pos = robot_vision.robot[kicker_team][i].pos;
    }
    if (isGettingDist) {
        double dist = recordChipData(i, power, send_power);
        if (dist > 0) { reset(); } // reset会导致输出数据减少
    }
}

void CAutoShootFit::getKickerMes(int t, int n, bool m) {
    kicker_team = t;
    i = n;
    mode = m;
    isWaiting = false;
}

void CAutoShootFit::getKickPower(int p, double sp) {
    power = p;
    send_power = sp;
    // GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3000),QString("FlatPARAMTEST is running  1111111").toLatin1(),COLOR_GREEN);
}

double CAutoShootFit::recordFlatData(int id, int now_power, double send_power) {
    std::ofstream ratio_file("data/level_of_kick/data_online.txt", std::ios::app);
    double my_vel = GlobalData::instance()->maintain[0].ball->velocity.mod();
    if (my_maxvel < my_vel) {
        my_maxvel = my_vel;
    }
    if (my_oldid != id) {
        my_oldid = id;
        my_maxvel = -1.0;
    }
    if(ratio_file.is_open()) {
        bool isNew;
        ZSS::ZParamManager::instance()->loadParam(isNew,QString::fromStdString(fmt::format("RobotVersion/{:02d}_New?",id)));
        // file:write(string.format("%d",(power())())," ",average_ballvel," ",real_kicker, " " , 1, "\n")
        ratio_file << send_power <<" "<< my_vel << " " << id << " " << (isNew ? 1 : 0) << std::endl;
        ratio_file.close();
    }
    // qDebug() << "Flat " << id << " " << my_vel << " " << my_maxvel  << " " << send_power;
    return my_vel;
}

double CAutoShootFit::recordChipData(int id, int now_power, double send_power) {
    double dist = -1.0;
    CGeoPoint ball_pos = GlobalData::instance()->maintain[0].ball[0].pos;
    CGeoPoint car_pos = GlobalData::instance()->maintain[0].robot[kicker_team][id].pos;
    if(GlobalData::instance()->maintain[0].ball->ball_state_machine == 10 && -6000 < GlobalData::instance()->maintain[0].ball->best_predict_pos.x()
                && GlobalData::instance()->maintain[0].ball->best_predict_pos.x() < 6000){
        dist = (GlobalData::instance()->maintain[0].ball->best_predict_pos - chip_robot_pos).mod();
        std::ofstream ratio_file("data/level_of_kick/data_chip.txt", std::ios::app);
        if(ratio_file.is_open()) {
            bool isNew;
            ZSS::ZParamManager::instance()->loadParam(isNew,QString::fromStdString(fmt::format("RobotVersion/{:02d}_New?",id)));
            // file:write(string.format("%d",(power())())," ",average_ballvel," ",real_kicker, " " , 1, "\n")
            ratio_file << send_power <<" "<< dist << " " << id << " " << (isNew ? 1 : 0) << std::endl;
            ratio_file.close();
        }
    }
    return dist;
    // double my_dist = dist;
    // double ball_vel = GlobalData::instance()->maintain[0].ball[0].velocity.mod();
    // std::ofstream ratio_file("data/ChipData_one.txt", std::ios::app);
    // if(ratio_file.is_open()) {
    //     ratio_file << " " << id << " " << ball_vel << " " << my_dist << " " << now_power << " " << send_power << " " << ball_pos.x() << " " << ball_pos.y() << " " << car_pos.x() << " " << car_pos.y() << std::endl;
    //     ratio_file.close();
    // }
    // qDebug() << "Chip " << id << " " << ball_vel << " " << my_dist << " " << now_power << " " << send_power << " " << ball_pos.x() << " " << ball_pos.y() << " " << car_pos.x() << " " << car_pos.y();
    // return my_dist;
}

void CAutoShootFit::BayesShootFit(int id,double vel,int power, bool if_flat){//1 flat, 0 chip
    double a0, b0, c0;
    double min_power, max_power;
    QString key = "";
    QSettings *read_ini = new QSettings("kickparam_test.ini", QSettings::IniFormat);
    key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    a0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    b0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    c0 = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_MIN").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    min_power = read_ini->value(key).toDouble();
    key = QString("Robot%1/%2_MAX").arg(id).arg(if_flat ? "FLAT" : "CHIP");
    max_power = read_ini->value(key).toDouble();
    std::ofstream ratio_file("data/bayes.txt", std::ios::app);
    GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3200),QString("a,b,c:%1,%2,%3").arg(a0).arg(b0).arg(c0).toLatin1(),COLOR_RED);
    ratio_file << "a0 " << a0 << "b0 " << b0 << "c0 " <<c0<<std::endl;
    //used for test, because fendang is not in simulation
//    vel = 6000;
//    power = a0*1.1*vel*vel+b0*1.1*vel+c0*1.1;
    //
    ratio_file << "vel " << vel << "power " << power <<std::endl;
    double a_new, b_new, c_new;
    //x: 0-7000,y:0-127
    Eigen::Matrix<double, 3, 1> h;//h = (a,b,c)
    Eigen::Matrix<double, 3, 3> H;
    Eigen::Matrix<double, 3, 1> b;
    // Eigen::Matrix<double, 3, 3> H_test;
    //e:xi's invariance, a,b,c:their parameters
    //目前的方差设置方法，虽然直觉上是比较由可解释性的，但是在实际操作中，会让不同车的调节显著不同，所以换为关系式的。
    //我个人认为c的变化比前边两个剧烈，所以给的方差大一些
    double sigma_a2 = pow(a0*0.5,2);
    double sigma_b2 = pow(b0*0.5,2);
    double sigma_c2 = pow(c0*2,2);
    double sigma_e2 = pow(vel/30,2);
    double xi = vel;
    double yi = power; 
    // H<<pow(xi,4)/sigma_e2+1/sigma_a2  <<  pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2
    //  <<pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2+1/sigma_b2  <<  xi/sigma_e2
    //  <<pow(xi,2)/sigma_e2  <<  xi/sigma_e2                    <<  (1/sigma_e2+1/sigma_c2);
    H<<pow(xi,4)/sigma_e2+1/sigma_a2  ,  pow(xi,3)/sigma_e2  ,  pow(xi,2)/sigma_e2
     ,pow(xi,3)/sigma_e2  ,  pow(xi,2)/sigma_e2+1/sigma_b2   ,  xi/sigma_e2
     ,pow(xi,2)/sigma_e2  ,  xi/sigma_e2                     ,  (1/sigma_e2+1/sigma_c2);
    b<<-2*(pow(xi,2)*yi/sigma_e2+a0/sigma_a2)
     ,-2*(xi*yi/sigma_e2 + b0/sigma_b2)
     ,-2*(yi/sigma_e2+c0/sigma_c2);
    h = -0.5*H.inverse()*b;
    a_new = h(0,0);
    b_new = h(1,0);
    c_new = h(2,0);
    // H_test<<1  , 0  ,  0
    //  ,0  , 1   ,  0
    //  ,0  ,  0      , 0;
    Eigen::LLT<Eigen::MatrixXd> lltOfA(H); // compute the Cholesky decomposition of A 
    if(lltOfA.info() == Eigen::NumericalIssue) 
    { 
        ratio_file << "Possibly non semi-positive definitie matrix!"<<std::endl;
        ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
    }
    else if( abs(a_new-a0)>abs(0.3*a0) or abs(b_new-b0)>abs(0.3*b0) or abs(c_new-c0)>abs(0.3*c0)) {
        ratio_file << "too large change!"<<std::endl;
        ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
    }  
    else{
        if(online_fit)
        {
            ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl;
            key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, a_new);
            key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, b_new);
            key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
            read_ini->setValue(key, c_new);
        }
        }
}
// void CAutoShootFit::BayesShootFit(int id,double vel[3],int power[3], bool if_flat){//1 flat, 0 chip
//     double a0, b0, c0;
//     double min_power, max_power;
//     QString key = "";
//     QSettings *read_ini = new QSettings("kickparam_test.ini", QSettings::IniFormat);
//     key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     a0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     b0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     c0 = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_MIN").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     min_power = read_ini->value(key).toDouble();
//     key = QString("Robot%1/%2_MAX").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//     max_power = read_ini->value(key).toDouble();
//     std::ofstream ratio_file("data/bayes.txt", std::ios::app);
//     GDebugEngine::instance()->gui_debug_msg(CGeoPoint(-2000,3200),QString("a,b,c:%1,%2,%3").arg(a0).arg(b0).arg(c0).toLatin1(),COLOR_RED);
//     ratio_file << "a0 " << a0 << "b0 " << b0 << "c0 " <<c0<<std::endl;
//     //used for test, because fendang is not in simulation
//     vel_batch[0] = 6000;
//     vel_batch[1] = vel_batch[0];
//     vel_batch[2] = vel_batch[0];
//     power_batch[0] = a0*1*vel[0]*vel[0]+b0*1*vel[0]+c0*1;
//     power_batch[1] = power_batch[0];
//     power_batch[2] = power_batch[0];
//     //
//     ratio_file << "vel " << vel << "power " << power <<std::endl;
//     double a_new, b_new, c_new;
//     //x: 0-7000,y:0-127
//     Eigen::Matrix<double, 3, 1> h;//h = (a,b,c)
//     Eigen::Matrix<double, 3, 3> H;
//     Eigen::Matrix<double, 3, 1> b;
//     // Eigen::Matrix<double, 3, 3> H_test;
//     double xi_sigma = vel[0]+vel[1]+vel[2];
//     double xi_pow2_sigma = pow(vel[0],2)+pow(vel[1],2)+pow(vel[2],2);
//     double xi_pow3_sigma = pow(vel[0],3)+pow(vel[1],3)+pow(vel[2],3);
//     double xi_pow4_sigma = pow(vel[0],4)+pow(vel[1],4)+pow(vel[2],4);
//     double yi_sigma = power[0]+power[1]+power[2]; 
//     //e:xi's invariance, a,b,c:their parameters
//     //目前的方差设置方法，虽然直觉上是比较由可解释性的，但是在实际操作中，会让不同车的调节显著不同，所以换为关系式的。
//     //我个人认为c的变化比前边两个剧烈，所以给的方差大一些
//     double sigma_a2 = pow(a0*0.5,2);
//     double sigma_b2 = pow(b0*0.5,2);
//     double sigma_c2 = pow(c0*2,2);
//     double sigma_e2 = pow(xi_sigma/90,2);
//     // H<<pow(xi,4)/sigma_e2+1/sigma_a2  <<  pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2
//     //  <<pow(xi,3)/sigma_e2  <<  pow(xi,2)/sigma_e2+1/sigma_b2  <<  xi/sigma_e2
//     //  <<pow(xi,2)/sigma_e2  <<  xi/sigma_e2                    <<  (1/sigma_e2+1/sigma_c2);
//     H<<xi_pow4_sigma/sigma_e2+1/sigma_a2  ,  xi_pow3_sigma/sigma_e2  ,  xi_pow2_sigma/sigma_e2
//      ,xi_pow3_sigma/sigma_e2  ,  xi_pow2_sigma/sigma_e2+1/sigma_b2   ,  xi_sigma/sigma_e2
//      ,xi_pow2_sigma/sigma_e2  ,  xi_sigma/sigma_e2                     ,  (3/sigma_e2+1/sigma_c2);
//     b<<-2*(xi_pow2_sigma*yi_sigma/sigma_e2+a0/sigma_a2)
//      ,-2*(xi_sigma*yi_sigma/sigma_e2 + b0/sigma_b2)
//      ,-2*(yi_sigma/sigma_e2+c0/sigma_c2);
//     h = -0.5*H.inverse()*b;
//     a_new = h(0,0);
//     b_new = h(1,0);
//     c_new = h(2,0);
//     // H_test<<1  , 0  ,  0
//     //  ,0  , 1   ,  0
//     //  ,0  ,  0      , 0;
//     Eigen::LLT<Eigen::MatrixXd> lltOfA(H); // compute the Cholesky decomposition of A 
//     if(lltOfA.info() == Eigen::NumericalIssue) 
//     { 
//         ratio_file << "Possibly non semi-positive definitie matrix!"<<std::endl;
//         ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
//     }
//     else if( abs(a_new-a0)>abs(0.1*a0) or abs(b_new-b0)>abs(0.1*b0) or abs(c_new-c0)>abs(0.1*c0)) {
//         ratio_file << "too large change!"<<std::endl;
//         ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl; 
//     }  
//     else{
//         if(online_fit)
//         {
//             ratio_file << "a_new " << a_new  << "b_new " << b_new  << "c_new " <<c_new<<std::endl;
//             key = QString("Robot%1/%2_A").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, a_new);
//             key = QString("Robot%1/%2_B").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, b_new);
//             key = QString("Robot%1/%2_C").arg(id).arg(if_flat ? "FLAT" : "CHIP");
//             read_ini->setValue(key, c_new);
//         }
//         }
// }
