
cmake_minimum_required(VERSION 3.16)

project(TransitConnect VERSION 1.0 LANGUAGES CXX)
set(CMAKE_AUTOMOC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    Charts
    Sql
)


add_executable(TransitConnect
    src/main.cpp

    src/database/DatabaseManager.cpp
    src/database/BusStopRepository.cpp
    src/database/BusRouteRepository.cpp
    src/database/BusTripRepository.cpp

    src/ui/BusStopsPage.cpp
    src/ui/BusRoutesPage.cpp
    src/ui/BusTripsPage.cpp

    include/database/BusStopRepository.h
    include/database/BusRouteRepository.h
    include/database/BusTripRepository.h

    include/models/BusStop.h
    include/models/BusRoute.h
    include/models/BusTrip.h

    include/ui/BusStopsPage.h
    include/ui/BusRoutesPage.h
    include/ui/BusTripsPage.h

    src/services/JourneyPlannerService.cpp
    src/ui/JourneyPlannerPage.cpp
    include/services/JourneyPlannerService.h
    include/ui/JourneyPlannerPage.h
    include/models/Journey.h

    src/services/RiskAnalysisService.cpp
    src/ui/RiskSimulatorPage.cpp
    include/services/RiskAnalysisService.h
    include/ui/RiskSimulatorPage.h
    include/models/RiskResult.h

    src/database/SimulationRepository.cpp
    src/ui/SimulationHistoryPage.cpp
    include/database/SimulationRepository.h
    include/ui/SimulationHistoryPage.h
    include/models/SimulationRecord.h

    src/ui/AnalyticsPage.cpp
    include/ui/AnalyticsPage.h

    src/ui/SettingsPage.cpp
    include/ui/SettingsPage.h

    src/ui/DashboardPage.cpp
    include/ui/DashboardPage.h
)



target_include_directories(TransitConnect PRIVATE
    ${PROJECT_SOURCE_DIR}/include
)

target_link_libraries(TransitConnect PRIVATE
    Qt6::Widgets
    Qt6::Charts
    Qt6::Sql
)

message(STATUS "TransitConnect configuration successful")
message(STATUS "C++ Standard: C++17")
