#define _USE_MATH_DEFINES
#include "KalmanFilter.h"

#include <cmath>
#include <iostream>

// 常量定义
namespace {
const double DEFAULT_POS_NOISE = 10.0;   // 默认位置测量噪声 (米)
const double DEFAULT_VEL_NOISE = 5.0;    // 默认速度测量噪声 (米/秒)
const double DEFAULT_ACC_NOISE = 2.0;    // 默认加速度过程噪声 (米/秒²)
const double GRAVITY = 9.81;             // 重力加速度
const double DEG_TO_RAD = M_PI / 180.0;  // 角度转弧度
}  // namespace

KalmanFilter::KalmanFilter(bool use_acceleration, int measurement_type)
    : initialized_(false),
      use_acceleration_(use_acceleration),
      measurement_type_(measurement_type),
      last_innovation_norm_(0.0),
      dt_(1.0),
      pos_noise_(DEFAULT_POS_NOISE),
      vel_noise_(DEFAULT_VEL_NOISE),
      acc_noise_(DEFAULT_ACC_NOISE) {
    int state_dim = use_acceleration_ ? DIM_X : 6;  // 如果不使用加速度，状态维度为6
    x_ = Eigen::VectorXd::Zero(state_dim);
    P_ = Eigen::MatrixXd::Identity(state_dim, state_dim) * 1000.0;  // 初始不确定度较大

    // 初始化默认噪声协方差
    int meas_dim = (measurement_type_ == 1) ? 6 : 3;
    R_ = Eigen::MatrixXd::Identity(meas_dim, meas_dim);
    Q_ = Eigen::MatrixXd::Identity(state_dim, state_dim);
}

KalmanFilter::~KalmanFilter() {
    // 清理资源
}

bool KalmanFilter::initialize(const Position3D& initial_pos, const Position3D& initial_vel,
                              const Position3D& initial_acc, double dt) {
    if (dt <= 0) {
        std::cerr << "[KalmanFilter] Invalid dt: " << dt << std::endl;
        return false;
    }

    dt_ = dt;
    int state_dim = use_acceleration_ ? DIM_X : 6;

    // 设置初始状态
    x_.resize(state_dim);
    x_ << initial_pos.x, initial_pos.y, initial_pos.z, initial_vel.x, initial_vel.y, initial_vel.z;

    if (use_acceleration_) {
        x_.segment(6, 3) << initial_acc.x, initial_acc.y, initial_acc.z;
    }

    // 初始化协方差矩阵 - 位置不确定度大，速度次之，加速度更大
    P_ = Eigen::MatrixXd::Zero(state_dim, state_dim);

    // 位置协方差
    P_(0, 0) = 100.0;
    P_(1, 1) = 100.0;
    P_(2, 2) = 100.0;
    // 速度协方差
    P_(3, 3) = 50.0;
    P_(4, 4) = 50.0;
    P_(5, 5) = 50.0;

    if (use_acceleration_) {
        // 加速度协方差
        P_(6, 6) = 25.0;
        P_(7, 7) = 25.0;
        P_(8, 8) = 25.0;
    }

    // 计算初始矩阵
    computeStateTransitionMatrix(dt_);
    computeProcessNoiseCovariance(dt_);
    computeMeasurementMatrix();
    computeMeasurementNoiseCovariance();

    initialized_ = true;
    std::cout << "[KalmanFilter] Initialized with state dim: " << state_dim
              << ", measurement type: " << measurement_type_ << std::endl;

    return true;
}

