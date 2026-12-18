/***************************************************************************
 *            tests/test_drawer.cpp
 *
 *  Copyright  2026  Luca Geretti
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

/** @file tests/test_drawer.cpp
 *  @brief Test drawer behavior.
 */

#include <limits>
#include <sstream>
#include <stdexcept>

#include "drawing/drawer.hpp"
#include "drawing/geometry_draw.hpp"
#include "drawing/null_drawer.hpp"
#include "logging/test_runner.hpp"
#include "rendering/null_rendering.hpp"
#include "set/function_set.hpp"

#include "ariadne-testing.hpp"

using namespace Ariadne;

class BoundaryCanvas final : public NullCanvas {
  public:
    List<List<Point2d>> boundaries;

    Void fill_boundary(const List<Point2d>& boundary) override {
        boundaries.append(boundary);
    }
};

class UnclippedDrawer final : public DrawerInterface {
  public:
    Void draw(CanvasInterface& canvas, const Projection2d& projection, const ValidatedConstrainedImageSet& set) const override {
        BoxDrawer().draw(canvas, projection, set);
    }

    OutputStream& _write(OutputStream& os) const override { return os << "UnclippedDrawer()"; }
};

class TestDrawer : public Ariadne::Testing::ContextFixture {
  public:
    using ContextFixture::ContextFixture;

    void test_concrete_drawers() {
        NullCanvas canvas;
        Projection2d projection(2, 0, 1);
        ValidatedConstrainedImageSet set(ExactBoxType::unit_box(2));

        BoxDrawer box_drawer;
        box_drawer.draw(canvas, projection, set);
        std::ostringstream box_stream;
        box_drawer._write(box_stream);
        ARIADNE_TESTING_EXPECT_EQUAL(box_stream.str(), "BoxDrawer()");

        AffineDrawer affine_drawer(1u);
        affine_drawer.draw(canvas, projection, set);
        std::ostringstream affine_stream;
        affine_drawer._write(affine_stream);
        ARIADNE_TESTING_EXPECT_EQUAL(affine_stream.str(), "AffineDrawer(splittings=1)");
    }

    void test_certified_projection_clipping() {
        const auto square = certified_support_polygon_2d({0.0, 1.0, 0.0, 1.0}, {});
        const auto triangle = clip_projected_polygon(square, {
                                                                 {1.0, 1.0, 1.0}
        });
        ARIADNE_TESTING_EXPECT_EQUAL(triangle.number_of_vertices(), 3u);
        for (const auto& point: triangle.vertices())
            ARIADNE_TESTING_PROVE(point[0] + point[1] <= Rational(1));
        const auto diagonal = clip_projected_polygon(square, {
                                                                 { 1.0,  1.0,  1.0},
                                                                 {-1.0, -1.0, -1.0}
        });
        ARIADNE_TESTING_EXPECT_EQUAL(diagonal.number_of_vertices(), 2u);
        for (const auto& point: diagonal.vertices())
            ARIADNE_TESTING_PROVE(point[0] + point[1] == Rational(1));
        const auto empty = clip_projected_polygon(square, {
                                                              {1.0, 1.0, -1.0},
                                                              {1.0, 0.0,  1.0}
        });
        ARIADNE_TESTING_PROVE(empty.empty());
        BoundaryCanvas empty_canvas;
        draw_projected_polygon(empty_canvas, empty);
        ARIADNE_TESTING_PROVE(empty_canvas.boundaries.empty());

        NullCanvas canvas;
        const ValidatedConstrainedImageSet set(ExactBoxType::unit_box(2));
        const Projection2d projection(2, 0, 1);
        BoxDrawer().draw(canvas, projection, set, {
                                                      {1.0, 1.0, 1.0}
        });
        AffineDrawer(1u).draw(canvas, projection, set, {
                                                           {1.0, 1.0, 1.0}
        });
    }

