add_executable(uin-campus main.cpp)
target_link_libraries(uin-campus PRIVATE uin::core uincampus_options)
install(TARGETS uin-campus RUNTIME DESTINATION bin)

add_executable(demo_matrice demo_matrice.cpp)
target_link_libraries(demo_matrice PRIVATE uin::core uincampus_options)

add_executable(demo_tp12 demo_tp12.cpp)
target_link_libraries(demo_tp12 PRIVATE uin::core uincampus_options)

add_executable(demo_tp13 demo_tp13.cpp)
target_link_libraries(demo_tp13 PRIVATE uin::core uincampus_options)

add_executable(demo_tp14 demo_tp14.cpp)
target_link_libraries(demo_tp14 PRIVATE uin::core uincampus_options)

add_executable(demo_tp15 demo_tp15.cpp)
target_link_libraries(demo_tp15 PRIVATE uin::core uincampus_options)

add_executable(demo_tp20 demo_tp20.cpp)
target_link_libraries(demo_tp20 PRIVATE uin::core uincampus_options)
