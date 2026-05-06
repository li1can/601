#ifndef PARTICLESWARMOPTIMIZATION_H
#define PARTICLESWARMOPTIMIZATION_H

#include <vector>
#include <utility>
#include <random>
#include <iostream>
#include <cmath>
#include "common.h"


class ParticleSwarmOptimization {
public:
    // 决策变量向量 - 对应任务要求中的 {雷达开机时刻, 导弹发射数量, 发射时间点, 脱离时刻}
    struct DecisionVariables {
        double radar_on_time;    // 雷达开机时刻
        int missile_count;       // 导弹发射数量
        double launch_time;      // 发射时间点
        double breakaway_time;   // 脱离时刻
        
        // 向量转换方法 - 实现粒子位置向量与决策变量的映射
        std::vector<double> toVector() const;
        void fromVector(const std::vector<double>& vec);
    };

    // 构造函数 - PSO算法参数输入
    ParticleSwarmOptimization(int pop_size = 50, int max_iter = 100, 
                            double inertia = 0.7, double cognitive = 1.5, double social = 1.5);
    
    // 主要输入接口 - 战场态势数据和杀伤概率输入
 void setInputData(const Position3D& our_pos,
                     const Position3D& target_pos,
                     const Velocity3D& target_vel,    
                     double kill_probability);
    
    // 主要输出接口 - 返回最优火力打击策略
    DecisionVariables run();

    // 公有方法，供外部调用分析结果
    double calculateSurvivalCost(const DecisionVariables& dv);
    double calculateResourceCost(const DecisionVariables& dv);

private:
    // 粒子结构体 - 对应任务要求中的粒子定义
    struct Particle {
        std::vector<double> position;      // 位置向量（决策变量向量）
        std::vector<double> velocity;      // 速度向量
        std::vector<double> best_position; // 个体历史最优位置
        double best_fitness;               // 个体历史最优适应度
        double current_fitness;            // 当前适应度
        
        Particle(int dim);
    };

    // 输入参数 - 实时战场态势数据
    Position3D our_position;      // 三维位置
    Position3D target_position;   // 三维位置
    Velocity3D target_velocity;   // 三维速度
    double kill_probability;                     // 杀伤概率
    
    // PSO算法参数
    int population_size;                   // 种群大小
    int max_iterations;                    // 最大迭代次数
    int dimension;                         // 问题维度（4个决策变量）
    double inertia_weight;                 // 惯性权重
    double cognitive_weight;               // 认知权重
    double social_weight;                  // 社会权重
    
    // 算法状态
    std::vector<Particle> particles;       // 粒子群
    std::vector<double> global_best_position;  // 全局最优位置（决策变量向量）
    double global_best_fitness;            // 全局最优适应度
    
    // 约束条件集 - 对应任务要求中的约束条件
    std::vector<std::pair<double, double>> bounds;

    // 内部核心方法
    double calculateFitness(const std::vector<double>& position);  // 综合成本函数
    bool checkConstraints(const DecisionVariables& dv);           // 约束检查
    void initializeParticles();                                   // 种群初始化
};

#endif
