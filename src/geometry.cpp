#include "geometry.hpp"

#include <cmath>
#include <stdexcept>
#include <string>

#include <gp_Circ.hxx>
#include <gp_Ax2.hxx>
#include <gp_Pnt.hxx>
#include <gp_Dir.hxx>
#include <gp_Pln.hxx>

#include <TopoDS_Edge.hxx>
#include <TopoDS_Wire.hxx>
#include <TopoDS_Face.hxx>

#include <BRepBuilderAPI_MakeEdge.hxx>
#include <BRepBuilderAPI_MakeWire.hxx>
#include <BRepBuilderAPI_MakeFace.hxx>
#include <BRepBuilderAPI_MakePolygon.hxx>

#include <BRepAlgoAPI_Fuse.hxx>
#include <BRepAlgoAPI_Common.hxx>
#include <BRepAlgoAPI_Cut.hxx>
#include <BRepAlgoAPI_Section.hxx>

#include <BRepFilletAPI_MakeFillet2d.hxx>
#include <ChFi2d_ConstructionError.hxx>
#include <BRepTools_ReShape.hxx>
#include <BRep_Tool.hxx>
#include <TopExp.hxx>
#include <TopoDS_Vertex.hxx>

#include <BRepCheck_Analyzer.hxx>
#include <ShapeUpgrade_UnifySameDomain.hxx>
#include <Standard_Failure.hxx>
#include <BRepOffsetAPI_MakeOffset.hxx>
#include <BRepTools.hxx>
#include <BRepTools_WireExplorer.hxx>

#include <BRepAdaptor_Curve.hxx>
#include <TopExp_Explorer.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopAbs_Orientation.hxx>
#include <GeomAbs_CurveType.hxx>
#include <numbers>
#include <TopoDS.hxx>
#include <algorithm>
#include <limits>
// ------------------------------------------------------------
// Internal helpers
// ------------------------------------------------------------

const gp_Pln XYPlane(
	gp_Pnt(0.0, 0.0, 0.0),
	gp_Dir(0.0, 0.0, 1.0)
);


void geometry::Boundaries2f::ApplyOperation(
    const TopoDS_Shape& incoming,
    OperationType operation)
{
    if (incoming.IsNull())
        throw std::runtime_error("Incoming shape is null.");

    if (shape.IsNull())
    {
        if (operation == OperationType::Union)
            shape = incoming;

        return;
    }

    TopoDS_Shape result;

    try
    {
        switch (operation)
        {
        case OperationType::Union:
        {
            BRepAlgoAPI_Fuse algorithm(shape, incoming);
            algorithm.Build();

            if (!algorithm.IsDone())
                throw std::runtime_error("Union operation failed.");

            result = algorithm.Shape();
            break;
        }

        case OperationType::Intersect:
        {
            BRepAlgoAPI_Common algorithm(shape, incoming);
            algorithm.Build();

            if (!algorithm.IsDone())
                throw std::runtime_error("Intersection operation failed.");

            result = algorithm.Shape();
            break;
        }

        case OperationType::Subtract:
        {
            BRepAlgoAPI_Cut algorithm(shape, incoming);
            algorithm.Build();

            if (!algorithm.IsDone())
                throw std::runtime_error("Subtraction operation failed.");

            result = algorithm.Shape();
            break;
        }

        default:
            throw std::invalid_argument("Unknown Boolean operation.");
        }

        // An empty Boolean result is valid.
        if (result.IsNull())
        {
            shape = result;
            return;
        }

        if (!BRepCheck_Analyzer(result).IsValid())
            throw std::runtime_error(
                "Boolean operation produced invalid geometry.");

        ShapeUpgrade_UnifySameDomain unify(
            result,
            Standard_True,
            Standard_True,
            Standard_False);

        unify.Build();

        const TopoDS_Shape simplified = unify.Shape();

        if (simplified.IsNull() ||
            !BRepCheck_Analyzer(simplified).IsValid())
        {
            throw std::runtime_error(
                "Shape unification produced invalid geometry.");
        }

        shape = simplified;
    }
    catch (const Standard_Failure& error)
    {
        throw std::runtime_error(
            std::string("OCCT operation failed: ") +
            error.GetMessageString());
    }
}


