/***************************************************************************
 *            src/affine_set_draw.cpp
 *
 *  Copyright  2009-20  Pieter Collins
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Drawing.
 *
 *  Ariadne Drawing is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Drawing is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Drawing. If not, see <https://www.gnu.org/licenses/>.
 */

/** @file src/affine_set_draw.cpp
 *  @brief Implement affine set draw.
 */

#include <cmath>
#include <stdexcept>

#include "drawing/geometry_draw.hpp"
#include "function/function.hpp"
#include "logging/logging.hpp"
#include "rendering/geometry2d.hpp"
#include "rendering/rendering_interface.hpp"
#include "set/polytope.hpp"

namespace Ariadne {

namespace {
List<Point2d> projected_boundary(const Polytope& polygon) {
    List<Point2d> boundary;
    for (const auto& vertex: polygon.vertices()) {
        boundary.push_back(Point2d(vertex[0].get_d(), vertex[1].get_d()));
    }
    return boundary;
}
} // namespace

Void draw(CanvasInterface& canvas, const Projection2d& projection, const ValidatedAffineConstrainedImageSet& set) {
    Ariadne::draw(canvas, projection, set, {});
}

Void draw(CanvasInterface& canvas, const Projection2d& projection, const ValidatedAffineConstrainedImageSet& set,
          const std::vector<CertifiedSupportHalfplane2d>& cuts) {
    LOGGING_SCOPE_CREATE;
    LOGGING_PRINTLN("set=" << set);
    LOGGING_PRINTLN("projection=" << projection);

    // A single definitely violated affine guard proves emptiness cheaply.
    // The full LP emptiness check is intentionally avoided for plotting large
    // families of enclosures (including the SPRE22 benchmark).
    for (const auto& constraint: set.constraint_models()) {
        const auto range = constraint.function().range();
        if (definitely(range.lower_bound() > constraint.upper_bound()) ||
            definitely(range.upper_bound() < constraint.lower_bound())) {
            LOGGING_PRINTLN("empty: inconsistent affine guard");
            return;
        }
    }

    // The certified outer projection does not traverse the potentially
    // cycling affine boundary. Geometry remains exact until this adapter
    // converts its vertices into display coordinates.
    const Polytope enclosure = outer_project2d(
        set, projection.x_coordinate(), projection.y_coordinate());
    LOGGING_PRINTLN("projection_vertices=" << enclosure.number_of_vertices());
    const auto boundary = projected_boundary(cuts.empty() ? enclosure : clip_projected_polygon(enclosure, cuts));
    if (boundary.empty())
        return;
    LOGGING_PRINTLN("boundary=" << boundary);
    canvas.fill_boundary(boundary);
}

Polytope clip_projected_polygon(const Polytope& polygon, const std::vector<CertifiedSupportHalfplane2d>& cuts) {
    if (polygon.dimension() != 2u)
        throw std::invalid_argument("Projected polygon must have dimension two");
    Polytope result = polygon;
    result.reduce2d();
    const auto exact = [](double value) -> Rational {
        if (!std::isfinite(value))
            throw std::invalid_argument("Projected support bounds must be finite");
        return Rational(ExactDouble(value));
    };
    const Rational zero(0);
    for (const auto& cut: cuts) {
        if (result.empty())
            break;
        const Rational a = exact(cut.nx), b = exact(cut.ny), c = exact(cut.upper);
        const auto distance = [&](const RationalPoint& point) { return a * point[0] + b * point[1] - c; };
        Polytope next(2u);
        auto previous = result.vertices().back();
        Rational previous_distance = distance(previous);
        for (const auto& current: result.vertices()) {
            const Rational current_distance = distance(current);
            const bool was_inside = previous_distance <= zero;
            const bool is_inside = current_distance <= zero;
            if (was_inside != is_inside) {
                const Rational t = previous_distance / (previous_distance - current_distance);
                Vector<Rational> point(2u, zero);
                for (SizeType i = 0u; i != 2u; ++i)
                    point[i] = previous[i] + t * (current[i] - previous[i]);
                next.new_vertex(RationalPoint(point));
            }
            if (is_inside)
                next.new_vertex(current);
            previous = current;
            previous_distance = current_distance;
        }
        next.reduce2d();
        result = std::move(next);
    }
    return result;
}

Void draw_projected_polygon(CanvasInterface& canvas, const Polytope& enclosure) {
    if (!enclosure.empty())
        canvas.fill_boundary(projected_boundary(enclosure));
}

} // namespace Ariadne
