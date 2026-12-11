#include "SvgWriter.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace
{
    constexpr double Epsilon = 1.0e-8;
    constexpr double Pi = 3.14159265358979323846;

    struct Bounds
    {
        double minX = std::numeric_limits<double>::max();
        double minY = std::numeric_limits<double>::max();
        double maxX = std::numeric_limits<double>::lowest();
        double maxY = std::numeric_limits<double>::lowest();

        void Include(double x, double y)
        {
            minX = std::min(minX, x);
            minY = std::min(minY, y);
            maxX = std::max(maxX, x);
            maxY = std::max(maxY, y);
        }

        void Include(
            const std::vector<geometry::Section2f>& sections)
        {
            for (const auto& section : sections)
            {
                Include(section.head.x, section.head.y);
                Include(section.tail.x, section.tail.y);

                const double rotation =
                    std::abs(section.rotation) * Pi / 180.0;

                if (rotation < Epsilon)
                    continue;

                const double dx =
                    section.tail.x - section.head.x;

                const double dy =
                    section.tail.y - section.head.y;

                const double chord = std::hypot(dx, dy);

                if (chord < Epsilon)
                    continue;

                const double radius =
                    chord / (2.0 * std::sin(rotation * 0.5));

                // A conservative bound around the arc endpoints.
                Include(
                    section.head.x - radius,
                    section.head.y - radius);

                Include(
                    section.head.x + radius,
                    section.head.y + radius);

                Include(
                    section.tail.x - radius,
                    section.tail.y - radius);

                Include(
                    section.tail.x + radius,
                    section.tail.y + radius);
            }
        }

        bool IsValid() const
        {
            return minX <= maxX && minY <= maxY;
        }
    };

    void AppendSections(
        std::ostringstream& path,
        const std::vector<geometry::Section2f>& sections)
    {
        for (const auto& section : sections)
        {
            const double x1 = section.head.x;
            const double y1 = -section.head.y;

            const double x2 = section.tail.x;
            const double y2 = -section.tail.y;

            const double rotation =
                static_cast<double>(section.rotation);

            path << "M " << x1 << ' ' << y1 << ' ';

            if (std::abs(rotation) < Epsilon)
            {
                path << "L " << x2 << ' ' << y2 << ' ';
                continue;
            }

            const double dx = x2 - x1;
            const double dy = y2 - y1;
            const double chord = std::hypot(dx, dy);

            // A full circle cannot be reconstructed from coincident
            // endpoints without its radius or centre.
            if (chord < Epsilon)
            {
                throw std::runtime_error(
                    "Cannot export a full-circle section: "
                    "Section2f does not contain its radius.");
            }

            const double angle =
                std::abs(rotation) * Pi / 180.0;

            const double radius =
                chord / (2.0 * std::sin(angle * 0.5));

            if (!std::isfinite(radius))
                throw std::runtime_error("Invalid arc radius.");

            const int largeArc =
                std::abs(rotation) > 180.0 ? 1 : 0;

            // Geometry uses Y-up coordinates; SVG uses Y-down.
            // Therefore the sweep direction is inverted.
            const int sweep =
                rotation < 0.0 ? 1 : 0;

            path
                << "A "
                << radius << ' '
                << radius << " 0 "
                << largeArc << ' '
                << sweep << ' '
                << x2 << ' '
                << y2 << ' ';
        }
    }

    std::string MakePath(
        const std::vector<geometry::Section2f>& outer,
        const std::vector<geometry::Section2f>& pocket,
        const std::string& stroke,
        const std::string& dashArray = {})
    {
        std::ostringstream path;

        path << std::setprecision(10);

        AppendSections(path, outer);
        AppendSections(path, pocket);

        std::ostringstream result;

        result << "<path d=\""
               << path.str()
               << "\" fill=\"none\" "
               << "stroke=\"" << stroke << "\" "
               << "stroke-width=\"0.8\" "
               << "stroke-linejoin=\"round\" "
               << "stroke-linecap=\"round\"";

        if (!dashArray.empty())
            result << " stroke-dasharray=\"" << dashArray << "\"";

        result << " />\n";

        return result.str();
    }
}

// ============================================================
// CreateProfilesSvg
// ============================================================

std::string CreateProfilesSvg(
    const std::vector<geometry::Section2f>& original_outer,
    const std::vector<geometry::Section2f>& original_pocket,
    const std::vector<geometry::Section2f>& outer_R5,
    const std::vector<geometry::Section2f>& pocket_R5,
    const std::vector<geometry::Section2f>& outer_R8,
    const std::vector<geometry::Section2f>& pocket_R8)
{
    Bounds bounds;

    bounds.Include(original_outer);
    bounds.Include(original_pocket);

    bounds.Include(outer_R5);
    bounds.Include(pocket_R5);

    bounds.Include(outer_R8);
    bounds.Include(pocket_R8);

    if (!bounds.IsValid())
        throw std::runtime_error("Cannot create SVG from empty profiles.");

    constexpr double Padding = 5.0;

    const double minX = bounds.minX - Padding;
    const double minY = -bounds.maxY - Padding;

    const double width =
        bounds.maxX - bounds.minX + Padding * 2.0;

    const double height =
        bounds.maxY - bounds.minY + Padding * 2.0;

    std::ostringstream svg;

    svg << std::fixed << std::setprecision(4);

    svg << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";

    svg << "<svg xmlns=\"http://www.w3.org/2000/svg\" "
        << "viewBox=\""
        << minX << ' '
        << minY << ' '
        << width << ' '
        << height
        << "\">\n";

    // Original geometry
    svg << MakePath(
        original_outer,
        original_pocket,
        "#808080",
        "3 2");

    // R5
    svg << MakePath(
        outer_R5,
        pocket_R5,
        "#00BCD4");

    // R8
    svg << MakePath(
        outer_R8,
        pocket_R8,
        "#00A000");

    svg << "</svg>\n";

    return svg.str();
}