#include "argparse.h"

#include <cstdlib>
#include <unistd.h>

bool get_opts(int argc, char **argv, struct options_t *opts)
{
    opts->in_file = NULL;
    opts->out_file = NULL;
    opts->steps = 0;
    opts->theta = 0.0;
    opts->dt = 0.005;
    opts->morton = false;

    int c;
    while ((c = getopt(argc, argv, "i:o:s:t:d:Vz")) != -1)
    {
        switch (c)
        {
        case 'i':
            opts->in_file = optarg;
            break;
        case 'o':
            opts->out_file = optarg;
            break;
        case 's':
            opts->steps = atoi(optarg);
            break;
        case 't':
            opts->theta = atof(optarg);
            break;
        case 'd':
            opts->dt = atof(optarg);
            break;
        case 'V':
            // no visualization, the flag is accepted so the documented command line still runs
            break;
        case 'z':
            opts->morton = true;
            break;
        default:
            return false;
        }
    }

    return opts->in_file != NULL && opts->out_file != NULL;
}
