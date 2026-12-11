#pragma once
#include <string>
#include "geometry.hpp"
#include<vector>

struct TaskProfiles
{
    geometry::Boundaries2f outer_profile;
    geometry::Boundaries2f pocket;
};

TaskProfiles LoadTaskProfiles(const std::string& file_path);
std::string CreateProfileJson(const std::vector<geometry::Section2f>& sections, const std::string& profile_name, float tool_radius);
