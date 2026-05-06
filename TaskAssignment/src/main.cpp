#include <chrono>
#include <cstring>  // 用于 strncpy
#include <iostream>
#include <memory>
#include <vector>

#include "DataTypes.h"
#include "ManagementLayer.h"
#include "PerceptionLayer.h"
#include "PlanningLayer.h"
#include "userCode.h"

// 内部常量（从旧 userCode.h 迁移，GCKontrol 版头文件不含宏定义维度）
#ifndef MAX_ARRAY_SIZE
#define MAX_ARRAY_SIZE 50
#endif
#ifndef MAX_STR_LEN
#define MAX_STR_LEN 32
#endif

static std::shared_ptr<PerceptionLayer> perception = nullptr;
static std::shared_ptr<PlanningLayer> planner = nullptr;
static std::shared_ptr<ManagementLayer> management = nullptr;
static bool isInitialized = false;

void executeSystemStep(double timestamp, const OwnUnit* ownUnits, int ownUnitsCount,
                       const EnemyTarget* enemyTargets, int enemyTargetsCount, const Task* tasks,
                       int tasksCount, const Environment& env, OutVar* out) {
    try {
        if (!isInitialized) {
            perception = std::make_shared<PerceptionLayer>();
            planner = std::make_shared<PlanningLayer>();
            management = std::make_shared<ManagementLayer>();
            isInitialized = true;
            std::cout << ">>> SYSTEM INITIALIZED <<<" << std::endl;
        }

        // 将传入的散装数据组装为 PerceptionOutput
        PerceptionOutput currentData;
        currentData.timestamp = timestamp;
        for (int i = 0; i < ownUnitsCount; ++i) currentData.ownUnits.push_back(ownUnits[i]);
        for (int i = 0; i < enemyTargetsCount; ++i)
            currentData.enemyTargets.push_back(enemyTargets[i]);
        for (int i = 0; i < tasksCount; ++i) currentData.tasks.push_back(tasks[i]);
        currentData.environment = env;

        // 更新感知层数据
        perception->updatePerceptionData(1.0);

        // 规划与重规划逻辑
        static bool isFirstPlan = true;
        if (isFirstPlan || perception->shouldTriggerReplanning(currentData)) {
            if (isFirstPlan) {
                std::cout << ">>> INITIAL GLOBAL PLANNING <<<" << std::endl;
            } else {
                std::cout << "\n[Alert] Replanning Triggered: Tactical change detected!"
                          << std::endl;
            }

            perception->setCurrentData(currentData);
            PerceptionOutput processedData = perception->getPerceptionOutput();

            auto paretoFront = planner->planTasks(processedData);
            PlanningOutput selectedPlan = management->selectExecutionPlan(paretoFront, "balanced");
            management->processPlan(selectedPlan);

            isFirstPlan = false;
        } else {
            perception->setCurrentData(currentData);
        }
        // 将 ManagementLayer 中的结果打包到 OutVar 中输出
        // 清空之前的输出计数
        out->targetPriorityCount = 0;
        out->formationCount = 0;
        out->missionCount = 0;

        // 填充表1：目标优先级表
        for (const auto& pair : management->getTargetPriorityTable()) {
            if (out->targetPriorityCount >= MAX_ARRAY_SIZE) break;
            int idx = out->targetPriorityCount;
            std::strncpy(out->targetPriority_Ids[idx], pair.first.c_str(), MAX_STR_LEN - 1);
            out->targetPriority_Ids[idx][MAX_STR_LEN - 1] = '\0';
            out->targetPriority_Levels[idx] = pair.second;
            out->targetPriorityCount++;
        }

        // 编队组织表
        for (const auto& pair : management->getFormationTable()) {
            if (out->formationCount >= MAX_ARRAY_SIZE) break;
            int idx = out->formationCount;
            const auto& form = pair.second;
            std::strncpy(out->formation_GroupIds[idx], form.groupId.c_str(), MAX_STR_LEN - 1);
            out->formation_GroupIds[idx][MAX_STR_LEN - 1] = '\0';
            std::strncpy(out->formation_LeaderIds[idx], form.leaderUnitId.c_str(), MAX_STR_LEN - 1);
            out->formation_LeaderIds[idx][MAX_STR_LEN - 1] = '\0';
            out->formationCount++;
        }

        // 任务清单表
        for (const auto& pair : management->getMissionTable()) {
            if (out->missionCount >= MAX_ARRAY_SIZE) break;
            int idx = out->missionCount;
            const auto& seq = pair.second;
            std::strncpy(out->mission_UnitIds[idx], seq.unitId.c_str(), MAX_STR_LEN - 1);
            out->mission_UnitIds[idx][MAX_STR_LEN - 1] = '\0';
            out->mission_EstimatedTimes[idx] = seq.estimatedEndTime;
            out->missionCount++;
        }

    } catch (const std::exception& e) {
        std::cerr << "[SYSTEM ERROR] " << e.what() << std::endl;
    }
}