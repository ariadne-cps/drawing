/***************************************************************************
 *            drawing/labelled_set.hpp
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

/** @file drawing/labelled_set.hpp
 *  @brief Drawing adapters for Euclidean sets with named coordinates.
 */

#ifndef ARIADNE_DRAWING_LABELLED_SET_HPP
#define ARIADNE_DRAWING_LABELLED_SET_HPP

#include "drawing/geometry_draw.hpp"
#include "drawing/labelled_graphics_interface.hpp"
#include "drawing/list_set_draw.hpp"
#include "drawing/point_draw.hpp"
#include "labelled/labelled_set.hpp"
#include "rendering/geometry2d.hpp"

namespace Ariadne {

template<class S>
class LabelledDrawableWrapper : public LabelledDrawable2dInterface {
    LabelledSet<S> _lset;

  public:
    /** @brief Construct a LabelledDrawableWrapper instance. */
    LabelledDrawableWrapper(LabelledSet<S> lset) : _lset(lset) {}
    /** @brief Create a copy of the labelled drawable. */
    LabelledDrawableWrapper<S>* labelled_clone() const override { return new LabelledDrawableWrapper<S>(*this); }
    /** @brief Render the object in the selected coordinate system. */
    Void draw(CanvasInterface& cnvs, const Variables2d& vars) const override {
        Projection2d prj(this->_lset.euclidean_set().dimension(),
                         this->_lset.space()[vars.x()], this->_lset.space()[vars.y()]);
        Ariadne::draw(cnvs, prj, this->_lset.euclidean_set());
    }
};

} // namespace Ariadne

#endif
