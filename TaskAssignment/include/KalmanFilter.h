#pragma once
#include "DataTypes.h"
#include <Eigen/Dense>
#include <vector>
#include <memory>

/**
 * @brief 卡尔曼滤波器类，用于目标跟踪
 * 
 * 实现完整的卡尔曼滤波算法，包括：
 * 1. 航迹初始化
 * 2. 状态预测
 * 3. 测量更新
 * 4. 协方差管理
 * 5. 新息检验
 */
class KalmanFilter {
public:
    /**
     * @brief 状态向量维度定义
     */
    enum StateDim {
        DIM_X = 9,      // 位置(x,y,z), 速度(vx,vy,vz), 加速度(ax,ay,az)
        DIM_MEAS = 6    // 测量的维度 (位置+速度或仅位置)
    };

    /**
     * @brief 构造函数
     * @param use_acceleration 是否使用加速度作为状态变量
     * @param measurement_type 测量类型 (0: 仅位置, 1: 位置+速度)
     */
    KalmanFilter(bool use_acceleration = true, int measurement_type = 0);
    
    /**
     * @brief 析构函数
     */
    ~KalmanFilter();

    /**
     * @brief 初始化卡尔曼滤波器
     * @param initial_pos 初始位置
     * @param initial_vel 初始速度 (可选)
     * @param initial_acc 初始加速度 (可选)
     * @param dt 采样时间间隔
     * @return 是否初始化成功
     */
    bool initialize(const Position3D& initial_pos, 
                   const Position3D& initial_vel = Position3D(),
                   const Position3D& initial_acc = Position3D(),
                   double dt = 1.0);

    /**
     * @brief 预测下一个状态
     * @param dt 时间步长
     * @return 预测的状态
     */
    Eigen::VectorXd predict(double dt);

    /**
     * @brief 更新滤波器状态
     * @param measurement 测量值 (位置或位置+速度)
     * @param dt 时间步长
     * @param r 测量噪声协方差 (可选)
     * @return 是否更新成功
     */
    bool update(const Eigen::VectorXd& measurement, double dt, 
                const Eigen::MatrixXd& r = Eigen::MatrixXd());

    /**
     * @brief 使用位置测量进行更新
     * @param pos 位置测量
     * @param dt 时间步长
     * @return 是否更新成功
     */
    bool updateWithPosition(const Position3D& pos, double dt);

    /**
     * @brief 使用位置和速度测量进行更新
     * @param pos 位置测量
     * @param vel 速度测量
     * @param dt 时间步长
     * @return 是否更新成功
     */
    bool updateWithPositionVelocity(const Position3D& pos, const Position3D& vel, double dt);

    /**
     * @brief 获取当前估计位置
     * @return 估计位置
     */
    Position3D getEstimatedPosition() const;

    /**
     * @brief 获取当前估计速度
     * @return 估计速度
     */
    Position3D getEstimatedVelocity() const;

    /**
     * @brief 获取当前估计加速度
     * @return 估计加速度
     */
    Position3D getEstimatedAcceleration() const;

    /**
     * @brief 获取位置协方差
     * @return 位置协方差矩阵(3x3)
     */
    Eigen::Matrix3d getPositionCovariance() const;

    /**
     * @brief 获取速度协方差
     * @return 速度协方差矩阵(3x3)
     */
    Eigen::Matrix3d getVelocityCovariance() const;

    /**
     * @brief 获取滤波器状态
     * @return 状态向量
     */
    Eigen::VectorXd getState() const { return x_; }

    /**
     * @brief 获取状态协方差矩阵
     * @return 协方差矩阵
     */
    Eigen::MatrixXd getCovariance() const { return P_; }

    /**
     * @brief 检查滤波器是否已初始化
     * @return 是否已初始化
     */
    bool isInitialized() const { return initialized_; }

    /**
     * @brief 设置过程噪声协方差
     * @param q 过程噪声协方差矩阵
     */
    void setProcessNoiseCovariance(const Eigen::MatrixXd& q);

    /**
     * @brief 设置测量噪声协方差
     * @param r 测量噪声协方差矩阵
     */
    void setMeasurementNoiseCovariance(const Eigen::MatrixXd& r);

    /**
     * @brief 获取滤波器置信度 (0-1)
     * @return 置信度
     */
    double getConfidence() const;

    /**
     * @brief 重置滤波器
     */
    void reset();

    /**
     * @brief 获取新息序列
     * @return 最近的新息值
     */
    double getInnovation() const { return last_innovation_norm_; }

    /**
     * @brief 检查测量是否为异常值
     * @param measurement 测量值
     * @param dt 时间步长
     * @param gate_threshold 门限阈值 (默认3.0 sigma)
     * @return 是否为异常值
     */
    bool isOutlier(const Eigen::VectorXd& measurement, double dt, double gate_threshold = 3.0);

private:
    // 状态向量和协方差矩阵
    Eigen::VectorXd x_;          // 状态向量
    Eigen::MatrixXd P_;          // 状态协方差矩阵
    Eigen::MatrixXd Q_;          // 过程噪声协方差
    Eigen::MatrixXd R_;          // 测量噪声协方差
    Eigen::MatrixXd F_;          // 状态转移矩阵
    Eigen::MatrixXd H_;          // 测量矩阵
    
    bool initialized_;           // 滤波器是否已初始化
    bool use_acceleration_;      // 是否使用加速度
    int measurement_type_;       // 测量类型
    double last_innovation_norm_; // 最后的新息范数
    
    // 初始化参数
    double dt_;                  // 采样时间间隔
    double pos_noise_;           // 位置测量噪声
    double vel_noise_;           // 速度测量噪声
    double acc_noise_;           // 加速度过程噪声

    /**
     * @brief 计算状态转移矩阵
     * @param dt 时间步长
     */
    void computeStateTransitionMatrix(double dt);

    /**
     * @brief 计算过程噪声协方差矩阵
     * @param dt 时间步长
     */
    void computeProcessNoiseCovariance(double dt);

    /**
     * @brief 计算测量矩阵
     */
    void computeMeasurementMatrix();

    /**
     * @brief 计算测量噪声协方差矩阵
     */
    void computeMeasurementNoiseCovariance();

    /**
     * @brief 执行预测步骤
     * @param dt 时间步长
     */
    void performPrediction(double dt);

    /**
     * @brief 执行更新步骤
     * @param z 测量值
     * @param r 测量噪声协方差
     */
    void performUpdate(const Eigen::VectorXd& z, const Eigen::MatrixXd& r);
};