void KalmanFilter::computeStateTransitionMatrix(double dt) {
    int state_dim = use_acceleration_ ? DIM_X : 6;
    F_ = Eigen::MatrixXd::Identity(state_dim, state_dim);

    if (use_acceleration_) {
        // 9维状态: [x, y, z, vx, vy, vz, ax, ay, az]^T
        // 使用匀加速模型
        F_.block(0, 3, 3, 3) = Eigen::Matrix3d::Identity() * dt;
        F_.block(0, 6, 3, 3) = Eigen::Matrix3d::Identity() * (0.5 * dt * dt);
        F_.block(3, 6, 3, 3) = Eigen::Matrix3d::Identity() * dt;
    } else {
        // 6维状态: [x, y, z, vx, vy, vz]^T
        // 使用匀速模型
        F_.block(0, 3, 3, 3) = Eigen::Matrix3d::Identity() * dt;
    }
}

void KalmanFilter::computeProcessNoiseCovariance(double dt) {
    int state_dim = use_acceleration_ ? DIM_X : 6;
    Q_ = Eigen::MatrixXd::Zero(state_dim, state_dim);

    if (use_acceleration_) {
        // Singer模型的过程噪声协方差
        double dt2 = dt * dt;
        double dt3 = dt2 * dt;
        double dt4 = dt3 * dt;
        double dt5 = dt4 * dt;

        double alpha = 1.0 / 60.0;  // 机动时间常数

        // 位置-位置协方差
        Q_.block(0, 0, 3, 3) =
            Eigen::Matrix3d::Identity() *
            (2 * alpha * dt3 - 2 * alpha * alpha * dt4 + 0.4 * alpha * alpha * alpha * dt5);

        // 位置-速度协方差
        Q_.block(0, 3, 3, 3) = Eigen::Matrix3d::Identity() * (alpha * dt2 - alpha * alpha * dt3 +
                                                              0.2 * alpha * alpha * alpha * dt4);
        Q_.block(3, 0, 3, 3) = Q_.block(0, 3, 3, 3).transpose();

        // 位置-加速度协方差
        Q_.block(0, 6, 3, 3) = Eigen::Matrix3d::Identity() *
                               (0.5 * dt2 - 0.5 * alpha * dt3 + 0.1 * alpha * alpha * dt4);
        Q_.block(6, 0, 3, 3) = Q_.block(0, 6, 3, 3).transpose();

        // 速度-速度协方差
        Q_.block(3, 3, 3, 3) =
            Eigen::Matrix3d::Identity() *
            (2 * alpha * dt - 2 * alpha * alpha * dt2 + 0.6667 * alpha * alpha * alpha * dt3);

        // 速度-加速度协方差
        Q_.block(3, 6, 3, 3) =
            Eigen::Matrix3d::Identity() * (dt - alpha * dt2 + 0.3333 * alpha * alpha * dt3);
        Q_.block(6, 3, 3, 3) = Q_.block(3, 6, 3, 3).transpose();

        // 加速度-加速度协方差
        Q_.block(6, 6, 3, 3) = Eigen::Matrix3d::Identity() * (2 * alpha - 2 * alpha * alpha * dt +
                                                              0.6667 * alpha * alpha * alpha * dt2);

        // 乘以加速度噪声方差
        Q_ *= acc_noise_ * acc_noise_;
    } else {
        // 匀速模型的过程噪声
        double dt2 = dt * dt;
        double dt3 = dt2 * dt;
        double dt4 = dt3 * dt;

        // 位置噪声
        Q_(0, 0) = dt4 / 4.0 * acc_noise_ * acc_noise_;
        Q_(1, 1) = dt4 / 4.0 * acc_noise_ * acc_noise_;
        Q_(2, 2) = dt4 / 4.0 * acc_noise_ * acc_noise_;

        // 速度噪声
        Q_(3, 3) = dt2 * acc_noise_ * acc_noise_;
        Q_(4, 4) = dt2 * acc_noise_ * acc_noise_;
        Q_(5, 5) = dt2 * acc_noise_ * acc_noise_;

        // 交叉项
        Q_(0, 3) = Q_(3, 0) = dt3 / 2.0 * acc_noise_ * acc_noise_;
        Q_(1, 4) = Q_(4, 1) = dt3 / 2.0 * acc_noise_ * acc_noise_;
        Q_(2, 5) = Q_(5, 2) = dt3 / 2.0 * acc_noise_ * acc_noise_;
    }
}

