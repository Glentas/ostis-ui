/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include "HTMLTranslator.hpp"

#include <algorithm>
#include <cstddef>
#include <exception>
#include <format>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "AbstractUIModel.hpp"
#include "HTMLTagMapper.hpp"

namespace htmltranslator
{

std::string HTMLTranslator::GenerateHTML(
    std::unordered_map<UILinkType, std::vector<UILink>> && resolvedUILinks,
    std::vector<UIComponent> && resolvedUIComponents,
    std::string && name)
{
  auto interfaceAbstractTree = BuildInterfaceAbstractTree(resolvedUILinks, resolvedUIComponents);
  auto html = BuildHTML(
      std::move(interfaceAbstractTree), std::move(resolvedUIComponents), std::move(resolvedUILinks), std::move(name));
  return html;
}

std::unordered_map<std::string, std::vector<std::string>> HTMLTranslator::BuildInterfaceAbstractTree(
    std::unordered_map<UILinkType, std::vector<UILink>> const & resolvedUILinks,
    std::vector<UIComponent> const & resolvedUIComponents)
{
  std::unordered_map<std::string, std::vector<std::string>> interfaceAbstractTree;
  auto const & containLinks_it = resolvedUILinks.find(UILinkType::Contains);
  if (containLinks_it != resolvedUILinks.cend())
    for (auto const & uiLink : containLinks_it->second)
    {
      interfaceAbstractTree[uiLink.Source].push_back(uiLink.Target);
    }
  return interfaceAbstractTree;
}

UIComponent HTMLTranslator::GenerateFakeRootComponent(std::vector<UIComponent> const & uiComponents)
{
  UIComponent fakeRoot;
  fakeRoot.ID = "fake_root";
  fakeRoot.Type = UIComponentType::Spacer;
  std::unordered_map<UIParamType, std::string> params{
      {UIParamType::X, "0"}, {UIParamType::Y, "0"}, {UIParamType::Width, "800"}, {UIParamType::Height, "450"}};

  size_t maxWidth = 0, maxHeight = 0, minX = 0, minY = 0;
  bool firstRun = true;
  for (auto const & uiComponent : uiComponents)
  {
    auto x_it = uiComponent.Params.find(UIParamType::X);
    auto y_it = uiComponent.Params.find(UIParamType::Y);
    auto width_it = uiComponent.Params.find(UIParamType::Width);
    auto height_it = uiComponent.Params.find(UIParamType::Height);
    auto margin_it = uiComponent.Params.find(UIParamType::Margin);
    if (x_it == uiComponent.Params.cend() || y_it == uiComponent.Params.cend() || width_it == uiComponent.Params.cend()
        || height_it == uiComponent.Params.cend())
    {
      auto const message =
          std::format("{}: component {} does not have X, Y, Width or Height attribute.", className, uiComponent.ID);
      throw std::runtime_error(message);
    }
    try
    {
      auto margin = 0ul;
      if (margin_it != uiComponent.Params.cend())
      {
        margin = std::stoul(margin_it->second);
      }
      auto x = std::stoul(x_it->second);
      auto y = std::stoul(y_it->second);
      auto width = std::stoul(width_it->second);
      auto height = std::stoul(height_it->second);
      if (firstRun)
      {
        firstRun = false;
        minX = x;
        minY = y;
      }
      minX = std::min(minX, x);
      minY = std::min(minY, y);
      maxWidth = std::max(maxWidth, x + width + margin);
      maxHeight = std::max(maxHeight, y + height + margin);
    }
    catch (std::exception const & e)
    {
      auto const message =
          std::format("{}: component {} has X, Y, Width or Height with invalid value.", className, uiComponent.ID);
      throw std::runtime_error(message);
    }
  }
  params[UIParamType::X] = std::to_string(minX);
  params[UIParamType::Y] = std::to_string(minY);
  params[UIParamType::Width] = std::to_string(maxWidth - minX);
  params[UIParamType::Height] = std::to_string(maxHeight - minY);
  fakeRoot.Params = std::move(params);
  return fakeRoot;
}

std::string HTMLTranslator::GenerateParams(
    UIComponent const & parentComponent,
    UIComponent const & rootComponent,
    std::unordered_map<UIParamType, std::string> const & params,
    std::string & text,
    std::string & actionID)
{
  std::string generatedParams;
  for (auto const & [type, value] : params)
  {
    if (type == UIParamType::TextValue)
    {
      text = value;
      continue;
    }
    if (type == UIParamType::ActionId)
    {
      actionID = value;
      continue;
    }
    auto processedValue = value;
    if (type == UIParamType::Visible)
    {
      processedValue = (value == "true") ? "visible" : "hidden";
    }
    if ((type == UIParamType::MaxWidth || type == UIParamType::MaxHeight) && value == "0")
    {
      processedValue = "none";
    }
    if (type == UIParamType::BorderWidth || type == UIParamType::CornerRadius)
    {
      processedValue += "px";
    }
    if (type == UIParamType::X)
    {
      std::string suffix = "cqw";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Width));
      auto parentV = std::stod(parentComponent.Params.at(UIParamType::X));
      auto currentV = std::stod(value);
      auto newV = 100.0 * (currentV - parentV) / maxV;
      processedValue = std::to_string(newV) + suffix;
    }
    switch (type)
    {
    case UIParamType::Width:
    {
      std::string suffix = "cqw";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Width));
      auto currentV = std::stod(value);
      auto newV = 100.0 * currentV / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    case UIParamType::Y:
    {
      std::string suffix = "cqh";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Height));
      auto parentV = std::stod(parentComponent.Params.at(UIParamType::Y));
      auto currentV = std::stod(value);
      auto newV = 100.0 * (currentV - parentV) / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    case UIParamType::Height:
    {
      std::string suffix = "cqh";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Height));
      auto currentV = std::stod(value);
      auto newV = 100.0 * currentV / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    case UIParamType::FontSize:
    {
      std::string suffix = "cqmin";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Width))
                  + std::stod(rootComponent.Params.at(UIParamType::Height));
      auto currentV = 2.0 * std::stod(value);
      auto newV = 100.0 * currentV / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    case UIParamType::Margin:
    {
      std::string suffix = "cqmin";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Width))
                  + std::stod(rootComponent.Params.at(UIParamType::Height));
      auto currentV = std::stod(value);
      auto newV = 100.0 * currentV / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    case UIParamType::Padding:
    {
      std::string suffix = "cqmin";
      auto maxV = std::stod(rootComponent.Params.at(UIParamType::Width))
                  + std::stod(rootComponent.Params.at(UIParamType::Height));
      auto currentV = std::stod(value);
      auto newV = 100.0 * currentV / maxV;
      processedValue = std::to_string(newV) + suffix;
      break;
    }
    default:
    {
      break;
    }
    }
    auto paramTemplateIT = HTMLTagMapper::HTMLTemplateByUIParamType.find(type);

    if (paramTemplateIT != HTMLTagMapper::HTMLTemplateByUIParamType.cend())
    {
      generatedParams += "    " + std::vformat(paramTemplateIT->second, std::make_format_args(processedValue)) + "\n";
      continue;
    }
  }
  return generatedParams;
}

