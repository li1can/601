#include "PerceptionLayer.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <random>

#include "nlohmann/json.hpp"

PerceptionLayer::PerceptionLayer() {
    // 构造函数：可以在这里初始化卡尔曼滤波器的参数库
}

bool PerceptionLayer::initialize(const std::string& scenarioPath) {
    std::cout << "[Perception] Initializing with scenario: " << scenarioPath << std::endl;
    
    // 初始化安全的环境初值，避免出现未初始化导致的极小值问题
    currentData.environment.weatherSeverity = 0.2;
    currentData.environment.visibility = 0.8;
    currentData.environment.windSpeed = 5.0;
    currentData.environment.windDirection = 90.0;
    currentData.environment.electronicJam = 0.1;
    currentData.timestamp = 0.0;
    
    // 尝试解析 JSON
    bool jsonLoaded = false;
    try {
        std::ifstream file(scenarioPath);
        if (file.is_open()) {
            nlohmann::json j;
            file >> j;
            
            currentData.ownUnits.clear();
            for (const auto& item : j["ownUnits"]) {
                OwnUnit unit;
                unit.id = item["id"];
                unit.type = item["type"];
                unit.position = {item["position"]["x"], item["position"]["y"], item["position"]["z"]};
                unit.velocity = {item["velocity"]["x"], item["velocity"]["y"], item["velocity"]["z"]};
                unit.ammunition = item["ammunition"];
                unit.fuel = item["fuel"];
                unit.status = item["status"];
                currentData.ownUnits.push_back(unit);
            }
            
            currentData.enemyTargets.clear();
            for (const auto& item : j["enemyTargets"]) {
                EnemyTarget target;
                target.id = item["id"];
                target.type = item["type"];
                target.position = {item["position"]["x"], item["position"]["y"], item["position"]["z"]};
                target.velocity = {item["velocity"]["x"], item["velocity"]["y"], item["velocity"]["z"]};
                target.threatLevel = item["threatLevel"];
                target.strategicValue = item["strategicValue"];
                target.isTracked = false;
                target.trackId = -1;
                currentData.enemyTargets.push_back(target);
            }
            
            if (j.contains("environment")) {
                currentData.environment.weatherSeverity = j["environment"].value("weatherSeverity", 0.2);
                currentData.environment.visibility = j["environment"].value("visibility", 0.8);
                currentData.environment.windSpeed = j["environment"].value("windSpeed", 5.0);
                currentData.environment.windDirection = j["environment"].value("windDirection", 90.0);
                currentData.environment.electronicJam = j["environment"].value("electronicJam", 0.1);
            }
            
            // Generate tasks based on enemy targets
            currentData.tasks.clear();
            for (size_t i = 0; i < currentData.enemyTargets.size(); i++) {
                Task task;
                task.id = "Task_" + std::to_string(i + 1);
                task.type = "attack";
                task.targetId = currentData.enemyTargets[i].id;
                task.targetLocation = currentData.enemyTargets[i].position;
                task.priority = 5.0;
                task.status = "pending";
                currentData.tasks.push_back(task);
            }
            
            jsonLoaded = true;
            std::cout << "[Perception] Automatically loaded " << currentData.ownUnits.size() 
                      << " friendly units and " << currentData.enemyTargets.size() 
                      << " enemy targets from JSON." << std::endl;
        }
    } catch (const std::exception& e) {
        std::cerr << "[Perception] Failed to load JSON scenario: " << e.what() << ". Falling back to hardcoded data." << std::endl;
    }
    
    if (!jsonLoaded) {
        // 直接注入经过初始化的战况数据 (fallback)
        currentData.ownUnits.clear();
        for (int i = 0; i < 3; i++) {
            OwnUnit unit;
            unit.id = "Friend_" + std::to_string(i + 1);
            unit.type = "fighter";
            unit.position = {0.0, i * 3000.0, 4000.0 + i * 1000.0};
            unit.velocity = {250.0, 15.0 * i, 5.0 * i};
            unit.ammunition = 100;
            unit.fuel = 100.0;
            unit.status = "ready";
            currentData.ownUnits.push_back(unit);
        }
        
        currentData.enemyTargets.clear();
        for (int i = 0; i < 3; i++) {
            EnemyTarget target;
            target.id = "Enemy_" + std::to_string(i + 1);
            target.position = {40000.0, -2000.0 + i * 4000.0, 7000.0 - i * 1000.0};
            target.velocity = {-200.0, -20.0 * i, -10.0 * i};
            
            if (i == 0) target.type = "Y";
            else if (i == 1) target.type = "Z";
            else target.type = "W";
            
            target.threatLevel = 0.5;
            target.strategicValue = 50.0;
            target.isTracked = false;
            target.trackId = -1;
            currentData.enemyTargets.push_back(target);
        }
        
        currentData.tasks.clear();
        for (int i = 0; i < 3; i++) {
            Task task;
            task.id = "Task_" + std::to_string(i + 1);
            task.type = "attack";
            task.targetId = currentData.enemyTargets[i].id;
            task.targetLocation = currentData.enemyTargets[i].position;
            task.priority = 5.0;
            task.status = "pending";
            currentData.tasks.push_back(task);
        }
    }
    
    return true;
}

