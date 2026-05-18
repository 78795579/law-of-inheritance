cmake_minimum_required(VERSION 3.16)
project(LawOfInheritance LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(law_of_inheritance
    Cgenes.cpp Cgenes.h
    CGamete.cpp CGamete.h
    Cgenotype.cpp Cgenotype.h
    CPea.cpp CPea.h
    PeaUtils.h
    MendelQuotes.h
    SandboxWidget.h SandboxWidget.cpp
    MendelWidget.h MendelWidget.cpp
    MainWindow.h MainWindow.cpp
    main.cpp
)

target_link_libraries(law_of_inheritance PRIVATE Qt6::Widgets)
