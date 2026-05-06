// GeneticAlgorithmWTA.h
#ifndef GENETICALGORITHMWTA_H
#define GENETICALGORITHMWTA_H

#include <vector>
#include <utility>
#include <random>
#include <iostream>
#include <algorithm>
#include <cmath>
#include "common.h"

class GeneticAlgorithmWTA {
public:
    // 平台类型枚举
    enum PlatformType { YJ, ZDJ, WRJ };
    
    // 目标类型枚举
    enum TargetType { ENEMY_YJ, ENEMY_ZDJ, ENEMY_WRJ };
    
    GeneticAlgorithmWTA(int pop_size = 100, int max_gen = 200, 
                       double cross_rate = 0.8, double mut_rate = 0.1);
    
    // 设置输入数据
    void setInputData(const std::vector<Position3D>& our_platforms,      
                     const std::vector<Position3D>& enemy_targets,       
                     const std::vector<double>& target_values,
                     const std::vector<PlatformType>& platform_types,
                     const std::vector<TargetType>& target_types,
                     const std::vector<std::vector<double>>& effectiveness_matrix);
    
    // 运行遗传算法
    std::vector<int> run();

private:
    struct Chromosome {
        std::vector<int> assignment;  // 染色体编码：平台i分配的目标j
        double fitness;               // 适应度值
        Chromosome(int size = 0) : assignment(size, -1), fitness(0.0) {}
    };

    // 输入参数
    std::vector<Position3D> our_platforms;      // 我方位置
    std::vector<Position3D> enemy_targets;      // 敌方位置
    std::vector<double> target_values;          // 目标价值向量
    std::vector<PlatformType> platform_types;   // 我方平台类型
    std::vector<TargetType> target_types;       // 敌方目标类型
    std::vector<std::vector<double>> effectiveness_matrix;  // 作战效能矩阵Pij
    
    // 算法参数
    int population_size;
    int max_generations;
    double crossover_rate;
    double mutation_rate;
    
    std::vector<Chromosome> population;
    std::mt19937 rng;

    // 内部方法
    double calculateFitness(const Chromosome& chromosome);
    double calculatePriorityPenalty(const Chromosome& chromosome);
    bool canPlatformAttackTarget(int platform_idx, int target_idx) const;
    void initializePopulation();
    Chromosome selection();
    std::pair<Chromosome, Chromosome> crossover(const Chromosome& parent1, const Chromosome& parent2);
    void repairChromosome(Chromosome& chromosome);
    void mutate(Chromosome& chromosome);
};

#endif
