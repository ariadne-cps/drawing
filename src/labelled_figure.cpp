/***************************************************************************
 *            src/labelled_figure.cpp
 *
 *  Copyright  2026  Luca Geretti
 *
 ****************************************************************************/

/*
 *  This file is part of Ariadne Labelled.
 *
 *  Ariadne Labelled is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Ariadne Labelled is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with Ariadne Labelled. If not, see <https://www.gnu.org/licenses/>.
 */

/** @file src/labelled_figure.cpp
 *  @brief Implement labelled figures and axes.
 */

#include "drawing/labelled_figure.hpp"

#include <memory>

namespace Ariadne {

namespace {

RenderingInterval coordinate_interval(const ApproximateDoubleInterval& ivl) {
    return RenderingInterval(numeric_cast<double>(ivl.lower_bound()),
                             numeric_cast<double>(ivl.upper_bound()));
}

Bool has_axis_bounds(const Variables2d& vars, const Map<RealVariable, ApproximateDoubleInterval>& bounds) {
    return bounds.find(vars.x()) != bounds.end() && bounds.find(vars.y()) != bounds.end();
}

RenderingBox coordinate_box(const Variables2d& vars, const Map<RealVariable, ApproximateDoubleInterval>& bounds) {
    return RenderingBox({coordinate_interval(bounds[vars.x()]),
                         coordinate_interval(bounds[vars.y()])});
}

// Convert the mathematical bounds explicitly: the interval value types are
// constructible, but maps with different value types are not implicitly convertible.
Map<RealVariable, ApproximateDoubleInterval> coordinate_bounds(
    const VariablesBox<ApproximateIntervalType>& box) {
    Map<RealVariable, ApproximateDoubleInterval> bounds;
    for (const auto& [variable, interval]: box.bounds()) {
        bounds.insert(variable, ApproximateDoubleInterval(
                                    numeric_cast<double>(interval.lower_bound()),
                                    numeric_cast<double>(interval.upper_bound())));
    }
    return bounds;
}

class LabelledDrawableAdapter final : public Drawable2dInterface {
  public:
    LabelledDrawableAdapter(const LabelledDrawable2dInterface& shape, const Variables2d& variables)
        : _shape(shape.labelled_clone()), _variables(variables) {}

    LabelledDrawableAdapter* clone() const override { return new LabelledDrawableAdapter(*this); }
    DimensionType dimension() const override { return 2u; }

    Void draw(CanvasInterface& canvas, const Projection2d&) const override {
        _shape->draw(canvas, _variables);
    }

  private:
    std::shared_ptr<const LabelledDrawable2dInterface> _shape;
    Variables2d _variables;
};

} // namespace

Variables2d::Variables2d(const RealVariable& x, const RealVariable& y) : _x(x.name()), _y(y.name()) {}
RealVariable Variables2d::x() const { return RealVariable(_x); }
RealVariable Variables2d::y() const { return RealVariable(_y); }

Axes2d::Axes2d(const ApproximateDoubleVariableInterval x, const ApproximateDoubleVariableInterval& y)
    : variables(x.variable(), y.variable()), bounds() {
    bounds.insert(x.variable(), x.interval());
    bounds.insert(y.variable(), y.interval());
}

Axes2d::Axes2d(ApproximateDouble xl, const RealVariable& x, ApproximateDouble xu,
               ApproximateDouble yl, const RealVariable& y, ApproximateDouble yu)
    : variables(x, y), bounds() {
    bounds.insert(x, ApproximateDoubleInterval(xl, xu));
    bounds.insert(y, ApproximateDoubleInterval(yl, yu));
}

Bool valid_axis_variables(const RealSpace& space, const Variables2d& variables) {
    return ((variables.x().name() == TimeVariable().name()) || space.contains(variables.x())) && space.contains(variables.y());
}

Projection2d projection(const RealSpace& space, const Variables2d& variables) {
    ARIADNE_ASSERT(valid_axis_variables(space, variables));
    DimensionType x_index = static_cast<DimensionType>(
        (variables.x() == TimeVariable() && !space.contains(variables.x()))
            ? space.dimension()
            : space.index(variables.x()));
    DimensionType y_index = static_cast<DimensionType>(space.index(variables.y()));
    return Projection2d(space.dimension(), x_index, y_index);
}

struct LabelledFigure::Data {
    Data(const Variables2d& vars, const Map<RealVariable, ApproximateDoubleInterval>& bnds)
        : variables(vars), bounds(bnds),
          figure(coordinate_box(vars, bnds), Projection2d(2u, 0u, 1u)) {
        figure.set_axis_labels(vars.x().name(), vars.y().name());
    }

