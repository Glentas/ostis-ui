project(ostis-ui-interface-translator)

set(IF_TRANSLATOR_SOURCES
	"IFTranslatorModule.cpp"
	"IFTranslatorAgent.cpp"
    "IFTranslator.cpp"
    "IFParameterRetriever.cpp"
)

set(IF_TRANSLATOR_HEADERS
    "IFTranslatorModule.hpp"
    "IFTranslatorKeynodes.hpp"
    "IFTranslatorAgent.hpp"
    "IFTranslator.hpp"
    "IFParameterRetriever.hpp"
)

add_library(${PROJECT_NAME}
    SHARED ${IF_TRANSLATOR_SOURCES} ${IF_TRANSLATOR_HEADERS}
)

target_include_directories(${PROJECT_NAME}
    PUBLIC ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(${PROJECT_NAME}
    LINK_PUBLIC sc-machine::sc-memory
    LINK_PUBLIC sc-machine::sc-agents-common
    LINK_PUBLIC html-translator
)

if(${APPLE})
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    find_library(CFNETWORK_FRAMEWORK CFNetwork)

    target_link_libraries(${PROJECT_NAME}
        LINK_PRIVATE ${COREFOUNDATION_FRAMEWORK}
        LINK_PRIVATE ${CFNETWORK_FRAMEWORK}
    )
endif()
