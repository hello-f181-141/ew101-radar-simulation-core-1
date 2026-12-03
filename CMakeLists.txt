cmake_minimum_required(VERSION 3.25)

project(ew101_radar_simulation_core
    VERSION 0.1.0
    DESCRIPTION "EW 101 Radar and Electronic Warfare Link Budget Engine"
    LANGUAGES CXX
)

# 1. C++17 standardını zorunlu kıl ve derleyiciye özel uzantıları kapat
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 2. Test derlemesini isteğe bağlı kıl (varsayılan açık)
option(EW101_BUILD_TESTS "Build GoogleTest unit test suite" ON)

# 3. Sıfır uyarı politikası için izole INTERFACE hedefi
# Not: add_compile_options() yerine INTERFACE hedefi kullanılır ki
# GoogleTest gibi üçüncü parti kodlar bizim /WX bayrağımız yüzünden kırılmasın.
add_library(ew101_warnings INTERFACE)
if(MSVC)
    target_compile_options(ew101_warnings INTERFACE
        /W4           # Yüksek uyarı seviyesi
        /WX           # Tüm uyarıları derleme hatasına çevir
        /permissive-  # Standart dışı MSVC esnekliklerini kapat (strict ISO C++)
    )
else()
    target_compile_options(ew101_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
        -Wconversion
        -Wsign-conversion
    )
endif()

# 4. Çekirdek kütüphane hedefi
# Adım 1'de yalnızca header-only Units.hpp olduğu için INTERFACE tanımlanır.
# Adım 2'de src/*.cpp eklendiğinde STATIC kütüphaneye çevrilecektir.
add_library(ew101_core INTERFACE)
add_library(ew101::core ALIAS ew101_core)

target_include_directories(ew101_core INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(ew101_core INTERFACE cxx_std_17)
target_link_libraries(ew101_core INTERFACE ew101_warnings)

# 5. Test alt dizini
if(EW101_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