TopoDS_Face MakeCircleFace(float centerX, float centerY, float radius)
{
	gp_Circ circle(
		gp_Ax2(
			gp_Pnt(centerX, centerY, 0.0),
			gp_Dir(0.0, 0.0, 1.0)
		),
		radius
	);

	BRepBuilderAPI_MakeEdge edgeBuilder(circle);

	if (!edgeBuilder.IsDone())
		throw std::runtime_error("Failed to create circle edge.");

	TopoDS_Edge edge = edgeBuilder.Edge();

	BRepBuilderAPI_MakeWire wireBuilder(edge);

	if (!wireBuilder.IsDone())
		throw std::runtime_error("Failed to create circle wire.");

	TopoDS_Wire wire = wireBuilder.Wire();

	BRepBuilderAPI_MakeFace faceBuilder(XYPlane, wire);

	if (!faceBuilder.IsDone())
		throw std::runtime_error("Failed to create circle face.");

	return faceBuilder.Face();
}

static TopoDS_Face MakeRectangleFace(float x, float y, float width, float height)
{
	BRepBuilderAPI_MakePolygon polygon;

	polygon.Add(gp_Pnt(x, y, 0.0));
	polygon.Add(gp_Pnt(x + width, y, 0.0));
	polygon.Add(gp_Pnt(x + width, y + height, 0.0));
	polygon.Add(gp_Pnt(x, y + height, 0.0));

	polygon.Close();

	if (!polygon.IsDone())
		throw std::runtime_error("Failed to create rectangle wire.");

	TopoDS_Wire wire = polygon.Wire();

	BRepBuilderAPI_MakeFace faceBuilder(XYPlane, wire);

	if (!faceBuilder.IsDone())
		throw std::runtime_error("Failed to create rectangle face.");

	return faceBuilder.Face();
}

// ------------------------------------------------------------
// AddCircle
// ------------------------------------------------------------

void geometry::Boundaries2f::AddCircle(float centerX, float centerY, float radius, OperationType operation, std::string name)
{
	if (!std::isfinite(centerX) ||
		!std::isfinite(centerY) ||
		!std::isfinite(radius) ||
		radius <= 0.0f)
	{
		throw std::invalid_argument("Invalid circle parameters.");
	}

	TopoDS_Face face = MakeCircleFace(centerX, centerY, radius);
	primitives[name] = face;
	ApplyOperation(face, operation);
}

// ------------------------------------------------------------
// AddRectangle
// ------------------------------------------------------------

void geometry::Boundaries2f::AddRectangle(float x, float y,	float width, float height, OperationType operation, std::string name)
{
	if (!std::isfinite(x) ||
		!std::isfinite(y) ||
		!std::isfinite(width) ||
		!std::isfinite(height) ||
		width <= 0.0f ||
		height <= 0.0f)
	{
		throw std::invalid_argument("Invalid rectangle parameters.");
	}

	if (!std::isfinite(x + width) ||
		!std::isfinite(y + height))
	{
		throw std::invalid_argument("Rectangle coordinates overflow.");
	}

	TopoDS_Face face = MakeRectangleFace(x, y, width, height);
	primitives[name] = face;
	ApplyOperation(face, operation);
}



std::vector<geometry::Section2f>
geometry::Boundaries2f::GetSections(float offset) const
{
    std::vector<Section2f> sections;

    if (shape.IsNull())
        return sections;

    TopoDS_Wire boundaryWire;

    // Find the outer boundary of the profile.
    for (TopExp_Explorer explorer(shape, TopAbs_FACE);
         explorer.More();
         explorer.Next())
    {
        const TopoDS_Face face = TopoDS::Face(explorer.Current());
        boundaryWire = BRepTools::OuterWire(face);
        break;
    }

    if (boundaryWire.IsNull())
    {
        throw std::runtime_error(
            "Could not find the profile boundary wire.");
    }

    // Apply offset when requested.
    if (std::abs(offset) > 1.0e-7f)
    {
        BRepOffsetAPI_MakeOffset offsetBuilder(
            boundaryWire,
            GeomAbs_Arc);

        offsetBuilder.Perform(static_cast<double>(offset));

        if (!offsetBuilder.IsDone())
            throw std::runtime_error("Offset operation failed.");

        const TopoDS_Shape offsetShape = offsetBuilder.Shape();

        if (offsetShape.IsNull())
            throw std::runtime_error("Offset produced a null shape.");

        // The offset may produce a different wire topology.
        // Use the first resulting wire.
        TopoDS_Wire offsetWire;

        for (TopExp_Explorer explorer(offsetShape, TopAbs_WIRE);
             explorer.More();
             explorer.Next())
        {
            offsetWire = TopoDS::Wire(explorer.Current());
            break;
        }

        if (offsetWire.IsNull())
            throw std::runtime_error("Offset produced no boundary wire.");

        boundaryWire = offsetWire;
    }

    // Extract segments in wire order.
    for (BRepTools_WireExplorer explorer(boundaryWire);
         explorer.More();
         explorer.Next())
    {
        const TopoDS_Edge edge = explorer.Current();

        BRepAdaptor_Curve curve(edge);

        const double first = curve.FirstParameter();
        const double last = curve.LastParameter();

        gp_Pnt head = curve.Value(first);
        gp_Pnt tail = curve.Value(last);

        double rotation = 0.0;

        if (curve.GetType() == GeomAbs_Circle)
        {
            rotation = last - first;

            if (curve.Circle().Axis().Direction().Z() < 0.0)
                rotation = -rotation;
        }
        else if (curve.GetType() != GeomAbs_Line)
        {
            throw std::runtime_error(
                "Unsupported boundary curve.");
        }

        if (edge.Orientation() == TopAbs_REVERSED)
        {
            std::swap(head, tail);
            rotation = -rotation;
        }

        sections.emplace_back(
            Vector2f(
                static_cast<float>(head.X()),
                static_cast<float>(head.Y())),
            Vector2f(
                static_cast<float>(tail.X()),
                static_cast<float>(tail.Y())),
            static_cast<float>(
                rotation * 180.0 / std::numbers::pi));
    }

    return sections;
}

