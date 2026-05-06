#include "PlanningLayer.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <queue>
#include <set>
PlanningLayer::PlanningLayer()
    : rng(std::random_device{}()),
      externalArchiveMaxSize(50),
      currentIteration(0),
      maxIterations(100) {
    w_effectiveness = 1.0;  
    w_risk = 0.8;
    w_time = 0.6;
    w_inertia_max = 0.9;
    w_inertia_min = 0.4;
    w_cognitive = 1.5;  
    w_social = 1.5;     
}
std::vector<PlanningOutput> PlanningLayer::planTasks(const PerceptionOutput& perceptionData) {
    std::cout << "[Planning] Starting task planning..." << std::endl;
    currentPerceptionData = perceptionData;
    std::vector<OwnUnit> availableUnits = filterAvailableUnits(perceptionData.ownUnits);
    std::vector<Task> unassignedTasks = filterUnassignedTasks(perceptionData.tasks);
    if (availableUnits.empty() || unassignedTasks.empty()) {
        std::cout << "[Planning] No available units or tasks. Skipping planning." << std::endl;
        return std::vector<PlanningOutput>();
    }
    bool isHotStart = !externalArchive.empty();
    if (isHotStart) {
        std::cout << "[Planning] Hot Start mechanism triggered. Utilizing previous Pareto front."
                  << std::endl;
    }
    initializeParticles(unassignedTasks, availableUnits, isHotStart);
    externalArchive.clear();
    currentIteration = 0;
    while (currentIteration < maxIterations) {
        for (auto& particle : particles) {
            evaluateParticle(particle, unassignedTasks, availableUnits);
        }
        updatePersonalBest();
        updateExternalArchive();
        selectGlobalLeaders();
        if (currentIteration < maxIterations - 1) {
            updateParticlesVelocityAndPosition(unassignedTasks, availableUnits);
        }
        currentIteration++;
        if (checkConvergence()) {
            std::cout << "[Planning] Convergence reached at iteration " << currentIteration
                      << std::endl;
            break;
        }
    }
    std::cout << "[Planning] Final Pareto front size: " << externalArchive.size() << std::endl;
    std::vector<PlanningOutput> paretoFrontOutputs;
    int solutionIndex = 1;  
    for (const auto& sol : externalArchive) {
        PlanningOutput output = decodeParticleToOutput(sol, unassignedTasks, availableUnits);
        paretoFrontOutputs.push_back(output);
        std::cout << "  --- Pareto Solution #" << solutionIndex++
                  << " (Total Risk: " << output.totalRisk
                  << ", Total Eff: " << output.totalEffectiveness << ") ---" << std::endl;
        for (const auto& task : output.allocatedTasks) {
            std::cout << "    [Planning] Task " << task.id << " -> Unit " << task.assignedUnitId
                      << " " << task.status  
                      << " : risk=" << task.totalRisk
                      << ", effectiveness=" << task.totalEffectiveness << std::endl;
        }
    }
    std::cout << std::endl;
    if (paretoFrontOutputs.empty()) {
        paretoFrontOutputs.push_back(createDefaultOutput(unassignedTasks, availableUnits));
    }
    return paretoFrontOutputs;
}
void PlanningLayer::initializeParticles(const std::vector<Task>& tasks,
                                        const std::vector<OwnUnit>& units, bool useHotStart) {
    std::uniform_int_distribution<int> unitDist(0, units.size() - 1);
    std::uniform_int_distribution<int> seqDist(0, 3);
    particles.clear();
    particles.resize(50);
    int maxSequence = std::min(4, (int)tasks.size());
    int hotStartCount = 0;
    if (useHotStart && !externalArchive.empty()) {
        int injectCount = std::min((int)externalArchive.size(), 50);
        for (int i = 0; i < injectCount; i++) {
            particles[i] = externalArchive[i];
            auto& p = particles[i];
            p.taskMatrix.resize(units.size());
            p.velocityMatrix.resize(units.size());
            p.pbestMatrix.resize(units.size());
            p.gbestMatrix.resize(units.size());
            for (size_t u = 0; u < units.size(); ++u) {
                p.taskMatrix[u].resize(maxSequence, -1);
                p.velocityMatrix[u].resize(maxSequence, 0.0);
                p.pbestMatrix[u].resize(maxSequence, -1);
                p.gbestMatrix[u].resize(maxSequence, -1);
                for (size_t s = 0; s < maxSequence; ++s) {
                    if (p.taskMatrix[u][s] >= (int)tasks.size()) p.taskMatrix[u][s] = -1;
                    if (p.pbestMatrix[u][s] >= (int)tasks.size()) p.pbestMatrix[u][s] = -1;
                    if (p.gbestMatrix[u][s] >= (int)tasks.size()) p.gbestMatrix[u][s] = -1;
                }
            }
            hotStartCount++;
        }
    }
    for (int i = hotStartCount; i < 50; i++) {
        auto& particle = particles[i];
        particle.taskMatrix.clear();
        for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
            particle.taskMatrix.push_back(std::vector<int>(maxSequence, -1));
        }
        std::vector<int> allTaskIndices(tasks.size());
        std::iota(allTaskIndices.begin(), allTaskIndices.end(), 0);
        std::shuffle(allTaskIndices.begin(), allTaskIndices.end(), rng);
        std::vector<bool> taskAssigned(tasks.size(), false);
        for (int taskIdx : allTaskIndices) {
            const Task& task = tasks[taskIdx];
            std::vector<std::pair<int, double>> unitCandidates;
            for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
                const OwnUnit& unit = units[unitIdx];
                if (unit.status != "ready" && unit.status != "normal") continue;
                double suitabilityScore = 10.0;
                double distance = calculateDistance(unit.position, task.targetLocation);
                suitabilityScore += 5000.0 / (distance + 100.0);
                if (unit.fuel < 100.0)
                    suitabilityScore -= 15.0;
                else if (unit.fuel > 500.0)
                    suitabilityScore += 2.0;
                if (unit.ammunition > 0) suitabilityScore += unit.ammunition * 0.5;
                int currentLoad = 0;
                for (int seqIdx = 0; seqIdx < maxSequence; seqIdx++) {
                    if (particle.taskMatrix[unitIdx][seqIdx] != -1) currentLoad++;
                }
                if (currentLoad >= maxSequence)
                    suitabilityScore = -100.0;
                else
                    suitabilityScore -= currentLoad * 2.0;
                if (suitabilityScore > 0) unitCandidates.emplace_back(unitIdx, suitabilityScore);
            }
            if (!unitCandidates.empty()) {
                std::sort(unitCandidates.begin(), unitCandidates.end(),
                          [](const std::pair<int, double>& a, const std::pair<int, double>& b) {
                              return a.second > b.second;
                          });
                bool assigned = false;
                for (const auto& candidate : unitCandidates) {
                    int unitIdx = candidate.first;
                    for (int seqIdx = 0; seqIdx < maxSequence; seqIdx++) {
                        if (particle.taskMatrix[unitIdx][seqIdx] == -1) {
                            particle.taskMatrix[unitIdx][seqIdx] = taskIdx;
                            taskAssigned[taskIdx] = true;
                            assigned = true;
                            break;
                        }
                    }
                    if (assigned) break;
                }
            }
        }
        particle.velocityMatrix =
            std::vector<std::vector<double>>(units.size(), std::vector<double>(maxSequence, 0.0));
        particle.pbestMatrix = particle.taskMatrix;
        particle.pbestEffectiveness = 0.0;
        particle.pbestRisk = 0.0;
        particle.pbestTime = 0.0;
        particle.gbestMatrix = particle.taskMatrix;
    }
    for (int i = 0; i < 50; i++) {
        auto& particle = particles[i];
        std::set<int> uniqueTasks;
        for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
            for (int seqIdx = 0; seqIdx < maxSequence; seqIdx++) {
                int taskIdx = particle.taskMatrix[unitIdx][seqIdx];
                if (taskIdx != -1) uniqueTasks.insert(taskIdx);
            }
        }
        if (uniqueTasks.size() < tasks.size()) {
            for (int taskIdx = 0; taskIdx < (int)tasks.size(); taskIdx++) {
                if (uniqueTasks.find(taskIdx) == uniqueTasks.end()) {
                    int bestUnit = -1;
                    int minLoad = maxSequence + 1;
                    for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
                        int unitLoad = 0;
                        for (int seqIdx = 0; seqIdx < maxSequence; seqIdx++) {
                            if (particle.taskMatrix[unitIdx][seqIdx] != -1) unitLoad++;
                        }
                        if (unitLoad < minLoad) {
                            minLoad = unitLoad;
                            bestUnit = unitIdx;
                        }
                    }
                    if (bestUnit != -1) {
                        for (int seqIdx = 0; seqIdx < maxSequence; seqIdx++) {
                            if (particle.taskMatrix[bestUnit][seqIdx] == -1) {
                                particle.taskMatrix[bestUnit][seqIdx] = taskIdx;
                                break;
                            }
                        }
                    }
                }
            }
        }
        if (i < hotStartCount) {
            particle.pbestMatrix = particle.taskMatrix;
            particle.gbestMatrix = particle.taskMatrix;
        }
    }
}
void PlanningLayer::evaluateParticle(Particle& particle, const std::vector<Task>& tasks,
                                     const std::vector<OwnUnit>& units) {
    double totalEffectiveness = 0.0;  
    double totalRiskCost = 0.0;       
    double maxCompletionTime = 0.0;   
    std::map<int, std::vector<std::pair<int, int>>> taskAssignments;
    for (size_t unitIdx = 0; unitIdx < particle.taskMatrix.size(); unitIdx++) {
        const auto& sequence = particle.taskMatrix[unitIdx];
        const OwnUnit& unit = units[unitIdx];
        double unitCompletionTime = 0.0;
        for (size_t seqIdx = 0; seqIdx < sequence.size(); seqIdx++) {
            int taskIdx = sequence[seqIdx];
            if (taskIdx < 0 || taskIdx >= (int)tasks.size()) continue;
            const Task& task = tasks[taskIdx];
            taskAssignments[taskIdx].emplace_back(unitIdx, seqIdx);          
            double P_ijk = calculateSuccessProbability(task, unit, seqIdx);  
            double V_k = calculateTargetStrategicValue(task);
            totalEffectiveness += P_ijk * V_k;
            double Cost_ijk = calculateMissionCost(task, unit, seqIdx);
            totalRiskCost += Cost_ijk;
            double taskTime = calculateTaskExecutionTime(task, unit, seqIdx, unitCompletionTime);
            unitCompletionTime += taskTime;
        }
        maxCompletionTime = std::max(maxCompletionTime, unitCompletionTime);
    }
    double constraintViolation = checkConstraints(particle, tasks, units, taskAssignments);
    if (constraintViolation > 0) {
        totalEffectiveness *= (1.0 - constraintViolation);
    }
    particle.effectiveness = totalEffectiveness;
    particle.risk = totalRiskCost;
    particle.completionTime = maxCompletionTime;
    particle.constraintViolation = constraintViolation;
}
double PlanningLayer::calculateSuccessProbability(const Task& task, const OwnUnit& unit,
                                                  int sequencePosition) {
    double baseSuccess = 0.7;
    double ammunitionMatch = 1.0;
    if (task.type == "attack") {
        if (unit.ammunition <= 0) {
            ammunitionMatch = 0.2;  
        } else if (unit.ammunition < 2) {
            ammunitionMatch = 0.6;  
        } else if (unit.ammunition < 5) {
            ammunitionMatch = 0.8;  
        }
    } else {
        ammunitionMatch = 1.0;
    }
    double fuelMatch = 1.0;
    if (unit.fuel < 100.0) {
        fuelMatch = 0.3;  
    } else if (unit.fuel < 300.0) {
        fuelMatch = 0.7;  
    } else if (unit.fuel < 500.0) {
        fuelMatch = 0.9;  
    }
    double statusMatch = 1.0;
    if (unit.status == "damaged") {
        statusMatch = 0.4;  
    } else if (unit.status == "returning") {
        statusMatch = 0.6;  
    } else if (unit.status == "engaged") {
        statusMatch = 0.8;  
    }
    double threatFactor = 1.0;
    for (const auto& target : currentPerceptionData.enemyTargets) {
        double dx = task.targetLocation.x - target.position.x;
        double dy = task.targetLocation.y - target.position.y;
        double dz = task.targetLocation.z - target.position.z;
        double distance = sqrt(dx * dx + dy * dy + dz * dz);
        if (distance < 5000.0) {
            threatFactor *= (1.0 - target.threatLevel * 0.3);
        }
    }
    double sequenceFactor = 1.0 / (1.0 + sequencePosition * 0.1);
    double envFactor = 1.0;
    envFactor *= (1.0 - currentPerceptionData.environment.weatherSeverity * 0.2);
    envFactor *= currentPerceptionData.environment.visibility;
    return std::min(0.99, baseSuccess * ammunitionMatch * fuelMatch * statusMatch * threatFactor *
                              sequenceFactor * envFactor);
}
double PlanningLayer::calculateTargetStrategicValue(const Task& task) {
    for (const auto& target : currentPerceptionData.enemyTargets) {
        if (task.targetId == target.id) {
            double value = target.strategicValue;
            if (task.priority == 1)
                value *= 1.5;
            else if (task.priority == 2)
                value *= 1.2;
            return value;
        }
    }
    std::cout << "[Planning] Warning: Target " << task.targetId << " not found, using default value"
              << std::endl;
    return 50.0;
}
double PlanningLayer::calculateMissionCost(const Task& task, const OwnUnit& unit,
                                           int sequencePosition) {
    double distance = calculateDistance(unit.position, task.targetLocation);
    double fuelCost = distance * 0.01;
    double riskCost = 0.0;
    double unitValue = (unit.fuel > 300) ? 100.0 : 50.0;
    for (const auto& target : currentPerceptionData.enemyTargets) {
        if (task.targetId == target.id) {
            double distToThreat = calculateDistance(task.targetLocation, target.position);
            if (distToThreat < 10000.0) {
                double distanceFactor = 1.0 / (1.0 + distToThreat / 5000.0);
                riskCost += target.threatLevel * unitValue * distanceFactor;
            }
            break;
        }
    }
    double timeCost = sequencePosition * 10.0;
    return fuelCost + riskCost + timeCost;
}
double PlanningLayer::calculateTaskRisk(const Task& task, const OwnUnit& unit) {
    double risk = 0.0;
    for (const auto& target : currentPerceptionData.enemyTargets) {
        if (task.targetId == target.id) {
            risk = target.threatLevel * 100.0;
            double distance = calculateDistance(unit.position, task.targetLocation);
            if (distance > 50000.0) risk *= 1.2;  
            if (distance < 10000.0) risk *= 1.5;  
            if (task.type == "attack") risk *= 1.3;
            if (task.type == "recon") risk *= 0.8;
            break;
        }
    }
    return risk > 0 ? risk : 30.0;  
}
double PlanningLayer::calculateTaskEffectiveness(const Task& task, const OwnUnit& unit) {
    double effectiveness = 0.0;
    for (const auto& target : currentPerceptionData.enemyTargets) {
        if (task.targetId == target.id) {
            double successProb = calculateSuccessProbability(task, unit, 0);
            effectiveness = target.strategicValue * successProb;
            break;
        }
    }
    return effectiveness > 0 ? effectiveness : 50.0;  
}
double PlanningLayer::calculateTaskExecutionTime(const Task& task, const OwnUnit& unit,
                                                 int sequencePosition, double previousTasksTime) {
    double distance = calculateDistance(unit.position, task.targetLocation);
    double flightSpeed = (unit.fuel > 400) ? 250.0 : 150.0;
    double flightTime = distance / flightSpeed;
    double executionTime = task.estimatedDuration > 0 ? task.estimatedDuration : 120.0;
    double preparationTime = (sequencePosition == 0) ? 30.0 : 10.0;
    double returnTime = distance / flightSpeed * 0.5;
    return flightTime + executionTime + preparationTime + returnTime + previousTasksTime;
}
double PlanningLayer::checkConstraints(
    const Particle& particle, const std::vector<Task>& tasks, const std::vector<OwnUnit>& units,
    const std::map<int, std::vector<std::pair<int, int>>>& assignments) {
    double violation = 0.0;
    std::vector<bool> taskAllocated(tasks.size(), false);
    std::vector<int> unallocatedTaskIndices;  
    int totalAllocated = 0;
    for (size_t unitIdx = 0; unitIdx < particle.taskMatrix.size(); unitIdx++) {
        for (size_t seqIdx = 0; seqIdx < particle.taskMatrix[unitIdx].size(); seqIdx++) {
            int taskIdx = particle.taskMatrix[unitIdx][seqIdx];
            if (taskIdx >= 0 && taskIdx < (int)tasks.size()) {
                taskAllocated[taskIdx] = true;
                totalAllocated++;
            }
        }
    }
    for (int taskIdx = 0; taskIdx < (int)tasks.size(); taskIdx++) {
        if (!taskAllocated[taskIdx]) {
            unallocatedTaskIndices.push_back(taskIdx);
        }
    }
    int unallocatedCount = unallocatedTaskIndices.size();
    if (unallocatedCount > 0) {
        double basePenalty = 2.0;  
        violation += basePenalty * unallocatedCount;
        violation += 5.0 * (unallocatedCount > 0 ? 1.0 : 0.0);
    }
    for (int taskIdx = 0; taskIdx < (int)tasks.size(); taskIdx++) {
        int allocationCount = 0;
        std::vector<std::pair<int, int>> allocationPositions;  
        for (size_t unitIdx = 0; unitIdx < particle.taskMatrix.size(); unitIdx++) {
            for (size_t seqIdx = 0; seqIdx < particle.taskMatrix[unitIdx].size(); seqIdx++) {
                if (particle.taskMatrix[unitIdx][seqIdx] == taskIdx) {
                    allocationCount++;
                    allocationPositions.emplace_back(unitIdx, seqIdx);
                }
            }
        }
        if (allocationCount > 1) {
            double multiPenalty = 0.5 * (allocationCount - 1);  
            violation += multiPenalty;
            if (allocationCount > 2) {
            }
        } else if (allocationCount == 0 && taskAllocated[taskIdx]) {
            violation += 0.5;  
        }
    }
    for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
        const OwnUnit& unit = units[unitIdx];
        int assignedTasks = 0;
        for (size_t seqIdx = 0; seqIdx < particle.taskMatrix[unitIdx].size(); seqIdx++) {
            if (particle.taskMatrix[unitIdx][seqIdx] >= 0) {
                assignedTasks++;
            }
        }
        if (unit.fuel < 50.0) {  
            violation += 0.05;
        }
        if (unit.ammunition <= 0) {
            for (size_t seqIdx = 0; seqIdx < particle.taskMatrix[unitIdx].size(); seqIdx++) {
                int taskIdx = particle.taskMatrix[unitIdx][seqIdx];
                if (taskIdx >= 0 && taskIdx < (int)tasks.size()) {
                    if (tasks[taskIdx].type == "attack") {
                        violation += 0.1;  
                    }
                }
            }
        }
        if (unit.status == "damaged" && assignedTasks > 0) {
            violation += 0.1 * assignedTasks;  
        } else if (unit.status == "returning" && assignedTasks > 0) {
            violation += 0.05 * assignedTasks;  
        }
        if (assignedTasks > 4) {                      
            violation += 0.02 * (assignedTasks - 4);  
        }
    }
    return std::min(1.0, violation);
}
void PlanningLayer::updateExternalArchive() {
    std::vector<Particle> combined;
    for (const auto& particle : particles) {
        if (particle.constraintViolation < 0.5) {  
            combined.push_back(particle);
        }
    }
    combined.insert(combined.end(), externalArchive.begin(), externalArchive.end());
    std::vector<Particle> newArchive;
    for (size_t i = 0; i < combined.size(); i++) {
        bool isDominated = false;
        bool isDuplicate = false;
        std::string hash_i = "";
        for (const auto& seq : combined[i].taskMatrix) {
            for (int t : seq) {
                hash_i += std::to_string(t) + "_";
            }
            hash_i += "|";
        }
        for (size_t j = 0; j < combined.size(); j++) {
            if (i == j) continue;
            if (dominates(combined[j], combined[i])) {
                isDominated = true;
                break;
            }
            if (j < i) {
                std::string hash_j = "";
                for (const auto& seq : combined[j].taskMatrix) {
                    for (int t : seq) {
                        hash_j += std::to_string(t) + "_";
                    }
                    hash_j += "|";
                }
                if (hash_i == hash_j) {
                    isDuplicate = true;  
                    break;
                }
            }
        }
        if (!isDominated && !isDuplicate) {
            newArchive.push_back(combined[i]);
        }
    }
    if (newArchive.size() > externalArchiveMaxSize) {
        std::cout << "[Planning] Archive overflow (" << newArchive.size() << " > "
                  << externalArchiveMaxSize << "), applying crowding distance..." << std::endl;
        newArchive = selectByCrowdingDistance(newArchive, externalArchiveMaxSize);
    }
    externalArchive = newArchive;
}
bool PlanningLayer::dominates(const Particle& a, const Particle& b) const {
    bool betterOrEqual = (a.effectiveness >= b.effectiveness) && (a.risk <= b.risk) &&
                         (a.completionTime <= b.completionTime);
    bool strictlyBetter = (a.effectiveness > b.effectiveness) || (a.risk < b.risk) ||
                          (a.completionTime < b.completionTime);
    return betterOrEqual && strictlyBetter;
}
std::vector<PlanningLayer::Particle> PlanningLayer::selectByCrowdingDistance(
    const std::vector<Particle>& solutions, size_t targetSize) {
    if (solutions.size() <= targetSize) return solutions;
    std::vector<Particle> selected = solutions;
    std::vector<double> crowdingDistances(selected.size(), 0.0);
    for (int obj = 0; obj < 3; obj++) {
        std::vector<size_t> indices(selected.size());
        std::iota(indices.begin(), indices.end(), 0);
        if (obj == 0) {  
            std::sort(indices.begin(), indices.end(), [&](size_t i, size_t j) {
                return selected[i].effectiveness > selected[j].effectiveness;
            });
        } else if (obj == 1) {  
            std::sort(indices.begin(), indices.end(),
                      [&](size_t i, size_t j) { return selected[i].risk < selected[j].risk; });
        } else {  
            std::sort(indices.begin(), indices.end(), [&](size_t i, size_t j) {
                return selected[i].completionTime < selected[j].completionTime;
            });
        }
        crowdingDistances[indices[0]] = std::numeric_limits<double>::infinity();
        crowdingDistances[indices.back()] = std::numeric_limits<double>::infinity();
        double maxVal, minVal;
        if (obj == 0) {
            maxVal = selected[indices[0]].effectiveness;
            minVal = selected[indices.back()].effectiveness;
        } else if (obj == 1) {
            maxVal = selected[indices.back()].risk;
            minVal = selected[indices[0]].risk;
        } else {
            maxVal = selected[indices.back()].completionTime;
            minVal = selected[indices[0]].completionTime;
        }
        double range = maxVal - minVal;
        if (range < 1e-10) range = 1.0;
        for (size_t i = 1; i < indices.size() - 1; i++) {
            double prevVal, nextVal;
            if (obj == 0) {
                prevVal = selected[indices[i - 1]].effectiveness;
                nextVal = selected[indices[i + 1]].effectiveness;
                crowdingDistances[indices[i]] += (prevVal - nextVal) / range;
            } else if (obj == 1) {
                prevVal = selected[indices[i - 1]].risk;
                nextVal = selected[indices[i + 1]].risk;
                crowdingDistances[indices[i]] += (nextVal - prevVal) / range;
            } else {
                prevVal = selected[indices[i - 1]].completionTime;
                nextVal = selected[indices[i + 1]].completionTime;
                crowdingDistances[indices[i]] += (nextVal - prevVal) / range;
            }
        }
    }
    std::vector<size_t> finalIndices(selected.size());
    std::iota(finalIndices.begin(), finalIndices.end(), 0);
    std::sort(finalIndices.begin(), finalIndices.end(),
              [&](size_t i, size_t j) { return crowdingDistances[i] > crowdingDistances[j]; });
    std::vector<Particle> result;
    for (size_t i = 0; i < targetSize; i++) {
        result.push_back(selected[finalIndices[i]]);
    }
    return result;
}
void PlanningLayer::selectGlobalLeaders() {
    if (externalArchive.empty()) return;
    std::vector<double> crowdingDistances = calculateAllCrowdingDistances(externalArchive);
    for (auto& particle : particles) {
        if (externalArchive.size() == 1) {
            particle.gbestMatrix = externalArchive[0].taskMatrix;
        } else {
            double totalCrowding = 0.0;
            for (double dist : crowdingDistances) {
                totalCrowding += dist;
            }
            if (totalCrowding < 1e-10) {
                std::uniform_int_distribution<size_t> dist(0, externalArchive.size() - 1);
                size_t idx = dist(rng);
                particle.gbestMatrix = externalArchive[idx].taskMatrix;
            } else {
                std::uniform_real_distribution<double> roulette(0.0, totalCrowding);
                double pick = roulette(rng);
                double cumulative = 0.0;
                for (size_t i = 0; i < externalArchive.size(); i++) {
                    cumulative += crowdingDistances[i];
                    if (cumulative >= pick) {
                        particle.gbestMatrix = externalArchive[i].taskMatrix;
                        break;
                    }
                }
            }
        }
    }
}
void PlanningLayer::updateParticlesVelocityAndPosition(const std::vector<Task>& tasks,
                                                       const std::vector<OwnUnit>& units) {
    double w = w_inertia_max -
               (w_inertia_max - w_inertia_min) * (currentIteration / (double)maxIterations);
    for (auto& particle : particles) {
        for (size_t unitIdx = 0; unitIdx < particle.taskMatrix.size(); unitIdx++) {
            for (size_t seqIdx = 0; seqIdx < particle.taskMatrix[unitIdx].size(); seqIdx++) {
                double r1 = std::uniform_real_distribution<double>(0.0, 1.0)(rng);
                double r2 = std::uniform_real_distribution<double>(0.0, 1.0)(rng);
                double& velocity = particle.velocityMatrix[unitIdx][seqIdx];
                int& position = particle.taskMatrix[unitIdx][seqIdx];
                int pbestPos = particle.pbestMatrix[unitIdx][seqIdx];
                int gbestPos = particle.gbestMatrix[unitIdx][seqIdx];
                velocity = w * velocity + w_cognitive * r1 * (pbestPos - position) +
                           w_social * r2 * (gbestPos - position);
                if (std::abs(velocity) > 1.0) {
                    double followProb = std::abs(velocity) / 10.0;
                    if (std::uniform_real_distribution<double>(0.0, 1.0)(rng) < followProb) {
                        if (r1 > r2) {
                            position = pbestPos;
                        } else {
                            position = gbestPos;
                        }
                    }
                }
                if (position < -1) position = -1;
                if (position >= (int)tasks.size()) position = tasks.size() - 1;
            }
        }
        if (std::uniform_real_distribution<double>(0.0, 1.0)(rng) < 0.1) {
            applyLocalSearch(particle, tasks, units);
        }
    }
}
std::vector<OwnUnit> PlanningLayer::filterAvailableUnits(const std::vector<OwnUnit>& allUnits) {
    std::vector<OwnUnit> available;
    for (const auto& unit : allUnits) {
        if (unit.status == "normal" || unit.status == "ready") {
            available.push_back(unit);
        }
    }
    return available;
}
std::vector<Task> PlanningLayer::filterUnassignedTasks(const std::vector<Task>& allTasks) {
    std::vector<Task> unassigned;
    for (const auto& task : allTasks) {
        if (task.status == "pending" || task.status.empty()) {
            unassigned.push_back(task);
        }
    }
    return unassigned;
}
double PlanningLayer::calculateDistance(const Position3D& a, const Position3D& b) {
    double dx = a.x - b.x;
    double dy = a.y - b.y;
    double dz = a.z - b.z;
    return sqrt(dx * dx + dy * dy + dz * dz);
}
void PlanningLayer::updatePersonalBest() {
    for (auto& particle : particles) {
        bool currentBetter = false;
        if (particle.constraintViolation < 0.3) {  
            if (particle.effectiveness > particle.pbestEffectiveness * 1.1 ||
                (particle.effectiveness > particle.pbestEffectiveness &&
                 particle.risk < particle.pbestRisk * 0.9)) {
                currentBetter = true;
            }
        }
        if (currentBetter) {
            particle.pbestMatrix = particle.taskMatrix;
            particle.pbestEffectiveness = particle.effectiveness;
            particle.pbestRisk = particle.risk;
            particle.pbestTime = particle.completionTime;
        }
    }
}
bool PlanningLayer::checkConvergence() {
    if (externalArchive.size() < 2) return false;
    static std::vector<double> lastFrontQuality;
    double currentQuality = 0.0;
    for (const auto& sol : externalArchive) {
        currentQuality += sol.effectiveness - sol.risk - sol.completionTime;
    }
    currentQuality /= externalArchive.size();
    if (lastFrontQuality.size() < 5) {
        lastFrontQuality.push_back(currentQuality);
        return false;
    }
    double variance = 0.0;
    double mean = std::accumulate(lastFrontQuality.begin(), lastFrontQuality.end(), 0.0) /
                  lastFrontQuality.size();
    for (double val : lastFrontQuality) {
        variance += (val - mean) * (val - mean);
    }
    variance /= lastFrontQuality.size();
    lastFrontQuality.erase(lastFrontQuality.begin());
    lastFrontQuality.push_back(currentQuality);
    return variance < 0.01;  
}
PlanningOutput PlanningLayer::createDefaultOutput(std::vector<Task>& tasks,
                                                  const std::vector<OwnUnit>& units) {
    PlanningOutput output;
    std::map<int, std::string> taskToUnitMap;
    for (size_t taskIdx = 0; taskIdx < tasks.size(); taskIdx++) {
        const Task& task = tasks[taskIdx];
        std::string bestUnitId = "";
        double bestScore = -1.0;
        for (size_t unitIdx = 0; unitIdx < units.size(); unitIdx++) {
            const OwnUnit& unit = units[unitIdx];
            double score = 0.0;
            double distance = calculateDistance(unit.position, task.targetLocation);
            score += 10000.0 / (distance + 1.0);
            if (unit.ammunition > 0) score += unit.ammunition * 0.5;
            if (unit.fuel > 300.0) score += 2.0;
            if (score > bestScore) {
                bestScore = score;
                bestUnitId = unit.id;
            }
        }
        if (!bestUnitId.empty()) taskToUnitMap[taskIdx] = bestUnitId;
    }
    double maxCompletionTime = 0.0;
    std::map<std::string, double> unitTaskTimes;
    for (size_t taskIdx = 0; taskIdx < tasks.size(); taskIdx++) {
        if (taskToUnitMap.count(taskIdx)) {
            const Task& task = tasks[taskIdx];
            const std::string& unitId = taskToUnitMap[taskIdx];
            const OwnUnit* unitPtr = nullptr;
            for (const auto& unit : units) {
                if (unit.id == unitId) {
                    unitPtr = &unit;
                    break;
                }
            }
            if (unitPtr) {
                Task assignedTask = task;
                assignedTask.assignedUnitId = unitId;
                assignedTask.status = "[Seq:0 | Time:0s-Default]";
                assignedTask.totalEffectiveness =
                    calculateTaskEffectiveness(assignedTask, *unitPtr);
                assignedTask.totalRisk = calculateTaskRisk(assignedTask, *unitPtr);
                output.allocatedTasks.push_back(assignedTask);
                output.totalEffectiveness += assignedTask.totalEffectiveness;
                output.totalRisk += assignedTask.totalRisk;
                double distance = calculateDistance(unitPtr->position, task.targetLocation);
                double taskTime = distance / 250.0 + task.estimatedDuration;
                unitTaskTimes[unitId] += taskTime;
                maxCompletionTime = std::max(maxCompletionTime, unitTaskTimes[unitId]);
            }
        }
    }
    output.completionTime = maxCompletionTime;
    return output;
}
PlanningOutput PlanningLayer::selectFinalSolution(std::vector<Task>& tasks,
                                                  const std::vector<OwnUnit>& units) {
    if (externalArchive.empty()) {
        return createDefaultOutput(tasks, units);
    }
    Particle balancedSolution = externalArchive[0];
    double bestScore = -std::numeric_limits<double>::infinity();
    for (const auto& sol : externalArchive) {
        double score =
            w_effectiveness * sol.effectiveness - w_risk * sol.risk - w_time * sol.completionTime;
        if (score > bestScore) {
            bestScore = score;
            balancedSolution = sol;
        }
    }
    updateTaskPrioritiesFromSolution(balancedSolution, tasks, units);  
    return decodeParticleToOutput(balancedSolution, tasks, units);
}
void PlanningLayer::updateTaskPrioritiesFromSolution(const Particle& solution,
                                                     std::vector<Task>& tasks,
                                                     const std::vector<OwnUnit>& units) {
    std::cout << "[Planning] Updating task priorities based on MOPSO solution..." << std::endl;
    std::map<int, bool> taskAssigned;
    std::map<int, int> earliestPosition;
    for (size_t unitIdx = 0; unitIdx < solution.taskMatrix.size(); unitIdx++) {
        const auto& sequence = solution.taskMatrix[unitIdx];
        for (size_t seqIdx = 0; seqIdx < sequence.size(); seqIdx++) {
            int taskIdx = sequence[seqIdx];
            if (taskIdx >= 0 && taskIdx < (int)tasks.size()) {
                taskAssigned[taskIdx] = true;
                if (earliestPosition.find(taskIdx) == earliestPosition.end() ||
                    seqIdx < earliestPosition[taskIdx]) {
                    earliestPosition[taskIdx] = seqIdx;
                }
            }
        }
    }
    for (int taskIdx = 0; taskIdx < (int)tasks.size(); taskIdx++) {
        Task& task = tasks[taskIdx];
        double threatLevel = 0.0;
        double strategicValue = 0.0;
        for (const auto& target : currentPerceptionData.enemyTargets) {
            if (task.targetId == target.id) {
                threatLevel = target.threatLevel;
                strategicValue = target.strategicValue;
                break;
            }
        }
        int newPriority = calculatePriorityFromAllocationInfo(
            taskAssigned[taskIdx], earliestPosition[taskIdx], threatLevel, strategicValue);
        if (task.priority != newPriority) {
            std::cout << "[Planning] Task " << task.id << " priority updated: " << task.priority
                      << " -> " << newPriority;
            if (taskAssigned[taskIdx]) {
                std::cout << " (assigned, position: " << earliestPosition[taskIdx]
                          << ", threat: " << threatLevel << ", value: " << strategicValue << ")";
            } else {
                std::cout << " (not assigned)";
            }
            std::cout << std::endl;
            task.priority = newPriority;
        }
    }
}
int PlanningLayer::calculatePriorityFromAllocationInfo(bool isAssigned, int earliestSeqPosition,
                                                       double threatLevel, double strategicValue) {
    if (!isAssigned) {
        return 3;
    }
    int priorityScore = 0;
    if (threatLevel > 7.0)
        priorityScore += 2;
    else if (threatLevel > 4.0)
        priorityScore += 1;
    if (strategicValue > 80.0)
        priorityScore += 2;
    else if (strategicValue > 50.0)
        priorityScore += 1;
    if (earliestSeqPosition == 0)
        priorityScore += 2;
    else if (earliestSeqPosition <= 1)
        priorityScore += 1;
    if (priorityScore >= 4)
        return 1;  
    else if (priorityScore >= 2)
        return 2;  
    else
        return 3;  
}
PlanningOutput PlanningLayer::decodeParticleToOutput(const Particle& particle,
                                                     const std::vector<Task>& tasks,
                                                     const std::vector<OwnUnit>& units) {
    PlanningOutput output;
    output.totalEffectiveness = particle.effectiveness;
    output.totalRisk = particle.risk;
    output.completionTime = particle.completionTime;
    for (size_t unitIdx = 0; unitIdx < particle.taskMatrix.size(); unitIdx++) {
        const auto& sequence = particle.taskMatrix[unitIdx];
        const OwnUnit& unit = units[unitIdx];
        double unitCurrentTime = 0.0;  
        for (size_t seqIdx = 0; seqIdx < sequence.size(); seqIdx++) {
            int taskIdx = sequence[seqIdx];
            if (taskIdx >= 0 && taskIdx < (int)tasks.size()) {
                Task assignedTask = tasks[taskIdx];
                assignedTask.assignedUnitId = unit.id;
                double taskTime =
                    calculateTaskExecutionTime(assignedTask, unit, seqIdx, unitCurrentTime);
                std::stringstream ss;
                ss << "[Seq:" << seqIdx << " | Time:" << (int)unitCurrentTime << "s-"
                   << (int)(unitCurrentTime + taskTime) << "s]";
                assignedTask.status = ss.str();
                assignedTask.totalRisk = calculateTaskRisk(assignedTask, unit);
                assignedTask.totalEffectiveness = calculateTaskEffectiveness(assignedTask, unit);
                output.allocatedTasks.push_back(assignedTask);
                unitCurrentTime += taskTime;
            }
        }
    }
    return output;
}
void PlanningLayer::applyLocalSearch(Particle& particle, const std::vector<Task>& tasks,
                                     const std::vector<OwnUnit>& units) {
    if (tasks.size() < 2) return;
    std::uniform_int_distribution<int> posDist1(0, particle.taskMatrix.size() - 1);
    std::uniform_int_distribution<int> posDist2(0, particle.taskMatrix.size() - 1);
    std::uniform_int_distribution<int> seqDist1(0, 3);
    std::uniform_int_distribution<int> seqDist2(0, 3);
    int unit1 = posDist1(rng);
    int unit2 = posDist2(rng);
    int seq1 = seqDist1(rng);
    int seq2 = seqDist2(rng);
    if (unit1 < (int)particle.taskMatrix.size() && unit2 < (int)particle.taskMatrix.size() &&
        seq1 < (int)particle.taskMatrix[unit1].size() &&
        seq2 < (int)particle.taskMatrix[unit2].size()) {
        std::swap(particle.taskMatrix[unit1][seq1], particle.taskMatrix[unit2][seq2]);
    }
}
std::vector<double> PlanningLayer::calculateAllCrowdingDistances(
    const std::vector<Particle>& solutions) {
    std::vector<double> distances(solutions.size(), 0.0);
    if (solutions.size() <= 2) {
        std::fill(distances.begin(), distances.end(), 1.0);
        return distances;
    }
    for (int obj = 0; obj < 3; obj++) {
        std::vector<size_t> indices(solutions.size());
        std::iota(indices.begin(), indices.end(), 0);
        if (obj == 0) {
            std::sort(indices.begin(), indices.end(), [&](size_t i, size_t j) {
                return solutions[i].effectiveness > solutions[j].effectiveness;
            });
        } else if (obj == 1) {
            std::sort(indices.begin(), indices.end(),
                      [&](size_t i, size_t j) { return solutions[i].risk < solutions[j].risk; });
        } else {
            std::sort(indices.begin(), indices.end(), [&](size_t i, size_t j) {
                return solutions[i].completionTime < solutions[j].completionTime;
            });
        }
        distances[indices[0]] = std::numeric_limits<double>::infinity();
        distances[indices.back()] = std::numeric_limits<double>::infinity();
        double maxVal, minVal;
        if (obj == 0) {
            maxVal = solutions[indices[0]].effectiveness;
            minVal = solutions[indices.back()].effectiveness;
        } else if (obj == 1) {
            maxVal = solutions[indices.back()].risk;
            minVal = solutions[indices[0]].risk;
        } else {
            maxVal = solutions[indices.back()].completionTime;
            minVal = solutions[indices[0]].completionTime;
        }
        double range = maxVal - minVal;
        if (range < 1e-10) range = 1.0;
        for (size_t i = 1; i < indices.size() - 1; i++) {
            double prevVal, nextVal;
            if (obj == 0) {
                prevVal = solutions[indices[i - 1]].effectiveness;
                nextVal = solutions[indices[i + 1]].effectiveness;
                distances[indices[i]] += (prevVal - nextVal) / range;
            } else if (obj == 1) {
                prevVal = solutions[indices[i - 1]].risk;
                nextVal = solutions[indices[i + 1]].risk;
                distances[indices[i]] += (nextVal - prevVal) / range;
            } else {
                prevVal = solutions[indices[i - 1]].completionTime;
                nextVal = solutions[indices[i + 1]].completionTime;
                distances[indices[i]] += (nextVal - prevVal) / range;
            }
        }
    }
    return distances;
}
