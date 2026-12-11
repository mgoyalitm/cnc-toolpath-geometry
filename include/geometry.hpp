
#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <gp_Dir.hxx>
#include <gp_Dir2d.hxx>
#include <gp_Ax1.hxx>
#include <gp_Ax2.hxx>
#include <gp_Ax2d.hxx>

#include <TopoDS_Shape.hxx>
#include <TopoDS_Face.hxx>

namespace geometry {

    enum class OperationType {
        Union,
        Intersect,
        Subtract
    };

    struct Vector2f
    {
        float x, y;

        Vector2f(float x, float y) : x(x), y(y) {}
    };

    struct Section2f
    {
        Vector2f head, tail;
        float rotation;

        Section2f(Vector2f head, Vector2f tail, float rotation)
            : head(head), tail(tail), rotation(rotation) {}
    };

    class Boundaries2f
    {
        TopoDS_Shape shape;
        std::unordered_map<std::string, TopoDS_Face> primitives;

        std::vector<gp_Pnt2d> FindContactPoints(
            const TopoDS_Face& first,
            const TopoDS_Face& second) const;

        void MakeRoundedCorner(
            const gp_Pnt2d& point,
            float radius);

        void ApplyOperation(
            const TopoDS_Shape& incoming,
            OperationType operation);

    public:
        void AddCircle(
            float centerX,
            float centerY,
            float radius,
            OperationType operation,
            std::string name);

        void AddRectangle(
            float x,
            float y,
            float width,
            float height,
            OperationType operation,
            std::string name);

        void AddRoundedCorners(
            float radius,
            std::string first_name,
            std::string second_name);

        std::vector<Section2f> GetSections(float offset = 0.0f) const;
    };
}
