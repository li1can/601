#include "../include/Plane.h"
#include <iostream>
#include <cmath>
#include <limits>
#include <random>
#include <algorithm>
#include "../include/MapManager.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

using namespace std;

static bool detectCircularMotion(const std::deque<MotionState>& history, RRTNode& center, double& radius, double& angularVelocity, double& threshold) {
    if (history.size() < 5) return false;

    std::vector<RRTNode> points;
    for (int i = 0; i < 5; i++) {
        points.push_back(history[history.size() - 1 - i].position);
    }

    center.lat = 0; center.lon = 0; center.alt = 0;
    for (const auto& p : points) {
        center.lat += p.lat; center.lon += p.lon; center.alt += p.alt;
    }
    center.lat /= points.size();
    center.lon /= points.size();
    center.alt /= points.size();

    std::vector<double> distances;
    double sumDist = 0;
    for (const auto& p : points) {
        double dist = sqrt(pow(p.lat - center.lat, 2) + pow(p.lon - center.lon, 2) + pow(p.alt - center.alt, 2));
        distances.push_back(dist);
        sumDist += dist;
    }
    radius = sumDist / distances.size();

    double maxDeviation = 0;
    for (double dist : distances) {
        maxDeviation = std::max(maxDeviation, abs(dist - radius));
    }

    if (maxDeviation > threshold) return false;

    if (history.size() >= 2) {
        const auto& recent = history.back();
        const auto& previous = history[history.size() - 2];
        double timeDiff = recent.timestamp - previous.timestamp;
        if (timeDiff > 1e-6) {
            double dx1 = recent.position.lat - center.lat;
            double dy1 = recent.position.lon - center.lon;
            double dx2 = previous.position.lat - center.lat;
            double dy2 = previous.position.lon - center.lon;
            double angle1 = atan2(dy1, dx1);
            double angle2 = atan2(dy2, dx2);
            double angleDiff = angle1 - angle2;

            if (angleDiff > M_PI) angleDiff -= 2 * M_PI;
            if (angleDiff < -M_PI) angleDiff += 2 * M_PI;

            angularVelocity = angleDiff / timeDiff;
        }
    }
    return true;
}

Plane::Plane(PlaneProfile profile, MapManager* mapMgr)
    : profile(profile), map(mapMgr), pathIndex(0), timeSinceLastPlan(0.0)
{
    currentPos = profile.start;
    prevPos = profile.start;
    currentTarget = profile.start;
    currentVelocity = RRTNode::create(0, 0, 0);
    inflatedMap = map->createInflatedMap(profile.bodySize);
    
    currentPos.psi = calculateHeadingAngle(1, 0);
    currentPos.theta = 0;
    currentPos.phi = 0;
    currentPos.wx = 0;
    currentPos.wy = 0;
    currentPos.wz = 0;
    currentPos.Vx = 0;
    currentPos.Vy = 0;
    currentPos.Vz = 0;
}

Plane::~Plane() {}

void Plane::update(double dt, RRTNode targetPos) {
    updateWithEnemyPrediction(dt, targetPos, std::vector<EnemyPlane*>());
}

void Plane::updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes) {
    currentTarget = targetPos;
    const auto& collisionMap = inflatedMap;

    double distToTarget = getNodeDist(currentPos, currentTarget);
    
    bool inVisualRange = (distToTarget <= profile.visualRange);
    
    if (inVisualRange) {
        bool hasLineOfSight = MapManager::checkLineCollision(currentPos, currentTarget, collisionMap);

        if (hasLineOfSight) {
            path.clear();
            path.push_back(currentPos);
            path.push_back(currentTarget);
            pathIndex = 0;
        } else {
            planPathWithRRT(enemyPlanes, dt);
        }
    } else {
        planPathWithRRT(enemyPlanes, dt);
    }

    moveAlongPath(dt);
    updateMotionHistory(dt);
}

