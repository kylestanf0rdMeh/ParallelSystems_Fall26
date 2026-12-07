#include "quadtree.h"

#include <cmath>

// two bodies at the same position would split forever, so past this depth a leaf just keeps
// collecting bodies. the cell is 4 / 2^32 wide by then, far below rlimit.
#define MAX_DEPTH 32

// left and bottom edges of a cell are inclusive, right and top are exclusive
static int quadrant(const node_t *node, const body_t *b)
{
    return (b->x >= node->cx ? 1 : 0) | (b->y >= node->cy ? 2 : 0);
}

static void add_body(node_t *node, const body_t *b)
{
    // comx and comy hold mass weighted sums until tree_build divides them out
    node->mass += b->mass;
    node->comx += b->mass * b->x;
    node->comy += b->mass * b->y;
}

static int new_leaf(quadtree_t *tree, double cx, double cy, double half, const body_t *bodies,
                    int b)
{
    node_t node;
    node.cx = cx;
    node.cy = cy;
    node.half = half;
    node.mass = 0.0;
    node.comx = 0.0;
    node.comy = 0.0;
    for (int q = 0; q < 4; q++)
    {
        node.child[q] = -1;
    }
    node.body = b;
    node.leaf = true;
    add_body(&node, &bodies[b]);

    tree->nodes.push_back(node);
    return (int)tree->nodes.size() - 1;
}

// puts body b into a new leaf under quadrant q of the parent
static void new_child(quadtree_t *tree, int parent, int q, const body_t *bodies, int b)
{
    // copy what is needed first, the push_back in new_leaf can move the node array
    double half = tree->nodes[parent].half / 2.0;
    double cx = tree->nodes[parent].cx + ((q & 1) ? half : -half);
    double cy = tree->nodes[parent].cy + ((q & 2) ? half : -half);

    int child = new_leaf(tree, cx, cy, half, bodies, b);
    tree->nodes[parent].child[q] = child;
}

static void insert(quadtree_t *tree, const body_t *bodies, int b)
{
    int cur = 0;

    for (int depth = 0;; depth++)
    {
        add_body(&tree->nodes[cur], &bodies[b]);

        if (depth == MAX_DEPTH)
        {
            tree->nodes[cur].body = -1;
            return;
        }

        if (tree->nodes[cur].leaf)
        {
            // a leaf can only hold one body, so it becomes an interior node and the body it
            // held moves down a level
            int old = tree->nodes[cur].body;
            tree->nodes[cur].body = -1;
            tree->nodes[cur].leaf = false;
            new_child(tree, cur, quadrant(&tree->nodes[cur], &bodies[old]), bodies, old);
        }

        int q = quadrant(&tree->nodes[cur], &bodies[b]);
        if (tree->nodes[cur].child[q] < 0)
        {
            new_child(tree, cur, q, bodies, b);
            return;
        }
        cur = tree->nodes[cur].child[q];
    }
}

void tree_build(quadtree_t *tree, const body_t *bodies, int n_bodies)
{
    tree->nodes.clear();

    for (int b = 0; b < n_bodies; b++)
    {
        if (bodies[b].mass < 0.0)
        {
            continue;
        }

        if (tree->nodes.empty())
        {
            new_leaf(tree, DOMAIN_SIZE / 2.0, DOMAIN_SIZE / 2.0, DOMAIN_SIZE / 2.0, bodies, b);
        }
        else
        {
            insert(tree, bodies, b);
        }
    }

    for (size_t i = 0; i < tree->nodes.size(); i++)
    {
        tree->nodes[i].comx /= tree->nodes[i].mass;
        tree->nodes[i].comy /= tree->nodes[i].mass;
    }
}

static void walk(const quadtree_t *tree, int cur, const body_t *bodies, int b, double theta,
                 double *fx, double *fy)
{
    const node_t *node = &tree->nodes[cur];

    if (node->body == b)
    {
        return;
    }

    double dx = node->comx - bodies[b].x;
    double dy = node->comy - bodies[b].y;
    double d = sqrt(dx * dx + dy * dy);

    // MAC: side length over distance below theta means the cell is far enough away to be
    // treated as one body at its center of mass
    if (node->leaf || 2.0 * node->half < theta * d)
    {
        if (d < RLIMIT)
        {
            d = RLIMIT;
        }
        double f = G * bodies[b].mass * node->mass / (d * d * d);
        *fx += f * dx;
        *fy += f * dy;
        return;
    }

    for (int q = 0; q < 4; q++)
    {
        if (node->child[q] >= 0)
        {
            walk(tree, node->child[q], bodies, b, theta, fx, fy);
        }
    }
}

void tree_force(const quadtree_t *tree, const body_t *bodies, int b, double theta, double *fx,
                double *fy)
{
    *fx = 0.0;
    *fy = 0.0;
    walk(tree, 0, bodies, b, theta, fx, fy);
}
