#include "../include/RRTPlanner.h"
#include "../include/nanoflann.hpp"
#include "../include/Plane.h"
#include <iostream>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <limits>

using namespace std;

struct PointCloud {
    std::vector<RRTNode> pts;
    inline size_t kdtree_get_point_count() const { return pts.size(); }
    inline double kdtree_get_pt(const size_t idx, const size_t dim) const {
        if (dim == 0) return pts[idx].lat;
        else if (dim == 1) return pts[idx].lon;
        else return pts[idx].alt;
    }
    template <class BBOX> bool kdtree_get_bbox(BBOX&) const { return false; }
};
typedef nanoflann::KDTreeSingleIndexAdaptor<nanoflann::L2_Simple_Adaptor<double, PointCloud>, PointCloud, 3> my_kd_tree;

RRTPlanner::RRTPlanner() {}
RRTPlanner::~RRTPlanner() {}

std::vector<RRTNode> RRTPlanner::plan(RRTNode startNode, RRTNode goalNode, const PlaneProfile& plane,
    const std::vector<std::vector<std::vector<int>>>& inflMap, double maxTimeMs) {
    return planWithEnemyPrediction(startNode, goalNode, plane, inflMap, {}, 0.0, maxTimeMs);
}

std::vector<RRTNode> RRTPlanner::planWithEnemyPrediction(RRTNode startNode, RRTNode goalNode, const PlaneProfile& plane,
    const std::vector<std::vector<std::vector<int>>>& inflMap,
    const std::vector<EnemyPlane*>& enemyPlanes,
    double predictionTime,
    double maxTimeMs) {

    auto startTime = std::chrono::high_resolution_clock::now();

    const int CURRENT_MAX_ITER = 1500;
    const double DT_ESTIMATE = 0.1;

    PointCloud cloud;
    cloud.pts.reserve(CURRENT_MAX_ITER + 500);
    cloud.pts.push_back(startNode);

    std::unique_ptr<my_kd_tree> index;
    index.reset(new my_kd_tree(3, cloud, nanoflann::KDTreeSingleIndexAdaptorParams(10)));
    index->buildIndex();

    bool reached = false;
    int bestNodeIdx = -1;

    for (int iter = 0; iter < CURRENT_MAX_ITER; ++iter) {
        if (iter % 50 == 0) {
            auto currTime = std::chrono::high_resolution_clock::now();
            double elapsed = std::chrono::duration<double, std::milli>(currTime - startTime).count();
            if (elapsed > maxTimeMs) break;
        }

        double latnext, lonnext, altnext;
        if (rand() % 100 < 50) {
            latnext = goalNode.lat; lonnext = goalNode.lon; altnext = goalNode.alt;
        }
        else {
            latnext = rand() % MapManager::W;
            lonnext = rand() % MapManager::H;
            altnext = rand() % MapManager::D;
        }

        const double query_pt[3] = { latnext, lonnext, altnext };
        size_t nearestIdx;
        double out_dist_sq;
        nanoflann::KNNResultSet<double> resultSet(1);
        resultSet.init(&nearestIdx, &out_dist_sq);
        index->findNeighbors(resultSet, &query_pt[0], {});

        RRTNode nearest = cloud.pts[nearestIdx];
        double dlat = latnext - nearest.lat;
        double dlon = lonnext - nearest.lon;
        double dalt = altnext - nearest.alt;
        double dist = sqrt(dlat * dlat + dlon * dlon + dalt * dalt);
        if (dist < 1e-6) continue;

        if (dist > plane.maxSpeed) {
            dlat = (dlat / dist) * plane.maxSpeed;
            dlon = (dlon / dist) * plane.maxSpeed;
            dalt = (dalt / dist) * plane.maxSpeed;
        }
        
        double targetLat = nearest.lat + dlat;
        double targetLon = nearest.lon + dlon;
        double targetAlt = nearest.alt + dalt;

        double searchRadius = 15.0;
        std::vector<nanoflann::ResultItem<size_t, double>> indices_dists;
        nanoflann::RadiusResultSet<double, size_t> radiusResultSet(searchRadius * searchRadius, indices_dists);
        const double query_pt_new[3] = { targetLat, targetLon, targetAlt };
        index->findNeighbors(radiusResultSet, &query_pt_new[0], {});

        int bestParentIdx = -1;
        double minCost = std::numeric_limits<double>::max();
        double finalLat = targetLat, finalLon = targetLon, finalAlt = targetAlt;
        
        for (const auto& idx_dist : indices_dists) {
            int idx = static_cast<int>(idx_dist.first);
            const RRTNode& potentialParent = cloud.pts[idx];
            
            double dlat_parent = targetLat - potentialParent.lat;
            double dlon_parent = targetLon - potentialParent.lon;
            double dalt_parent = targetAlt - potentialParent.alt;
            double dist_parent = sqrt(dlat_parent * dlat_parent + dlon_parent * dlon_parent + dalt_parent * dalt_parent);
            
            if (dist_parent > plane.maxSpeed) {
                dlat_parent = (dlat_parent / dist_parent) * plane.maxSpeed;
                dlon_parent = (dlon_parent / dist_parent) * plane.maxSpeed;
                dalt_parent = (dalt_parent / dist_parent) * plane.maxSpeed;
            }
            
            double actualLat = potentialParent.lat + dlat_parent;
            double actualLon = potentialParent.lon + dlon_parent;
            double actualAlt = potentialParent.alt + dalt_parent;
            
            RRTNode testNode;
            testNode.lat = actualLat;
            testNode.lon = actualLon;
            testNode.alt = actualAlt;
            testNode.latPrev = potentialParent.lat;
            testNode.lonPrev = potentialParent.lon;
            testNode.altPrev = potentialParent.alt;
            
            if (MapManager::checkLineCollision(potentialParent, testNode, inflMap) &&
                checkAttitudeConstraints(potentialParent, potentialParent, testNode, plane, DT_ESTIMATE)) {
                if (enemyPlanes.empty() || predictionTime <= 0.0 || !checkEnemyCollision(testNode, enemyPlanes, predictionTime)) {
                    double cost = potentialParent.totalCost + getNodeDist(potentialParent, testNode);
                    if (cost < minCost) {
                        minCost = cost;
                        bestParentIdx = idx;
                        finalLat = actualLat;
                        finalLon = actualLon;
                        finalAlt = actualAlt;
                    }
                }
            }
        }
        
        if (bestParentIdx == -1) {
            continue;
        }

        RRTNode newNode;
        newNode.lat = finalLat;
        newNode.lon = finalLon;
        newNode.alt = finalAlt;
        newNode.latPrev = cloud.pts[bestParentIdx].lat;
        newNode.lonPrev = cloud.pts[bestParentIdx].lon;
        newNode.altPrev = cloud.pts[bestParentIdx].alt;
        newNode.totalCost = minCost;
        newNode.indPrev = bestParentIdx;
        newNode.phi = 0;
        newNode.theta = 0;
        newNode.psi = 0;
        newNode.wx = 0;
        newNode.wy = 0;
        newNode.wz = 0;
        newNode.Vx = 0;
        newNode.Vy = 0;
        newNode.Vz = 0;
        
        cloud.pts.push_back(newNode);
        int newNodeIndex = static_cast<int>(cloud.pts.size()) - 1;

        for (const auto& idx_dist : indices_dists) {
            int idx = static_cast<int>(idx_dist.first);
            if (idx == bestParentIdx) continue;
            
            RRTNode& nearbyNode = cloud.pts[idx];
            double newCost = newNode.totalCost + getNodeDist(newNode, nearbyNode);
            
            if (newCost < nearbyNode.totalCost) {
                bool wouldCreateCycle = false;
                int checkIdx = newNodeIndex;
                int cycleCheckDepth = 0;
                const int MAX_CYCLE_CHECK_DEPTH = 2000;
                while (checkIdx != -1 && cycleCheckDepth < MAX_CYCLE_CHECK_DEPTH) {
                    if (checkIdx == idx) {
                        wouldCreateCycle = true;
                        break;
                    }
                    checkIdx = cloud.pts[checkIdx].indPrev;
                    cycleCheckDepth++;
                }
                
                if (wouldCreateCycle) continue;
                
                if (MapManager::checkLineCollision(newNode, nearbyNode, inflMap) &&
                    checkAttitudeConstraints(newNode, newNode, nearbyNode, plane, DT_ESTIMATE)) {
                    if (enemyPlanes.empty() || predictionTime <= 0.0 || !checkEnemyCollision(nearbyNode, enemyPlanes, predictionTime)) {
                        nearbyNode.totalCost = newCost;
                        nearbyNode.indPrev = newNodeIndex;
                        nearbyNode.latPrev = newNode.lat;
                        nearbyNode.lonPrev = newNode.lon;
                        nearbyNode.altPrev = newNode.alt;
                    }
                }
            }
        }

        if (cloud.pts.size() % REBUILD_INTERVAL == 0) {
            index.reset(new my_kd_tree(3, cloud, nanoflann::KDTreeSingleIndexAdaptorParams(10)));
            index->buildIndex();
        }

        if (!reached && getNodeDist(newNode, goalNode) <= 10.0) {
            reached = true;
            bestNodeIdx = newNodeIndex;
            break;
        }
    }

    if (!reached) {
        const double query_pt[3] = { goalNode.lat, goalNode.lon, goalNode.alt };
        size_t nearestIdx;
        double out_dist_sq;
        nanoflann::KNNResultSet<double> resultSet(1);
        resultSet.init(&nearestIdx, &out_dist_sq);
        index->findNeighbors(resultSet, &query_pt[0], {});
        bestNodeIdx = static_cast<int>(nearestIdx);
    }

    vector<RRTNode> finalPath;
    if (bestNodeIdx != -1) {
        vector<RRTNode> rawPath;
        int curr = bestNodeIdx;
        int depth = 0;
        const int MAX_PATH_DEPTH = 10000;
        while (curr != -1 && depth < MAX_PATH_DEPTH) {
            rawPath.push_back(cloud.pts[curr]);
            curr = cloud.pts[curr].indPrev;
            depth++;
        }
        if (depth >= MAX_PATH_DEPTH) {
            return vector<RRTNode>();
        }
        std::reverse(rawPath.begin(), rawPath.end());
        finalPath = rawPath;
        
        for (size_t i = 1; i < finalPath.size(); ++i) {
            updateNodeAttitude(finalPath[i], finalPath[i-1], DT_ESTIMATE);
        }
    }
    return finalPath;
}

bool RRTPlanner::checkEnemyCollision(const RRTNode& node, const std::vector<EnemyPlane*>& enemyPlanes, double predictionTime) const {
    double safetyRadius = 10.0;
    for (const auto& enemy : enemyPlanes) {
        RRTNode predictedEnemyPos = enemy->predictFuturePosition(predictionTime);
        if (getNodeDist(node, predictedEnemyPos) < safetyRadius) return true;
    }
    return false;
}

void RRTPlanner::calculateDangerZones(const std::vector<EnemyPlane*>& enemyPlanes, double predictionTime, std::vector<RRTNode>& dangerZones) const {
    dangerZones.clear();
    for (const auto& enemy : enemyPlanes) {
        dangerZones.push_back(enemy->predictFuturePosition(predictionTime));
    }
}
