/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#pragma once

#include <sc-memory/sc_keynodes.hpp>
#include <sc-memory/sc_type.hpp>

namespace colorerModule
{
class ColorerKeynodes : public ScKeynodes
{
public:
  static inline ScKeynode const action_change_color_by_id{"action_change_color_by_id", ScType::ConstNodeClass};
};

}  // namespace colorerModule
