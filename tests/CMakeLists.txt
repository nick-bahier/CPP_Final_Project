add_executable(test_bar test_bar.cpp)
target_link_libraries(test_bar PRIVATE cpp_final_project_lib)
target_include_directories(test_bar PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(test_indicators test_indicators.cpp)
target_link_libraries(test_indicators PRIVATE cpp_final_project_lib)
target_include_directories(test_indicators PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(test_portfolio test_portfolio.cpp)
target_link_libraries(test_portfolio PRIVATE cpp_final_project_lib)
target_include_directories(test_portfolio PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(test_strategy test_strategy.cpp)
target_link_libraries(test_strategy PRIVATE cpp_final_project_lib)
target_include_directories(test_strategy PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src)

add_executable(test_csv_loader test_csv_loader.cpp)
target_link_libraries(test_csv_loader PRIVATE cpp_final_project_lib)
target_include_directories(test_csv_loader PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src)