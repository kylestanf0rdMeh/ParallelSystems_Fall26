#include "io.h"

#include <cstdio>

bool read_bodies(const char *file_name, std::vector<int> &index, std::vector<body_t> &bodies)
{
    FILE *in = fopen(file_name, "r");
    if (in == NULL)
    {
        return false;
    }

    int n = 0;
    if (fscanf(in, "%d", &n) != 1 || n < 0)
    {
        fclose(in);
        return false;
    }

    index.resize(n);
    bodies.resize(n);

    for (int i = 0; i < n; i++)
    {
        body_t *b = &bodies[i];
        if (fscanf(in, "%d %lf %lf %lf %lf %lf", &index[i], &b->x, &b->y, &b->mass, &b->vx,
                   &b->vy) != 6)
        {
            fclose(in);
            return false;
        }
    }

    fclose(in);
    return true;
}

bool write_bodies(const char *file_name, const std::vector<int> &index,
                  const std::vector<body_t> &bodies)
{
    FILE *out = fopen(file_name, "w");
    if (out == NULL)
    {
        return false;
    }

    // same layout as the sample inputs
    fprintf(out, "%d\n", (int)bodies.size());
    for (size_t i = 0; i < bodies.size(); i++)
    {
        const body_t *b = &bodies[i];
        fprintf(out, "%d\t%e\t%e\t%e\t%e\t%e\n", index[i], b->x, b->y, b->mass, b->vx, b->vy);
    }

    fclose(out);
    return true;
}
