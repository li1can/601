#pragma once
#include <memory>
#include <nlohmann/json.hpp>
#include <string>
#include <vector>

// 三维坐标
struct Position3D {
    double x, y, z;  // 或 lat, lon, alt

    Position3D(double x = 0, double y = 0, double z = 0) : x(x), y(y), z(z) {}
};

// 己方作战单元
struct OwnUnit {
    std::string id;
    std::string type;
    Position3D position;
    Position3D velocity;  // 速度
    int ammunition;       // 弹药数量
    double fuel;
    std::string status;  // "ready", "engaged", "damaged", "returning"

    nlohmann::json toJson() const;
};

// 敌方目标
struct EnemyTarget {
    std::string id;
    Position3D position;
    Position3D velocity;
    std::string type;       // "aircraft", "sam", "radar"
    double threatLevel;     // 0-1
    double strategicValue;  // 0-100
    bool isTracked;
    int trackId;
    double priority;                  // 目标优先级 感知层算？
    std::string recommendedTaskType;  // 建议的任务类型 匹配
    nlohmann::json toJson() const;
};

// 作战任务
struct Task {
    std::string id;
    std::string type;  // "attack", "recon", "defend", "patrol"
    Position3D targetLocation;
    double priority;  // 1-10

    std::string targetId;  // 对应 EnemyTarget 的 id
    std::string assignedUnitId;
    std::string status;         // "pending", "assigned", "executing", "completed"
    double estimatedDuration;   // 秒
    double totalRisk;           // 任务风险
    double totalEffectiveness;  // 任务效能
    nlohmann::json toJson() const;
};

// 环境参数
struct Environment {
    double weatherSeverity;  // 0-1
    double visibility;       // 0-1
    double windSpeed;
    double windDirection;
    double electronicJam;  // 0-1

    nlohmann::json toJson() const;
};

// 航路节点 任务管理层用
struct Waypoint {
    Position3D location;
    double altitude;     // 高度限制
    double speed;        // 速度要求
    std::string action;  // 节点动作
    double timeWindow;   // 时间窗口

    nlohmann::json toJson() const {
        return {{"location", {{"x", location.x}, {"y", location.y}, {"z", location.z}}},
                {"altitude", altitude},
                {"speed", speed},
                {"action", action},
                {"time_window", timeWindow}};
    }
};

// 武器配置
struct WeaponConfig {
    std::string weaponType;
    int quantity;
    std::string targetType;  // 适用目标类型
    double engagementRange;  // 交战距离

    nlohmann::json toJson() const {
        return {{"weapon_type", weaponType},
                {"quantity", quantity},
                {"target_type", targetType},
                {"engagement_range", engagementRange}};
    }
};

// 作战条令规则
struct TacticalRule {
    std::string ruleId;
    std::string condition;    // 触发条件
    std::string action;       // 执行动作
    int priority;             // 规则优先级
    std::string description;  // 规则描述

    nlohmann::json toJson() const {
        return {{"rule_id", ruleId},
                {"condition", condition},
                {"priority", priority},
                {"description", description}};
    }
};

// 作战单元编组信息
struct FormationGroup {
    std::string groupId;
    std::string leaderUnitId;
    std::vector<std::string> memberUnitIds;
    std::string communicationProtocol;
    std::string commandChain;

    nlohmann::json toJson() const {
        return {{"group_id", groupId},
                {"leader_unit", leaderUnitId},
                {"members", memberUnitIds},
                {"comm_protocol", communicationProtocol},
                {"command_chain", commandChain}};
    }
};

// 单元任务序列（任务清单表用）
struct UnitTaskSequence {
    std::string unitId;
    std::vector<Waypoint> route;        // 航路节点序列
    std::vector<WeaponConfig> weapons;  // 武器配置
    std::vector<Task> tasks;            // 任务序列
    double startTime;                   // 开始时间
    double estimatedEndTime;            // 预计结束时间

    nlohmann::json toJson() const {
        nlohmann::json tasksJson = nlohmann::json::array();
        for (const auto& task : tasks) {
            tasksJson.push_back(task.toJson());
        }

        nlohmann::json routeJson = nlohmann::json::array();
        for (const auto& wp : route) {
            routeJson.push_back(wp.toJson());
        }

        nlohmann::json weaponsJson = nlohmann::json::array();
        for (const auto& weapon : weapons) {
            weaponsJson.push_back(weapon.toJson());
        }

        return {{"unit_id", unitId},       {"route", routeJson},
                {"weapons", weaponsJson},  {"tasks", tasksJson},
                {"start_time", startTime}, {"estimated_end_time", estimatedEndTime}};
    }
};

// 任务执行状态
struct TaskExecutionStatus {
    std::string taskId;
    std::string unitId;
    std::string phase;  // "preparing", "en_route", "executing", "returning", "completed"
    double progress;    // 0-1 进度
    Position3D currentPosition;
    double remainingDuration;  // 剩余时间
    std::string issues;        // 遇到的问题

    nlohmann::json toJson() const {
        return {{"task_id", taskId},
                {"unit_id", unitId},
                {"phase", phase},
                {"progress", progress},
                {"current_position",
                 {{"x", currentPosition.x}, {"y", currentPosition.y}, {"z", currentPosition.z}}},
                {"remaining_duration", remainingDuration},
                {"issues", issues}};
    }
};

// 感知层输出数据包
struct PerceptionOutput {
    std::vector<OwnUnit> ownUnits;
    std::vector<EnemyTarget> enemyTargets;
    std::vector<Task> tasks;
    Environment environment;
    double timestamp;

    nlohmann::json toJson() const;
};

// 规划层输出
struct PlanningOutput {
    std::vector<Task> allocatedTasks;
    double totalEffectiveness;
    double totalRisk;
    double completionTime;

    nlohmann::json toJson() const;
};

// 管理指令
struct ManagementCommand {
    std::string unitId;
    std::string taskId;
    std::string commandType;  // "execute", "abort", "reroute"
    Position3D destination;
    double executionTime;    // 执行时间
    int sequenceOrder;       // 指令序列顺序
    std::string dependency;  // 依赖的指令ID
    nlohmann::json toJson() const {
        return {{"unit_id", unitId},
                {"task_id", taskId},
                {"command_type", commandType},
                {"destination", {{"x", destination.x}, {"y", destination.y}, {"z", destination.z}}},
                {"execution_time", executionTime},
                {"sequence_order", sequenceOrder},
                {"dependency", dependency}};
    }
};
