/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include "IFTranslator.hpp"

#include <sc-memory/sc_addr.hpp>
#include <sc-memory/sc_debug.hpp>
#include <sc-memory/sc_template.hpp>
#include <sc-memory/sc_type.hpp>
#include <sc-memory/utils/sc_logger.hpp>
#include <optional>
#include <sc-agents-common/utils/IteratorUtils.hpp>

#include "HTMLTagMapper.hpp"
#include "HTMLTranslator.hpp"
#include "IFParameterRetriever.hpp"
#include "IFTranslatorKeynodes.hpp"

using namespace htmltranslator;

namespace iftranslator
{
std::optional<ScAddr> IFTranslator::TranslateSCToHTML(ScAgentContext & context, ScAddr const & interfaceNode)
{
  if (!context.IsElement(interfaceNode))
  {
    auto const message = std::format(
        "{}: given '{},{}' interface node is invalid.",
        className,
        interfaceNode.GetRealAddr().seg,
        interfaceNode.GetRealAddr().offset);
    SC_LOG_ERROR(message);
    return std::nullopt;
  }

  auto answerHTMLLink = context.GenerateLink();
  try
  {
    auto uiComponents = GetUIComponents(context, interfaceNode);
    auto uiLinks = GetUILinks(context, uiComponents);
    auto mappedUIComponents = GetMappedUIComponents(context, uiComponents);
    auto resolvedUILinks = ResolveUILinks(context, uiLinks, mappedUIComponents);
    auto resolvedUIComponents = ResolveUIComponents(std::move(mappedUIComponents));

    auto html = HTMLTranslator::GenerateHTML(
        std::move(resolvedUILinks), std::move(resolvedUIComponents), GetUIName(context, interfaceNode));
    context.SetLinkContent(answerHTMLLink, html);
  }
  catch (std::exception const & e)
  {
    auto const message = std::format("{}: caught exception while generating interface: {}", className, e.what());
    SC_LOG_ERROR(message);
    return std::nullopt;
  }

  ScAddr arcAddr = context.GenerateConnector(ScType::ConstCommonArc, interfaceNode, answerHTMLLink);
  context.GenerateConnector(ScType::ConstPermPosArc, IFTranslatorKeynodes::nrel_html_representation, arcAddr);
  if (!context.IsElement(answerHTMLLink))
  {
    auto const message = std::format("{}: given result link is invalid.", className);
    SC_LOG_ERROR(message);
    return std::nullopt;
  }
  return answerHTMLLink;
}

std::string IFTranslator::GetUIName(ScAgentContext & context, ScAddr const & interfaceNode)
{
  std::string name;

  try
  {
    ScTemplate nodeTemplate;
    constexpr auto nodeAlias = "_node";
    nodeTemplate.Triple(nodeAlias, ScType::VarPermPosArc, interfaceNode);
    ScAddrUnorderedSet nodes;
    // collect component nodes
    context.SearchByTemplate(
        nodeTemplate,
        [&](ScTemplateSearchResultItem const & item)
        {
          ScAddr node;
          item.Get(nodeAlias, node);
          nodes.insert(std::move(node));
        });
    ScAddr nameNode;
    for (auto const & node : nodes)
    {
      bool isFound = false;
      ScTemplate nameNodeTemplate;
      nameNodeTemplate.Triple(IFTranslatorKeynodes::concept_ui_name, ScType::VarPermPosArc, node);
      context.SearchByTemplate(
          nameNodeTemplate,
          [&](ScTemplateSearchResultItem const & item)
          {
            isFound = true;
          });
      if (isFound)
      {
        nameNode = node;
        break;
      }
    }

    ScTemplate nameTemplate;
    constexpr auto nameAlias = "_name";
    nameTemplate.Quintuple(
        nameNode, ScType::VarCommonArc, nameAlias, ScType::VarPermPosArc, IFTranslatorKeynodes::nrel_ui_value);
    context.SearchByTemplate(
        nameTemplate,
        [&](ScTemplateSearchResultItem const & item)
        {
          ScAddr nameLink;
          item.Get(nameAlias, nameLink);
          context.GetLinkContent(nameLink, name);
        });
  }
  catch (std::exception const & e)
  {
    auto const message = std::format("{}: search by template failed: {}.", className, e.what());
    SC_LOG_ERROR(message);
  }

  return name;
}

ScAddrUnorderedSet IFTranslator::GetUIComponents(ScAgentContext & context, ScAddr const & interfaceNode)
{
  ScAddrUnorderedSet uniqueUIComponents;
  constexpr auto uiComponentAlias = "_ui_component";
  ScTemplate uiComponentTemplate;
  //
  // interfaceNode = = = = = => _ui_component
  //                ^
  //                |
  //
  //                |
  //
  //                |
  //
  //       nrel_ui_has_component
  //
  uiComponentTemplate.Quintuple(
      interfaceNode,
      ScType::VarCommonArc,
      uiComponentAlias,
      ScType::VarPermPosArc,
      IFTranslatorKeynodes::nrel_ui_has_component);

  try
  {
    // collect component nodes
    context.SearchByTemplate(
        uiComponentTemplate,
        [&](ScTemplateSearchResultItem const & item)
        {
          ScAddr uiComponent;
          item.Get(uiComponentAlias, uiComponent);
          uniqueUIComponents.insert(std::move(uiComponent));
        });
  }
  catch (std::exception const & e)
  {
    auto const message = std::format("{}: search by template failed: {}.", className, e.what());
    throw std::runtime_error(message);
  }

  return uniqueUIComponents;
}

std::unordered_map<UILinkType, std::vector<std::pair<ScAddr, ScAddr>>> IFTranslator::GetUILinks(
    ScAgentContext & context,
    ScAddrUnorderedSet const & uiComponents)
{
  std::unordered_map<UILinkType, std::vector<std::pair<ScAddr, ScAddr>>> uiLinks;
  auto const & uiLinkMap = HTMLTagMapper::GetUILinkTypeByKeynodeClass();
  for (auto const & source : uiComponents)
  {
    for (auto const & linkType : HTMLTagMapper::ALL_UI_LINK_TYPES)
    {
      constexpr auto targetAlias = "_target";
      ScTemplate uiLinkTemplate;
      //
      // source = = = = = => _target
      //             ^
      //             |
      //
      //             |
      //
      //             |
      //
      //      nrel_ui_contains
      //
      auto const linkAddr = context.SearchElementBySystemIdentifier(linkType);
      uiLinkTemplate.Quintuple(source, ScType::VarCommonArc, targetAlias, ScType::VarPermPosArc, linkAddr);
      try
      {
        // collect component nodes
        context.SearchByTemplate(
            uiLinkTemplate,
            [&](ScTemplateSearchResultItem const & item)
            {
              ScAddr target;
              item.Get(targetAlias, target);
              uiLinks[uiLinkMap.at(linkType)].emplace_back(source, std::move(target));
            });
      }
      catch (std::exception const & e)
      {
        auto const message = std::format("{}: search by template failed: {}.", className, e.what());
        throw std::runtime_error(message);
      }
    }
  }
  return uiLinks;
}

UIComponentType IFTranslator::ResolveUIComponentType(ScAgentContext & context, ScAddr const & uiComponent)
{
  constexpr auto uiComponentClassAlias = "_candidate";
  ScTemplate uiComponentTemplate;
  ScAddrUnorderedSet candidates;
  UIComponentType type;
  //
  // _ui_component_class - - - - - -> uiComponent
  //
  uiComponentTemplate.Triple(uiComponentClassAlias, ScType::VarPermPosArc, uiComponent);
  try
  {
    context.SearchByTemplate(
        uiComponentTemplate,
        [&](ScTemplateSearchResultItem const & item)
        {
          ScAddr candidate;
          item.Get(uiComponentClassAlias, candidate);
          candidates.emplace(std::move(candidate));
        });
  }
  catch (std::exception const & e)
  {
    auto const message = std::format("{}: search by template failed: {}.", className, e.what());
    throw std::runtime_error(message);
  }

  for (auto const & candidate : candidates)
  {
    bool gotItem = false;
    ScTemplate filter;
    filter.Quintuple(
        candidate, ScType::VarCommonArc, "_unused", ScType::VarPermPosArc, IFTranslatorKeynodes::nrel_ui_value);
    try
    {
      context.SearchByTemplate(
          filter,
          [&](ScTemplateSearchResultItem const & item)
          {
            gotItem = true;
          });
      if (!gotItem)
      {
        auto const identificator = context.GetElementSystemIdentifier(candidate);
        type = HTMLTagMapper::GetUIComponentTypeByKeynodeHash().at(identificator);
        break;
      }
    }
    catch (std::exception const & e)
    {
      auto const message = std::format("{}: search by template failed: {}.", className, e.what());
      throw std::runtime_error(message);
    }
  }
  return type;
}

std::vector<std::pair<ScAddr, UIComponent>> IFTranslator::GetMappedUIComponents(
    ScAgentContext & context,
    ScAddrUnorderedSet const & uiComponents)
{
  std::vector<std::pair<ScAddr, UIComponent>> resolvedUIComponents;

  for (auto const & uiComponent : uiComponents)
  {
    auto type = ResolveUIComponentType(context, uiComponent);
    auto params = IFParameterRetriever::GetUIComponentParams(context, uiComponent);
    constexpr auto uiComponentClassAlias = "_ui_component_class", uiComponentIDAlias = "_ui_component_id";
    ScTemplate uiComponentTemplate;
    //
    // uiComponent = = = = = => _ui_component_id
    //                  ^
    //                  |
    //
    //                  |
    //
    //                  |
    //
    //             nrel_ui_id
    //
    uiComponentTemplate.Quintuple(
        uiComponent, ScType::VarCommonArc, uiComponentIDAlias, ScType::VarPermPosArc, IFTranslatorKeynodes::nrel_ui_id);
    try
    {
      context.SearchByTemplate(
          uiComponentTemplate,
          [&](ScTemplateSearchResultItem const & item)
          {
            ScAddr uiComponentID;
            item.Get(uiComponentIDAlias, uiComponentID);
            std::string idValue;
            context.GetLinkContent(uiComponentID, idValue);
            auto component = UIComponent(idValue, type, std::move(params));
            resolvedUIComponents.emplace_back(uiComponent, std::move(component));
          });
    }
    catch (std::exception const & e)
    {
      auto const message = std::format("{}: search by template failed: {}.", className, e.what());
      throw std::runtime_error(message);
    }
  }
  return resolvedUIComponents;
}

std::unordered_map<UILinkType, std::vector<UILink>> IFTranslator::ResolveUILinks(
    ScAgentContext & context,
    std::unordered_map<UILinkType, std::vector<std::pair<ScAddr, ScAddr>>> const & uiLinks,
    std::vector<std::pair<ScAddr, UIComponent>> const & mappedUIComponents)
{
  std::unordered_map<UILinkType, std::vector<UILink>> resolvedUILinks;
  auto getID = [&](ScAddr const & node)
  {
    auto searcher = [&](std::pair<ScAddr, UIComponent> const & p)
    {
      if (p.first == node)
      {
        return true;
      }
      return false;
    };
    auto res_it = std::find_if(mappedUIComponents.cbegin(), mappedUIComponents.cend(), searcher);
    if (res_it == mappedUIComponents.cend())
    {
      auto const message = std::format("{}: link's corresponding node is not found.", className);
      throw std::runtime_error(message);
    }
    return res_it->second.ID;
  };
  for (auto const & [type, links] : uiLinks)
  {
    for (auto const & l : links)
    {
      UILink uiLink;
      uiLink.Source = getID(l.first);
      uiLink.Target = getID(l.second);
      resolvedUILinks[type].emplace_back(std::move(uiLink));
    }
  }
  return resolvedUILinks;
}

std::vector<UIComponent> IFTranslator::ResolveUIComponents(
    std::vector<std::pair<ScAddr, UIComponent>> && mappedUIComponents)
{
  std::vector<UIComponent> resolvedUIComponents;
  resolvedUIComponents.resize(mappedUIComponents.size());
  std::transform(
      mappedUIComponents.begin(),
      mappedUIComponents.end(),
      resolvedUIComponents.begin(),
      [](std::pair<ScAddr, UIComponent> const & p)
      {
        return p.second;
      });
  return resolvedUIComponents;
}
}  // namespace iftranslator