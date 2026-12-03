include(FetchContent)

# MSVC'de GoogleTest'in statik (/MT) yerine dinamik (/MD) C++ çalışma zamanı
# kütüphanesiyle derlenmesini zorunlu kılar. Aksi halde LNK2038 link hatası alınır.
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.15.2
    SYSTEM         # GTest başlıklarını sistem başlığı işaretler (/external:I), /W4 /WX çakışmasını önler
)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(test_units
    test_units.cpp
)

target_link_libraries(test_units PRIVATE
    ew101::core
    ew101_warnings
    GTest::gtest_main
)

gtest_discover_tests(test_units)
