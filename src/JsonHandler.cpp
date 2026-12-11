
#include "JsonHandler.hpp"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

using json = nlohmann::ordered_json;

namespace
{
    constexpr double Pi = 3.14159265358979323846;
    constexpr double JoinTolerance = 0.001;
    constexpr double TangencyTolerance = 0.05 * Pi / 180.0;
    constexpr double Epsilon = 1.0e-10;

    // OCCT requires finite rectangle dimensions.
    // Null bounds are represented by sufficiently distant coordinates.
    constexpr float Infinity = 100000.0f;

    struct Segment
    {
        std::array<double, 2> start{};
        std::array<double, 2> end{};
        std::array<double, 2> center{};

        double sweep = 0.0;
        bool isArc = false;
    };

    // --------------------------------------------------------
    // Rectangle construction
    // --------------------------------------------------------

    float ReadBound(const json& feature, const char* key, float null_value)
    {
        if (!feature.contains(key) || feature[key].is_null())
            return null_value;

        return feature[key].get<float>();
    }

    void AddRectangle(
        geometry::Boundaries2f& profile,
        const std::string& name,
        const json& feature,
        geometry::OperationType operation)
    {
        const float x_min = ReadBound(feature, "x_min", -Infinity);
        const float x_max = ReadBound(feature, "x_max", Infinity);
        const float y_min = ReadBound(feature, "y_min", -Infinity);
        const float y_max = ReadBound(feature, "y_max", Infinity);

        profile.AddRectangle(
            x_min,
            y_min,
            x_max - x_min,
            y_max - y_min,
            operation,
            name);

        // Round the primitive's corners when a radius is specified.
        float radius = 0.0f;

        if (feature.contains("corner_radius"))
            radius = feature["corner_radius"].get<float>();
        else if (feature.contains("cornerradius"))
            radius = feature["cornerradius"].get<float>();
        else if (feature.contains("end_corner_fillets"))
            radius = feature["end_corner_fillets"]["radius"].get<float>();

        if (radius > 0.0f)
            profile.AddRoundedCorners(radius, name, name);
    }

    // --------------------------------------------------------
    // Feature processing
    // --------------------------------------------------------

    void ProcessFeature(
        geometry::Boundaries2f& profile,
        const std::string& name,
        const json& feature)
    {
        const std::string shape = feature["shape"].get<std::string>();

        if (shape == "circle")
        {
            const auto& center = feature["center"];

            profile.AddCircle(
                center[0].get<float>(),
                center[1].get<float>(),
                feature["radius"].get<float>(),
                geometry::OperationType::Union,
                name);
        }
        else if (shape == "rectangle")
        {
            AddRectangle(
                profile,
                name,
                feature,
                geometry::OperationType::Union);
        }
        else if (shape == "rectangle-cut")
        {
            AddRectangle(
                profile,
                name,
                feature,
                geometry::OperationType::Subtract);
        }
        else if (shape == "vertical-cut")
        {
            const float x = feature["x"].get<float>();
            const std::string direction =
                feature["direction"].get<std::string>();

            const float x_min =
                direction == "left" ? -Infinity : x;

            const float x_max =
                direction == "right" ? Infinity : x;

            profile.AddRectangle(
                x_min,
                -Infinity,
                x_max - x_min,
                2.0f * Infinity,
                geometry::OperationType::Subtract,
                name);
        }
        else if (shape == "circular-corner")
        {
            const auto& tangent_to = feature["tangent_to"];

            profile.AddRoundedCorners(
                feature["radius"].get<float>(),
                tangent_to[0].get<std::string>(),
                tangent_to[1].get<std::string>());
        }
        else
        {
            throw std::runtime_error(
                "Unknown shape: " + shape);
        }
    }

    // --------------------------------------------------------
    // Profile construction
    // --------------------------------------------------------

    void ProcessProfile(
        geometry::Boundaries2f& profile,
        const json& profile_json)
    {
        for (const auto& [name, feature] : profile_json.items())
        {
            if (feature.is_object() && feature.contains("shape"))
                ProcessFeature(profile, name, feature);
        }
    }

    // --------------------------------------------------------
    // Segment utilities
    // --------------------------------------------------------

    double Distance(
        const std::array<double, 2>& a,
        const std::array<double, 2>& b)
    {
        return std::hypot(a[0] - b[0], a[1] - b[1]);
    }

    bool SamePoint(
        const std::array<double, 2>& a,
        const std::array<double, 2>& b)
    {
        return Distance(a, b) <= JoinTolerance;
    }

    void ReverseSegment(Segment& segment)
    {
        std::swap(segment.start, segment.end);
        segment.sweep = -segment.sweep;
    }

    bool TryOrderSegments(
        const std::vector<Segment>& input,
        bool reverse_first,
        std::vector<Segment>& ordered)
    {
        ordered.clear();

        if (input.empty())
            return false;

        std::vector<bool> used(input.size(), false);

        Segment first = input.front();

        if (reverse_first)
            ReverseSegment(first);

        ordered.push_back(first);
        used[0] = true;

        while (ordered.size() < input.size())
        {
            const Segment& current = ordered.back();
            bool found = false;

            for (std::size_t i = 1; i < input.size(); ++i)
            {
                if (used[i])
                    continue;

                Segment candidate = input[i];

                if (SamePoint(current.end, candidate.start))
                {
                    candidate.start = current.end;
                }
                else if (SamePoint(current.end, candidate.end))
                {
                    ReverseSegment(candidate);
                    candidate.start = current.end;
                }
                else
                {
                    continue;
                }

                ordered.push_back(candidate);
                used[i] = true;
                found = true;
                break;
            }

            if (!found)
                return false;
        }

        if (!SamePoint(ordered.back().end, ordered.front().start))
            return false;

        ordered.back().end = ordered.front().start;
        return true;
    }

