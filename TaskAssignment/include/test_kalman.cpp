#include <cmath>
#include <iomanip>
#include <iostream>
#include <random>
#include <vector>

#include "DataTypes.h"  // 确保包含 Position3D 的定义
#include "KalmanFilter.h"

// 计算两点之间的距离（用于计算误差）
double calculateError(const Position3D& p1, const Position3D& p2) {
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    double dz = p1.z - p2.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

int main() {
    std::cout << "=== Kalman Filter Standalone Test ===" << std::endl;

    // 1. 初始化滤波器设置
    double dt = 1.0;         // 步长 1 秒
    bool use_accel = false;  // 使用匀速模型
    int meas_type = 0;       // 仅测量位置

    KalmanFilter kf(use_accel, meas_type);

    // 2. 设定目标的真实初始状态
    Position3D true_pos{0.0, 0.0, 1000.0};
    Position3D true_vel{50.0, 20.0, 0.0};  // 每秒向 X 移动 50m，向 Y 移动 20m
    Position3D zero_acc{0.0, 0.0, 0.0};

    // 3. 初始化滤波器 (假设初始观测完美)
    kf.initialize(true_pos, true_vel, zero_acc, dt);

    // 4. 设置随机噪声生成器 (模拟雷达误差，标准差 30 米)
    std::default_random_engine generator(12345);  // 固定种子以便结果可复现
    std::normal_distribution<double> noise(0.0, 30.0);

    // 记录统计数据
    double total_meas_error = 0.0;
    double total_est_error = 0.0;
    int steps = 50;  // 模拟 50 秒

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Step | True X  | Meas X  | Est X   | Meas Err | Est Err" << std::endl;
    std::cout << "-------------------------------------------------------" << std::endl;

    // 5. 开始模拟循环
    for (int i = 1; i <= steps; ++i) {
        // --- A. 更新真实物理状态 ---
        true_pos.x += true_vel.x * dt;
        true_pos.y += true_vel.y * dt;
        true_pos.z += true_vel.z * dt;

        // --- B. 生成带有噪声的观测值 ---
        Position3D meas_pos;
        meas_pos.x = true_pos.x + noise(generator);
        meas_pos.y = true_pos.y + noise(generator);
        meas_pos.z = true_pos.z + noise(generator);

        // --- C. 核心：调用卡尔曼滤波 ---
        kf.predict(dt);                       // 预测状态
        kf.updateWithPosition(meas_pos, dt);  // 用带噪声的观测值更新

        Position3D est_pos = kf.getEstimatedPosition();  // 获取滤波后的平滑位置

        // --- D. 计算并打印误差 ---
        double meas_err = calculateError(true_pos, meas_pos);
        double est_err = calculateError(true_pos, est_pos);

        total_meas_error += meas_err;
        total_est_error += est_err;

        // 每 5 步打印一次，避免输出过多
        if (i % 5 == 0) {
            std::cout << std::setw(4) << i << " | " << std::setw(7) << true_pos.x << " | "
                      << std::setw(7) << meas_pos.x << " | " << std::setw(7) << est_pos.x << " | "
                      << std::setw(8) << meas_err << " | " << std::setw(7) << est_err << std::endl;
        }
    }

    std::cout << "-------------------------------------------------------" << std::endl;
    std::cout << "Average Measurement Error : " << (total_meas_error / steps) << " meters"
              << std::endl;
    std::cout << "Average Estimated Error   : " << (total_est_error / steps) << " meters"
              << std::endl;

    if (total_est_error < total_meas_error) {
        std::cout << "\n[SUCCESS] The Kalman Filter effectively reduced the noise!" << std::endl;
    } else {
        std::cout << "\n[WARNING] The filter did not perform better than raw measurements. Check "
                     "covariance matrices."
                  << std::endl;
    }

    return 0;
}