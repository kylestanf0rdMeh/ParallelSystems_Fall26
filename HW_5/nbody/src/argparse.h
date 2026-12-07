#pragma once

struct options_t {
    char *in_file;
    char *out_file;
    int steps;
    double theta;
    double dt;
    bool morton;
};

// returns false if a required argument is missing
bool get_opts(int argc, char **argv, struct options_t *opts);
