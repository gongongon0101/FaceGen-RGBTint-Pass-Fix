cmake_minimum_required(VERSION 3.24)
project(FaceGenRGBTintPassFix VERSION 0.3.4 LANGUAGES CXX)
set(CMAKE_MAP_IMPORTED_CONFIG_RELWITHDEBINFO Release)
set(ENABLE_SKYRIM_SE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_AE ON CACHE BOOL "" FORCE)
set(ENABLE_SKYRIM_VR OFF CACHE BOOL "" FORCE)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SKSE_SUPPORT_PATCH_SAFETY OFF CACHE BOOL "" FORCE)
set(COMMONLIB_ENABLE_IPO OFF CACHE BOOL "" FORCE)
set(COMMONLIB_PREBUILT OFF CACHE BOOL "" FORCE)
set(COMMONLIB_SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/../dependencies/CommonLibSSE-NG" CACHE PATH "alandtse CommonLibSSE-NG source")
add_subdirectory("${COMMONLIB_SOURCE}" CommonLibSSE)
target_compile_options(CommonLibSSE PRIVATE /EHsc)

# Plugin identity is declared manually in TintPassFix.cpp; do not generate it twice.
add_library(FaceGenRGBTintPassFix SHARED TintPassFix.cpp)
target_link_libraries(FaceGenRGBTintPassFix PRIVATE CommonLibSSE::CommonLibSSE)
target_compile_features(FaceGenRGBTintPassFix PRIVATE cxx_std_23)
target_compile_options(FaceGenRGBTintPassFix PRIVATE /Zc:preprocessor /EHsc /Zi)
target_precompile_headers(FaceGenRGBTintPassFix PRIVATE <SKSE/Impl/PCH.h>)
target_link_options(FaceGenRGBTintPassFix PRIVATE /DEBUG /OPT:REF /OPT:ICF)




