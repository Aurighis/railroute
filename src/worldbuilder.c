#include "worldbuilder.h"
#include "hashmap.h"
#include "log.h"

#include <libxml/xmlstring.h>
#include <libxml/tree.h>
#include <libxml/parser.h>
#include <libxml/xpath.h>
#include <libxml/xpathInternals.h>

#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

bool getAttrInt(xmlNode *node, const char *name, int *out) {
    xmlChar *valueStr;
    if (xmlNodeGetAttrValue(node, (const xmlChar *)name, NULL, &valueStr)) {
        return false;
    }
    *out = atoi((char *)valueStr);
    xmlFree(valueStr);
    return true;
}

bool getAttrDouble(xmlNode *node, const char *name, double *out) {
    xmlChar *valueStr;
    if (xmlNodeGetAttrValue(node, (const xmlChar *)name, NULL, &valueStr)) {
        return false;
    }
    *out = atof((char *)valueStr);
    xmlFree(valueStr);
    return true;
}

// warning: user is responsible for cleanup with xmlFree(out)
bool getAttrStr(xmlNode *node, const char *name, xmlChar **out) {
    return xmlNodeGetAttrValue(node, (const xmlChar *)name, NULL, out);
}

RailwayNode parseNode(RailwayWorld *world, xmlDoc *doc, xmlNode *node) {
    RailwayNode railNode = {0};

    getAttrInt(node, "id", &railNode.osmId);
    getAttrDouble(node, "lat", &railNode.lat);
    getAttrDouble(node, "lon", &railNode.lon);

    return railNode;
}

int parseNd(RailwayWorld *world, xmlDoc *doc, xmlNode *node) {
    int id = 0;
    getAttrInt(node, "ref", &id);
    return id;
}

// https://www.geeksforgeeks.org/dsa/haversine-formula-to-find-distance-between-two-points-on-a-sphere/
double haversine(double lat1, double lon1, double lat2, double lon2) {
    double dLat = (lat2 - lat1) * M_PI / 180.0;
    double dLon = (lon2 - lon1) * M_PI / 180.0;

    lat1 = (lat1) * M_PI / 180.0;
    lat2 = (lat2) * M_PI / 180.0;

    double a = pow(sin(dLat / 2), 2)
            + pow(sin(dLon / 2), 2)
            * cos(lat1) * cos(lat2);
    double rad = 6371;
    double c = 2 * asin(sqrt(a));
    return rad * c;
}

double calculateTrackLength(RailwayWorld *world, RailwayTrack *track) {
    double length = 0.0;

    for (int i = 0; i < track->nodeCount - 1; i++) {
        RailwayNode *cur = getRailwayNode(world, track->nodeIds[i]);
        RailwayNode *next = getRailwayNode(world, track->nodeIds[i+1]);
        length += haversine(cur->lat, cur->lon, next->lat, next->lon);
    }
    return length;
}

RailwayTrack parseTrack(RailwayWorld *world, xmlDoc *doc, xmlNode *way) {
    RailwayTrack track = {0};
    
    // parse id and uid
    getAttrInt(way, "id", &track.osmId);
    getAttrInt(way, "uid", &track.uniqueId);

    xmlNode *cur = way->children;
    int nodeCapacity = 4; // initial capacity
    track.nodeIds = malloc(nodeCapacity * sizeof(int));
    while (cur) {
        // create nodes
        if (!xmlStrcmp(cur->name, (xmlChar *)"nd")){
            if (nodeCapacity <= track.nodeCount) {
                // double capacity if we reach the cap
                nodeCapacity *= 2;
                track.nodeIds = realloc(track.nodeIds, nodeCapacity * sizeof(int));
            }
            track.nodeIds[track.nodeCount] = parseNd(world, doc, cur);

            track.nodeCount++;
        }
        // parse other data
        if (!xmlStrcmp(cur->name, (xmlChar *)"tag")) {
            xmlChar* tagName;
			getAttrStr(cur, "k", &tagName);

            // parse max speed
            if (!xmlStrcmp(tagName, (xmlChar *)"maxspeed")) {
                xmlChar* maxSpeedStr;
                getAttrStr(cur, "v", &maxSpeedStr);
                track.railwaySpeed = atoi((char *)maxSpeedStr);

                // covert if value contains mph
                if (xmlStrstr(maxSpeedStr, (xmlChar *)"mph")) {
                    track.railwaySpeed *= 1.609344;
                }
                xmlFree(maxSpeedStr);
            }

            xmlFree(tagName);
        }
		 
	    cur = cur->next;
    }

    // If there is no maxSpeed tag, default to 100
    if (track.railwaySpeed == 0) {
        track.railwaySpeed = 100;
    }

    return track;
}

