# ---------------------------------------------------------------------------
# Crumbs2D : la bibliothèque de physique
# Attendu : Crumbs2D.h, Crumbs2D/ (API publique), src/ (interne), vendor/glm/
# ---------------------------------------------------------------------------

# glm (header-only). Si le projet parent (Oven) fournit déjà glm::glm,
# on réutilise sa cible pour éviter deux copies.
if(NOT TARGET glm::glm)
    add_library(crumbs2d_glm INTERFACE)
    target_include_directories(crumbs2d_glm SYSTEM INTERFACE
        ${CMAKE_CURRENT_SOURCE_DIR}/vendor/glm
    )
    add_library(glm::glm ALIAS crumbs2d_glm)
endif()

file(GLOB_RECURSE CRUMBS2D_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp
)

add_library(crumbs2d ${CRUMBS2D_SOURCES})
add_library(Crumbs2D::crumbs2d ALIAS crumbs2d)

# Public: the library root, for "Crumbs2D.h" and "Crumbs2D/<Module>/<Header>.h".
# Private: src/, for internal headers ("Collision/BroadPhase.h"), invisible to users of the library.
target_include_directories(crumbs2d
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(crumbs2d PUBLIC cxx_std_20)
target_link_libraries(crumbs2d PUBLIC glm::glm)

# Macro disponible dans le code de Crumbs2D pour du debug supplémentaire
# (vérifications coûteuses, compteurs...). Les assert() dépendent déjà de NDEBUG.
target_compile_definitions(crumbs2d PRIVATE $<$<CONFIG:Debug>:CRUMBS2D_DEBUG>)

if(MSVC)
    target_compile_options(crumbs2d PRIVATE /W4 /permissive-)
    if(CRUMBS2D_WARNINGS_AS_ERRORS)
        target_compile_options(crumbs2d PRIVATE /WX)
    endif()
else()
    target_compile_options(crumbs2d PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion)
    if(CRUMBS2D_WARNINGS_AS_ERRORS)
        target_compile_options(crumbs2d PRIVATE -Werror)
    endif()
endif()

# Optimisation pour le processeur de la machine : utile pour mesurer le
# maximum atteignable, mais le binaire ne tournera pas forcément ailleurs.
if(CRUMBS2D_NATIVE_ARCH AND NOT MSVC)
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag("-mcpu=native" CRUMBS2D_HAS_MCPU_NATIVE)
    check_cxx_compiler_flag("-march=native" CRUMBS2D_HAS_MARCH_NATIVE)
    if(CRUMBS2D_HAS_MCPU_NATIVE)
        target_compile_options(crumbs2d PRIVATE -mcpu=native)
    elseif(CRUMBS2D_HAS_MARCH_NATIVE)
        target_compile_options(crumbs2d PRIVATE -march=native)
    endif()
endif()