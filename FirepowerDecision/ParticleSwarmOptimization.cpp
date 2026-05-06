#include "ParticleSwarmOptimization.h"

// 粒子构造函数
ParticleSwarmOptimization::Particle::Particle(int dim) 
    : position(dim, 0.0), velocity(dim, 0.0), 
      best_position(dim, 0.0), best_fitness(-1e9), current_fitness(0.0) {}

// 决策变量转换为向量
std::vector<double> ParticleSwarmOptimization::DecisionVariables::toVector() const {
    return {radar_on_time, static_cast<double>(missile_count), launch_time, breakaway_time};
}

// 向量转换为决策变量
void ParticleSwarmOptimization::DecisionVariables::fromVector(const std::vector<double>& vec) {
    radar_on_time = vec[0];
    missile_count = static_cast<int>(vec[1]);
    launch_time = vec[2];
    breakaway_time = vec[3];
}

// PSO构造函数 - 初始化算法参数和约束边界
ParticleSwarmOptimization::ParticleSwarmOptimization(int pop_size, int max_iter, 
                                                   double inertia, double cognitive, double social)
    : population_size(pop_size), max_iterations(max_iter), dimension(4),
      inertia_weight(inertia), cognitive_weight(cognitive), social_weight(social),
      global_best_fitness(-1e9), kill_probability(0.0) {
    
    // 调整边界约束，确保脱离时机远大于发射时机
    bounds = {
        {0.0, 60.0},      // 雷达开机时刻 [0, 60]秒
        {1.0, 4.0},       // 导弹发射数量 [1, 4]枚
        {15.0, 120.0},    // 发射时间点 [15, 120]秒（提高最小值）
        {60.0, 180.0}     // 脱离时刻 [60, 180]秒（提高最小值）
    };
}

// 输入数据设置 - 接收战场态势和杀伤概率
void ParticleSwarmOptimization::setInputData(const Position3D& our_pos,
                                           const Position3D& target_pos,
                                           const Velocity3D& target_vel,  
                                           double kill_probability) {
    this->our_position = our_pos;
    this->target_position = target_pos;
    this->target_velocity = target_vel;
    this->kill_probability = kill_probability;
}

// 生存成本计算 - 对应任务要求中的 R_survive(d)
double ParticleSwarmOptimization::calculateSurvivalCost(const DecisionVariables& dv) {
    // 暴露时间越长，生存成本越高
    double exposure_time = dv.breakaway_time - dv.radar_on_time;
    return exposure_time / 100.0;  // 归一化处理
}

// 资源成本计算 - 对应任务要求中的 C_resource(d)
double ParticleSwarmOptimization::calculateResourceCost(const DecisionVariables& dv) {
    // 导弹成本和燃料成本
    double missile_cost = dv.missile_count * 0.2;    // 每枚导弹成本权重
    double fuel_cost = dv.breakaway_time / 200.0;    // 任务时间成本权重
    return missile_cost + fuel_cost;
}

// 约束检查 - 对应任务要求中的约束处理
bool ParticleSwarmOptimization::checkConstraints(const DecisionVariables& dv) {
    // 战术动作时序约束 - 修复：使用严格不等式
    if (dv.radar_on_time >= dv.launch_time) return false;        // 雷达必须在发射前开机
    if (dv.launch_time >= dv.breakaway_time) return false;       // 发射必须在脱离前（严格）
    if (dv.launch_time - dv.radar_on_time < 5.0) return false;   // 最小雷达准备时间
    
    // 增加最小攻击持续时间约束
    if (dv.breakaway_time - dv.launch_time < 10.0) return false; // 最小攻击持续时间10秒
    
    // 决策变量边界约束
    if (dv.radar_on_time < bounds[0].first || dv.radar_on_time > bounds[0].second) return false;
    if (dv.missile_count < static_cast<int>(bounds[1].first) || dv.missile_count > static_cast<int>(bounds[1].second)) return false;
    if (dv.launch_time < bounds[2].first || dv.launch_time > bounds[2].second) return false;
    if (dv.breakaway_time < bounds[3].first || dv.breakaway_time > bounds[3].second) return false;
    
    return true;
}