// 数据注入与获取接口 (与顶层和规划层交互)
void PerceptionLayer::setCurrentData(const PerceptionOutput& data) { currentData = data; }

void PerceptionLayer::syncFromExternal(int friendCount, int enemyCount, 
                          const double friendPos[30][3], const double enemyPos[15][3],
                          const double friendVel[30][3], const double enemyVel[15][3],
                          const int32_t friendTypes[30], const int32_t enemyTypes[15],
                          const double targetValues[15], const double threatLevels[15]) {
    // 1. 同步己方
    friendCount = std::min(friendCount, 30);
    currentData.ownUnits.resize(friendCount);
    for (int i = 0; i < friendCount; ++i) {
        if (currentData.ownUnits[i].id.empty()) {
            currentData.ownUnits[i].id = "Friend_" + std::to_string(i + 1);
            currentData.ownUnits[i].status = "ready";
        }
        if (friendTypes[i] == 0) currentData.ownUnits[i].type = "YJ";
        else if (friendTypes[i] == 1) currentData.ownUnits[i].type = "ZDJ";
        else if (friendTypes[i] == 2) currentData.ownUnits[i].type = "WRJ";
        else currentData.ownUnits[i].type = "fighter";
        
        currentData.ownUnits[i].position = {friendPos[i][0], friendPos[i][1], friendPos[i][2]};
        currentData.ownUnits[i].velocity = {friendVel[i][0], friendVel[i][1], friendVel[i][2]};
    }

    // 2. 同步敌方目标
    enemyCount = std::min(enemyCount, 15);
    currentData.enemyTargets.resize(enemyCount);
    for (int i = 0; i < enemyCount; ++i) {
        if (currentData.enemyTargets[i].id.empty()) {
            currentData.enemyTargets[i].id = "Enemy_" + std::to_string(i + 1);
        }
        
        if (enemyTypes[i] == 0) currentData.enemyTargets[i].type = "Y";
        else if (enemyTypes[i] == 1) currentData.enemyTargets[i].type = "Z";
        else if (enemyTypes[i] == 2) currentData.enemyTargets[i].type = "W";
        else currentData.enemyTargets[i].type = "Z";
        
        currentData.enemyTargets[i].position = {enemyPos[i][0], enemyPos[i][1], enemyPos[i][2]};
        currentData.enemyTargets[i].velocity = {enemyVel[i][0], enemyVel[i][1], enemyVel[i][2]};
        
        if (targetValues[i] > 0) {
            currentData.enemyTargets[i].strategicValue = targetValues[i];
        }
        if (threatLevels[i] > 0) {
            currentData.enemyTargets[i].threatLevel = threatLevels[i];
        }
    }

    // 3. 动态维护任务清单
    if (currentData.tasks.size() != (size_t)enemyCount) {
        currentData.tasks.clear();
        for (int i = 0; i < enemyCount; ++i) {
            Task task;
            task.id = "Task_" + std::to_string(i + 1);
            task.type = "attack";
            task.targetId = currentData.enemyTargets[i].id;
            task.status = "pending";
            currentData.tasks.push_back(task);
        }
    }

    // 4. 重评估与任务绑定
    assessThreats();
    bindTasksWithLiveTargets(currentData.tasks);
}

