#pragma once

#define G 0.0001
#define RLIMIT 0.03

// the domain is the square (0,0) -- (4,4)
#define DOMAIN_SIZE 4.0

// all doubles so an array of bodies can go through MPI as plain MPI_DOUBLEs. the index from
// the file is kept in a separate array on rank 0, since only the output needs it.
struct body_t {
    double x;
    double y;
    double mass;    // -1 once the body has left the domain
    double vx;
    double vy;
};

#define BODY_DOUBLES 5