std::string HTMLTranslator::GenerateHTMLComponent(
    std::string const & componentID,
    std::string const & parentID,
    std::string const & rootID,
    std::unordered_map<std::string, std::vector<std::string>> const & interfaceAbstractTree,
    std::unordered_map<std::string, UIComponent> const & uiComponentByID,
    std::unordered_map<std::string, std::string> & actionIDbyTriggerID)
{
  std::string placeholder, text, actionID = "";
  auto const & children_it = interfaceAbstractTree.find(componentID);
  if (children_it != interfaceAbstractTree.cend())
  {
    for (auto const & childID : children_it->second)
    {
      auto childHTML = GenerateHTMLComponent(
          childID, componentID, rootID, interfaceAbstractTree, uiComponentByID, actionIDbyTriggerID);
      if (uiComponentByID.at(componentID).Type == UIComponentType::Select)
      {
        placeholder += HTMLTagMapper::WrapOptionComponent(
            childID, uiComponentByID.at(componentID).Params.at(UIParamType::ActionId), childHTML);
      }
      else
      {
        placeholder += childHTML;
      }
    }
  }
  auto component = uiComponentByID.at(componentID);
  auto componentTemplate = HTMLTagMapper::HTMLTemplateByUIComponentType.at(component.Type);
  auto params =
      GenerateParams(uiComponentByID.at(parentID), uiComponentByID.at(rootID), component.Params, text, actionID);
  if ((uiComponentByID.at(componentID).Type == UIComponentType::Button
       || uiComponentByID.at(componentID).Type == UIComponentType::Select
       || uiComponentByID.at(componentID).Type == UIComponentType::MenuItem)
      && !actionID.empty())
  {
    actionIDbyTriggerID.try_emplace(componentID, actionID);
  }
  placeholder += text;
  return std::vformat(componentTemplate, std::make_format_args(componentID, params, placeholder));
}

