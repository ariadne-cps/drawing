/***************************************************************************
 *            tests/test_affine_set_draw.cpp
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

/** @file tests/test_affine_set_draw.cpp
 *  @brief Test affine set draw behavior.
 */

#include <iostream>
#include <sstream>

#include "drawing/box_draw.hpp"
#include "drawing/geometry_draw.hpp"
#include "function/function.hpp"
#include "geometry/box.hpp"
#include "logging/logging.hpp"
#include "logging/test_runner.hpp"
#include "rendering/geometry2d.hpp"
#include "rendering/null_rendering.hpp"
#include "set/affine_set.hpp"
#include "threading/thread_manager.hpp"

#include "ariadne-testing.hpp"

using namespace Ariadne;
using namespace std;

static const Colour colour(0.5, 1.0, 1.0);
static const Colour expected_colour(1.0, 0.25, 0.25);

namespace Ariadne {

template<class X>
AffineConstraint<X> operator<=(const Dyadic& l, const Affine<X>& a) {
    return AffineConstraint<X>({l, a.value().precision()}, a, {+infty, a.value().precision()});
}
template<class X>
AffineConstraint<X> operator<=(const Affine<X>& a, const Dyadic& u) {
    return AffineConstraint<X>(-infty, a, u);
}
template<class X>
AffineConstraint<X> operator<=(const AffineConstraint<X>& ac, const Dyadic& u) {
    ARIADNE_ASSERT(decide(ac.upper_bound() == infty));
    return AffineConstraint<X>(ac.lower_bound(), ac.function(), {u, ac.lower_bound().precision()});
}
template<class X>
AffineConstraint<X> operator==(const Affine<X>& a, const Dyadic& u) {
    return AffineConstraint<X>(u, a, u);
}
} // namespace Ariadne

struct FloatDPVector2d : FloatDPVector,
                         Vector2d {
    FloatDPVector2d(double vx, double vy) : FloatDPVector({ExactDouble(vx), ExactDouble(vy)}, dp), Vector2d(vx, vy) {}
};

class TestAffineSetDraw : public Ariadne::Testing::ContextFixture {
    Figure figure;
    ExactBoxType D;
    Vector<Affine<FloatDPBounds> > x;
    ValidatedAffineConstrainedImageSet set;

  public:
    explicit TestAffineSetDraw(Ariadne::Testing::Context& context)
        : ContextFixture(context), figure(ApproximateBoxType({
                                              {-1, +1},
                                              {-1, +1}
    }),
                                          Projection2d(2, 0, 1)),
          set(ExactBoxType::unit_box(2), Matrix<FloatDP>(2, 2, dp), Vector<FloatDP>(2, dp)) {}

