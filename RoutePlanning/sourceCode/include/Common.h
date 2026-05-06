#pragma once
#include <cmath>
#include <vector>
#include <string>
#include <deque>
#include <chrono>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

struct ColorRGB {
    int b;
    int g;
    int r;

    constexpr ColorRGB(int blue = 0, int green = 0, int red = 0) : b(blue), g(green), r(red) {}
};

struct RRTNode {
    double lat, lon, alt;
    double latPrev, lonPrev, altPrev;
    double totalCost;
    int indPrev;
    
    double phi;
    double theta;
    double psi;
    
    double wx;
    double wy;
    double wz;
    
    double Vx;
    double Vy;
    double Vz;
    
    RRTNode() : lat(0), lon(0), alt(0), latPrev(0), lonPrev(0), altPrev(0),
                totalCost(0), indPrev(-1),
                phi(0), theta(0), psi(0),
                wx(0), wy(0), wz(0),
                Vx(0), Vy(0), Vz(0) {}
    
    static RRTNode create(double lat_, double lon_, double alt_, int indPrev_ = -1) {
        RRTNode n;
        n.lat = lat_; n.lon = lon_; n.alt = alt_;
        n.latPrev = 0; n.lonPrev = 0; n.altPrev = 0;
        n.totalCost = 0;
        n.indPrev = indPrev_;
        n.phi = 0; n.theta = 0; n.psi = 0;
        n.wx = 0; n.wy = 0; n.wz = 0;
        n.Vx = 0; n.Vy = 0; n.Vz = 0;
        return n;
    }
};

struct PlaneProfile {
    std::string name;
    double maxSpeed;
    double maxTurnAngle;
    double radarRadius;
    int bodySize;
    ColorRGB color;
    RRTNode start;
    RRTNode goal;
    
    double maxRollAngle;
    double maxPitchAngle;
    double maxRollRate;
    double maxPitchRate;
    double maxYawRate;
    double maxNy;
    double maxNz;
    double maxClimbAngle;
    double visualRange;
    
    PlaneProfile() : maxSpeed(10.0), maxTurnAngle(45.0), radarRadius(30.0), bodySize(3),
                     maxRollAngle(60.0), maxPitchAngle(30.0),
                     maxRollRate(30.0), maxPitchRate(15.0), maxYawRate(20.0),
                     maxNy(6.0), maxNz(8.0), maxClimbAngle(25.0), visualRange(50.0) {}
};

enum class EnemyAILevel {
    EASY = 0,
    MEDIUM = 1,
    HARD = 2
};

typedef struct EnemyProfile : public PlaneProfile {
    EnemyAILevel aiLevel;
    double aggression;
    double evasion;
    
    EnemyProfile() : aiLevel(EnemyAILevel::EASY), aggression(0.5), evasion(0.5) {}
} EnemyProfile;

typedef struct MotionState {
    RRTNode position;
    RRTNode velocity;
    RRTNode acceleration;
    double timestamp;
    
    double phi;
    double theta;
    double psi;
    double wx;
    double wy;
    double wz;
    
    MotionState() : timestamp(0), phi(0), theta(0), psi(0), wx(0), wy(0), wz(0) {}
} MotionState;

inline double dist3D(double lat1, double lon1, double alt1, double lat2, double lon2, double alt2) {
    return std::sqrt(std::pow(lat1 - lat2, 2) + std::pow(lon1 - lon2, 2) + std::pow(alt1 - alt2, 2));
}

inline double getNodeDist(const RRTNode& a, const RRTNode& b) {
    return dist3D(a.lat, a.lon, a.alt, b.lat, b.lon, b.alt);
}

inline double calculateAngle(const RRTNode& prev, const RRTNode& curr, const RRTNode& next) {
    double lat1 = curr.lat - prev.lat; double lon1 = curr.lon - prev.lon; double alt1 = curr.alt - prev.alt;
    double lat2 = next.lat - curr.lat; double lon2 = next.lon - curr.lon; double alt2 = next.alt - curr.alt;
    double dot = lat1 * lat2 + lon1 * lon2 + alt1 * alt2;
    double len1 = std::sqrt(lat1 * lat1 + lon1 * lon1 + alt1 * alt1);
    double len2 = std::sqrt(lat2 * lat2 + lon2 * lon2 + alt2 * alt2);
    if (len1 < 1e-6 || len2 < 1e-6) return 0.0;
    double cosTheta = dot / (len1 * len2);
    if (cosTheta > 1.0) cosTheta = 1.0;
    if (cosTheta < -1.0) cosTheta = -1.0;
    return std::acos(cosTheta) * 180.0 / 3.1415926;
}

inline double calculateHeadingAngle(double dx, double dy) {
    return std::atan2(dy, dx) * 180.0 / M_PI;
}

inline double calculateClimbAngle(double horizontalDist, double verticalDist) {
    if (horizontalDist < 1e-6) return (verticalDist >= 0) ? 90.0 : -90.0;
    return std::atan2(verticalDist, horizontalDist) * 180.0 / M_PI;
}

inline double calculateRollAngle(double turnAngle, double speed, double maxSpeed) {
    double speedFactor = std::min(1.0, speed / maxSpeed);
    return turnAngle * speedFactor * 0.5;
}

