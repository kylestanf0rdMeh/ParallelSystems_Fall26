#pragma once

#include "body.h"

#include <vector>

// both return false if the file cannot be opened or is malformed
bool read_bodies(const char *file_name, std::vector<int> &index, std::vector<body_t> &bodies);
bool write_bodies(const char *file_name, const std::vector<int> &index,
                  const std::vector<body_t> &bodies);
