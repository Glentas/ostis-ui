/*
 * This source file is part of an OSTIS project. For the latest info, see
 * http://ostis.net Distributed under the MIT License (See accompanying file
 * COPYING.MIT or copy at http://opensource.org/licenses/MIT)
 */

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>

#include <sc-memory/sc_agent.hpp>
#include <sc-memory/test/sc_test.hpp>
#include <sc-memory/utils/sc_logger.hpp>
#include <sc-agents-common/utils/IteratorUtils.hpp>
#include <sc-builder/scs_loader.hpp>

#include "IFTranslatorAgent.hpp"
#include "IFTranslatorKeynodes.hpp"
#include <string>

namespace fs = std::filesystem;

using namespace iftranslator;

namespace
{
class Timer
{
  using Time = std::chrono::steady_clock::time_point;
  using SteadyClock = std::chrono::steady_clock;

public:
  Timer()
    : start(SteadyClock::now())
  {
  }

  ~Timer() {}

  Timer(Timer const &) = delete;
  Timer & operator=(Timer const &) = delete;
  Timer(Timer &&) = delete;
  Timer & operator=(Timer &&) = delete;

  size_t elapsed() const noexcept
  {
    return std::chrono::duration_cast<std::chrono::milliseconds>(SteadyClock::now() - start).count();
  }

private:
  Time start;
  static constexpr inline std::string class_name = "Timer";
};

}  // namespace

namespace htmlTranslatorAgentTest
{
using HTMLTranslatorAgentTest = ScMemoryTest;
ScsLoader loader;
auto const rootPath = fs::path(__FILE__).parent_path().parent_path();
auto const kbFolder = "kb";
auto const generatedFolder = "generated";
auto const examplesFolder = "examples";

void loadKB(ScAgentContext & context, ScsLoader & loader, fs::path const & kbPath)
{
  for (auto const & entry : fs::recursive_directory_iterator(kbPath, fs::directory_options::skip_permission_denied))
  {
    if (fs::is_regular_file(entry.path()) && entry.path().extension() == ".scs")
    {
      SC_LOG(utils::ScLogLevel::Info, std::format("Found KB entry: {}", entry.path().generic_string()));
      loader.loadScsFile(context, entry.path());
    }
  }
}

void TestHTMLTranslatorAgent(ScAgentContext & context, fs::path const & path)
{
  Timer t;

  context.SubscribeAgent<IFTranslatorAgent>();

  // Call the agent, get and validate result
  ScAddr actionNode = context.SearchElementBySystemIdentifier(path.stem());
  EXPECT_TRUE(context.IsElement(actionNode));

  ScAction action = context.GenerateAction(IFTranslatorKeynodes::action_translate_sc_to_html);
  action.SetArguments(actionNode);
  action.InitiateAndWait();

  ScStructure result = action.GetResult();
  EXPECT_TRUE(context.IsElement(result));

  ScAddr resultLink = utils::IteratorUtils::getAnyFromSet(&context, result);
  EXPECT_TRUE(context.IsElement(resultLink));

  std::string resultLinkContent;
  context.GetLinkContent(resultLink, resultLinkContent);
  EXPECT_NE(resultLinkContent, "");

  {
    fs::create_directories(rootPath / generatedFolder);
    auto htmlPath = rootPath / generatedFolder / (path.stem().string() + ".html");
    std::ofstream os(htmlPath);
    os << resultLinkContent;
  }

  context.UnsubscribeAgent<IFTranslatorAgent>();
  SC_LOG(utils::ScLogLevel::Warning, "Generation took n=" + std::to_string(t.elapsed()) + "ms");
}

TEST_F(HTMLTranslatorAgentTest, TranslateUi)
{
  loadKB(*m_ctx, loader, rootPath / kbFolder);
  SC_LOG(utils::ScLogLevel::Info, "Loaded test KB");

  for (auto const & entry :
       fs::recursive_directory_iterator(rootPath / examplesFolder, fs::directory_options::skip_permission_denied))
  {
    if (fs::is_regular_file(entry.path()) && entry.path().extension() == ".scs")
    {
      SC_LOG(utils::ScLogLevel::Info, std::format("Found test entry: {}", entry.path().generic_string()));
      Timer t;
      loader.loadScsFile(*m_ctx, entry.path());
      SC_LOG(utils::ScLogLevel::Warning, "Loading took n=" + std::to_string(t.elapsed()) + "ms");
      TestHTMLTranslatorAgent(*m_ctx, entry.path());
    }
  }
}

}  // namespace htmlTranslatorAgentTest