    Void synchronise() {
        figure.set_axis_labels(variables.x().name(), variables.y().name());
        if (has_axis_bounds(variables, bounds)) {
            figure.set_bounding_box(coordinate_box(variables, bounds));
        }
    }

    Variables2d variables;
    Map<RealVariable, ApproximateDoubleInterval> bounds;
    Figure figure;
};

LabelledFigure::~LabelledFigure() { delete _data; }

LabelledFigure::LabelledFigure(const Axes2d& axes)
    : _data(new Data(axes.variables, axes.bounds)) {}

LabelledFigure::LabelledFigure(const Variables2d& vars, const VariablesBox<ApproximateIntervalType>& bbx)
    : _data(nullptr) {
    ARIADNE_PRECONDITION_MSG(bbx.bounds().size() >= 2, "The box must be at least two-dimensional.")
    Map<RealVariable, ApproximateDoubleInterval> bounds = coordinate_bounds(bbx);
    ARIADNE_PRECONDITION_MSG(has_axis_bounds(vars, bounds), "The box must contain bounds for both axis variables.")
    _data = new Data(vars, bounds);
}

Void LabelledFigure::set_axes(const Axes2d& axes) {
    _data->variables = axes.variables;
    _data->bounds = axes.bounds;
    _data->synchronise();
}

Void LabelledFigure::set_bounds(const RealVariable& x, const ApproximateDoubleInterval& ivl) {
    _data->bounds.insert(x, ivl);
    _data->synchronise();
}

Void LabelledFigure::set_bounds(const Map<RealVariable, ApproximateDoubleInterval>& b) {
    _data->bounds = b;
    _data->synchronise();
}

Void LabelledFigure::set_bounding_box(const VariablesBox<ApproximateIntervalType>& bx) {
    _data->bounds = coordinate_bounds(bx);
    _data->synchronise();
}

RenderingProperties& LabelledFigure::properties() { return _data->figure.properties(); }
const RenderingProperties& LabelledFigure::properties() const { return _data->figure.properties(); }

LabelledFigure& LabelledFigure::draw(const LabelledDrawable2dInterface& shape) {
    LabelledDrawableAdapter adapter(shape, _data->variables);
    _data->figure.draw(adapter);
    return *this;
}

LabelledFigure& LabelledFigure::clear() {
    _data->figure.clear();
    return *this;
}

LabelledFigure& LabelledFigure::set_animated(Bool b) {
    _data->figure.set_animated(b);
    return *this;
}

Void LabelledFigure::_paint_all(CanvasInterface& canvas) const {
    ARIADNE_ASSERT(_data->variables.x().name() != "" && _data->variables.y().name() != "");
    _data->figure._paint_all(canvas);
}

Void LabelledFigure::write(const Char* filename) const {
    _data->figure.write(filename);
}

Void LabelledFigure::write(const Char* filename, Nat nx, Nat ny) const {
    _data->figure.write(filename, nx, ny);
}

Void draw(LabelledFigure& fig, const LabelledDrawable2dInterface& shape) {
    fig.draw(shape);
}

LabelledFigure& operator<<(LabelledFigure& fig, const LabelledDrawable2dInterface& shape) {
    return fig.draw(shape);
}

} // namespace Ariadne