void Plane::planPathWithRRT(const std::vector<EnemyPlane*>& enemyPlanes, double dt) {
    bool needsPlan = false;
    if (path.empty()) needsPlan = true;
    else {
        double distEndToTarget = getNodeDist(path.back(), currentTarget);
        if (distEndToTarget > 15.0) needsPlan = true;
    }

    timeSinceLastPlan += dt;

    if (needsPlan && timeSinceLastPlan > 0.1) {
        std::vector<RRTNode> newPath;
        double timeBudget = 30.0;

        if (!enemyPlanes.empty()) {
            newPath = planner.planWithEnemyPrediction(currentPos, currentTarget, profile, 
                                                      inflatedMap, enemyPlanes, 2.0, timeBudget);
        } else {
            newPath = planner.plan(currentPos, currentTarget, profile, inflatedMap, timeBudget);
        }

        if (!newPath.empty()) {
            path = newPath;
            pathIndex = 0;
            timeSinceLastPlan = 0.0;
        } else {
            timeSinceLastPlan = 0.0;
            path.clear();
            path.push_back(currentPos);
            path.push_back(currentTarget);
            pathIndex = 0;
        }
    }
}

void Plane::moveAlongPath(double dt) {
    double moveDist = profile.maxSpeed * dt;
    
    RRTNode oldPos = currentPos;

    if (path.empty()) {
        double distToTarget = getNodeDist(currentPos, currentTarget);
        if (distToTarget <= moveDist) currentPos = currentTarget;
        else {
            double ratio = moveDist / distToTarget;
            currentPos.lat += (currentTarget.lat - currentPos.lat) * ratio;
            currentPos.lon += (currentTarget.lon - currentPos.lon) * ratio;
            currentPos.alt += (currentTarget.alt - currentPos.alt) * ratio;
        }
        prevPos = oldPos;
        updateAttitudeFromMovement(oldPos, currentPos, dt);
        return;
    }

    if (pathIndex >= static_cast<int>(path.size()) - 1) {
        double distToTarget = getNodeDist(currentPos, currentTarget);
        if (distToTarget <= moveDist) currentPos = currentTarget;
        else {
            double ratio = moveDist / distToTarget;
            currentPos.lat += (currentTarget.lat - currentPos.lat) * ratio;
            currentPos.lon += (currentTarget.lon - currentPos.lon) * ratio;
            currentPos.alt += (currentTarget.alt - currentPos.alt) * ratio;
        }
        prevPos = oldPos;
        updateAttitudeFromMovement(oldPos, currentPos, dt);
        return;
    }

    prevPos = oldPos;
    RRTNode nextWaypoint = path[pathIndex + 1];
    double distToWaypoint = getNodeDist(currentPos, nextWaypoint);

    if (distToWaypoint <= moveDist) {
        currentPos = nextWaypoint;
        pathIndex++;
        if (pathIndex >= path.size()) pathIndex = static_cast<int>(path.size()) - 1;
    }
    else {
        double ratio = moveDist / distToWaypoint;
        currentPos.lat += (nextWaypoint.lat - currentPos.lat) * ratio;
        currentPos.lon += (nextWaypoint.lon - currentPos.lon) * ratio;
        currentPos.alt += (nextWaypoint.alt - currentPos.alt) * ratio;
    }
    
    updateAttitudeFromMovement(oldPos, currentPos, dt);
}

