// GeneticAlgorithmWTA.cpp
#include "GeneticAlgorithmWTA.h"

GeneticAlgorithmWTA::GeneticAlgorithmWTA(int pop_size, int max_gen, 
                                       double cross_rate, double mut_rate)
    : population_size(pop_size), max_generations(max_gen),
      crossover_rate(cross_rate), mutation_rate(mut_rate) {
    rng.seed(42);  // 固定随机种子，保证多次调用结果一致
}

void GeneticAlgorithmWTA::setInputData(const std::vector<Position3D>& our_platforms,
                                     const std::vector<Position3D>& enemy_targets,
                                     const std::vector<double>& target_values,
                                     const std::vector<PlatformType>& platform_types,
                                     const std::vector<TargetType>& target_types,
                                     const std::vector<std::vector<double>>& effectiveness_matrix) {
    this->our_platforms = our_platforms;    
    this->enemy_targets = enemy_targets;    
    this->target_values = target_values;
    this->platform_types = platform_types;
    this->target_types = target_types;
    this->effectiveness_matrix = effectiveness_matrix;
}

bool GeneticAlgorithmWTA::canPlatformAttackTarget(int platform_idx, int target_idx) const {
    // 只有战斗机（ZDJ）才能进行火力打击
    if (platform_types[platform_idx] != ZDJ) {
        return false;
    }
    return true;
}

double GeneticAlgorithmWTA::calculatePriorityPenalty(const Chromosome& chromosome) {
    double penalty = 0.0;
    const double PRIORITY_PENALTY_WEIGHT = 100.0;  // 降低惩罚权重
    
    // 统计各种目标是否被攻击，以及场上是否存在各种有效目标
    bool yj_attacked = false;
    bool zdj_attacked = false;
    bool wrj_attacked = false;
    
    bool yj_exist = false;
    bool zdj_exist = false;
    bool wrj_exist = false;
    
    // 先遍历所有目标，看场上有哪些有效目标
    for (size_t j = 0; j < enemy_targets.size(); j++) {
        if (target_values[j] > 0.0) {
            switch (target_types[j]) {
                case ENEMY_YJ: yj_exist = true; break;
                case ENEMY_ZDJ: zdj_exist = true; break;
                case ENEMY_WRJ: wrj_exist = true; break;
            }
        }
    }
    
    // 再看哪些类型被攻击了
    for (size_t i = 0; i < chromosome.assignment.size(); i++) {
        int target_idx = chromosome.assignment[i];
        if (target_idx != -1 && platform_types[i] == ZDJ) {
            switch (target_types[target_idx]) {
                case ENEMY_YJ: yj_attacked = true; break;
                case ENEMY_ZDJ: zdj_attacked = true; break;
                case ENEMY_WRJ: wrj_attacked = true; break;
            }
        }
    }
    
    // 优先级惩罚逻辑：只有当高优目标存在且未被攻击时，才惩罚攻击低优目标
    if (wrj_attacked && zdj_exist && !zdj_attacked) {
        penalty += PRIORITY_PENALTY_WEIGHT;
    }
    if (zdj_attacked && yj_exist && !yj_attacked) {
        penalty += PRIORITY_PENALTY_WEIGHT;
    }
    if (wrj_attacked && yj_exist && !yj_attacked) {
        penalty += PRIORITY_PENALTY_WEIGHT * 2;  // 无人机被攻击而预警机（存在却）未攻击，惩罚更大
    }
    
    return penalty;
}

double GeneticAlgorithmWTA::calculateFitness(const Chromosome& chromosome) {
    double total_effectiveness = 0.0;
    
    // 统计每个目标被攻击的次数和攻击了多少个不同目标
    std::vector<int> target_attack_count(enemy_targets.size(), 0);
    bool has_duplicate = false;
    
    // 计算预期总作战效益：Σ(Pij × vj)
    for (size_t i = 0; i < chromosome.assignment.size(); i++) {
        int target_idx = chromosome.assignment[i];
        if (target_idx != -1) {
            // 检查是否只有战斗机在攻击
            if (!canPlatformAttackTarget(i, target_idx)) {
                return -1e9;
            }
            
            target_attack_count[target_idx]++;
            if (target_attack_count[target_idx] > 1) {
                has_duplicate = true;
            }
            
            double kill_prob = effectiveness_matrix[i][target_idx];
            double target_value = target_values[target_idx];
            total_effectiveness += kill_prob * target_value;
        }
    }
    
    // 如果有重复攻击，给予极大惩罚
    if (has_duplicate) {
        return -1e9;
    }
    
    // 计算攻击了多少个不同目标
    int distinct_targets = 0;
    for (int count : target_attack_count) {
        if (count > 0) distinct_targets++;
    }
    
    // 添加目标覆盖奖励（鼓励攻击更多目标）
    double coverage_bonus = 0.0;
    if (distinct_targets >= 2) {  // 如果攻击了至少2个不同目标
        coverage_bonus = 0.1 * distinct_targets;  // 每个目标奖励0.1
    }
    
    // 惩罚项：优先级惩罚
    double priority_penalty = calculatePriorityPenalty(chromosome);
    
    return total_effectiveness + coverage_bonus - priority_penalty;
}

