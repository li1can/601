#include <iostream>
#include <vector>
#include <memory>
#include <filesystem>
#include <chrono>
#include <cmath>
#include <algorithm>
#include <opencv2/core/utils/logger.hpp>
#include "../include/MapManager.h"
#include "../include/RRTPlanner.h"
#include "../include/Visualizer.h"
#include "../include/Plane.h"

using namespace std;

enum class InterceptionStatus {
    ONGOING,
    SUCCESS,
    FAILED_TOO_FAR,
    FAILED_TIMEOUT,
    FAILED_SPEED_DISADVANTAGE
};

long long getCurrentTimeMs() {
    auto now = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();
}

string getStatusString(InterceptionStatus status) {
    switch (status) {
        case InterceptionStatus::ONGOING: return "ONGOING";
        case InterceptionStatus::SUCCESS: return "SUCCESS";
        case InterceptionStatus::FAILED_TOO_FAR: return "FAILED_TOO_FAR";
        case InterceptionStatus::FAILED_TIMEOUT: return "FAILED_TIMEOUT";
        case InterceptionStatus::FAILED_SPEED_DISADVANTAGE: return "FAILED_SPEED_DISADVANTAGE";
        default: return "UNKNOWN";
    }
}

int main(int argc, char** argv) {
    cv::utils::logging::setLogLevel(cv::utils::logging::LOG_LEVEL_ERROR);
    srand((unsigned int)time(nullptr));

    bool headless = false;
    std::string recordDir = "";
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--headless") headless = true;
        if (arg.rfind("--record-dir=", 0) == 0) recordDir = arg.substr(13);
    }
    if (headless && !recordDir.empty()) {
        try { std::filesystem::create_directories(recordDir); } catch (...) {}
    }

    MapManager mapMgr;
    mapMgr.initDefaultObstacles();
    Visualizer viz(headless, recordDir);

    const int N_FRIEND = 3;
    const int N_ENEMY = 3;
    const double interceptDistance = 8.0;
    const double timeoutSec = 60.0;

    std::vector<std::unique_ptr<Plane>> friendFighters;
    friendFighters.reserve(N_FRIEND);

    ColorRGB friendColors[3] = { ColorRGB(0,255,255), ColorRGB(0,200,200), ColorRGB(0,150,150) };
    RRTNode friendStarts[3] = { RRTNode::create(20,20,20), RRTNode::create(20,40,25), RRTNode::create(40,20,25) };

    for (int i = 0; i < N_FRIEND; ++i) {
        PlaneProfile p;
        p.name = "Interceptor_" + std::to_string(i+1);
        p.maxSpeed = 30.0;
        p.maxTurnAngle = 60.0;
        p.radarRadius = 40.0;
        p.bodySize = 3;
        p.color = friendColors[i];
        p.start = friendStarts[i];
        p.maxRollAngle = 60.0;
        p.maxPitchAngle = 30.0;
        p.maxRollRate = 30.0;
        p.maxPitchRate = 15.0;
        p.maxYawRate = 20.0;
        p.maxNy = 6.0;
        p.maxNz = 8.0;
        p.maxClimbAngle = 25.0;
        p.visualRange = 60.0;
        friendFighters.emplace_back(std::make_unique<Plane>(p, &mapMgr));
    }

    PlaneProfile uavProfile;
    uavProfile.name = "UAV";
    uavProfile.maxSpeed = 15.0;
    uavProfile.maxTurnAngle = 60.0;
    uavProfile.radarRadius = 60.0;
    uavProfile.bodySize = 2;
    uavProfile.color = ColorRGB(255, 255, 0);
    uavProfile.start = RRTNode::create(30, 30, 30);
    uavProfile.visualRange = 80.0;
    UAVPlane uav(uavProfile, &mapMgr, RRTNode::create(50, 50, 40), 15.0);

    PlaneProfile reconProfile;
    reconProfile.name = "Recon";
    reconProfile.maxSpeed = 20.0;
    reconProfile.maxTurnAngle = 60.0;
    reconProfile.radarRadius = 80.0;
    reconProfile.bodySize = 2;
    reconProfile.color = ColorRGB(255, 0, 255);
    reconProfile.start = RRTNode::create(35, 35, 35);
    reconProfile.visualRange = 100.0;
    ReconPlane recon(reconProfile, &mapMgr);

    std::vector<std::unique_ptr<EnemyPlane>> enemies;
    enemies.reserve(N_ENEMY);
    ColorRGB enemyColors[3] = { ColorRGB(255,0,0), ColorRGB(255,60,60), ColorRGB(255,120,120) };
    RRTNode enemyStarts[3] = { RRTNode::create(130,130,130), RRTNode::create(120,120,110), RRTNode::create(110,140,120) };
    for (int i = 0; i < N_ENEMY; ++i) {
        EnemyProfile e;
        e.name = "Enemy_" + std::to_string(i+1);
        e.maxSpeed = 12.0;
        e.maxTurnAngle = 45.0;
        e.radarRadius = 30.0;
        e.bodySize = 3;
        e.color = enemyColors[i];
        e.start = enemyStarts[i];
        e.aiLevel = EnemyAILevel::EASY;
        e.maxRollAngle = 45.0;
        e.maxPitchAngle = 25.0;
        e.maxRollRate = 20.0;
        e.maxPitchRate = 10.0;
        e.maxYawRate = 15.0;
        e.maxNy = 5.0;
        e.maxNz = 6.0;
        e.maxClimbAngle = 20.0;
        e.visualRange = 40.0;
        enemies.emplace_back(std::make_unique<EnemyPlane>(e, &mapMgr, nullptr));
    }

    std::vector<RRTNode> enemyBaseTargets = {
        RRTNode::create(120,120,80),
        RRTNode::create(110,130,70),
        RRTNode::create(130,110,90)
    };

    auto visualInflMap = mapMgr.createInflatedMap(3);
    std::vector<EnemyPlane*> enemiesList;
    enemiesList.reserve(N_ENEMY);
    for (auto& ep : enemies) enemiesList.push_back(ep.get());

    long long lastTick = getCurrentTimeMs();
    long long startTick = lastTick;
    long long lastOutputTick = 0; // 用于控制0.1s输出

    InterceptionStatus status = InterceptionStatus::ONGOING;
    int frameCount = 0;
    std::vector<bool> enemyAlive(N_ENEMY, true);
    int enemiesLeft = N_ENEMY;
    std::vector<bool> friendSucceeded(N_FRIEND, false);
    int friendsSucceeded = 0;

    cout << "========================================" << endl;
    cout << "INTERCEPTION SIMULATION STARTED" << endl;
    cout << "========================================" << endl;
    cout << "Friend Fighters: " << N_FRIEND << " | Enemies: " << N_ENEMY << endl;
    cout << "Success Distance: < " << interceptDistance << " m" << endl;
    cout << "Timeout: " << timeoutSec << " s" << endl;
    cout << "========================================" << endl;

    while (status == InterceptionStatus::ONGOING) {
        frameCount++;
        long long currentTick = getCurrentTimeMs();
        double deltaTime = (currentTick - lastTick) * 0.001;
        
        // 强制每0.1s执行一次核心逻辑
        if (deltaTime < 0.1) {
            viz.show(1);
            continue;
        }
        lastTick = currentTick;

        if (deltaTime > 0.15) deltaTime = 0.1; // 防止步长过大
        double timeSec = (currentTick - startTick) * 0.001;

        // 模拟调接口获取位置数据 (2 Lat, 3 Lon, 4 H)
        auto getAirplaneStateFromInterface = [&](int id) {
            std::vector<double> state(10, 0.0);
            state[0] = id;
            RRTNode cur = friendFighters[id-1]->getCurrentPos();
            state[1] = cur.lat;
            state[2] = cur.lon;
            state[3] = cur.alt;
            return state;
        };

        // 模拟雷达探测接口 (1:Target_ID, 3:高度角, 4:方位角, 5:距离, 9:探测结果, 10:Self_ID)
        auto getRadarAirplaneDetectResult = [&](int selfId) {
            std::vector<std::vector<double>> results;
            RRTNode selfPos = friendFighters[selfId - 1]->getCurrentPos();

            for (int i = 0; i < N_ENEMY; ++i) {
                if (!enemyAlive[i]) continue;
                
                // 这里为了模拟，先计算出真实的敌机位置（地面真值模拟）
                double trueLat = 100 + 25 * cos(timeSec * 0.2 + i);
                double trueLon = 100 + 25 * sin(timeSec * 0.25 + i * 0.5);
                double trueAlt = 80 + 10 * sin(timeSec * 0.3 + i);

                double dLat = trueLat - selfPos.lat;
                double dLon = trueLon - selfPos.lon;
                double dAlt = trueAlt - selfPos.alt;
                double dist = sqrt(dLat * dLat + dLon * dLon + dAlt * dAlt);

                // 只有在雷达范围内的才返回探测结果
                if (dist < friendFighters[selfId - 1]->getProfile().radarRadius) {
                    std::vector<double> data(11, 0.0);
                    data[1] = i + 1; // Target_ID
                    data[3] = atan2(dAlt, sqrt(dLat * dLat + dLon * dLon)) * 180.0 / M_PI; // 高度角
                    data[4] = atan2(dLon, dLat) * 180.0 / M_PI; // 方位角
                    data[5] = dist; // 距离
                    data[9] = 1.0;  // 探测结果有效
                    data[10] = selfId; // Self_ID
                    results.push_back(data);
                }
            }
            return results;
        };

        // 每0.1s输出一下位置信息
        for (int i = 0; i < N_FRIEND; ++i) {
            auto state = getAirplaneStateFromInterface(i + 1);
            printf("[0.1s Output] Plane %d | Lat: %.4f, Lon: %.4f, Alt: %.2f\n", 
                   (int)state[0], state[1], state[2], state[3]);
        }

        // 使用雷达接口更新敌机位置
        for (int fi = 0; fi < N_FRIEND; ++fi) {
            auto radarResults = getRadarAirplaneDetectResult(fi + 1);
            for (const auto& res : radarResults) {
                int targetId = (int)res[1];
                if (res[9] > 0.5) { // 探测结果有效
                    double elevation = res[3] * M_PI / 180.0;
                    double azimuth = res[4] * M_PI / 180.0;
                    double dist = res[5];
                    
                    RRTNode selfPos = friendFighters[fi]->getCurrentPos();
                    RRTNode enemyTargetPos;
                    // 球坐标转经纬高相对位移
                    double dLat = dist * cos(elevation) * cos(azimuth);
                    double dLon = dist * cos(elevation) * sin(azimuth);
                    double dAlt = dist * sin(elevation);

                    enemyTargetPos.lat = selfPos.lat + dLat;
                    enemyTargetPos.lon = selfPos.lon + dLon;
                    enemyTargetPos.alt = selfPos.alt + dAlt;

                    // 更新对应的敌机对象
                    enemies[targetId - 1]->update(deltaTime, enemyTargetPos);
                }
            }
        }

        enemiesList.clear();
        for (int i = 0; i < N_ENEMY; ++i) if (enemyAlive[i]) enemiesList.push_back(enemies[i].get());

        std::vector<int> assignment(N_FRIEND, -1);
        std::vector<bool> enemyTaken(N_ENEMY, false);
        for (int fi = 0; fi < N_FRIEND; ++fi) {
            if (friendSucceeded[fi]) continue;
            double bestDist = 1e9;
            int bestEj = -1;
            RRTNode fpos = friendFighters[fi]->getCurrentPos();
            for (int ej = 0; ej < N_ENEMY; ++ej) {
                if (!enemyAlive[ej] || enemyTaken[ej]) continue;
                RRTNode epos = enemies[ej]->getCurrentPos();
                double d = getNodeDist(fpos, epos);
                if (d < bestDist) { bestDist = d; bestEj = ej; }
            }
            if (bestEj != -1) {
                assignment[fi] = bestEj;
                enemyTaken[bestEj] = true;
            }
        }

        for (int fi = 0; fi < N_FRIEND; ++fi) {
            if (friendSucceeded[fi]) {
                RRTNode holdPos = friendFighters[fi]->getCurrentPos();
                friendFighters[fi]->update(deltaTime, holdPos);
                continue;
            }

            if (assignment[fi] != -1) {
                int ej = assignment[fi];
                RRTNode fpos = friendFighters[fi]->getCurrentPos();
                RRTNode epos = enemies[ej]->getCurrentPos();
                double distToEnemy = getNodeDist(fpos, epos);

                double enemySpeed = std::sqrt(epos.Vx * epos.Vx + epos.Vy * epos.Vy + epos.Vz * epos.Vz);
                double closingSpeed = friendFighters[fi]->getProfile().maxSpeed + std::max(enemySpeed, 1.0);
                double predictionTime = distToEnemy / std::max(10.0, closingSpeed);
                predictionTime = std::max(0.05, std::min(1.2, predictionTime));

                RRTNode interceptPoint = epos;
                if (distToEnemy > interceptDistance * 2.0) {
                    interceptPoint = enemies[ej]->predictFuturePosition(predictionTime);
                    if (distToEnemy < 25.0) {
                        double alpha = (25.0 - distToEnemy) / 25.0;
                        alpha = std::max(0.0, std::min(1.0, alpha));
                        interceptPoint.lat = interceptPoint.lat * (1.0 - alpha) + epos.lat * alpha;
                        interceptPoint.lon = interceptPoint.lon * (1.0 - alpha) + epos.lon * alpha;
                        interceptPoint.alt = interceptPoint.alt * (1.0 - alpha) + epos.alt * alpha;
                    }
                }
                friendFighters[fi]->updateWithEnemyPrediction(deltaTime, interceptPoint, enemiesList);
            } else {
                friendFighters[fi]->update(deltaTime, RRTNode::create(60,60,40));
            }
        }

        uav.update(deltaTime, RRTNode::create(0,0,0));
        recon.updateWithEnemyPrediction(deltaTime, RRTNode::create(0,0,0), enemiesList);

        viz.clear();
        viz.drawObstacles(visualInflMap, 4);
        viz.drawLegend();

        for (int fi = 0; fi < N_FRIEND; ++fi) {
            RRTNode fpos = friendFighters[fi]->getCurrentPos();
            viz.drawNode(fpos.lat, fpos.lon, fpos.alt, friendFighters[fi]->getProfile().color, 5);
            auto path = friendFighters[fi]->getCurrentPath();
            if (path.size() > 1) viz.drawPath(path, friendFighters[fi]->getProfile().color);
            if (assignment[fi] != -1) {
                RRTNode epos = enemies[assignment[fi]]->getCurrentPos();
                viz.drawLine(fpos, epos, ColorRGB(0,255,0), 1, true);
            }
        }

        for (int i = 0; i < N_ENEMY; ++i) {
            if (!enemyAlive[i]) continue;
            RRTNode epos = enemies[i]->getCurrentPos();
            viz.drawNode(epos.lat, epos.lon, epos.alt, enemies[i]->getEnemyProfile().color, 5);
        }

        RRTNode upos = uav.getCurrentPos();
        viz.drawNode(upos.lat, upos.lon, upos.alt, uav.getProfile().color, 4);
        viz.drawCircle(upos, uav.getProfile().visualRange, ColorRGB(200,200,0), 1, true);

        RRTNode rpos = recon.getCurrentPos();
        viz.drawNode(rpos.lat, rpos.lon, rpos.alt, recon.getProfile().color, 4);
        viz.drawCircle(rpos, recon.getProfile().visualRange, ColorRGB(200,0,200), 1, true);

        for (int fi = 0; fi < N_FRIEND; ++fi) {
            if (friendSucceeded[fi] || assignment[fi] == -1) continue;
            int ej = assignment[fi];
            if (!enemyAlive[ej]) continue;
            RRTNode fpos = friendFighters[fi]->getCurrentPos();
            RRTNode epos = enemies[ej]->getCurrentPos();
            double d = getNodeDist(fpos, epos);
            if (d < interceptDistance) {
                friendSucceeded[fi] = true;
                friendsSucceeded++;
                enemyAlive[ej] = false;
                enemiesLeft--;
                viz.drawNode(epos.lat, epos.lon, epos.alt, ColorRGB(0,255,0), 8);
                if (friendsSucceeded == N_FRIEND) {
                    status = InterceptionStatus::SUCCESS;
                }
            }
        }

        double elapsedTime = (currentTick - startTick) * 0.001;
        if (elapsedTime > timeoutSec && status == InterceptionStatus::ONGOING) {
            status = InterceptionStatus::FAILED_TIMEOUT;
        }

        char statusText[220];
        sprintf_s(statusText, sizeof(statusText), "Frame: %d | Friend success: %d/%d | Enemies left: %d | Elapsed: %.1fs",
                  frameCount, friendsSucceeded, N_FRIEND, enemiesLeft, elapsedTime);
        viz.drawText(statusText, 10, 20);

        viz.show(16);
        if (status != InterceptionStatus::ONGOING) break;
    }

    cout << "\n========================================" << endl;
    cout << "FINAL RESULT: " << getStatusString(status) << endl;
    cout << "========================================" << endl;
    cout << "Total Frames: " << frameCount << endl;
    cout << "Friend success: " << friendsSucceeded << "/" << N_FRIEND << endl;
    cout << "Enemies left: " << enemiesLeft << endl;

    if (status == InterceptionStatus::SUCCESS) {
        cout << "SUCCESS: All friend fighters tracked and intercepted targets!" << endl;
    } else if (status == InterceptionStatus::FAILED_TIMEOUT) {
        cout << "FAILED: Time limit exceeded (60s)" << endl;
    }

    cout << "========================================" << endl;
    if (!headless) {
        cout << "Press any key to exit..." << endl;
        viz.show(0);
        cv::waitKey(0);
    } else {
        cout << "Headless mode finished." << endl;
    }

    return 0;
}