    std::vector<Segment> OrderSegments(
        const std::vector<Segment>& input)
    {
        std::vector<Segment> ordered;

        if (TryOrderSegments(input, false, ordered))
            return ordered;

        if (TryOrderSegments(input, true, ordered))
            return ordered;

        throw std::runtime_error(
            "Could not assemble boundary sections into a closed loop.");
    }

    // --------------------------------------------------------
    // Arc geometry
    // --------------------------------------------------------

    void CalculateArcCenter(Segment& segment)
    {
        const double dx = segment.end[0] - segment.start[0];
        const double dy = segment.end[1] - segment.start[1];

        const double chord = std::hypot(dx, dy);
        const double half_sweep = segment.sweep * 0.5;

        const double offset =
            chord / (2.0 * std::tan(half_sweep));

        const double midpoint_x =
            (segment.start[0] + segment.end[0]) * 0.5;

        const double midpoint_y =
            (segment.start[1] + segment.end[1]) * 0.5;

        const double normal_x = -dy / chord;
        const double normal_y = dx / chord;

        segment.center = {
            midpoint_x + normal_x * offset,
            midpoint_y + normal_y * offset
        };
    }

    std::array<double, 2> GetTangent(
        const Segment& segment,
        bool at_end)
    {
        double dx;
        double dy;

        if (!segment.isArc)
        {
            dx = segment.end[0] - segment.start[0];
            dy = segment.end[1] - segment.start[1];
        }
        else
        {
            const auto& point = at_end
                ? segment.end
                : segment.start;

            const double rx = point[0] - segment.center[0];
            const double ry = point[1] - segment.center[1];

            const double direction = segment.sweep > 0.0 ? 1.0 : -1.0;

            dx = -ry * direction;
            dy = rx * direction;
        }

        const double length = std::hypot(dx, dy);

        return { dx / length, dy / length };
    }

    // --------------------------------------------------------
    // Convert OCCT sections
    // --------------------------------------------------------

    std::vector<Segment> ConvertSections(
        const std::vector<geometry::Section2f>& sections)
    {
        std::vector<Segment> segments;
        segments.reserve(sections.size());

        for (const auto& section : sections)
        {
            Segment segment;

            segment.start = {
                section.head.x,
                section.head.y
            };

            segment.end = {
                section.tail.x,
                section.tail.y
            };

            segment.sweep =
                static_cast<double>(section.rotation) * Pi / 180.0;

            segment.isArc = std::abs(segment.sweep) > Epsilon;

            if (segment.isArc)
                CalculateArcCenter(segment);

            segments.push_back(segment);
        }

        return OrderSegments(segments);
    }

    // --------------------------------------------------------
    // Output serialization
    // --------------------------------------------------------

    json SerializeSegments(const std::vector<Segment>& segments)
    {
        json result = json::array();

        for (const auto& segment : segments)
        {
            json item;

            item["type"] = segment.isArc ? "arc" : "line";
            item["start"] = segment.start;
            item["end"] = segment.end;

            if (segment.isArc)
            {
                item["center"] = segment.center;
                item["ccw"] = segment.sweep > 0.0;
            }

            result.push_back(std::move(item));
        }

        return result;
    }

    json FindSharpCorners(const std::vector<Segment>& segments)
    {
        json result = json::array();

        for (std::size_t i = 0; i < segments.size(); ++i)
        {
            const auto& current = segments[i];
            const auto& next = segments[(i + 1) % segments.size()];

            const auto a = GetTangent(current, true);
            const auto b = GetTangent(next, false);

            const double cross = a[0] * b[1] - a[1] * b[0];
            const double dot = a[0] * b[0] + a[1] * b[1];

            const double angle = std::abs(std::atan2(cross, dot));

            if (angle > TangencyTolerance)
                result.push_back(current.end);
        }

        return result;
    }
}

// ============================================================
// Public API
// ============================================================

TaskProfiles LoadTaskProfiles(const std::string& file_path)
{
    std::ifstream file(file_path);

    if (!file.is_open())
        throw std::runtime_error("Could not open JSON file: " + file_path);

    json document;
    file >> document;

    TaskProfiles profiles;

    ProcessProfile(
        profiles.outer_profile,
        document["outer_profile"]);

    ProcessProfile(
        profiles.pocket,
        document["pocket"]);

    return profiles;
}

std::string CreateProfileJson(
    const std::vector<geometry::Section2f>& sections,
    const std::string& profile_name,
    float tool_radius)
{
    const auto segments = ConvertSections(sections);

    json output;

    output["case"] = profile_name;
    output["tool_radius"] = tool_radius;
    output["segments"] = SerializeSegments(segments);
    output["sharp_corners"] = FindSharpCorners(segments);
    output["unreachable"] = json::array();

    return output.dump(4);
}
