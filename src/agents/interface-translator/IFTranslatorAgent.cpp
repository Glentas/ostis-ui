/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

/*
Purpose: transform sc-model of the UI to a state that's translatable to HTML
and launch the process of getting the full HTML component tree
1. Traverse through the model: create relations from sc-nodes of components to
their respective templates 1.1 Use rules to check which templates should be used
for a respective component class 1.2 generate a relation
2. Generate the variables needed for the templates
    2.1 Check specs of the template: required variables, optional variables
    2.2 Generate variable map for the templates (lazy evaluation: <name, sc-link
| sc-action | sc-template>) 2.2.1 OPTION 1: Template spec will define
sc-templates /sc-actions to get the value of the variables 2.2.1.1 Run a search
/ run agent against each required variable, add it to the map, oportunistically
complete with optional variables 2.2.1 OPTION 2: (slow but extensible) We could
check each parameter that the component has 2.2.1.1 does the parameter have an
html translation rule? we should know how can it be integrated into the
component template 2.2.1.2 each parameter that has an html template gets
inserted into a variable map 2.3 We'll get a tree of templates that depend on
each other (something like an execution plan for the templater) root template ->
variable <name, (sc-template | sc-action) -> nested template -> variable <name,
(...)>  >
3. Run template evaluation agent for the root of the tree
*/

#include <sc-memory/sc_action.hpp>
#include <sc-memory/sc_event.hpp>
#include <sc-memory/sc_result.hpp>
#include <sc-memory/sc_structure.hpp>

#include "IFTranslator.hpp"
#include "IFTranslatorKeynodes.hpp"

#include "IFTranslatorAgent.hpp"

using namespace utils;

namespace iftranslator
{
ScResult IFTranslatorAgent::DoProgram(ScActionInitiatedEvent const & event, ScAction & action)
{
  auto const [interfaceNode] = action.GetArguments<1>();

  if (!interfaceNode.IsValid())
  {
    SC_LOG_ERROR("Given UI element is invalid");
    return action.FinishUnsuccessfully();
  }

  // Returns ScLink with html representation of given UI component
  auto answer = IFTranslator::TranslateSCToHTML(m_context, interfaceNode);
  if (!answer)
  {
    SC_LOG_ERROR("Translation was unsuccessful");
    return action.FinishUnsuccessfully();
  }
  auto answerHTMLLink = *answer;
  // Create agent answer and finish agent work
  ScStructure structAddr = m_context.GenerateStructure();
  structAddr << answerHTMLLink;
  action.SetResult(structAddr);
  return action.FinishSuccessfully();
}

ScAddr IFTranslatorAgent::GetActionClass() const
{
  return IFTranslatorKeynodes::action_translate_sc_to_html;
}

}  // namespace iftranslator