void KalmanFilter::computeMeasurementMatrix() {
    if (measurement_type_ == 0) {
        // 仅测量位置
        H_ = Eigen::MatrixXd::Zero(3, x_.size());
        H_(0, 0) = H_(1, 1) = H_(2, 2) = 1.0;
    } else {
        // 测量位置和速度
        H_ = Eigen::MatrixXd::Zero(6, x_.size());
        H_(0, 0) = H_(1, 1) = H_(2, 2) = 1.0;
        H_(3, 3) = H_(4, 4) = H_(5, 5) = 1.0;
    }
}

void KalmanFilter::computeMeasurementNoiseCovariance() {
    if (measurement_type_ == 0) {
        // 仅位置测量
        R_ = Eigen::Matrix3d::Identity() * pos_noise_ * pos_noise_;
    } else {
        // 位置和速度测量
        R_ = Eigen::MatrixXd::Zero(6, 6);
        R_.block(0, 0, 3, 3) = Eigen::Matrix3d::Identity() * pos_noise_ * pos_noise_;
        R_.block(3, 3, 3, 3) = Eigen::Matrix3d::Identity() * vel_noise_ * vel_noise_;
    }
}

Eigen::VectorXd KalmanFilter::predict(double dt) {
    if (!initialized_) {
        std::cerr << "[KalmanFilter] Not initialized, cannot predict" << std::endl;
        return Eigen::VectorXd::Zero(x_.size());
    }

    performPrediction(dt);
    return x_;
}

void KalmanFilter::performPrediction(double dt) {
    computeStateTransitionMatrix(dt);
    computeProcessNoiseCovariance(dt);

    // 状态预测: x = F * x
    x_ = F_ * x_;

    // 协方差预测: P = F * P * F^T + Q
    P_ = F_ * P_ * F_.transpose() + Q_;

    // 确保协方差矩阵对称
    P_ = 0.5 * (P_ + P_.transpose());
}

bool KalmanFilter::update(const Eigen::VectorXd& measurement, double dt, const Eigen::MatrixXd& r) {
    if (!initialized_) {
        std::cerr << "[KalmanFilter] Not initialized, cannot update" << std::endl;
        return false;
    }

    if (measurement.size() != H_.rows()) {
        std::cerr << "[KalmanFilter] Measurement dimension mismatch: expected " << H_.rows()
                  << ", got " << measurement.size() << std::endl;
        return false;
    }

    // 使用提供的测量噪声协方差，否则使用默认值
    Eigen::MatrixXd R_used = r;
    if (r.size() == 0) {
        computeMeasurementNoiseCovariance();
        R_used = R_;
    }

    // 检查是否为异常值
    if (isOutlier(measurement, dt)) {
        std::cout << "[KalmanFilter] Outlier detected, skipping update" << std::endl;
        return false;
    }

    performUpdate(measurement, R_used);
    return true;
}

bool KalmanFilter::updateWithPosition(const Position3D& pos, double dt) {
    Eigen::Vector3d measurement;
    measurement << pos.x, pos.y, pos.z;
    return update(measurement, dt);
}

bool KalmanFilter::updateWithPositionVelocity(const Position3D& pos, const Position3D& vel,
                                              double dt) {
    Eigen::VectorXd measurement(6);
    measurement << pos.x, pos.y, pos.z, vel.x, vel.y, vel.z;
    return update(measurement, dt);
}

