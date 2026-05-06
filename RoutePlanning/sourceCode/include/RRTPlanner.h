#pragma once
#include <vector>
#include <memory>
#include <chrono>
#include "Common.h"
#include "MapManager.h"


class EnemyPlane;

class RRTPlanner {
public:
    RRTPlanner();
    ~RRTPlanner();

    std::vector<RRTNode> plan(RRTNode startNode, RRTNode goalNode, const PlaneProfile& plane,
        const std::vector<std::vector<std::vector<int>>>& inflMap,
        double maxTimeMs);

    std::vector<RRTNode> planWithEnemyPrediction(RRTNode startNode, RRTNode goalNode, const PlaneProfile& plane,
        const std::vector<std::vector<std::vector<int>>>& inflMap,
        const std::vector<EnemyPlane*>& enemyPlanes,
        double predictionTime,
        double maxTimeMs);

private:
    const int MAX_ITER = 50000;
    const int REBUILD_INTERVAL = 100;

    bool checkEnemyCollision(const RRTNode& node, const std::vector<EnemyPlane*>& enemyPlanes, double predictionTime) const;

    void calculateDangerZones(const std::vector<EnemyPlane*>& enemyPlanes, double predictionTime, std::vector<RRTNode>& dangerZones) const;
};