void cleanupTrackNodes(RailwayTrack* track) {
    free(track->nodeIds);
    track->nodeIds = NULL;
    track->nodeCount = 0;
}

RailwayTrackVec createRailwayTrackVec() {
    const int initialCapacity = 512;
    return (RailwayTrackVec) {
        .tracks = malloc(initialCapacity * sizeof(RailwayTrack)),
        .length = 0,
        .capacity = initialCapacity,
    };
}

void appendToRailwayTrackVec(RailwayTrackVec *vec, RailwayTrack track) {
    if (vec->capacity <= vec->length) {
        vec->capacity *= 2;
        vec->tracks = realloc(vec->tracks, vec->capacity * sizeof(RailwayTrack));
    }
    vec->tracks[vec->length] = track;
    vec->length++;
}

void cleanupRailwayTrackVec(RailwayTrackVec *vec) {
    for (int i = 0; i < vec->length; i++) {
        cleanupTrackNodes(&vec->tracks[i]);
    }

    vec->length = 0;
    free(vec);
}

RailwayNode* getRailwayNode(RailwayWorld *world, int osmId) {
    return (RailwayNode *)hashmap_get(world->nodeMap, &(RailwayNode){ .osmId = osmId });
}

int nodeCompare(const void *a, const void *b, void *udata) {
    const RailwayNode *nodeA = a;
    const RailwayNode *nodeB = b;
    return nodeA->osmId != nodeB->osmId;
}

uint64_t nodeHash(const void *item, uint64_t seed0, uint64_t seed1) {
    const RailwayNode *node = item;
    return hashmap_sip(&node->osmId, sizeof(int), seed0, seed1);
}

bool loadWorld(const char *fileName, RailwayWorld *world) {
    xmlDoc *doc = xmlReadFile(fileName, NULL, 0);
    if (!doc) {
        log_error("Failed to read XML %s", fileName);
        return false;
    }
    xmlNode *root = xmlDocGetRootElement(doc);
    if(!root) {
        log_error("Invalid XML %s, cannot get root element", fileName);
        xmlFreeDoc(doc); 
        return false;
    }

    world->trackVec = createRailwayTrackVec();
    world->nodeMap = hashmap_new(sizeof(RailwayNode), 0, 0, 0, nodeHash, nodeCompare, NULL, NULL);
    
    // Pass 1: get nodes and populate railway tracks
    xmlNode *cur = root->children;
    while (cur) {
        if (!xmlStrcmp(cur->name, (xmlChar *)"node")) {
			RailwayNode node = parseNode(world, doc, cur);
            hashmap_set(world->nodeMap, &node);
        }
        if (!xmlStrcmp(cur->name, (xmlChar *)"way")) {
            appendToRailwayTrackVec(&world->trackVec, parseTrack(world, doc, cur));
		}

	    cur = cur->next;
    }

    // Pass 2: calculate track lengths
    for (int i = 0; i < world->trackVec.length; i++) {
        RailwayTrack *track = &world->trackVec.tracks[i];
        track->railwayLength = calculateTrackLength(world, track);
    }

    log_info("Loaded %s", fileName);

    xmlFreeDoc(doc); 
    return true;
}

void cleanupWorld(RailwayWorld *world) {
    hashmap_free(world->nodeMap);
    world->nodeMap = NULL;
    cleanupRailwayTrackVec(&world->trackVec);
}