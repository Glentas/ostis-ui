/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include "IFTranslatorAgent.hpp"

#include "IFTranslatorModule.hpp"

using namespace iftranslator;

SC_MODULE_REGISTER(IFTranslatorModule)->Agent<IFTranslatorAgent>();