inline double calculatePitchAngle(double climbAngle) {
    return climbAngle;
}

inline double calculateYawRate(double prevPsi, double currPsi, double dt) {
    if (dt < 1e-6) return 0.0;
    double deltaPsi = currPsi - prevPsi;
    while (deltaPsi > 180.0) deltaPsi -= 360.0;
    while (deltaPsi < -180.0) deltaPsi += 360.0;
    return deltaPsi / dt;
}

inline double calculateLateralLoad(double rollAngle, double speed, double gravity = 9.8) {
    double rollRad = rollAngle * M_PI / 180.0;
    return std::tan(rollRad) * speed * speed / gravity;
}

inline double calculateLongitudinalLoad(double pitchAngle, double speed, double gravity = 9.8) {
    double pitchRad = pitchAngle * M_PI / 180.0;
    return std::sin(pitchRad) * speed * speed / gravity;
}

inline bool checkAttitudeConstraints(const RRTNode& prev, const RRTNode& curr, RRTNode& next,
                                     const PlaneProfile& plane, double dt) {
    double dlat = next.lat - curr.lat;
    double dlon = next.lon - curr.lon;
    double dalt = next.alt - curr.alt;
    double horizontalDist = std::sqrt(dlat * dlat + dlon * dlon);
    double totalDist = std::sqrt(dlat * dlat + dlon * dlon + dalt * dalt);
    
    if (totalDist < 1e-6) return true;
    
    double nextPsi = calculateHeadingAngle(dlat, dlon);
    double nextTheta = calculateClimbAngle(horizontalDist, dalt);
    
    double psiChange = nextPsi - curr.psi;
    while (psiChange > 180.0) psiChange -= 360.0;
    while (psiChange < -180.0) psiChange += 360.0;
    
    double requiredRoll = calculateRollAngle(std::abs(psiChange), plane.maxSpeed, plane.maxSpeed);
    if (requiredRoll > plane.maxRollAngle) return false;
    
    if (std::abs(nextTheta) > plane.maxClimbAngle) return false;
    
    if (dt > 1e-6) {
        double yawRate = std::abs(psiChange / dt);
        if (yawRate > plane.maxYawRate) return false;
        
        double pitchRate = std::abs((nextTheta - curr.theta) / dt);
        if (pitchRate > plane.maxPitchRate) return false;
    }
    
    double ny = calculateLateralLoad(requiredRoll, plane.maxSpeed);
    if (ny > plane.maxNy) return false;
    
    double nz = calculateLongitudinalLoad(nextTheta, plane.maxSpeed);
    if (std::abs(nz) > plane.maxNz) return false;
    
    next.psi = nextPsi;
    next.theta = nextTheta;
    next.phi = requiredRoll;
    
    return true;
}

inline void updateNodeAttitude(RRTNode& node, const RRTNode& prev, double dt) {
    double dlat = node.lat - prev.lat;
    double dlon = node.lon - prev.lon;
    double dalt = node.alt - prev.alt;
    double horizontalDist = std::sqrt(dlat * dlat + dlon * dlon);
    
    double newPsi = calculateHeadingAngle(dlat, dlon);
    double newTheta = calculateClimbAngle(horizontalDist, dalt);
    
    if (dt > 1e-6) {
        node.wz = calculateYawRate(prev.psi, newPsi, dt);
        node.wy = (newTheta - prev.theta) / dt;
    }
    
    node.psi = newPsi;
    node.theta = newTheta;
    
    double totalDist = std::sqrt(dlat * dlat + dlon * dlon + dalt * dalt);
    if (totalDist > 1e-6 && dt > 1e-6) {
        double speed = totalDist / dt;
        node.Vx = dlat / dt;
        node.Vy = dlon / dt;
        node.Vz = dalt / dt;
        node.phi = calculateRollAngle(std::abs(node.wz), speed, speed);
    }
}

inline RRTNode predictLinear(const RRTNode& currentPos, const RRTNode& currentVel, double time) {
    RRTNode predicted;
    predicted.lat = currentPos.lat + currentVel.Vx * time;
    predicted.lon = currentPos.lon + currentVel.Vy * time;
    predicted.alt = currentPos.alt + currentVel.Vz * time;
    predicted.indPrev = -1;
    predicted.phi = currentPos.phi;
    predicted.theta = currentPos.theta;
    predicted.psi = currentPos.psi;
    return predicted;
}

inline RRTNode calculateVelocity(const RRTNode& pos1, const RRTNode& pos2, double timeDiff) {
    RRTNode velocity;
    if (timeDiff < 1e-6) {
        velocity.lat = 0;
        velocity.lon = 0;
        velocity.alt = 0;
    } else {
        velocity.lat = (pos2.lat - pos1.lat) / timeDiff;
        velocity.lon = (pos2.lon - pos1.lon) / timeDiff;
        velocity.alt = (pos2.alt - pos1.alt) / timeDiff;
    }
    velocity.indPrev = -1;
    velocity.psi = calculateHeadingAngle(velocity.lat, velocity.lon);
    velocity.theta = calculateClimbAngle(
        std::sqrt(velocity.lat * velocity.lat + velocity.lon * velocity.lon), 
        velocity.alt);
    return velocity;
}
