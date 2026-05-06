#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "DataTypes.h"
#include "JsonUtils.h"
#include "KalmanFilter.h"
class PerceptionLayer {
   private:
    std::vector<OwnUnit> ownUnits;
    std::vector<EnemyTarget> enemyTargets;
    std::vector<Task> tasks;
    Environment environment;

    // 卡尔曼滤波器
    std::map<std::string, std::shared_ptr<KalmanFilter>> targetFilters;

   public:
    PerceptionLayer();

    void print();

    // 初始化感知层
    bool initialize(const std::string& scenarioPath);

    // 更新感知数据
    void updatePerceptionData(double deltaTime);
    void setCurrentData(const PerceptionOutput& data);
    
    void syncFromExternal(int friendCount, int enemyCount, 
                          const double friendPos[30][3], const double enemyPos[15][3],
                          const double friendVel[30][3], const double enemyVel[15][3],
                          const int32_t friendTypes[30], const int32_t enemyTypes[15],
                          const double targetValues[15], const double threatLevels[15]);

    // 同步环境全局参数
    void syncEnvironment(double weather, double visible, double windS, double windD, double jam);

    // 获取感知输出
    PerceptionOutput getPerceptionOutput() const;

    // 获取JSON格式的感知数据
    nlohmann::json getPerceptionJson() const;
    bool shouldTriggerReplanning(const PerceptionOutput& newData);
    double loadThreat(const std::string& aircraftType);

   private:
    PerceptionOutput currentData;

    std::map<std::string, KalmanFilter> kalmanFilters;
    // 读取想定文件
    bool loadScenario(const std::string& scenarioPath);

    // 更新己方单位状态
    void updateOwnUnits(double deltaTime);

    // 更新敌方目标跟踪
    void updateEnemyTargets(double deltaTime);

    // 评估威胁等级
    void assessThreats();

    double calculateTargetPriority(const EnemyTarget& target);
    void bindTasksWithLiveTargets(std::vector<Task>& currentTasks);
};
