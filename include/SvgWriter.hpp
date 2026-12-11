
#pragma once

#include "geometry.hpp"
#include <string>
#include <vector>

std::string CreateProfilesSvg(
    const std::vector<geometry::Section2f>& original_outer,
    const std::vector<geometry::Section2f>& original_pocket,
    const std::vector<geometry::Section2f>& outer_R5,
    const std::vector<geometry::Section2f>& pocket_R5,
    const std::vector<geometry::Section2f>& outer_R8,
    const std::vector<geometry::Section2f>& pocket_R8
);
