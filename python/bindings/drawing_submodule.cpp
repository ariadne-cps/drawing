/***************************************************************************
 *            python/bindings/drawing_submodule.cpp
 *
 *  Copyright  2008-26  Luca Geretti, Pieter Collins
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

/** @file python/bindings/drawing_submodule.cpp
 *  @brief Provide Python bindings for drawing primitives.
 */

#include "drawing/box_draw.hpp"
#include "drawing/drawer.hpp"
#include "drawing/drawer_manager.hpp"
#include "drawing/drawing_command_line_interface.hpp"
#include "drawing/geometry_draw.hpp"
#include "drawing/labelled_figure.hpp"
#include "drawing/labelled_set.hpp"
#include "drawing/list_set_draw.hpp"
#include "drawing/point_draw.hpp"
#include "geometry/box.hpp"
#include "pybind11.hpp"
#include "rendering/figure.hpp"
#include "utilities.hpp"

using namespace Ariadne;

namespace {

Void export_cli(pybind11::module& module) {
    pybind11::class_<CommandLineInterface> base_class(module, "CommandLineInterface");
    // Python sequences need an explicit adapter: Ariadne::List<Ariadne::String>
    // is not a std::vector<std::string> for pybind11's automatic conversion.
    base_class.def("acquire", [](const CommandLineInterface& cli,
                                 const std::vector<std::string>& arguments) {
        List<String> args;
        for (const auto& argument: arguments) {
            args.append(String(argument));
        }
        return cli.acquire(args);
    });

    pybind11::class_<DrawingCommandLineInterface, CommandLineInterface> drawing_class(module, "DrawingCommandLineInterface");
    drawing_class.def(pybind11::init<>());
}

Void export_drawer(pybind11::module& module) {
    pybind11::class_<Drawer> drawer_class(module, "Drawer");
    drawer_class.def("__str__", &__cstr__<Drawer>);
    drawer_class.def("__repr__", &__cstr__<Drawer>);

    pybind11::class_<AffineDrawer> affine_drawer_class(module, "AffineDrawer");
    affine_drawer_class.def(pybind11::init<Nat>());
    pybind11::implicitly_convertible<AffineDrawer, Drawer>();
    drawer_class.def(pybind11::init<AffineDrawer>());

    pybind11::class_<BoxDrawer> box_drawer_class(module, "BoxDrawer");
    box_drawer_class.def(pybind11::init<>());
    pybind11::implicitly_convertible<BoxDrawer, Drawer>();
    drawer_class.def(pybind11::init<BoxDrawer>());
}

Void export_drawer_manager(pybind11::module& module) {
    const auto& reference = pybind11::return_value_policy::reference;
    pybind11::class_<DrawerManager> drawer_manager_class(module, "DrawerManager");
    drawer_manager_class.def_static("instance", &DrawerManager::instance, reference);
    drawer_manager_class.def("drawer", &DrawerManager::drawer, reference);
    drawer_manager_class.def("set_drawer", &DrawerManager::set_drawer);
}

Void export_drawing_collections(pybind11::module& module) {
    // Set already registers ListSet<ExactBoxType>. Reuse that Python type
    // instead of registering the same C++ class a second time with pybind11.
    using ExactBoxList = ListSet<ExactBoxType>;
    auto box_list_class = pybind11::reinterpret_borrow<pybind11::class_<ExactBoxList>>(
        module.attr("ListSetFloatDPExactBox"));
    // Preserve Drawing's dimensional constructor and its historical name.
    box_list_class.def(pybind11::init<DimensionType>());
    module.attr("ExactBoxListSet") = module.attr("ListSetFloatDPExactBox");
}

Void extend_set_geometry_bindings(pybind11::module& module) {
    auto bounded = pybind11::reinterpret_borrow<pybind11::class_<BoundedConstraintSet>>(
        module.attr("BoundedConstraintSet"));
    bounded.def(pybind11::init<RealBox>());
    bounded.def(pybind11::init<RealBox, EffectiveVectorMultivariateFunction, RealBox>());

    auto constrained = pybind11::reinterpret_borrow<pybind11::class_<ConstrainedImageSet>>(
        module.attr("ConstrainedImageSet"));
    constrained.def(pybind11::init<RealBox>());

    auto curve = pybind11::reinterpret_borrow<pybind11::class_<InterpolatedCurve>>(
        module.attr("InterpolatedCurve"));
    curve.def(pybind11::init<InterpolatedCurve::PointType, InterpolatedCurve::PointType>());
}

Void export_drawing_figure_adapters(pybind11::module& module) {
    static constexpr auto reference_internal = pybind11::return_value_policy::reference_internal;
    auto figure_class =
        pybind11::reinterpret_borrow<pybind11::class_<Figure>>(module.attr("Figure"));
    figure_class.def(pybind11::init([](const ApproximateBoxType& box,
                                       const Projection2d& projection) {
        return new Figure(to_rendering_box(box), projection);
    }));
    figure_class.def("set_bounding_box", [](Figure& figure, const ApproximateBoxType& box) -> Figure& { return figure.set_bounding_box(to_rendering_box(box)); }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const RealBox& box) -> Figure& {
            draw_to_figure(figure,box); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const ApproximateBoxType& box) -> Figure& {
            draw_to_figure(figure,box); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const BoundedConstraintSet& set) -> Figure& {
            draw_to_figure(figure,set); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const ConstrainedImageSet& set) -> Figure& {
            draw_to_figure(figure,set); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const ValidatedConstrainedImageSet& set) -> Figure& {
            draw_to_figure(figure,set); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const ValidatedAffineConstrainedImageSet& set) -> Figure& {
            draw_to_figure(figure,set); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const InterpolatedCurve& set) -> Figure& {
            draw_to_figure(figure,set); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const FloatDPPoint& point) -> Figure& {
            Ariadne::draw(figure,point); return figure; }, reference_internal);
    figure_class.def("draw", [](Figure& figure, const ListSet<ExactBoxType>& boxes) -> Figure& {
            Ariadne::draw(figure,boxes); return figure; }, reference_internal);
}

} // namespace