    Void test_draw() {
        FloatDPVector2d offsets{0.0, 0.0}; // Offsets
        FloatDPVector& o = offsets;
        Polytope2d expected_set({
            {0.0, 0.0}
        });
        Vector<Affine<FloatDPBounds> > a;
        ExactBoxType dom;
        figure.clear();
        figure.set_bounding_box(ExactBoxType{
            {-1.0_x, +15.0_x},
            {-1.0_x, +15.0_x}
        });
        figure.set_fill_colour(0.5, 1.0, 1.0);
        figure.set_fill_opacity(0.5);

        {
            // Draw overlapping sets to check colours
            figure << fill_colour(expected_colour) << Polytope2d({
                                                          {0., -0.5},
                                                          {2., -0.5},
                                                          {2.,   0.},
                                                          {0.,   0.}
            })
                   << fill_colour(colour) << Polytope2d({{1., -0.5}, {3., -0.5}, {3., 0.}, {1., 0.}});
        }

        {
            // Test draw of nondegenerate two-dimensional image set
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{1.0, 13.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.5_x * a[0], o[1] + 0.25_x * a[1]});
            expected_set = Polytope2d({
                               {-0.5, -0.25},
                               {+0.5, -0.25},
                               {+0.5, +0.25},
                               {-0.5, +0.25}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of nondegenerate two-dimensional constrained image set
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d(4.0, 13.0);
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.5_x * a[0], o[1] + 0.25_x * a[1]}, {a[0] + a[1] <= 0.5_x});
            expected_set = Polytope2d({
                               { -0.5,  -0.25},
                               { +0.5,  -0.25},
                               { +0.5, -0.125},
                               {-0.25,  +0.25},
                               { -0.5,  +0.25}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of two-dimensional image set with errors
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{7.0, 13.0};
            FloatDPBounds e = FloatDPBounds(-1.0_x, +1.0_x, dp);

            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.25_x * a[0] + 0.25_x * a[1] + 0.5_x * e, o[1] + 0.5_x * a[0] - 0.5_x * a[1]});
            expected_set = Polytope2d({
                               {-1.0,  0.0},
                               {-0.5, -1.0},
                               {+0.5, -1.0},
                               {+1.0,  0.0},
                               {+0.5, +1.0},
                               {-0.5, +1.0}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of nondegenerate one-dimensional image set
            a = Affine<FloatDPBounds>::variables(1, dp);
            dom = ExactBoxType::unit_box(1);
            offsets = FloatDPVector2d{1.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.5_x * a[0], o[1] + 0.25_x * a[0]}, {0.0_x * a[0] <= 1.0_x, a[0] == 0.75_x});
            expected_set = Polytope2d({
                               {0.375, 0.1875}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of one-dimensional image set
            a = Affine<FloatDPBounds>::variables(1, dp);
            dom = ExactBoxType::unit_box(1);
            offsets = FloatDPVector2d{4.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.5_x * a[0], o[1] + 0.25_x * a[0]});
            expected_set = Polytope2d({
                               {-0.5, -0.25},
                               { 0.5,  0.25}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of one-dimensional constraint set
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{7.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {0.0_x * a[0] <= 1.0_x, a[0] + a[1] == 0.5_x});
            expected_set = Polytope2d({
                               {-0.5, +1.0},
                               {+1.0, -0.5}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of one-dimensional constraint set with one proper constraint on boundary
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{10.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {1.0_x <= a[0], a[1] <= 0.5_x});
            expected_set = Polytope2d({
                               {+1.0, -1.0},
                               {+1.0, +0.5}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of set with constraint a<=0 and a>=0
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{13.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {a[0] + 0.5_x * a[1] <= 0.75_x, 0.75_x <= a[0] + 0.5_x * a[1]});
            expected_set = Polytope2d({
                               {+0.25, +1.0},
                               { +1.0, -0.5}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of set with constraint 0<=a<=0
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{13.0, 1.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {0.75_x <= a[0] + 0.5_x * a[1] <= 0.75_x});
            expected_set = Polytope2d({
                               {+0.25, +1.0},
                               { +1.0, -0.5}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of set with degenerate constraints at corner of box
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{1.0, 4.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {a[0] + 2 * a[1] <= 3, 1.5_x * (a[0] + a[1]) <= 3, 2 * a[0] + a[1] <= 3});
            expected_set = Polytope2d({
                               {-1.0, -1.0},
                               {+1.0, -1.0},
                               {+1.0, +1.0},
                               {-1.0, +1.0}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of set with degenerate constraints near corner of box
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{4.0, 4.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {a[0] + 2 * a[1] <= 2, 1.5_x * (a[0] + a[1]) <= 2, 2 * a[0] + a[1] <= 2});
            expected_set = Polytope2d({
                               {  -1.0,   -1.0},
                               {  +1.0,   -1.0},
                               {  +1.0,    0.0},
                               {+0.667, +0.667},
                               {   0.0,   +1.0},
                               {  -1.0,   +1.0}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of set repeated constraints
            a = Affine<FloatDPBounds>::variables(2, dp);
            dom = ExactBoxType::unit_box(2);
            offsets = FloatDPVector2d{7.0, 4.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {a[0] + 2.0_x * a[1] <= 2.0_x, a[0] / 3.0_x + a[1] * 2.0_x / 3.0_x <= 0.333333333333333333_pr});
            expected_set = Polytope2d({
                               {-1.0, -1.0},
                               {+1.0, -1.0},
                               {+1.0,  0.5},
                               { 0.0, +1.0},
                               {-1.0, +1.0}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of projection of three-dimensional box with single equality constraint
            a = Affine<FloatDPBounds>::variables(3, dp);
            dom = ExactBoxType::unit_box(3);
            offsets = FloatDPVector2d{10.0, 4.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + a[0], o[1] + a[1]}, {a[0] + 2.0_x * a[1] + a[2] == 1.5_x});
            expected_set = Polytope2d({
                               {+1.0, -0.25},
                               {+1.0, +0.75},
                               {+0.5,  +1.0},
                               {-1.0,  +1.0},
                               {-1.0, +0.75}
            }) +
                           offsets;
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        {
            // Test draw of two-dimensional set with nondegenerate inequality and equality constraints
            a = Affine<FloatDPBounds>::variables(3, dp);
            dom = ExactBoxType::unit_box(3);
            offsets = FloatDPVector2d{1.0, 7.0};
            set = ValidatedAffineConstrainedImageSet(dom, {o[0] + 0.3_pr * a[0] + 0.20_pr * a[1] + 0.05_pr * a[2], o[1] - 0.10_pr * a[0] + 0.1_pr * a[1] + 0.05_pr * a[2]}, {a[1] - a[2] <= -0.25_x, a[0] + a[1] + a[2] == 0.5_x});
            expected_set = Polytope2d({
                               {+0.0, 0.0}
            }) +
                           offsets; // Unknown
            figure << fill_colour(expected_colour) << expected_set << fill_colour(colour) << set;
        }

        figure.write("test_affine_set-draw");
    }
};

// A guard proven inconsistent by affine interval evaluation must not call the canvas.
class AffineBoundaryCanvas final : public NullCanvas {
  public:
    Nat boundaries = 0u;
    Void fill_boundary(const List<Point2d>&) override { ++boundaries; }
};

class TestAffineSetDiagnostics : public Ariadne::Testing::ContextFixture {
  public:
    using ContextFixture::ContextFixture;

    Void test_infeasible_affine_set_draw() {
        ExactBoxType domain = ExactBoxType::unit_box(2);
        auto variables = Affine<FloatDPBounds>::variables(2, dp);
        ValidatedAffineConstrainedImageSet empty_set(domain, {variables[0], variables[1]});
        empty_set.new_parameter_constraint(variables[0] <= -2.0_x);

        AffineBoundaryCanvas canvas;
        draw(canvas, Projection2d(2u, 0u, 1u), empty_set);
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 0u);
    }

    // The diagnostic rendering path must emit the set, projection and boundary
    // when logging is enabled, without changing the canvas output.
    class ScopedVerboseAffineLogCapture {
      public:
        ScopedVerboseAffineLogCapture()
            : _old_verbosity(Logger::instance().configuration().verbosity()) {
            // Flush queued logs and make the capture deterministic.
            ThreadManager::instance().set_logging_immediate_scheduler();
            Logger::instance().configuration().set_verbosity(2u);
            _old_buffer = std::clog.rdbuf(_output.rdbuf());
        }

        ~ScopedVerboseAffineLogCapture() {
            std::clog.rdbuf(_old_buffer);
            Logger::instance().configuration().set_verbosity(_old_verbosity);
            ThreadManager::instance().set_logging_nonblocking_scheduler();
        }

        std::string str() const { return _output.str(); }

      private:
        std::ostringstream _output;
        std::streambuf* _old_buffer = nullptr;
        unsigned int _old_verbosity;
    };

    Void test_verbose_affine_set_draw() {
        ExactBoxType domain = ExactBoxType::unit_box(2);
        auto variables = Affine<FloatDPBounds>::variables(2, dp);
        ValidatedAffineConstrainedImageSet square(domain, {variables[0], variables[1]});
        AffineBoundaryCanvas canvas;
        std::string log;

        {
            ScopedVerboseAffineLogCapture capture;
            draw(canvas, Projection2d(2u, 0u, 1u), square);
            log = capture.str();
        }

        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 1u);
        ARIADNE_TESTING_PROVE(log.find("set=") != std::string::npos);
        ARIADNE_TESTING_PROVE(log.find("projection=") != std::string::npos);
        ARIADNE_TESTING_PROVE(log.find("boundary=") != std::string::npos);
    }

    Void test_verbose_infeasible_affine_set_draw() {
        const ExactBoxType domain = ExactBoxType::unit_box(2u);
        const auto variables = Affine<FloatDPBounds>::variables(2u, dp);
        ValidatedAffineConstrainedImageSet empty_set(domain, {variables[0], variables[1]});
        empty_set.new_parameter_constraint(2.0_x <= variables[0]);

        AffineBoundaryCanvas canvas;
        std::string log;
        {
            ScopedVerboseAffineLogCapture capture;
            draw(canvas, Projection2d(2u, 0u, 1u), empty_set);
            log = capture.str();
        }
        ARIADNE_TESTING_EXPECT_EQUAL(canvas.boundaries, 0u);
        ARIADNE_TESTING_PROVE(log.find("empty: inconsistent affine guard") != std::string::npos);
    }
};

int main(int argc, char** argv) {
    ARIADNE_TESTING_SUITE("test_affine_set_draw");
    ARIADNE_TESTING_ADD_TEST(TestAffineSetDraw, test_draw);
    ARIADNE_TESTING_ADD_TEST(TestAffineSetDiagnostics, test_infeasible_affine_set_draw);
    ARIADNE_TESTING_ADD_TEST(TestAffineSetDiagnostics, test_verbose_affine_set_draw);
    ARIADNE_TESTING_ADD_TEST(TestAffineSetDiagnostics, test_verbose_infeasible_affine_set_draw);
    return Ariadne::Testing::run_logging_suite(ariadne_test_suite, argc, argv);
}
