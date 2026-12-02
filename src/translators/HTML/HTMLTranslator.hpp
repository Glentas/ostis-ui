
/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "AbstractUIModel.hpp"

namespace htmltranslator
{
class HTMLTranslator
{
public:
  static std::string GenerateHTML(
      std::unordered_map<UILinkType, std::vector<UILink>> && resolvedUILinks,
      std::vector<UIComponent> && resolvedUIComponents,
      std::string && name);

private:
  static std::unordered_map<std::string, std::vector<std::string>> BuildInterfaceAbstractTree(
      std::unordered_map<UILinkType, std::vector<UILink>> const & resolvedUILinks,
      std::vector<UIComponent> const & resolvedUIComponents);
  static UIComponent GenerateFakeRootComponent(std::vector<UIComponent> const & uiComponents);
  static std::string GenerateParams(
      UIComponent const & parentComponent,
      UIComponent const & rootComponent,
      std::unordered_map<UIParamType, std::string> const & params,
      std::string & text,
      std::string & actionID);
  static std::string GenerateHTMLComponent(
      std::string const & componentID,
      std::string const & parentID,
      std::string const & rootID,
      std::unordered_map<std::string, std::vector<std::string>> const & interfaceAbstractTree,
      std::unordered_map<std::string, UIComponent> const & uiComponentByID,
      std::unordered_map<std::string, std::string> & actionIDbyTriggerID);
  static std::string BuildHTML(
      std::unordered_map<std::string, std::vector<std::string>> && interfaceAbstractTree,
      std::vector<UIComponent> && uiComponents,
      std::unordered_map<UILinkType, std::vector<UILink>> && uiLinks,
      std::string && name);

private:
  constexpr inline static std::string_view className = "HTMLTranslator";
};

}  // namespace htmltranslator
