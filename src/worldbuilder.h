#ifndef SDLSTUFF_WORLDBUILDER_H
#define SDLSTUFF_WORLDBUILDER_H

#include "hashmap.h"
#include <stdbool.h>

typedef struct RailwayNode {
    int osmId;
    double lat, lon;
} RailwayNode;

typedef struct RailwayTrack {
    int osmId, uniqueId;
    int railwaySpeed;
    double railwayLength;
    int *nodeIds;
    int nodeCount;
} RailwayTrack;

typedef struct RailwayTrackVec {
    RailwayTrack *tracks;
    int length;
    int capacity;
} RailwayTrackVec;

typedef struct RailwayWorld {
    RailwayTrackVec trackVec;
    HashMap *nodeMap;
} RailwayWorld;

RailwayNode* getRailwayNode(RailwayWorld *world, int osmId);
bool loadWorld(const char *fileName, RailwayWorld *world);
void cleanupWorld(RailwayWorld *world);

#endif // SDLSTUFF_WORLDBUILDER_H