void PerceptionLayer::syncEnvironment(double weather, double visible, double windS, double windD, double jam) {
    currentData.environment.weatherSeverity = weather;
    currentData.environment.visibility = visible;
    currentData.environment.windSpeed = windS;
    currentData.environment.windDirection = windD;
    currentData.environment.electronicJam = jam;
}

PerceptionOutput PerceptionLayer::getPerceptionOutput() const { return currentData; }

// 更新感知层数据
void PerceptionLayer::updatePerceptionData(double deltaTime) {
    updateOwnUnits(deltaTime);      // 更新己方单位状态
    updateEnemyTargets(deltaTime);  // 更新敌方目标状态（此处运行卡尔曼滤波，平滑航迹）
    assessThreats();                // 基于机型 (Y/Z/W) 评估目标的威胁等级和战略价值
    bindTasksWithLiveTargets(currentData.tasks);  // 将顶层下发的任务与目标绑定
}

// 使用卡尔曼算法
void PerceptionLayer::updateEnemyTargets(double deltaTime) {
    for (auto& target : currentData.enemyTargets) {
        // 检查这架敌机是否是第一次被雷达发现
        if (kalmanFilters.find(target.id) == kalmanFilters.end()) {
            // 初始化卡尔曼滤波器：
            KalmanFilter kf(false, 1);
            Position3D initialAcc{0.0, 0.0, 0.0};  // 初始加速度设为0
            kf.initialize(target.position, target.velocity, initialAcc, deltaTime);
            kalmanFilters[target.id] = kf;  // 存入字典
            std::cout << "[Perception] New Kalman track established for Target: " << target.id
                      << std::endl;
        } else {
            // 老目标获取原来的滤波器
            auto& kf = kalmanFilters[target.id];

            kf.predict(deltaTime);
            // 这里应该先更新 measurement (即目标真实物理位置)
            target.position.x += target.velocity.x * deltaTime;
            target.position.y += target.velocity.y * deltaTime;
            target.position.z += target.velocity.z * deltaTime;
            
            bool updated =
                kf.updateWithPositionVelocity(target.position, target.velocity, deltaTime);
            target.position = kf.getEstimatedPosition();
            target.velocity = kf.getEstimatedVelocity();
        }
    }
}

void PerceptionLayer::updateOwnUnits(double deltaTime) {
    for (auto& unit : currentData.ownUnits) {
        unit.position.x += unit.velocity.x * deltaTime;
        unit.position.y += unit.velocity.y * deltaTime;
        unit.position.z += unit.velocity.z * deltaTime;
    }
}

// 4. 威胁评估模块 Y-yj Z-zdj W-wrj
double PerceptionLayer::loadThreat(const std::string& aircraftType) {
    if (aircraftType == "Y") return 0.9;  // 极高威胁：重型/隐身战机
    if (aircraftType == "Z") return 0.7;  // 高威胁：主力多用途战机
    if (aircraftType == "W") return 0.4;  // 中低威胁：老旧或轻型战机
    return 0.1;                           // 兜底安全值
}

void PerceptionLayer::assessThreats() {
    for (auto& target : currentData.enemyTargets) {
        // 加载基于机型的基础威胁值
        double baseThreat = loadThreat(target.type);
        // 结合动态距离计算最终威胁等级
        double minDistance = 10000.0;
        for (const auto& unit : currentData.ownUnits) {
            double dx = target.position.x - unit.position.x;
            double dy = target.position.y - unit.position.y;
            double dz = target.position.z - unit.position.z;
            double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (distance < minDistance) {
                minDistance = distance;
            }
        }
        double distanceFactor = 1.0 / (1.0 + minDistance / 5000.0);
        target.threatLevel = baseThreat * (1.0 + distanceFactor);

        // 战略价值 (Y > Z > W)
        if (target.type == "Y")
            target.strategicValue = 95.0;
        else if (target.type == "Z")
            target.strategicValue = 80.0;
        else if (target.type == "W")
            target.strategicValue = 60.0;
        else
            target.strategicValue = 50.0;

        // 计算优先处理级
        target.priority = calculateTargetPriority(target);
    }
}

