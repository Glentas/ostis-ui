/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include "IFParameterRetriever.hpp"

#include "AbstractUIModel.hpp"
#include "HTMLTagMapper.hpp"

#include <format>
#include <string>
#include <unordered_map>

#include <sc-agents-common/utils/IteratorUtils.hpp>
#include <sc-memory/sc_addr.hpp>
#include <sc-memory/sc_keynodes.hpp>
#include <sc-memory/sc_template.hpp>
#include <sc-memory/sc_type.hpp>

#include "IFTranslatorKeynodes.hpp"

using namespace utils;
using namespace htmltranslator;

namespace iftranslator {

std::unordered_map<UIParamType, std::string>
IFParameterRetriever::GetUIComponentParams(ScAgentContext &context,
                                         ScAddr const &uiComponent) {
  std::unordered_map<UIParamType, std::string> params;

  auto const rawUIParams = GetUIComponentRawParams(context, uiComponent);

  auto constexpr uiComponentParamLinkAlias = "_ui_param_link";
  auto constexpr uiComponentParamClassAlias = "_ui_param_class";

  for (auto const &uiParam : rawUIParams) {
    ScTemplate componentParamTemplate;
    //
    // uiParamClass - - - - - -> uiParam
    //
    componentParamTemplate.Triple(uiComponentParamClassAlias,
                                  ScType::VarPermPosArc, uiParam);

    //
    // uiParam = = = = = => _param_content_link
    //                ^
    //                |
    //
    //                |
    //
    //                |
    //
    //          nrel_ui_value
    //
    componentParamTemplate.Quintuple(
        uiParam, ScType::VarCommonArc, uiComponentParamLinkAlias,
        ScType::VarPermPosArc, IFTranslatorKeynodes::nrel_ui_value);

    try {
      context.SearchByTemplateInterruptibly(
          componentParamTemplate, [&](ScTemplateSearchResultItem const &item) {
            ScAddr uiParamValue;
            ScAddr uiParamType;
            item.Get(uiComponentParamLinkAlias, uiParamValue);
            item.Get(uiComponentParamClassAlias, uiParamType);
            const auto identificator =
                context.GetElementSystemIdentifier(uiParamType);
            auto type =
                HTMLTagMapper::GetUIParamTypeByKeynodeHash().at(identificator);
            std::string value;
            context.GetLinkContent(uiParamValue, value);
            params.emplace(type, std::move(value));
            return ScTemplateSearchRequest::STOP;
          });
    } catch (std::exception const &e) {
      auto const message = std::format("{}: search by template failed: {}.",
                                       className, e.what());
      SC_LOG_ERROR(message);
      throw std::runtime_error(message);
    }
  }
  return params;
}

ScAddrUnorderedSet
IFParameterRetriever::GetUIComponentRawParams(ScAgentContext &context,
                                            ScAddr const &uiComponent) {
  ScAddrUnorderedSet rawUIParams;

  ScTemplate rawUIParamTemplate;
  auto constexpr uiParamAlias = "_ui_param";

  //
  // uiParam - - - - - -> uiComponent
  //
  rawUIParamTemplate.Triple(uiParamAlias, ScType::VarPermPosArc, uiComponent);

  //
  // uiParam = = = = = => _param_content_link
  //                ^
  //                |
  //
  //                |
  //
  //                |
  //
  //          nrel_ui_value
  //
  rawUIParamTemplate.Quintuple(uiParamAlias, ScType::VarCommonArc,
                               ScType::VarNodeLink, ScType::VarPermPosArc,
                               IFTranslatorKeynodes::nrel_ui_value);

  try {
    context.SearchByTemplate(rawUIParamTemplate,
                             [&](ScTemplateSearchResultItem const &item) {
                               ScAddr uiParam;
                               item.Get(uiParamAlias, uiParam);
                               rawUIParams.insert(std::move(uiParam));
                             });
  } catch (std::exception const &e) {
    auto const message =
        std::format("{}: search by template failed: {}.", className, e.what());
    SC_LOG_ERROR(message);
    throw std::runtime_error(message);
  }
  return rawUIParams;
}
} // namespace iftranslator