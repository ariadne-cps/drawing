/***************************************************************************
 *            src/drawer.cpp
 *
 *  Copyright  2011-20  Pieter Collins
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

/** @file src/drawer.cpp
 *  @brief Implement drawer.
 */

#include "drawing/drawer.hpp"

#include <array>
#include <cmath>

#include "drawing/box_draw.hpp"
#include "drawing/geometry_draw.hpp"
#include "function/functional.hpp"
#include "rendering/rendering_interface.hpp"
#include "set/affine_set.hpp"
#include "set/function_set.hpp"
#include "utility/macros.hpp"

namespace Ariadne {

Void box_draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set);
Void affine_draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set, Nat splittings_remaining,
                 const std::vector<CertifiedSupportHalfplane2d>& cuts = {});

OutputStream& BoxDrawer::_write(OutputStream& os) const {
    return os << "BoxDrawer()";
}
OutputStream& AffineDrawer::_write(OutputStream& os) const {
    return os << "AffineDrawer(splittings=" << this->_splittings << ")";
}

Void BoxDrawer::draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set) const {
    box_draw(cnvs, proj, set);
}

Void AffineDrawer::draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set) const {
    affine_draw(cnvs, proj, set, this->_splittings);
}

Void BoxDrawer::draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set,
                     const std::vector<CertifiedSupportHalfplane2d>& cuts) const {
    if (cuts.empty()) {
        this->draw(cnvs, proj, set);
        return;
    }

    const auto box = apply(set.function(), set.domain());
    // An empty interval may have infinite endpoints in reverse order.
    if (definitely(box.is_empty())) {
        return;
    }

    const auto& x = box[proj.x_coordinate()];
    const auto& y = box[proj.y_coordinate()];
    const std::array<double, 4> bounds{x.lower_bound().raw().get_d(), x.upper_bound().raw().get_d(),
                                       y.lower_bound().raw().get_d(), y.upper_bound().raw().get_d()};
    for (double bound: bounds) {
        if (!std::isfinite(bound)) {
            this->draw(cnvs, proj, set);
            return;
        }
    }
    draw_projected_polygon(cnvs, certified_support_polygon_2d(bounds, cuts));
}

Void AffineDrawer::draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set,
                        const std::vector<CertifiedSupportHalfplane2d>& cuts) const {
    affine_draw(cnvs, proj, set, this->_splittings, cuts);
}

Void box_draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set) {
    const auto box = apply(set.function(), set.domain());
    if (!definitely(box.is_empty())) {
        Ariadne::draw(cnvs, proj, cast_exact_box(box));
    }
}

Void affine_draw(CanvasInterface& cnvs, const Projection2d& proj, const ValidatedConstrainedImageSet& set, Nat splittings_remaining,
                 const std::vector<CertifiedSupportHalfplane2d>& cuts) {
    if (splittings_remaining == 0) {
        Ariadne::draw(cnvs, proj, set.affine_over_approximation(), cuts);
    } else {
        Pair<ValidatedConstrainedImageSet, ValidatedConstrainedImageSet> split = set.split();
        affine_draw(cnvs, proj, split.first, splittings_remaining - 1u, cuts);
        affine_draw(cnvs, proj, split.second, splittings_remaining - 1u, cuts);
    }
}

} // namespace Ariadne

