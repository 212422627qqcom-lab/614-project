# 也可以单独配置 tests 目录，无需安装 Cocos2d-x。
cmake_minimum_required(VERSION 3.10)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(KitchenRules LANGUAGES CXX)
    enable_testing()
endif()

set(classes "${CMAKE_CURRENT_SOURCE_DIR}/../Classes")
add_library(RuleCore STATIC
    ${classes}/Session/RecipeBook.cpp
    ${classes}/Session/OrderManager.cpp
    ${classes}/Session/LevelLoader.cpp
    ${classes}/Session/GameSession.cpp
    ${classes}/Kitchen/KitchenWorld.cpp
    ${classes}/Kitchen/Player.cpp
    ${classes}/Kitchen/Station.cpp
)
target_include_directories(RuleCore PUBLIC ${classes})
target_compile_features(RuleCore PUBLIC cxx_std_14)
if(MSVC)
    target_compile_options(RuleCore PUBLIC /utf-8)
endif()

add_custom_target(RuleTests)
foreach(suite RecipeBookTest LevelLoaderTest OrderManagerTest GameSessionTest)
    add_executable(${suite} ${suite}.cpp)
    target_link_libraries(${suite} PRIVATE RuleCore)
    add_dependencies(RuleTests ${suite})
    add_test(NAME ${suite} COMMAND ${suite})
    set_tests_properties(${suite} PROPERTIES LABELS rules)
endforeach()