namespace
{
    constexpr double ContactTolerance = 1.0e-7;

    void AddUniquePoint(std::vector<gp_Pnt2d>& points, const gp_Pnt& point)
    {
        const gp_Pnt2d point2d(point.X(), point.Y());

        for (const gp_Pnt2d& existing : points)
        {
            if (existing.Distance(point2d) <= ContactTolerance)
                return;
        }

        points.push_back(point2d);
    }

    bool FindVertexAtPoint(
        const TopoDS_Face& face,
        const gp_Pnt2d& point,
        TopoDS_Vertex& result)
    {
        double bestDistance = ContactTolerance;
        bool found = false;

        for (TopExp_Explorer explorer(face, TopAbs_VERTEX);
             explorer.More();
             explorer.Next())
        {
            const TopoDS_Vertex vertex = TopoDS::Vertex(explorer.Current());
            const gp_Pnt vertexPoint = BRep_Tool::Pnt(vertex);
            const double distance =
                gp_Pnt2d(vertexPoint.X(), vertexPoint.Y()).Distance(point);

            if (distance <= bestDistance)
            {
                bestDistance = distance;
                result = vertex;
                found = true;
            }
        }

        return found;
    }
}

std::vector<gp_Pnt2d> geometry::Boundaries2f::FindContactPoints(
    const TopoDS_Face& first,
    const TopoDS_Face& second) const
{
    std::vector<gp_Pnt2d> points;

    if (first.IsNull() || second.IsNull())
        return points;

    // A primitive rounded against itself means: round its existing vertices.
    if (first.IsSame(second))
    {
        for (TopExp_Explorer explorer(first, TopAbs_VERTEX);
             explorer.More();
             explorer.Next())
        {
            AddUniquePoint(points, BRep_Tool::Pnt(
                TopoDS::Vertex(explorer.Current())));
        }

        return points;
    }

    // Compare the trimmed boundary edges. Section returns the actual
    // intersection points, including crossings and supported tangencies.
    for (TopExp_Explorer firstExplorer(first, TopAbs_EDGE);
         firstExplorer.More();
         firstExplorer.Next())
    {
        const TopoDS_Edge firstEdge =
            TopoDS::Edge(firstExplorer.Current());

        for (TopExp_Explorer secondExplorer(second, TopAbs_EDGE);
             secondExplorer.More();
             secondExplorer.Next())
        {
            const TopoDS_Edge secondEdge =
                TopoDS::Edge(secondExplorer.Current());

            try
            {
                BRepAlgoAPI_Section section(
                    firstEdge,
                    secondEdge,
                    Standard_False);

                section.Build();

                if (!section.IsDone())
                    continue;

                for (TopExp_Explorer vertexExplorer(
                         section.Shape(), TopAbs_VERTEX);
                     vertexExplorer.More();
                     vertexExplorer.Next())
                {
                    AddUniquePoint(
                        points,
                        BRep_Tool::Pnt(
                            TopoDS::Vertex(vertexExplorer.Current())));
                }
            }
            catch (const Standard_Failure&)
            {
                // A failed edge-pair intersection must not prevent the
                // remaining edge pairs from being examined.
            }

            // Explicitly include endpoint-to-endpoint contacts. This also
            // covers topological contacts that the section algorithm may
            // not report as a separate intersection vertex.
            TopoDS_Vertex firstStart, firstEnd;
            TopoDS_Vertex secondStart, secondEnd;

            TopExp::Vertices(firstEdge, firstStart, firstEnd);
            TopExp::Vertices(secondEdge, secondStart, secondEnd);

            const TopoDS_Vertex firstVertices[] = { firstStart, firstEnd };
            const TopoDS_Vertex secondVertices[] = { secondStart, secondEnd };

            for (const TopoDS_Vertex& firstVertex : firstVertices)
            {
                if (firstVertex.IsNull())
                    continue;

                const gp_Pnt firstPoint = BRep_Tool::Pnt(firstVertex);

                for (const TopoDS_Vertex& secondVertex : secondVertices)
                {
                    if (secondVertex.IsNull())
                        continue;

                    const gp_Pnt secondPoint = BRep_Tool::Pnt(secondVertex);

                    if (firstPoint.Distance(secondPoint) <= ContactTolerance)
                        AddUniquePoint(points, firstPoint);
                }
            }
        }
    }

    return points;
}