std::string HTMLTranslator::BuildHTML(
    std::unordered_map<std::string, std::vector<std::string>> && interfaceAbstractTree,
    std::vector<UIComponent> && uiComponents,
    std::unordered_map<UILinkType, std::vector<UILink>> && uiLinks,
    std::string && name)
{
  std::string result;
  std::unordered_set<std::string> rootComponents;
  std::unordered_map<std::string, UIComponent> uiComponentByID;
  std::unordered_map<std::string, std::string> actionIDbyTriggerID;
  std::string listener = HTMLTagMapper::AddListenerScript(uiComponents);
  auto fakeRoot = GenerateFakeRootComponent(uiComponents);
  uiComponentByID.emplace(fakeRoot.ID, fakeRoot);
  auto const & containLinks_it = uiLinks.find(UILinkType::Contains);
  auto const & inputLinks_it = uiLinks.find(UILinkType::Inputs);
  auto const & outputLinks_it = uiLinks.find(UILinkType::Outputs);

  if (containLinks_it != uiLinks.cend())
  {
    for (auto & uiComponent : uiComponents)
    {
      bool isRoot = true;
      for (auto const & uiLink : containLinks_it->second)
      {
        if (uiLink.Target == uiComponent.ID)
        {
          isRoot = false;
          break;
        }
      }
      if (isRoot)
      {
        rootComponents.insert(uiComponent.ID);
      }
    }
  }

  if (rootComponents.empty())
  {
    for (auto const & uiComponent : uiComponents)
    {
      rootComponents.insert(uiComponent.ID);
    }
  }

  for (auto & uiComponent : uiComponents)
  {
    auto ID = uiComponent.ID;
    uiComponentByID.emplace(std::move(ID), std::move(uiComponent));
  }

  if (rootComponents.empty())
  {
    auto const message = std::format("{}: no root components of interface were found.", className);
    throw std::runtime_error(message);
  }

  for (auto const & rootComponent : rootComponents)
  {
    result += GenerateHTMLComponent(
        rootComponent, fakeRoot.ID, fakeRoot.ID, interfaceAbstractTree, uiComponentByID, actionIDbyTriggerID);
  }

  for (auto const & [triggerID, actionID] : actionIDbyTriggerID)
  {
    std::string inputID = "";
    std::unordered_set<std::string> outputIDs;
    if (inputLinks_it != uiLinks.cend())
      for (auto const & in : inputLinks_it->second)
      {
        if (in.Source == triggerID)
        {
          inputID = in.Target;
          break;
        }
      }
    if (outputLinks_it != uiLinks.cend())
      for (auto const & out : outputLinks_it->second)
      {
        if (out.Source == triggerID)
        {
          outputIDs.insert(out.Target);
        }
      }
    if (!outputIDs.empty())
    {
      for (auto const & outputID : outputIDs)
      {
        result += "\n" + HTMLTagMapper::AddAgentScript(triggerID, actionID, inputID, outputID);
      }
    }
    else
    {
      result += "\n" + HTMLTagMapper::AddAgentScript(triggerID, actionID, inputID);
    }
  }
  result += listener;

  return HTMLTagMapper::GetFullHTML(result, name);
}
}  // namespace htmltranslator