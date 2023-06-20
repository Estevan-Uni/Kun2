/******************************
* PRMPathPlanner.h
* Author: zak
* Created on: 2023/6/16
******************************/

#ifndef CPRMPATHPLANNER_H
#define CPRMPATHPLANNER_H
#include "PathPlanner.h"
#include "VisionModule.h"
#include "geometry.h"
#include "ObstacleNew.h"
#include "utility"

class CPRMPathPlanner
{
    bool inited;
    bool isZBreak;
    CGeoPoint circleCenter;
    double circleRadius;
    std::vector<stateNew> pathPoints;
    stateNew start;
    stateNew target;
    ObstaclesNew obs;

    double upperLimit;
    double lowerLimit;
    double leftLimit;
    double rightLimit;

    double maxNodeNum;
    double maxMiddlePointSpeed;
    double maxMiddlePointRotSpeed;

    class node
    {
        CGeoPoint pos;
        std::map<int, double> neighbors;
        double dist;
        int parent;
        bool visited;
    public:
        node(const CGeoPoint &pos, const double &dist){
            this->pos = pos;
            this->dist = dist;
            parent = -1;
            visited = false;
        }
        const std::map<int, double> getNeighbors() const { return neighbors; }
        const CGeoPoint getPos() const { return pos; }
        const double getDist() const { return dist; }
        int getParent() const { return parent; }
        bool getVisited() const { return visited; }
        void addNeighbor(const int &index, const double &cost){
            neighbors[index] = cost;
        }
        void setParent(const int &parent){
            this->parent = parent;
        }
        void setVisited(const bool &visited){
            this->visited = visited;
        }
    };
    std::vector<node> nodes;

    void generateNodes();
    void generateNodesInCircle();
    bool searchRoute();

    bool drawDebug;
    bool drawRoute;
public:
    CPRMPathPlanner();
    void initPlanner(const bool &planInOurField = false, const bool &isZBreak = false, const CGeoPoint &circleCenter = CGeoPoint(0.0, 0.0), const double &circleRadius = 0.0);
    void planPath(const ObstaclesNew &obs, const stateNew &start, const stateNew &target);
    const std::vector<stateNew> getPath() const{ return pathPoints; }
    bool plannerInitted() const{ return inited; }
    const std::vector<node> getNodes() const{ return nodes; }
};

#endif // CPRMPATHPLANNER_H
