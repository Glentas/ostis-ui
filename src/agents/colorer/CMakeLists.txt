project(ostis-ui-colorer)
set(CALCULATOR_SOURCES
	"ColorerModule.cpp"
	"ColorerAgent.cpp"

)

set(CALCULATOR_HEADERS
    "ColorerModule.hpp"
    "ColorerKeynodes.hpp"
    "ColorerAgent.hpp"
)

add_library(${PROJECT_NAME}
    SHARED ${CALCULATOR_SOURCES} ${CALCULATOR_HEADERS}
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