// 综合成本函数 - 对应任务要求中的适应度评估
double ParticleSwarmOptimization::calculateFitness(const std::vector<double>& position) {
    // 将位置向量转换为决策变量
    DecisionVariables dv;
    dv.fromVector(position);
    
    // 约束处理：违反约束返回极差适应度
    if (!checkConstraints(dv)) {
        return -1e9;
    }
    
    // 计算三个成本分量
    double survival_cost = calculateSurvivalCost(dv);    // 生存成本
    double resource_cost = calculateResourceCost(dv);    // 资源成本
    
    // 多目标加权聚合：min J(d) = w1*R_survive + w2*C_resource - w3*P_kill
    double w1 = 0.4;  // 生存成本权重
    double w2 = 0.3;  // 资源成本权重
    double w3 = 0.3;  // 杀伤概率权重
    
    double total_cost = w1 * survival_cost + w2 * resource_cost - w3 * kill_probability;
    
    // 转换为适应度（越大越好）
    return -total_cost;
}

// 种群初始化 - 对应任务要求中的粒子编码与种群初始化
void ParticleSwarmOptimization::initializeParticles() {
    particles.clear();
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    std::mt19937 rng(42);  // 固定随机种子
    
    for (int i = 0; i < population_size; i++) {
        Particle particle(dimension);
        
        // 在合法解空间内随机初始化粒子位置
        for (int j = 0; j < dimension; j++) {
            double range = bounds[j].second - bounds[j].first;
            particle.position[j] = bounds[j].first + dist(rng) * range;
        }
        
        // 随机初始化粒子速度
        for (int j = 0; j < dimension; j++) {
            double range = bounds[j].second - bounds[j].first;
            particle.velocity[j] = -0.1 * range + dist(rng) * 0.2 * range;
        }
        
        // 计算初始适应度
        particle.current_fitness = calculateFitness(particle.position);
        particle.best_position = particle.position;
        particle.best_fitness = particle.current_fitness;
        
        particles.push_back(particle);
        
        // 更新全局最优
        if (particle.current_fitness > global_best_fitness) {
            global_best_fitness = particle.current_fitness;
            global_best_position = particle.position;
        }
    }
}

// 主算法流程 - 对应任务要求中的迭代优化循环
ParticleSwarmOptimization::DecisionVariables ParticleSwarmOptimization::run() {
    // 1. 种群初始化
    initializeParticles();
    std::mt19937 rng(42);  // 固定随机种子
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    
    // 2. 迭代优化
    for (int iter = 0; iter < max_iterations; iter++) {
        for (auto& particle : particles) {
            // 速度更新 - 核心驱动环节
            for (int j = 0; j < dimension; j++) {
                double r1 = dist(rng);
                double r2 = dist(rng);
                
                particle.velocity[j] = inertia_weight * particle.velocity[j] +
                                     cognitive_weight * r1 * (particle.best_position[j] - particle.position[j]) +
                                     social_weight * r2 * (global_best_position[j] - particle.position[j]);
                
                // 速度限制
                double max_velocity = 0.2 * (bounds[j].second - bounds[j].first);
                if (particle.velocity[j] > max_velocity) particle.velocity[j] = max_velocity;
                if (particle.velocity[j] < -max_velocity) particle.velocity[j] = -max_velocity;
            }
            
            // 位置更新
            for (int j = 0; j < dimension; j++) {
                particle.position[j] += particle.velocity[j];
                
                // 边界处理
                if (particle.position[j] < bounds[j].first) {
                    particle.position[j] = bounds[j].first;
                    particle.velocity[j] *= -0.5;
                }
                if (particle.position[j] > bounds[j].second) {
                    particle.position[j] = bounds[j].second;
                    particle.velocity[j] *= -0.5;
                }
            }
            
            // 适应度评估
            particle.current_fitness = calculateFitness(particle.position);
            
            // 个体最优更新
            if (particle.current_fitness > particle.best_fitness) {
                particle.best_fitness = particle.current_fitness;
                particle.best_position = particle.position;
                
                // 全局最优更新
                if (particle.current_fitness > global_best_fitness) {
                    global_best_fitness = particle.current_fitness;
                    global_best_position = particle.position;
                }
            }
        }
        
        // 进度输出
        if (iter % 20 == 0) {
            std::cout << "Iteration " << iter << ", Best Fitness: " << global_best_fitness << std::endl;
        }
    }
    
    // 3. 输出最优解 - 对应任务要求中的输出
    DecisionVariables result;
    result.fromVector(global_best_position);
    return result;
}