double PerceptionLayer::calculateTargetPriority(const EnemyTarget& target) {
    double score = target.strategicValue * 0.6 + (target.threatLevel * 100.0) * 0.4;

    if (score > 85.0)
        return 1;  // 优先级 1：必须立刻处理
    else if (score > 60.0)
        return 2;  // 优先级 2：常规处理
    else
        return 3;  // 优先级 3：延后处理
}

// 任务-目标坐标绑定
void PerceptionLayer::bindTasksWithLiveTargets(std::vector<Task>& currentTasks) {
    for (auto& task : currentTasks) {
        bool targetFound = false;

        for (const auto& target : currentData.enemyTargets) {
            if (task.targetId == target.id) {
                // 将卡尔曼滤波输出的最新平滑坐标实时注入给任务
                task.targetLocation = target.position;
                // 同步目标的最新威胁优先级，供规划层参考
                task.priority = target.priority;
                targetFound = true;
                break;
            }
        }
        if (!targetFound && task.status != "completed") {
            task.status = "target_lost";
        }
    }
}

// 态势异常监控（突发事件触发器）
bool PerceptionLayer::shouldTriggerReplanning(const PerceptionOutput& newData) {
    // 规则 1: 己方单位战损
    if (newData.ownUnits.size() < currentData.ownUnits.size()) {
        std::cout << "[Perception] Threshold Exceeded: Own unit lost!" << std::endl;
        return true;
    }

    // 规则 2: 突发新的高威胁 Y 型敌机
    if (newData.enemyTargets.size() > currentData.enemyTargets.size()) {
        for (const auto& newTarget : newData.enemyTargets) {
            bool isOld = false;
            for (const auto& oldTarget : currentData.enemyTargets) {
                if (newTarget.id == oldTarget.id) {
                    isOld = true;
                    break;
                }
            }
            if (!isOld && newTarget.type == "Y") {
                std::cout
                    << "[Perception] Threshold Exceeded: High threat Y-type aircraft detected!"
                    << std::endl;
                return true;
            }
        }
    }

    return false;
}

// JSON 序列化对外接口
nlohmann::json PerceptionLayer::getPerceptionJson() const {
    nlohmann::json j;
    j["timestamp"] = currentData.timestamp;

    // 序列化己方单位
    nlohmann::json unitsJson = nlohmann::json::array();
    for (const auto& unit : currentData.ownUnits) {
        unitsJson.push_back(
            {{"id", unit.id},
             {"type", unit.type},
             {"status", unit.status},
             {"position",
              {{"x", unit.position.x}, {"y", unit.position.y}, {"z", unit.position.z}}}});
    }
    j["ownUnits"] = unitsJson;

    // 序列化敌方目标
    nlohmann::json targetsJson = nlohmann::json::array();
    for (const auto& target : currentData.enemyTargets) {
        targetsJson.push_back(
            {{"id", target.id},
             {"type", target.type},
             {"threatLevel", target.threatLevel},
             {"priority", target.priority},
             {"strategicValue", target.strategicValue},
             {"position",
              {{"x", target.position.x}, {"y", target.position.y}, {"z", target.position.z}}}});
    }
    j["enemyTargets"] = targetsJson;

    // 序列化绑定的任务信息
    nlohmann::json tasksJson = nlohmann::json::array();
    for (const auto& task : currentData.tasks) {
        tasksJson.push_back({{"id", task.id},
                             {"type", task.type},
                             {"targetId", task.targetId},
                             {"status", task.status}});
    }
    j["tasks"] = tasksJson;

    return j;
}
