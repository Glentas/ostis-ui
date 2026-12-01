project(html-translator)

set(HTML_TRANSLATOR_SOURCES
    "HTMLTranslator.cpp"
)

set(HTML_TRANSLATOR_HEADERS
    "HTMLTranslator.hpp"
    "HTMLTagMapper.hpp"
    "AbstractUIModel.hpp"
)

add_library(${PROJECT_NAME}
    SHARED ${HTML_TRANSLATOR_SOURCES} ${HTML_TRANSLATOR_HEADERS}
)

target_include_directories(${PROJECT_NAME}
    PUBLIC ${CMAKE_CURRENT_LIST_DIR}
)

if(${APPLE})
    find_library(COREFOUNDATION_FRAMEWORK CoreFoundation)
    find_library(CFNETWORK_FRAMEWORK CFNetwork)

    target_link_libraries(${PROJECT_NAME}
        LINK_PRIVATE ${COREFOUNDATION_FRAMEWORK}
        LINK_PRIVATE ${CFNETWORK_FRAMEWORK}
    )
endif()