void Plane::updateAttitudeFromMovement(const RRTNode& oldPos, RRTNode& newPos, double dt) {
    double dlat = newPos.lat - oldPos.lat;
    double dlon = newPos.lon - oldPos.lon;
    double dalt = newPos.alt - oldPos.alt;
    double horizontalDist = sqrt(dlat * dlat + dlon * dlon);
    double totalDist = sqrt(dlat * dlat + dlon * dlon + dalt * dalt);
    
    if (totalDist < 1e-6 || dt < 1e-6) {
        newPos.Vx = 0;
        newPos.Vy = 0;
        newPos.Vz = 0;
        return;
    }
    
    double speed = totalDist / dt;
    newPos.Vx = dlat / dt;
    newPos.Vy = dlon / dt;
    newPos.Vz = dalt / dt;
    
    double newPsi = calculateHeadingAngle(dlat, dlon);
    double newTheta = calculateClimbAngle(horizontalDist, dalt);
    
    double deltaPsi = newPsi - oldPos.psi;
    while (deltaPsi > 180.0) deltaPsi -= 360.0;
    while (deltaPsi < -180.0) deltaPsi += 360.0;
    
    if (std::abs(deltaPsi) > 1e-6) {
        newPos.wz = deltaPsi / dt;
        
        if (std::abs(newPos.wz) > profile.maxYawRate) {
            newPos.wz = (newPos.wz > 0) ? profile.maxYawRate : -profile.maxYawRate;
        }
    } else {
        newPos.wz = 0;
    }
    
    double deltaTheta = newTheta - oldPos.theta;
    if (std::abs(deltaTheta) > 1e-6) {
        newPos.wy = deltaTheta / dt;
        
        if (std::abs(newPos.wy) > profile.maxPitchRate) {
            newPos.wy = (newPos.wy > 0) ? profile.maxPitchRate : -profile.maxPitchRate;
        }
    } else {
        newPos.wy = 0;
    }
    
    newPos.psi = newPsi;
    newPos.theta = newTheta;
    
    double requiredRoll = calculateRollAngle(std::abs(deltaPsi), speed, profile.maxSpeed);
    if (requiredRoll > profile.maxRollAngle) {
        requiredRoll = profile.maxRollAngle;
    }
    newPos.phi = requiredRoll;
    
    double deltaPhi = newPos.phi - oldPos.phi;
    if (std::abs(deltaPhi) > 1e-6) {
        newPos.wx = deltaPhi / dt;
        if (std::abs(newPos.wx) > profile.maxRollRate) {
            newPos.wx = (newPos.wx > 0) ? profile.maxRollRate : -profile.maxRollRate;
        }
    } else {
        newPos.wx = 0;
    }
}

void Plane::updateMotionHistory(double dt) {
    currentVelocity = calculateVelocity(prevPos, currentPos, dt);
    MotionState newState;
    newState.position = currentPos;
    newState.velocity = currentVelocity;
    
    newState.phi = currentPos.phi;
    newState.theta = currentPos.theta;
    newState.psi = currentPos.psi;
    newState.wx = currentPos.wx;
    newState.wy = currentPos.wy;
    newState.wz = currentPos.wz;

    auto now = std::chrono::high_resolution_clock::now();
    auto duration = now.time_since_epoch();
    newState.timestamp = std::chrono::duration<double>(duration).count();

    motionHistory.push_back(newState);
    if (motionHistory.size() > MAX_HISTORY_SIZE) {
        motionHistory.pop_front();
    }
}

RRTNode Plane::predictFuturePosition(double timeInFuture) const {
    if (motionHistory.empty()) return currentPos;

    RRTNode center;
    double radius, angularVelocity;
    double circularThreshold = 3.0;

    if (detectCircularMotion(motionHistory, center, radius, angularVelocity, circularThreshold)) {
        double dlat = currentPos.lat - center.lat;
        double dlon = currentPos.lon - center.lon;
        double currentAngle = atan2(dlon, dlat);
        double futureAngle = currentAngle + angularVelocity * timeInFuture;
        RRTNode futurePos;
        futurePos.lat = center.lat + radius * cos(futureAngle);
        futurePos.lon = center.lon + radius * sin(futureAngle);
        futurePos.alt = currentPos.alt + currentVelocity.Vz * timeInFuture;
        
        futurePos.psi = futureAngle * 180.0 / M_PI;
        futurePos.theta = currentPos.theta;
        futurePos.phi = currentPos.phi;
        futurePos.wz = angularVelocity * 180.0 / M_PI;
        
        return futurePos;
    }
    else {
        RRTNode v = motionHistory.back().velocity;
        double currentSpeed = sqrt(v.Vx * v.Vx + v.Vy * v.Vy + v.Vz * v.Vz);

        if (currentSpeed < 0.1) return currentPos;

        double scale = profile.maxSpeed / currentSpeed;
        double predVlat = v.Vx * scale;
        double predVlon = v.Vy * scale;
        double predValt = v.Vz * scale;

        RRTNode futurePos;
        futurePos.lat = currentPos.lat + predVlat * timeInFuture;
        futurePos.lon = currentPos.lon + predVlon * timeInFuture;
        futurePos.alt = currentPos.alt + predValt * timeInFuture;

        futurePos.lat = std::max(0.0, std::min((double)MapManager::W - 1, futurePos.lat));
        futurePos.lon = std::max(0.0, std::min((double)MapManager::H - 1, futurePos.lon));
        futurePos.alt = std::max(0.0, std::min((double)MapManager::D - 1, futurePos.alt));
        
        double dlat = futurePos.lat - currentPos.lat;
        double dlon = futurePos.lon - currentPos.lon;
        double dalt = futurePos.alt - currentPos.alt;
        futurePos.psi = calculateHeadingAngle(dlat, dlon);
        futurePos.theta = calculateClimbAngle(sqrt(dlat*dlat + dlon*dlon), dalt);
        futurePos.phi = currentPos.phi;
        futurePos.Vx = predVlat;
        futurePos.Vy = predVlon;
        futurePos.Vz = predValt;

        return futurePos;
    }
}