void export_labelled_graphics(pybind11::module& module) {
    static constexpr auto reference_internal = pybind11::return_value_policy::reference_internal;

    pybind11::class_<Variables2d> variables2d_class(module, "Variables2d");
    variables2d_class.def(pybind11::init<RealVariable, RealVariable>());
    variables2d_class.def("x", &Variables2d::x);
    variables2d_class.def("y", &Variables2d::y);

    module.def("projection", &projection);

    pybind11::class_<Axes2d> axes2d_class(module, "Axes2d");
    axes2d_class.def(pybind11::init<double, RealVariable, double, double, RealVariable, double>());
    axes2d_class.def(pybind11::init<Real, RealVariable, Real, Real, RealVariable, Real>());

    using LabelledRealBox = LabelledBox<RealInterval>;
    pybind11::class_<LabelledRealBox> labelled_real_box_class(module, "LabelledRealBox");
    labelled_real_box_class.def(pybind11::init<RealSpace, RealBox>());
    labelled_real_box_class.def("dimension", &LabelledRealBox::dimension);
    labelled_real_box_class.def("__str__", &__cstr__<LabelledRealBox>);
    labelled_real_box_class.def("__repr__", &__cstr__<LabelledRealBox>);

    using LabelledFloatDPUpperBox = LabelledBox<FloatDPUpperInterval>;
    pybind11::class_<LabelledFloatDPUpperBox> labelled_floatdp_upper_box_class(module, "LabelledFloatDPUpperBox");
    labelled_floatdp_upper_box_class.def("__getitem__", &LabelledFloatDPUpperBox::operator[]);
    labelled_floatdp_upper_box_class.def("__str__", &__cstr__<LabelledFloatDPUpperBox>);

    pybind11::class_<LabelledFigure> labelled_figure_class(module, "LabelledFigure");
    labelled_figure_class.def(pybind11::init<Axes2d>());
    labelled_figure_class.def("set_axes", (Void (LabelledFigure::*)(const Axes2d&))&LabelledFigure::set_axes, reference_internal);
    labelled_figure_class.def("properties", (RenderingProperties & (LabelledFigure::*)()) & LabelledFigure::properties, reference_internal);
    labelled_figure_class.def("draw", (LabelledFigure & (LabelledFigure::*)(const LabelledDrawable2dInterface&)) & LabelledFigure::draw, reference_internal);
    labelled_figure_class.def("draw", [](LabelledFigure& fig, const LabelledRealBox& box) -> LabelledFigure& {
        LabelledDrawableWrapper<RealBox> wrapper(box);
        return fig.draw(wrapper); }, reference_internal);
    labelled_figure_class.def("clear", &LabelledFigure::clear, reference_internal);
    labelled_figure_class.def("set_animated", &LabelledFigure::set_animated, reference_internal);
    labelled_figure_class.def("write", (Void (LabelledFigure::*)(const Char*) const) & LabelledFigure::write);
    labelled_figure_class.def("write", (Void (LabelledFigure::*)(const Char*, Nat, Nat) const) & LabelledFigure::write);
}

void drawing_submodule(pybind11::module& module) {
    export_cli(module);
    export_labelled_graphics(module);
    export_drawer(module);
    export_drawer_manager(module);
    export_drawing_collections(module);
    extend_set_geometry_bindings(module);
    export_drawing_figure_adapters(module);
}