void KalmanFilter::performUpdate(const Eigen::VectorXd& z, const Eigen::MatrixXd& r) {
    // 计算卡尔曼增益: K = P * H^T * (H * P * H^T + R)^{-1}
    Eigen::MatrixXd S = H_ * P_ * H_.transpose() + r;
    Eigen::MatrixXd K = P_ * H_.transpose() * S.inverse();

    // 计算新息: y = z - H * x
    Eigen::VectorXd innovation = z - H_ * x_;
    last_innovation_norm_ = innovation.norm();

    // 状态更新: x = x + K * y
    x_ = x_ + K * innovation;

    // 协方差更新: P = (I - K * H) * P
    Eigen::MatrixXd I = Eigen::MatrixXd::Identity(x_.size(), x_.size());
    P_ = (I - K * H_) * P_;

    // 确保协方差矩阵对称正定
    P_ = 0.5 * (P_ + P_.transpose());

    // 添加一个小量确保正定性
    P_ += Eigen::MatrixXd::Identity(x_.size(), x_.size()) * 1e-6;
}

Position3D KalmanFilter::getEstimatedPosition() const {
    if (!initialized_) return Position3D();
    return Position3D(x_(0), x_(1), x_(2));
}

Position3D KalmanFilter::getEstimatedVelocity() const {
    if (!initialized_ || x_.size() < 6) return Position3D();
    return Position3D(x_(3), x_(4), x_(5));
}

Position3D KalmanFilter::getEstimatedAcceleration() const {
    if (!initialized_ || !use_acceleration_ || x_.size() < 9) return Position3D();
    return Position3D(x_(6), x_(7), x_(8));
}

Eigen::Matrix3d KalmanFilter::getPositionCovariance() const {
    if (!initialized_) return Eigen::Matrix3d::Identity() * 1000.0;
    return P_.block(0, 0, 3, 3);
}

Eigen::Matrix3d KalmanFilter::getVelocityCovariance() const {
    if (!initialized_ || x_.size() < 6) return Eigen::Matrix3d::Identity() * 1000.0;
    return P_.block(3, 3, 3, 3);
}

void KalmanFilter::setProcessNoiseCovariance(const Eigen::MatrixXd& q) {
    if (q.rows() == Q_.rows() && q.cols() == Q_.cols()) {
        Q_ = q;
    } else {
        std::cerr << "[KalmanFilter] Process noise covariance dimension mismatch" << std::endl;
    }
}

void KalmanFilter::setMeasurementNoiseCovariance(const Eigen::MatrixXd& r) {
    if (r.rows() == R_.rows() && r.cols() == R_.cols()) {
        R_ = r;
    } else {
        std::cerr << "[KalmanFilter] Measurement noise covariance dimension mismatch" << std::endl;
    }
}

double KalmanFilter::getConfidence() const {
    if (!initialized_) return 0.0;

    // 基于位置协方差迹的倒数计算置信度
    Eigen::Matrix3d pos_cov = getPositionCovariance();
    double trace = pos_cov.trace();

    // 归一化到0-1范围
    double confidence = 1.0 / (1.0 + sqrt(trace) / 100.0);

    // 使用新息进一步调整置信度
    if (last_innovation_norm_ > 0) {
        double innovation_factor = exp(-last_innovation_norm_ * last_innovation_norm_ / 100.0);
        confidence *= innovation_factor;
    }

    return std::max(0.0, std::min(1.0, confidence));
}

bool KalmanFilter::isOutlier(const Eigen::VectorXd& measurement, double dt, double gate_threshold) {
    if (!initialized_) return false;

    // 计算新息协方差: S = H * P * H^T + R
    Eigen::MatrixXd S = H_ * P_ * H_.transpose() + R_;

    // 计算新息: y = z - H * x
    Eigen::VectorXd innovation = measurement - H_ * x_;

    // 计算归一化新息平方: d^2 = y^T * S^{-1} * y
    double normalized_innovation = innovation.transpose() * S.inverse() * innovation;

    // 检查是否超出门限
    double threshold_squared = gate_threshold * gate_threshold;
    return normalized_innovation > threshold_squared;
}

void KalmanFilter::reset() {
    initialized_ = false;
    x_.setZero();
    P_.setIdentity();
    P_ *= 1000.0;
    last_innovation_norm_ = 0.0;
}