/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include <cstddef>
#include <cstdlib>
#include <ctime>
#include <string>

#include <sc-memory/sc_action.hpp>
#include <sc-memory/sc_addr.hpp>
#include <sc-memory/sc_event.hpp>
#include <sc-memory/sc_result.hpp>
#include <sc-memory/sc_structure.hpp>
#include <sc-memory/sc_template.hpp>
#include <sc-memory/utils/sc_logger.hpp>

#include "ColorerKeynodes.hpp"
#include "ColorerAgent.hpp"

using namespace utils;

namespace
{
std::string get_color()
{
  std::string values = "0123456789abcdef";
  std::string color = "#";
  std::srand(std::time(nullptr));
  for (size_t i = 0; i < 6; ++i)
  {
    color += values[rand() % values.size()];
  }
  std::cout << color << "\n";
  return color;
}
}  // namespace

namespace colorerModule
{
ScResult ColorerAgent::DoProgram(ScActionInitiatedEvent const & event, ScAction & action)
{
  auto const [input_link] = action.GetArguments<1>();
  if (!input_link.IsValid())
  {
    SC_LOG_ERROR("Argument rrel_1 (input link) is invalid.");
    return action.FinishUnsuccessfully();
  }

  std::string content;
  if (!m_context.GetLinkContent(input_link, content))
  {
    SC_LOG_ERROR("Failed to read content of rrel_1 link.");
    return action.FinishUnsuccessfully();
  }

  auto id = *m_context.SearchLinksByContent(content).begin();

  auto const component_alias = "_component";
  ScAddr comp;
  ScTemplate t1;
  auto id_relation = m_context.SearchElementBySystemIdentifier("nrel_ui_id");
  t1.Triple(component_alias, ScType::VarCommonArc, id);
  m_context.SearchByTemplateInterruptibly(
      t1,
      [&](ScTemplateSearchResultItem const & item)
      {
        item.Get(component_alias, comp);
        return ScTemplateSearchRequest::STOP;
      });
  auto const node_alias = "_node";
  ScAddrSet nodes;
  ScTemplate t2;
  t2.Triple(node_alias, ScType::VarPermPosArc, comp);
  m_context.SearchByTemplate(
      t2,
      [&](ScTemplateSearchResultItem const & item)
      {
        ScAddr node;
        item.Get(node_alias, node);
        nodes.emplace(std::move(node));
      });

  ScAddr color_node;
  bool got_item = false;
  for (auto const & e : nodes)
  {
    ScTemplate t3;
    auto bg_color_class = m_context.SearchElementBySystemIdentifier("concept_ui_background_color");
    t3.Triple(bg_color_class, ScType::VarPermPosArc, e);
    m_context.SearchByTemplate(
        t3,
        [&](ScTemplateSearchResultItem const & item)
        {
          color_node = e;
          got_item = true;
        });
    if (got_item)
    {
      break;
    }
  }

  auto const link_alias = "_link";
  auto value_relation = m_context.SearchElementBySystemIdentifier("nrel_ui_value");
  ScAddr link;
  ScTemplate t4;
  t4.Quintuple(color_node, ScType::VarCommonArc, link_alias, ScType::VarPermPosArc, value_relation);
  m_context.SearchByTemplate(
      t4,
      [&](ScTemplateSearchResultItem const & item)
      {
        item.Get(link_alias, link);
      });
  m_context.SetLinkContent(link, get_color());
  return action.FinishSuccessfully();
}

ScAddr ColorerAgent::GetActionClass() const
{
  return ColorerKeynodes::action_change_color_by_id;
}

}  // namespace colorerModule