void geometry::Boundaries2f::MakeRoundedCorner(
    const gp_Pnt2d& point,
    float radius)
{
    if (shape.IsNull())
        return;

    // Resolve the point against the CURRENT result, not the original
    // primitive topology. Earlier fillets may have replaced its edges.
    for (TopExp_Explorer faceExplorer(shape, TopAbs_FACE);
         faceExplorer.More();
         faceExplorer.Next())
    {
        const TopoDS_Face face =
            TopoDS::Face(faceExplorer.Current());

        TopoDS_Vertex vertex;
        if (!FindVertexAtPoint(face, point, vertex))
            continue;

        try
        {
            BRepFilletAPI_MakeFillet2d filletBuilder(face);
            

            filletBuilder.AddFillet(vertex, radius);

            const auto status = filletBuilder.Status();

            if (status != ChFi2d_IsDone)
            {
                throw std::runtime_error(
                    "Fillet failed. Status = " +
                    std::to_string(static_cast<int>(status)) +
                    ", point = (" +
                    std::to_string(point.X()) + ", " +
                    std::to_string(point.Y()) + "), radius = " +
                    std::to_string(radius));
            }

            const TopoDS_Shape modifiedShape = filletBuilder.Shape();

            if (modifiedShape.IsNull() ||
                !BRepCheck_Analyzer(modifiedShape).IsValid())
            {
                throw std::runtime_error(
                    "OCCT produced an invalid face while rounding a corner.");
            }

            Handle(BRepTools_ReShape) reshaper = new BRepTools_ReShape();
            reshaper->Replace(face, modifiedShape);

            const TopoDS_Shape updatedShape = reshaper->Apply(shape);

            if (updatedShape.IsNull() ||
                !BRepCheck_Analyzer(updatedShape).IsValid())
            {
                throw std::runtime_error(
                    "Corner rounding produced an invalid boundary shape.");
            }

            shape = updatedShape;
            return;
        }
        catch (const Standard_Failure& error)
        {
            throw std::runtime_error(
                std::string("OCCT corner rounding failed: ") +
                error.GetMessageString());
        }
    }

    // A primitive-boundary intersection is not necessarily part of the
    // final Boolean boundary. Such points are intentionally ignored.
}

void geometry::Boundaries2f::AddRoundedCorners(
    float radius,
    std::string first_name,
    std::string second_name)
{
    if (!std::isfinite(radius) || radius <= 0.0f)
        throw std::invalid_argument("Fillet radius must be finite and positive.");

    const auto firstIt = primitives.find(first_name);
    if (firstIt == primitives.end())
        throw std::invalid_argument("First primitive was not found: " + first_name);

    const auto secondIt = primitives.find(second_name);
    if (secondIt == primitives.end())
        throw std::invalid_argument("Second primitive was not found: " + second_name);

    const std::vector<gp_Pnt2d> contactPoints =
        FindContactPoints(firstIt->second, secondIt->second);

    // Keep the operation transactional: if any requested fillet fails,
    // restore the shape as it was before this call.
    const TopoDS_Shape originalShape = shape;

    try
    {
        for (const gp_Pnt2d& point : contactPoints)
            MakeRoundedCorner(point, radius);
    }
    catch (...)
    {
        shape = originalShape;
        throw;
    }
}