    void test_invalid_clipping_inputs() {
        const auto square = certified_support_polygon_2d({0.0, 1.0, 0.0, 1.0}, {});
        const std::vector<CertifiedSupportHalfplane2d> finite_cut{
            {1.0, 0.0, 1.0}
        };
        const std::vector<CertifiedSupportHalfplane2d> infinite_cut{
            {1.0, 0.0, std::numeric_limits<double>::infinity()}
        };

        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)clip_projected_polygon(Polytope(3u), finite_cut));
        ARIADNE_TESTING_EXPECT_THROWS(std::invalid_argument, (void)clip_projected_polygon(square, infinite_cut));
    }

    void test_box_projection_edge_cases() {
        const Projection2d projection(2u, 0u, 1u);
        const std::vector<CertifiedSupportHalfplane2d> cuts{
            {1.0, 0.0, 0.0}
        };
        const BoxDrawer drawer;
        const ValidatedConstrainedImageSet square(ExactBoxType::unit_box(2u));
        const List<Point2d> expected{
            {-1.0, -1.0},
            { 1.0, -1.0},
            { 1.0,  1.0},
            {-1.0,  1.0}
        };

        BoundaryCanvas no_cuts;
        drawer.draw(no_cuts, projection, square, {});
        ARIADNE_TESTING_REQUIRE(no_cuts.boundaries.size() == 1u);
        ARIADNE_TESTING_EXPECT_EQUAL(no_cuts.boundaries[0], expected);

        for (SizeType axis: {0u, 1u}) {
            ExactBoxType empty_domain = ExactBoxType::unit_box(2u);
            empty_domain[axis] = ExactIntervalType(1.0_x, 0.0_x);
            ARIADNE_TESTING_PROVE(empty_domain.is_empty());
            const ValidatedConstrainedImageSet empty(empty_domain);
            BoundaryCanvas ordinary, clipped;
            drawer.draw(ordinary, projection, empty);
            drawer.draw(clipped, projection, empty, cuts);
            ARIADNE_TESTING_PROVE(ordinary.boundaries.empty());
            ARIADNE_TESTING_PROVE(clipped.boundaries.empty());
        }

        ExactBoxType unbounded_domain = ExactBoxType::unit_box(2u);
        unbounded_domain[0] = ExactIntervalType(FloatDP(0, dp), FloatDP::inf(dp));
        const ValidatedConstrainedImageSet unbounded(unbounded_domain);
        BoundaryCanvas ordinary, clipped;
        drawer.draw(ordinary, projection, unbounded);
        drawer.draw(clipped, projection, unbounded, cuts);
        ARIADNE_TESTING_REQUIRE(ordinary.boundaries.size() == 1u);
        ARIADNE_TESTING_REQUIRE(ordinary.boundaries[0].size() == 4u);
        ARIADNE_TESTING_EXPECT_EQUAL(ordinary.boundaries[0][1].x, std::numeric_limits<double>::infinity());
        ARIADNE_TESTING_EXPECT_EQUAL(clipped.boundaries, ordinary.boundaries);
    }

    void test_drawer_optional_cuts() {
        const Drawer drawer = UnclippedDrawer();
        const Projection2d projection(2u, 0u, 1u);
        const ValidatedConstrainedImageSet square(ExactBoxType::unit_box(2u));
        const std::vector<CertifiedSupportHalfplane2d> cuts{
            {1.0, 0.0, -2.0}
        };
        const List<Point2d> expected{
            {-1.0, -1.0},
            { 1.0, -1.0},
            { 1.0,  1.0},
            {-1.0,  1.0}
        };

        BoundaryCanvas custom;
        drawer.draw(custom, projection, square, cuts);
        ARIADNE_TESTING_REQUIRE(custom.boundaries.size() == 1u);
        ARIADNE_TESTING_EXPECT_EQUAL(custom.boundaries[0], expected);

        BoundaryCanvas affine;
        AffineDrawer(0u).draw(affine, projection, square, cuts);
        ARIADNE_TESTING_PROVE(affine.boundaries.empty());
    }

    void test_drawer() {
        NullCanvas canvas;
        NullDrawer drawer;
        Projection2d projection(2, 0, 1);
        ValidatedConstrainedImageSet set(ExactBoxType::unit_box(2));

        drawer.draw(canvas, projection, set);

        std::ostringstream oss;
        drawer._write(oss);
        ARIADNE_TESTING_EXPECT_EQUAL(oss.str(), "NullDrawer()");

        Drawer handle = NullDrawer();
        std::ostringstream handle_oss;
        handle_oss << handle;
        ARIADNE_TESTING_EXPECT_EQUAL(handle_oss.str(), "NullDrawer()");
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_drawer");
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_drawer);
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_concrete_drawers);
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_certified_projection_clipping);
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_invalid_clipping_inputs);
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_box_projection_edge_cases);
    ARIADNE_TESTING_ADD_TEST(TestDrawer, test_drawer_optional_cuts);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
