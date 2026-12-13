configure_file(
    config.hpp.in
    ${CMAKE_CURRENT_BINARY_DIR}/generated/uincampus/config.hpp
    @ONLY
)

add_library(uincampus_lib STATIC
    administratif.cpp
    calculs.cpp
    enseignant.cpp
    etudiant.cpp
    evaluation.cpp
    matrice.cpp
    matricule.cpp
    note.cpp
    notificateur.cpp
    persistence.cpp
    personne.cpp
    promotion.cpp
    regles.cpp
    saisie.cpp
    semestre.cpp
    ue.cpp
    version.cpp
)

add_library(uin::core ALIAS uincampus_lib)

target_include_directories(uincampus_lib
    PUBLIC ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/generated
)

target_compile_features(uincampus_lib PUBLIC cxx_std_23)
target_link_libraries(uincampus_lib
    PRIVATE uincampus_options nlohmann_json::nlohmann_json
)
