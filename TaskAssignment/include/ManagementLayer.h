#pragma once

#include <map>
#include <string>
#include <vector>

#include "DataTypes.h"

class ManagementLayer {
   public:
    ManagementLayer();

    // 规划输出生成管理指令
    std::vector<ManagementCommand> processPlan(const PlanningOutput& plan);

    // 从帕累托解集中选择执行方案
    PlanningOutput selectExecutionPlan(const std::vector<PlanningOutput>& paretoFront,
                                       const std::string& preference = "balanced");
    // 获取上一次规划产生的帕累托前沿，供规划层初始化粒子群时全量注入
    const std::vector<PlanningOutput>& getLastParetoFront() const;

    // 报告单位状态变更（核心用于战损反馈）
    void reportUnitStatusChange(const std::string& unitId, bool isLost);

    // 获取自上次规划以来损失的单位列表，供规划层在热启动前进行矩阵降维处理
    std::vector<std::string> getRecentlyLostUnits() const;

    // 清空近期战损列表（通常在规划层读取完降维信息后调用）
    void clearRecentlyLostUnits();
    // 状态跟踪与管理的接口
    void updateTaskStatus(const std::string& taskId, const std::string& newStatus);
    std::string getUnitStatus(const std::string& unitId) const;
    double getTaskProgress(const std::string& taskId) const;

    // 指令管理接口
    std::vector<ManagementCommand> getCommands() const;
    void clearExecutedCommands();

    // 作战条令管理
    bool loadTacticalRules(const std::string& rulesPath);
    void generateFormationTableFromPlanning(const PlanningOutput& planning);
    std::map<std::string, double> getTargetPriorityTable() const { return targetPriorityTable; }
    std::map<std::string, FormationGroup> getFormationTable() const { return formationTable; }
    std::map<std::string, UnitTaskSequence> getMissionTable() const { return missionTable; }
    void printManagementTables() const;

   private:
    // 核心管理数据结构
    std::map<std::string, double> targetPriorityTable;     // 目标优先级表
    std::map<std::string, FormationGroup> formationTable;  // 编队组织表
    std::map<std::string, UnitTaskSequence> missionTable;  // 任务清单表
    std::vector<PlanningOutput> lastParetoFront;           // 缓存上一次计算出的帕累托前沿解集
    std::vector<std::string> recentlyLostUnits;            // 记录两次规划期间新增的战损单位ID
    // 任务状态跟踪
    std::map<std::string, Task> taskTable;           // 任务状态表
    std::vector<ManagementCommand> pendingCommands;  // 待执行指令

    // 作战条令规则库
    std::vector<TacticalRule> tacticalRules;
    void parsePlanToStructures(const PlanningOutput& plan);
    std::vector<ManagementCommand> generateCommandSequence(const UnitTaskSequence& unitSequence);
    void applyTacticalRules(std::vector<ManagementCommand>& commands);
    void createDefaultTacticalRules();
    void initializeDefaultFormation(const std::vector<OwnUnit>& units);

    // 战术指令生成
    std::vector<Waypoint> generateRoute(const Position3D& start, const Position3D& end,
                                        const Task& task, const OwnUnit& unit);
    std::vector<WeaponConfig> selectWeapons(const Task& task, const OwnUnit& unit);

    // 决策偏好
    double calculateSolutionScore(const PlanningOutput& solution,
                                  const std::string& preference) const;
};
