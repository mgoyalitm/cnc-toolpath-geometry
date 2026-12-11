#include <iostream>
#include "JsonHandler.hpp"
#include "SvgWriter.hpp"
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace fs = std::filesystem;
void WriteOutput(const fs::path& output_dir, const std::string& filename, const std::string& content);

int main()
{
    try
    {
        // Load both profiles from the task specification.
        TaskProfiles profiles = LoadTaskProfiles("input\\task_spec.json");

        // Generate tool-radius offsets.
        auto outer_R5 = profiles.outer_profile.GetSections(5.0f);
        auto outer_R8 = profiles.outer_profile.GetSections(8.0f);

        auto pocket_R5 = profiles.pocket.GetSections(-5.0f);
        auto pocket_R8 = profiles.pocket.GetSections(-8.0f);

        // Serialize the resulting profiles.
        std::string outer_R5_json = CreateProfileJson(outer_R5, "outer_R5", 5.0f);

        std::string outer_R8_json = CreateProfileJson(outer_R8, "outer_R8", 8.0f);

        std::string pocket_R5_json = CreateProfileJson(pocket_R5, "pocket_R5", 5.0f);

        std::string pocket_R8_json = CreateProfileJson(pocket_R8, "pocket_R8", 8.0f);
            
        auto original_outer = profiles.outer_profile.GetSections();
        auto original_pocket = profiles.pocket.GetSections();
        std::string svg = CreateProfilesSvg(original_outer, original_pocket, outer_R5, pocket_R5, outer_R8,	pocket_R8);

        const fs::path output_dir = "output";

        fs::create_directories(output_dir);

        std::cout << "\nGenerating output files...\n";

        WriteOutput(output_dir, "outer_R5.json", outer_R5_json);
        WriteOutput(output_dir, "outer_R8.json", outer_R8_json);
        WriteOutput(output_dir, "pocket_R5.json", pocket_R5_json);
        WriteOutput(output_dir, "pocket_R8.json", pocket_R8_json);
        WriteOutput(output_dir, "test.svg", svg);

        std::cout << "\nAll output files generated successfully.\n";

    }
    catch (const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
        return 1;
    }

    return 0;
}

void WriteOutput(
    const fs::path& output_dir,
    const std::string& filename,
    const std::string& content)
{
    const fs::path path = output_dir / filename;

    std::ofstream file(path, std::ios::binary);

    if (!file)
        throw std::runtime_error(
            "Failed to write output: " + path.string());

    file << content;

    if (!file)
        throw std::runtime_error(
            "Failed while writing output: " + path.string());

    std::cout << "  " << fs::absolute(path).string() << '\n';
}