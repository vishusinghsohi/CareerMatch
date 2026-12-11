cmake_minimum_required(VERSION 3.16)

project(CareerMatch
    VERSION 1.0.0
    DESCRIPTION "Explainable candidate-job matching system"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CAREERMATCH_BUILD_TESTS "Build the core unit tests" ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets Sql)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ---------------------------------------------------------------------------
# Core library: pure C++17 / STL, no Qt. Holds the domain model and the
# matching algorithms so they can be unit-tested in isolation.
# ---------------------------------------------------------------------------
add_library(careermatch_core STATIC
    src/core/Education.h       src/core/Education.cpp
    src/core/Entity.h
    src/core/Skill.h           src/core/Skill.cpp
    src/core/Candidate.h       src/core/Candidate.cpp
    src/core/Job.h             src/core/Job.cpp
    src/core/MatchResult.h     src/core/MatchResult.cpp
    src/core/MatchStrategy.h   src/core/MatchStrategy.cpp
    src/core/MatchEngine.h     src/core/MatchEngine.cpp
)
target_include_directories(careermatch_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
set_target_properties(careermatch_core PROPERTIES AUTOMOC OFF)

if(MSVC)
    target_compile_options(careermatch_core PRIVATE /W4 /utf-8)
else()
    target_compile_options(careermatch_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Desktop application (Qt 6 Widgets + SQLite)
# ---------------------------------------------------------------------------
qt_add_executable(CareerMatch WIN32 MACOSX_BUNDLE
    src/main.cpp
    src/data/DatabaseManager.h     src/data/DatabaseManager.cpp
    src/data/Repository.h          src/data/Repository.cpp
    src/data/CandidateRepository.h src/data/CandidateRepository.cpp
    src/data/JobRepository.h       src/data/JobRepository.cpp
    src/data/HistoryRepository.h   src/data/HistoryRepository.cpp
    src/ui/UiHelpers.h             src/ui/UiHelpers.cpp
    src/ui/ScoreRing.h             src/ui/ScoreRing.cpp
    src/ui/MainWindow.h            src/ui/MainWindow.cpp
    src/ui/CandidatePage.h         src/ui/CandidatePage.cpp
    src/ui/JobPage.h               src/ui/JobPage.cpp
    src/ui/MatchPage.h             src/ui/MatchPage.cpp
    src/ui/RankingPage.h           src/ui/RankingPage.cpp
    src/ui/HistoryPage.h           src/ui/HistoryPage.cpp
    resources/resources.qrc
)
target_link_libraries(CareerMatch PRIVATE careermatch_core Qt6::Widgets Qt6::Sql)

if(MSVC)
    target_compile_options(CareerMatch PRIVATE /W4 /utf-8)
else()
    target_compile_options(CareerMatch PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(CAREERMATCH_BUILD_TESTS)
    enable_testing()
    add_executable(core_tests tests/test_core.cpp)
    set_target_properties(core_tests PROPERTIES AUTOMOC OFF)
    target_link_libraries(core_tests PRIVATE careermatch_core)
    add_test(NAME core_tests COMMAND core_tests)
endif()
