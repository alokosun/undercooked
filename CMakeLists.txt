cmake_minimum_required(VERSION 3.16)

project(Undercooked)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(SFML 2.5 COMPONENTS graphics window system REQUIRED)

set(GAME_SOURCES
    shared/Player.cpp
    shared/Map.cpp
    shared/GameState.cpp
    shared/Item.cpp
    shared/Station.cpp
    shared/Order.cpp
)

set(NETWORK_SOURCES
    shared/api.cpp
    shared/packetmaker.cpp
    shared/net-common.cpp
    shared/net-platform.cpp
    shared/string_helpers.cpp
)

add_executable(undercooked_server
    server/main.cpp
    ${GAME_SOURCES}
    ${NETWORK_SOURCES}
)

target_include_directories(
    undercooked_server
    PRIVATE shared
)

add_executable(undercooked_client
    client/main.cpp
    client/GameRenderer.cpp
    client/LobbyRenderer.cpp
    shared/Map.cpp
    ${NETWORK_SOURCES}
)

target_include_directories(
    undercooked_client
    PRIVATE shared client
)

target_link_libraries(
    undercooked_client
    sfml-graphics
    sfml-window
    sfml-system
)