const double EnemyPlane::PREDICTION_CACHE_DURATION = 0.5;

EnemyPlane::EnemyPlane(EnemyProfile profile, MapManager* mapMgr, Plane* targetPlane)
    : Plane(profile, mapMgr), enemyProfile(profile), targetPlane(targetPlane), targetUpdateTimer(0.0)
{
    lastKnownTargetPos = currentPos;
    cachedPredictedPos = currentPos;
    predictedPosCacheTime = 0.0;
    predictionTimeInFuture = 0.0;
}

RRTNode EnemyPlane::predictFuturePosition(double timeInFuture) const {
    auto currentTime = std::chrono::high_resolution_clock::now();
    double currentTimeSec = std::chrono::duration<double>(currentTime.time_since_epoch()).count();

    bool cacheValid = (std::abs(predictionTimeInFuture - timeInFuture) < 1e-6 &&
        (currentTimeSec - predictedPosCacheTime) < PREDICTION_CACHE_DURATION);

    if (cacheValid) return cachedPredictedPos;

    RRTNode predictedPos = Plane::predictFuturePosition(timeInFuture);
    cachedPredictedPos = predictedPos;
    predictedPosCacheTime = currentTimeSec;
    predictionTimeInFuture = timeInFuture;
    return predictedPos;
}

void EnemyPlane::update(double dt, RRTNode targetPos) {
    if (targetPlane != nullptr) decideNextTarget(dt);
    else currentTarget = targetPos;
    Plane::update(dt, currentTarget);
}

void EnemyPlane::updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes) {
    if (targetPlane != nullptr) decideNextTarget(dt);
    else currentTarget = targetPos;
    Plane::updateWithEnemyPrediction(dt, currentTarget, enemyPlanes);
}

void EnemyPlane::decideNextTarget(double dt) {
    targetUpdateTimer += dt;
    switch (enemyProfile.aiLevel) {
    case EnemyAILevel::EASY: executeEasyAI(dt); break;
    case EnemyAILevel::MEDIUM: executeMediumAI(dt); break;
    case EnemyAILevel::HARD: executeHardAI(dt); break;
    }
}

void EnemyPlane::executeEasyAI(double dt) {
    if (targetPlane != nullptr) {
        if (targetUpdateTimer > 1.0) {
            targetUpdateTimer = 0.0;
            currentTarget = targetPlane->getCurrentPos();
        }
    }
}

void EnemyPlane::executeMediumAI(double dt) {
    if (targetPlane != nullptr) {
        if (targetUpdateTimer > 2.0) {
            targetUpdateTimer = 0.0;
            if (rand() % 2 == 0) currentTarget = targetPlane->getCurrentPos();
            else currentTarget = calculateEvasionTarget();
        }
    }
}

void EnemyPlane::executeHardAI(double dt) {
    if (targetPlane != nullptr) {
        if (targetUpdateTimer > 1.0) {
            targetUpdateTimer = 0.0;
            RRTNode predictedTargetPos = targetPlane->predictFuturePosition(2.0);
            if (rand() % 10 < 7) currentTarget = predictedTargetPos;
            else currentTarget = calculateEvasionTarget();
        }
    }
}