void GeneticAlgorithmWTA::initializePopulation() {
    population.clear();
    size_t num_platforms = our_platforms.size();
    int num_targets = enemy_targets.size();
    
    // 收集所有有效目标的ID（价值 > 0 的认为是有效目标）
    std::vector<int> valid_targets;
    for (int j = 0; j < num_targets; j++) {
        if (target_values[j] > 0.0) {
            valid_targets.push_back(j);
        }
    }
    
    std::uniform_real_distribution<double> prob_dist(0.0, 1.0);
    
    for (int i = 0; i < population_size; i++) {
        Chromosome chromosome(num_platforms);
        
        // 随机初始化染色体
        for (size_t j = 0; j < num_platforms; j++) {
            // 只有战斗机才能分配目标，且必须有有效目标可选
            if (platform_types[j] == ZDJ && !valid_targets.empty() && prob_dist(rng) < 0.7) {
                // 从有效目标池中随机选一个
                std::uniform_int_distribution<int> valid_idx_dist(0, valid_targets.size() - 1);
                chromosome.assignment[j] = valid_targets[valid_idx_dist(rng)];
            } else {
                chromosome.assignment[j] = -1;  // 非战斗机或不分配
            }
        }
        
        // 计算初始适应度
        chromosome.fitness = calculateFitness(chromosome);
        population.push_back(chromosome);
    }
}

GeneticAlgorithmWTA::Chromosome GeneticAlgorithmWTA::selection() {
    std::uniform_int_distribution<int> dist(0, population_size - 1);
    
    // 锦标赛选择：随机选择两个个体，返回适应度更高的
    Chromosome candidate1 = population[dist(rng)];
    Chromosome candidate2 = population[dist(rng)];
    
    return (candidate1.fitness > candidate2.fitness) ? candidate1 : candidate2;
}

std::pair<GeneticAlgorithmWTA::Chromosome, GeneticAlgorithmWTA::Chromosome> 
GeneticAlgorithmWTA::crossover(const Chromosome& parent1, const Chromosome& parent2) {
    Chromosome child1(parent1.assignment.size());
    Chromosome child2(parent2.assignment.size());
    
    std::uniform_real_distribution<double> prob_dist(0.0, 1.0);
    
    // 按交叉概率决定是否进行交叉
    if (prob_dist(rng) < crossover_rate) {
        // 单点交叉
        std::uniform_int_distribution<size_t> point_dist(1, parent1.assignment.size() - 2);
        size_t crossover_point = point_dist(rng);
        
        for (size_t i = 0; i < parent1.assignment.size(); i++) {
            if (i < crossover_point) {
                child1.assignment[i] = parent1.assignment[i];
                child2.assignment[i] = parent2.assignment[i];
            } else {
                child1.assignment[i] = parent2.assignment[i];
                child2.assignment[i] = parent1.assignment[i];
            }
        }
        
        // 修复可能出现的重复分配
        repairChromosome(child1);
        repairChromosome(child2);
    } else {
        // 不交叉，直接复制父代
        child1.assignment = parent1.assignment;
        child2.assignment = parent2.assignment;
        child1.fitness = parent1.fitness;
        child2.fitness = parent2.fitness;
    }
    
    return {child1, child2};
}

