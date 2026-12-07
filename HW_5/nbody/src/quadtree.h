#pragma once

#include "body.h"

#include <vector>

struct node_t {
    double cx, cy;      // center of the cell
    double half;        // half of the side length
    double mass;        // total mass of the bodies below this node
    double comx, comy;  // center of mass of those bodies
    int child[4];       // index into the node array, -1 where there is no child
    int body;           // the body a leaf holds, -1 otherwise
    bool leaf;
};

// the nodes sit in one array and point at each other by index, so rebuilding the tree every
// step reuses the same memory instead of allocating node by node. the root is nodes[0].
struct quadtree_t {
    std::vector<node_t> nodes;
};

// builds the tree over every body that is still in the domain
void tree_build(quadtree_t *tree, const body_t *bodies, int n_bodies);

// adds up the force on body b from the rest of the tree
void tree_force(const quadtree_t *tree, const body_t *bodies, int b, double theta, double *fx,
                double *fy);