RRTNode EnemyPlane::calculateEvasionTarget() const {
    double evasionDistance = 20.0;
    double angle = (double)rand() / RAND_MAX * 2 * M_PI;
    double elevation = (double)rand() / RAND_MAX * M_PI - M_PI / 2;

    RRTNode evasionTarget;
    evasionTarget.lat = currentPos.lat + evasionDistance * cos(elevation) * cos(angle);
    evasionTarget.lon = currentPos.lon + evasionDistance * cos(elevation) * sin(angle);
    evasionTarget.alt = currentPos.alt + evasionDistance * sin(elevation);

    evasionTarget.lat = std::max(0.0, std::min((double)MapManager::W - 1, evasionTarget.lat));
    evasionTarget.lon = std::max(0.0, std::min((double)MapManager::H - 1, evasionTarget.lon));
    evasionTarget.alt = std::max(0.0, std::min((double)MapManager::D - 1, evasionTarget.alt));
    
    evasionTarget.psi = angle * 180.0 / M_PI;
    evasionTarget.theta = elevation * 180.0 / M_PI;
    evasionTarget.phi = 0;

    return evasionTarget;
}

UAVPlane::UAVPlane(PlaneProfile profile, MapManager* mapMgr, RRTNode patrolCenter, double patrolRadius)
    : Plane(profile, mapMgr), patrolCenter(patrolCenter), patrolRadius(patrolRadius), currentAngle(0.0), angularSpeed(0.3) {
}

void UAVPlane::update(double dt, RRTNode /*targetPos*/) {
    currentAngle += angularSpeed * dt;
    RRTNode next;
    next.lat = patrolCenter.lat + patrolRadius * cos(currentAngle);
    next.lon = patrolCenter.lon + patrolRadius * sin(currentAngle);
    next.alt = patrolCenter.alt;
    Plane::updateWithEnemyPrediction(dt, next, std::vector<EnemyPlane*>());
}

void UAVPlane::updateWithEnemyPrediction(double dt, RRTNode /*targetPos*/, const std::vector<EnemyPlane*>& /*enemyPlanes*/) {
    currentAngle += angularSpeed * dt;
    RRTNode next;
    next.lat = patrolCenter.lat + patrolRadius * cos(currentAngle);
    next.lon = patrolCenter.lon + patrolRadius * sin(currentAngle);
    next.alt = patrolCenter.alt;
    Plane::updateWithEnemyPrediction(dt, next, std::vector<EnemyPlane*>());
}

ReconPlane::ReconPlane(PlaneProfile profile, MapManager* mapMgr)
    : Plane(profile, mapMgr), orbitRadius(10.0), currentAngle(0.0), angularSpeed(0.4) {
}

void ReconPlane::update(double dt, RRTNode targetPos) {
    currentAngle += angularSpeed * dt;
    RRTNode next;
    next.lat = targetPos.lat + orbitRadius * cos(currentAngle);
    next.lon = targetPos.lon + orbitRadius * sin(currentAngle);
    next.alt = targetPos.alt;
    Plane::updateWithEnemyPrediction(dt, next, std::vector<EnemyPlane*>());
}

void ReconPlane::updateWithEnemyPrediction(double dt, RRTNode /*targetPos*/, const std::vector<EnemyPlane*>& enemyPlanes) {
    if (enemyPlanes.empty()) {
        currentAngle += angularSpeed * dt;
        RRTNode next = currentTarget;
        next.lat = currentTarget.lat + orbitRadius * cos(currentAngle);
        next.lon = currentTarget.lon + orbitRadius * sin(currentAngle);
        next.alt = currentTarget.alt;
        Plane::updateWithEnemyPrediction(dt, next, std::vector<EnemyPlane*>());
        return;
    }
    RRTNode center = RRTNode::create(0,0,0);
    for (auto e : enemyPlanes) {
        RRTNode p = e->predictFuturePosition(1.5);
        center.lat += p.lat; center.lon += p.lon; center.alt += p.alt;
    }
    center.lat /= enemyPlanes.size();
    center.lon /= enemyPlanes.size();
    center.alt /= enemyPlanes.size();
    currentAngle += angularSpeed * dt;
    RRTNode next;
    next.lat = center.lat + orbitRadius * cos(currentAngle);
    next.lon = center.lon + orbitRadius * sin(currentAngle);
    next.alt = center.alt;
    Plane::updateWithEnemyPrediction(dt, next, std::vector<EnemyPlane*>());
}
