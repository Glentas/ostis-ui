project(ostis-ui-html-translator)

set(HTML_TRANSLATOR_SOURCES
	"HTMLTranslatorModule.cpp"
	"agents/HTMLTranslatorAgent.cpp"
    "html-translator/HTMLTranslator.cpp"
    "utils/ParameterRetriever.cpp"
    "utils/HTMLTagMapper.cpp"
)

set(HTML_TRANSLATOR_HEADERS
    "HTMLTranslatorModule.hpp"
    "keynodes/HTMLTranslatorKeynodes.hpp"
    "agents/HTMLTranslatorAgent.hpp"
    "html-translator/HTMLTranslator.hpp"
    "utils/ParameterRetriever.hpp"
    "utils/HTMLTagMapper.hpp"
    "utils/AbstractUIModel.hpp"
)

add_library(${PROJECT_NAME}
    SHARED ${HTML_TRANSLATOR_SOURCES} ${HTML_TRANSLATOR_HEADERS}
)

target_include_directories(${PROJECT_NAME}
    PUBLIC ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(${PROJECT_NAME}
    LINK_PUBLIC sc-machine::sc-memory
    LINK_PUBLIC sc-machine::sc-agents-common
)

if(${APPLE})
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    find_library(CFNETWORK_FRAMEWORK CFNetwork)

    target_link_libraries(${PROJECT_NAME}
        LINK_PRIVATE ${COREFOUNDATION_FRAMEWORK}
        LINK_PRIVATE ${CFNETWORK_FRAMEWORK}
    )
endif()
