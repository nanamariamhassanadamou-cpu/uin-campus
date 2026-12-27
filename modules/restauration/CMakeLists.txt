add_library(uincampus_restauration
    src/placeholder.cpp
    src/persistance_csv.cpp

)

target_include_directories(uincampus_restauration
    PUBLIC include
)

target_link_libraries(uincampus_restauration
    PUBLIC uincampus_lib
    PRIVATE uincampus_options
)

add_executable(uin-restauration
    app/main.cpp
)

target_link_libraries(uin-restauration
    PRIVATE uincampus_restauration uincampus_options
)

add_executable(verification_domaine tests/verification_domaine.cpp)
target_link_libraries(verification_domaine
    PRIVATE uincampus_restauration uincampus_options
)
