#pragma once

#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "PerceptionLayer.h"

class PlanningLayer {
   public:
    PlanningLayer();
    std::vector<PlanningOutput> planTasks(const PerceptionOutput& perceptionData);

   private:
    // ==================== 粒子定义 ====================
    struct Particle {
        // taskMatrix[unit_index][sequence_position] = task_index
        std::vector<std::vector<int>> taskMatrix;

        // 速度矩阵
        std::vector<std::vector<double>> velocityMatrix;

        // 个体最优
        std::vector<std::vector<int>> pbestMatrix;
        double pbestEffectiveness;
        double pbestRisk;
        double pbestTime;

        // 全局领导者
        std::vector<std::vector<int>> gbestMatrix;

        // 目标函数值
        double effectiveness;   // f1: 总体任务收益
        double risk;            // f2: 总体作战风险与成本
        double completionTime;  // f3: 最大完成时间
        double constraintViolation;

        // 支配关系判断
        bool dominates(const Particle& other) const;
    };

    // ==================== MOPSO核心参数 ====================
    std::vector<Particle> particles;
    std::vector<Particle> externalArchive;
    size_t externalArchiveMaxSize;

    // 算法参数
    int currentIteration;
    int maxIterations;

    // 权重参数
    double w_effectiveness;
    double w_risk;
    double w_time;

    // MOPSO参数
    double w_inertia_max;
    double w_inertia_min;
    double w_cognitive;
    double w_social;

    // 随机数生成器
    std::mt19937 rng;

    // 当前感知数据
    PerceptionOutput currentPerceptionData;

    std::vector<Task> convertTargetsToTasks(const std::vector<EnemyTarget>& targets);
    double calculateDefaultDuration(const std::string& targetType);
    void initializeParticles(const std::vector<Task>& tasks, const std::vector<OwnUnit>& units,
                             bool useHotStart);
    void evaluateParticle(Particle& particle, const std::vector<Task>& tasks,
                          const std::vector<OwnUnit>& units);
    void updatePersonalBest();
    void updateExternalArchive();
    void selectGlobalLeaders();
    void updateParticlesVelocityAndPosition(const std::vector<Task>& tasks,
                                            const std::vector<OwnUnit>& units);

    double calculateSuccessProbability(const Task& task, const OwnUnit& unit, int sequencePosition);
    double calculateTargetStrategicValue(const Task& task);
    double calculateMissionCost(const Task& task, const OwnUnit& unit, int sequencePosition);
    double calculateTaskRisk(const Task& task, const OwnUnit& unit);
    double calculateTaskEffectiveness(const Task& task, const OwnUnit& unit);
    double calculateTaskExecutionTime(const Task& task, const OwnUnit& unit, int sequencePosition,
                                      double previousTasksTime);
    double checkConstraints(const Particle& particle, const std::vector<Task>& tasks,
                            const std::vector<OwnUnit>& units,
                            const std::map<int, std::vector<std::pair<int, int>>>& assignments);
    std::vector<OwnUnit> filterAvailableUnits(const std::vector<OwnUnit>& allUnits);
    std::vector<Task> filterUnassignedTasks(const std::vector<Task>& allTasks);
    double calculateDistance(const Position3D& a, const Position3D& b);
    bool checkConvergence();
    PlanningOutput createDefaultOutput(std::vector<Task>& tasks, const std::vector<OwnUnit>& units);
    PlanningOutput selectFinalSolution(std::vector<Task>& tasks, const std::vector<OwnUnit>& units);
    void updateTaskPrioritiesFromSolution(const Particle& solution, std::vector<Task>& tasks,
                                          const std::vector<OwnUnit>& units);
    int calculatePriorityFromAllocationInfo(bool isAssigned, int earliestSeqPosition,
                                            double threatLevel, double strategicValue);

    PlanningOutput decodeParticleToOutput(const Particle& particle, const std::vector<Task>& tasks,
                                          const std::vector<OwnUnit>& units);

    bool dominates(const Particle& a, const Particle& b) const;
    std::vector<Particle> selectByCrowdingDistance(const std::vector<Particle>& solutions,
                                                   size_t targetSize);
    std::vector<double> calculateAllCrowdingDistances(const std::vector<Particle>& solutions);

    void applyLocalSearch(Particle& particle, const std::vector<Task>& tasks,
                          const std::vector<OwnUnit>& units);
};