void GeneticAlgorithmWTA::mutate(Chromosome& chromosome) {
    std::uniform_real_distribution<double> prob_dist(0.0, 1.0);
    
    // 先统计哪些目标已经被分配
    std::vector<bool> target_taken(enemy_targets.size(), false);
    for (size_t i = 0; i < chromosome.assignment.size(); i++) {
        if (chromosome.assignment[i] != -1) {
            target_taken[chromosome.assignment[i]] = true;
        }
    }
    
    // 为每个战斗机选择目标时考虑优先级和效益
    for (size_t i = 0; i < chromosome.assignment.size(); i++) {
        if (platform_types[i] != ZDJ) continue;  // 只有战斗机可以攻击
        
        if (prob_dist(rng) < mutation_rate) {
            // 获取当前分配的目标
            int current_target = chromosome.assignment[i];
            
            // 如果当前没有分配目标，或者有30%概率重新分配
            if (current_target == -1 || prob_dist(rng) < 0.3) {
                // 基于优先级和效益选择新目标，排除已被分配的目标
                double best_score = -1.0;
                int best_target = -1;
                
                for (size_t j = 0; j < enemy_targets.size(); j++) {
                    // 跳过无效目标（价值<=0的认为是无效占位槽）
                    if (target_values[j] <= 0.0) {
                        continue;
                    }
                    
                    // 跳过已被其他飞机攻击的目标
                    if (target_taken[j] && j != static_cast<size_t>(current_target)) {
                        continue;
                    }
                    
                    // 计算这个目标的分数 = 基础效益 + 优先级加成
                    double base_score = effectiveness_matrix[i][j] * target_values[j];
                    double priority_bonus = 0.0;
                    
                    // 优先级加成
                    switch (target_types[j]) {
                        case ENEMY_YJ: priority_bonus = 0.5; break;   // 预警机最高优先级
                        case ENEMY_ZDJ: priority_bonus = 0.3; break;  // 战斗机次之
                        case ENEMY_WRJ: priority_bonus = 0.1; break;  // 无人机最低
                    }
                    
                    double total_score = base_score + priority_bonus;
                    
                    if (total_score > best_score) {
                        best_score = total_score;
                        best_target = j;
                    }
                }
                
                // 更新目标占用状态
                if (current_target != -1) {
                    target_taken[current_target] = false;
                }
                if (best_target != -1) {
                    target_taken[best_target] = true;
                    chromosome.assignment[i] = best_target;
                }
            }
        }
    }
}

std::vector<int> GeneticAlgorithmWTA::run() {
    // 每次run()前重置随机种子，保证多次调用结果完全一致
    rng.seed(42);
    
    // 1. 种群初始化
    initializePopulation();
    
    // 2. 进化迭代
    for (int gen = 0; gen < max_generations; gen++) {
        std::vector<Chromosome> new_population;
        
        // 精英保留策略：保留当前最优个体
        auto best_it = std::max_element(population.begin(), population.end(),
            [](const Chromosome& a, const Chromosome& b) { return a.fitness < b.fitness; });
        new_population.push_back(*best_it);
        
        // 生成新种群
        while (new_population.size() < static_cast<size_t>(population_size)) {
            // 选择父代
            Chromosome parent1 = selection();
            Chromosome parent2 = selection();
            
            // 交叉产生子代
            auto children = crossover(parent1, parent2);
            
            // 变异
            mutate(children.first);
            mutate(children.second);
            
            // 计算子代适应度
            children.first.fitness = calculateFitness(children.first);
            children.second.fitness = calculateFitness(children.second);
            
            // 加入新种群
            new_population.push_back(children.first);
            if (new_population.size() < static_cast<size_t>(population_size)) {
                new_population.push_back(children.second);
            }
        }
        
        // 更新种群
        population = new_population;
        
        // 输出进化进度
        if (gen % 50 == 0) {
            auto best = std::max_element(population.begin(), population.end(),
                [](const Chromosome& a, const Chromosome& b) { return a.fitness < b.fitness; });
            std::cout << "Generation " << gen << ", Best Fitness: " << best->fitness << std::endl;
        }
    }
    
    // 3. 输出最优解
    auto best = std::max_element(population.begin(), population.end(),
        [](const Chromosome& a, const Chromosome& b) { return a.fitness < b.fitness; });
    
    return best->assignment;
}
void GeneticAlgorithmWTA::repairChromosome(Chromosome& chromosome) {
    // 统计哪些目标已被分配
    std::vector<int> target_assignments(enemy_targets.size(), 0);
    for (size_t i = 0; i < chromosome.assignment.size(); i++) {
        if (chromosome.assignment[i] != -1 && platform_types[i] == ZDJ) {
            target_assignments[chromosome.assignment[i]]++;
        }
    }
    
    // 修复重复分配
    for (size_t j = 0; j < enemy_targets.size(); j++) {
        if (target_assignments[j] > 1) {
            // 找到所有攻击这个目标的战斗机
            std::vector<int> attackers;
            for (size_t i = 0; i < chromosome.assignment.size(); i++) {
                if (chromosome.assignment[i] == static_cast<int>(j) && 
                    platform_types[i] == ZDJ) {
                    attackers.push_back(i);
                }
            }
            
            // 保留第一个，其他的重新分配到未占用的目标
            for (size_t k = 1; k < attackers.size(); k++) {
                // 寻找未分配的目标
                int new_target = -1;
                for (size_t t = 0; t < enemy_targets.size(); t++) {
                    if (target_assignments[t] == 0 && target_values[t] > 0.0) {
                        new_target = t;
                        break;
                    }
                }
                
                if (new_target != -1) {
                    chromosome.assignment[attackers[k]] = new_target;
                    target_assignments[j]--;
                    target_assignments[new_target]++;
                } else {
                    // 所有目标都已分配，这个飞机不攻击
                    chromosome.assignment[attackers[k]] = -1;
                }
            }
        }
    }
}
