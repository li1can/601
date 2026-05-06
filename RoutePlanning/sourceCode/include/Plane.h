#pragma once
#include "Common.h"
#include "RRTPlanner.h"
#include "MapManager.h"

class Plane {
public:
    Plane(PlaneProfile profile, MapManager* mapMgr);

    virtual ~Plane();

    virtual void update(double dt, RRTNode targetPos);

    virtual void updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes);

    RRTNode getCurrentPos() const { return currentPos; }
    std::vector<RRTNode> getCurrentPath() const { return path; }
    PlaneProfile getProfile() const { return profile; }

    virtual RRTNode predictFuturePosition(double timeInFuture) const;

    std::deque<MotionState> getMotionHistory() const { return motionHistory; }

protected:
    PlaneProfile profile;
    RRTNode currentPos;
    RRTNode currentTarget;
    RRTNode prevPos;
    RRTNode currentVelocity;

    std::vector<RRTNode> path;
    int pathIndex;

    RRTPlanner planner;
    MapManager* map;
    std::vector<std::vector<std::vector<int>>> inflatedMap;

    std::deque<MotionState> motionHistory;
    const static int MAX_HISTORY_SIZE = 100;
    double timeSinceLastPlan;

    void updateMotionHistory(double dt);

    void moveAlongPath(double dt);
    
    void updateAttitudeFromMovement(const RRTNode& oldPos, RRTNode& newPos, double dt);

    void planPathWithRRT(const std::vector<EnemyPlane*>& enemyPlanes, double dt);
};


class EnemyPlane : public Plane {
public:
    EnemyPlane(EnemyProfile profile, MapManager* mapMgr, Plane* targetPlane = nullptr);

    EnemyProfile getEnemyProfile() const { return enemyProfile; }

    void setTargetPlane(Plane* plane) { targetPlane = plane; }

    void update(double dt, RRTNode targetPos) override;

    void updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes) override;

    void decideNextTarget(double dt);

    void executeEasyAI(double dt);
    void executeMediumAI(double dt);
    void executeHardAI(double dt);

    RRTNode calculateEvasionTarget() const;

    RRTNode predictFuturePosition(double timeInFuture) const override;

protected:
private:
    EnemyProfile enemyProfile;
    Plane* targetPlane;
    RRTNode lastKnownTargetPos;
    double targetUpdateTimer;

    mutable RRTNode cachedPredictedPos;
    mutable double predictedPosCacheTime;
    mutable double predictionTimeInFuture;
    const static double PREDICTION_CACHE_DURATION;
};

class UAVPlane : public Plane {
public:
    UAVPlane(PlaneProfile profile, MapManager* mapMgr, RRTNode patrolCenter, double patrolRadius);
    void update(double dt, RRTNode targetPos) override;
    void updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes) override;
private:
    RRTNode patrolCenter;
    double patrolRadius;
    double currentAngle;
    double angularSpeed;
};

class ReconPlane : public Plane {
public:
    ReconPlane(PlaneProfile profile, MapManager* mapMgr);
    void update(double dt, RRTNode targetPos) override;
    void updateWithEnemyPrediction(double dt, RRTNode targetPos, const std::vector<EnemyPlane*>& enemyPlanes) override;
private:
    double orbitRadius;
    double currentAngle;
    double angularSpeed;
};
