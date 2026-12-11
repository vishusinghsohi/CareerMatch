# CareerMatch — Explainable Job Matching

![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus) ![Qt 6](https://img.shields.io/badge/Qt-6-41CD52?logo=qt) ![SQLite](https://img.shields.io/badge/SQLite-local-003B57?logo=sqlite) ![CMake](https://img.shields.io/badge/Build-CMake-064F8C?logo=cmake)

A native desktop application that helps candidates and recruiters understand **why a candidate fits a job**, rather than presenting a compatibility percentage without context. CareerMatch compares skills, experience and education, highlights gaps, ranks opportunities and provides actionable recommendations.

Built as a team academic software engineering project by Team Sprinters.

## Application preview

### Match analysis

![Match analysis — score breakdown and missing skills](docs/screenshots/match-analysis.webp)

### Job management and skill importance

![Job management](docs/screenshots/job-management.webp)

### Candidate-to-job ranking

![Ranking](docs/screenshots/ranking.webp)

[Candidate management](docs/screenshots/1_candidates.webp) · [Saved history](docs/screenshots/5_history.webp)

## Features

| Capability | Description |
| --- | --- |
| Candidate management | Create, edit and delete profiles with skills, education and experience. |
| Job management | Define positions and categorize skills as critical, important or nice to have. |
| Explainable matching | View component scores, matched and missing skills, requirement gaps and recommendations. |
| Two scoring strategies | Standard (equal skill weights) or Weighted (importance-aware). |
| Two-way ranking | Rank jobs for a candidate or candidates for a job. |
| Reporting | Save match/ranking results to history, export history to CSV and individual match reports to PDF. |
| Local persistence | SQLite database, with sample profiles and jobs seeded on first launch. |

## Architecture

![CareerMatch system architecture](docs/architecture.svg)

The Qt Widgets interface delegates matching to a **Qt-independent C++17 core** and persistence to repository classes using Qt SQL. The `MatchEngine` uses interchangeable strategies to evaluate candidate/job pairs. `MatchResult` carries score components, skill gaps and recommendations back to the UI. SQLite stores candidates, jobs, their skills and match history locally.

### Design patterns

| Pattern | Implementation |
| --- | --- |
| Strategy | `IMatchStrategy`, `StandardMatchStrategy`, `WeightedMatchStrategy` |
| Factory | `MatchStrategyFactory` creates the selected strategy. |
| Template method | `IMatchStrategy::evaluate()` defines the evaluation flow; strategies customize skill scoring. |
| Repository | Candidate, job and history data access classes. |
| Singleton | `DatabaseManager::instance()` manages the database connection. |
| Observer-style | Qt signals and slots refresh dependent pages when data changes. |

## How matching works

**Overall score = 70% × skills + 20% × experience + 10% × education** (component scores are percentages).

| Criterion | Calculation |
| --- | --- |
| Standard skills | Matched required skills / total required skills |
| Weighted skills | Matched skill weights / total required skill weights; critical = 3, important = 2, nice to have = 1 |
| Experience | Candidate years / minimum years, capped at 100% |
| Education | Candidate education level / required level, capped at 100% |

An empty requirement category receives full credit. Skill normalization handles case and common aliases (e.g., `cpp` and `C++`). Scores are rounded to one decimal place. Ties in ranking favor fewer missing critical skills, then alphabetical name/title.

**Example:** Alex Chen vs. Backend Developer at CloudNest, using Standard scoring:

| Component | Score | Contribution |
| --- | ---: | ---: |
| Skills (1 of 6) | 16.7% | 11.7 pts |
| Experience (2 of 3 years) | 66.7% | 13.3 pts |
| Education (requirement met) | 100% | 10.0 pts |
| **Overall** | | **35.0% — Low match** |

Verdicts: Strong ≥ 80%, Good ≥ 60%, Partial ≥ 40%, Low below 40%.

## Technology stack

C++17 (STL, object-oriented design), Qt 6 Widgets (GUI), Qt SQL / SQLite (persistence), CMake (build), standalone C++ test harness (core verification).

## Getting started

Requirements: C++17 compiler, CMake 3.16+, Qt 6.2+ with Widgets and SQL/SQLite support. Use a Qt kit matching your compiler.

```bash
git clone https://github.com/vishusinghsohi/CareerMatch.git
cd CareerMatch
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.x.x/kit
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Replace the Qt path with your actual installation. On Windows, open `CMakeLists.txt` in Qt Creator, select your installed Qt kit, and run the project. For a distributable Windows build, run `windeployqt` against the built executable using the same Qt kit.

On Ubuntu, install dependencies with `sudo apt install qt6-base-dev libqt6sql6-sqlite cmake g++`. If Qt is discoverable by CMake, omit `CMAKE_PREFIX_PATH`.

The app starts with sample data. Select a candidate and job under **Match analysis**, choose a scoring method and analyze. Open **Ranking** to compare multiple matches. The database is stored as `careermatch.db` in the per-user application data folder (via `QStandardPaths::AppDataLocation`).

## Testing

The Qt-independent core can also be compiled directly on Linux:

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Isrc src/core/*.cpp tests/test_core.cpp -o core_tests
./core_tests
```

**Verification:** 59/59 core checks passed when compiled with g++ in a Linux environment. Tests cover normalization, domain models, both strategies, requirement gaps, empty requirements, rankings and formatting. This does not constitute GUI or integration testing.

## Repository layout

```text
CareerMatch/
├── src/
│   ├── core/        # Domain models, strategies and matching engine
│   ├── data/        # SQLite database and repositories
│   ├── ui/          # Qt pages, widgets and main window
│   └── main.cpp     # Application entry point
├── resources/      # Qt styles and icons
├── tests/          # Core unit tests
├── docs/           # Architecture and application screenshots
├── CMakeLists.txt  # Build configuration
└── README.md
```

## Scope and future improvements

CareerMatch is an educational, local-first decision-support tool, not a machine-learning hiring system or an automated hiring decision maker. Scores reflect explicitly entered requirements; they do not measure a person's overall potential or guarantee employment. Future work could include resume import, richer skill taxonomies, accessibility testing and CI builds across operating systems.

## Contributors

**Team Sprinters** — Vishu Sohi and Dipta Kumar Mondal.

Academic team project. No open-source license has been specified; consult the contributors before reuse or redistribution.
