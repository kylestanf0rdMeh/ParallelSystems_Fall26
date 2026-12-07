#include "argparse.h"
#include "body.h"
#include "io.h"
#include "quadtree.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <mpi.h>
#include <vector>

// spreads the low 16 bits of v so there is a zero bit between each of them
// (the interleave by magic numbers trick from the bit twiddling hacks page)
static uint32_t spread_bits(uint32_t v)
{
    v &= 0xffff;
    v = (v | (v << 8)) & 0x00ff00ff;
    v = (v | (v << 4)) & 0x0f0f0f0f;
    v = (v | (v << 2)) & 0x33333333;
    v = (v | (v << 1)) & 0x55555555;
    return v;
}

// position of a body along the z-order curve over a 65536 x 65536 grid on the domain
static uint32_t morton_key(const body_t *b)
{
    double scale = 65535.0 / DOMAIN_SIZE;
    return spread_bits((uint32_t)(b->x * scale)) | (spread_bits((uint32_t)(b->y * scale)) << 1);
}

// reorders the bodies along the z-order curve, so bodies that are next to each other in the
// array are also close in space. the file index moves with its body.
static void morton_sort(std::vector<int> &index, std::vector<body_t> &bodies)
{
    int n = (int)bodies.size();

    std::vector<std::pair<uint32_t, int> > order(n);
    for (int i = 0; i < n; i++)
    {
        order[i] = std::make_pair(morton_key(&bodies[i]), i);
    }
    std::sort(order.begin(), order.end());

    std::vector<int> sorted_index(n);
    std::vector<body_t> sorted_bodies(n);
    for (int i = 0; i < n; i++)
    {
        sorted_index[i] = index[order[i].second];
        sorted_bodies[i] = bodies[order[i].second];
    }
    index.swap(sorted_index);
    bodies.swap(sorted_bodies);
}

// leapfrog-verlet update of one body from the force on it
static void advance(body_t *b, double fx, double fy, double dt)
{
    double ax = fx / b->mass;
    double ay = fy / b->mass;

    b->x += b->vx * dt + 0.5 * ax * dt * dt;
    b->y += b->vy * dt + 0.5 * ay * dt * dt;
    b->vx += ax * dt;
    b->vy += ay * dt;

    if (b->x < 0.0 || b->x > DOMAIN_SIZE || b->y < 0.0 || b->y > DOMAIN_SIZE)
    {
        b->mass = -1.0;
    }
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank, n_procs;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &n_procs);

    struct options_t opts;
    if (!get_opts(argc, argv, &opts))
    {
        if (rank == 0)
        {
            fprintf(stderr, "usage: %s -i <input> -o <output> -s <steps> -t <theta> -d <dt> "
                            "[-z]\n", argv[0]);
        }
        MPI_Finalize();
        return 1;
    }

    // only rank 0 touches the files
    std::vector<int> index;
    std::vector<body_t> bodies;
    if (rank == 0 && !read_bodies(opts.in_file, index, bodies))
    {
        fprintf(stderr, "could not read %s\n", opts.in_file);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    double start = MPI_Wtime();

    if (rank == 0 && opts.morton)
    {
        morton_sort(index, bodies);
    }

    // every rank keeps a full copy of the bodies
    int n_bodies = (int)bodies.size();
    MPI_Bcast(&n_bodies, 1, MPI_INT, 0, MPI_COMM_WORLD);
    bodies.resize(n_bodies);
    MPI_Bcast(bodies.data(), n_bodies * BODY_DOUBLES, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    // each rank owns one contiguous block of bodies. counts and displs are in doubles, which
    // is what MPI_Allgatherv wants.
    std::vector<int> counts(n_procs), displs(n_procs);
    int offset = 0;
    for (int r = 0; r < n_procs; r++)
    {
        int share = n_bodies / n_procs + (r < n_bodies % n_procs ? 1 : 0);
        counts[r] = share * BODY_DOUBLES;
        displs[r] = offset * BODY_DOUBLES;
        offset += share;
    }
    int first = displs[rank] / BODY_DOUBLES;
    int last = first + counts[rank] / BODY_DOUBLES;

    quadtree_t tree;

    for (int step = 0; step < opts.steps; step++)
    {
        // all ranks hold the same bodies, so they all build the same tree
        tree_build(&tree, bodies.data(), n_bodies);

        // forces come from the centers of mass stored in the tree, which still describe the
        // start of the step, so updating a body in place does not affect the ones after it
        for (int b = first; b < last; b++)
        {
            if (bodies[b].mass < 0.0)
            {
                continue;
            }

            double fx, fy;
            tree_force(&tree, bodies.data(), b, opts.theta, &fx, &fy);
            advance(&bodies[b], fx, fy, opts.dt);
        }

        // each rank sends its block out of its own slot of the array and fills in the rest
        MPI_Allgatherv(MPI_IN_PLACE, 0, MPI_DATATYPE_NULL, bodies.data(), counts.data(),
                       displs.data(), MPI_DOUBLE, MPI_COMM_WORLD);
    }

    double elapsed = MPI_Wtime() - start;

    if (rank == 0)
    {
        printf("%lf\n", elapsed);

        if (!write_bodies(opts.out_file, index, bodies))
        {
            fprintf(stderr, "could not write %s\n", opts.out_file);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }

    MPI_Finalize();
    return 0;
}
