cmake_minimum_required(VERSION 3.16)

project(WordQuestProject VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)


find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Turns on AUTOMOC / AUTOUIC / AUTORCC (needed for Q_OBJECT and mainwindow.ui).
qt_standard_project_setup()

qt_add_executable(WordQuestProject
    main.cpp

    # UI (Akib)
    UI/mainwindow.h
    UI/mainwindow.cpp
    UI/mainwindow.ui

    #Login page ui(Madhusudan)
    UI/startwindow.h
    UI/startwindow.cpp

    #Logic (Madhusudan)
    Game/game.h
    Game/game.cpp

    # Game logic (Jarin)
    Game/letterstatus.h
    Game/wordchecker.h
    Game/wordchecker.cpp
    Game/wordmanager.h
    Game/wordmanager.cpp

    # Files and statistics (Rifat)
    Storage/filemanager.h
    Storage/filemanager.cpp

    #profile data storage(Tahmid)
    Storage/profilemanager.h
    Storage/profilemanager.cpp
)

target_link_libraries(WordQuestProject PRIVATE Qt6::Widgets)

# Windows: run as a GUI program (no console window). On macOS: make an .app bundle.
set_target_properties(WordQuestProject PROPERTIES
    WIN32_EXECUTABLE ON
    MACOSX_BUNDLE ON
)


add_custom_command(TARGET WordQuestProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/Data/answers.txt
            $<TARGET_FILE_DIR:WordQuestProject>/answers.txt
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_CURRENT_SOURCE_DIR}/Data/valid_words.txt
            $<TARGET_FILE_DIR:WordQuestProject>/valid_words.txt
    COMMENT "Copying word lists beside the executable"
)


configure_file(Data/answers.txt     ${CMAKE_CURRENT_BINARY_DIR}/answers.txt     COPYONLY)
configure_file(Data/valid_words.txt ${CMAKE_CURRENT_BINARY_DIR}/valid_words.txt COPYONLY)


option(BUILD_TESTS "Build the console tests" OFF)

if(BUILD_TESTS)
    find_package(Qt6 REQUIRED COMPONENTS Core)

    qt_add_executable(GameLogicTest
        Tests/game_logic_test.cpp
        Game/game.cpp Game/wordchecker.cpp Game/wordmanager.cpp)
    target_link_libraries(GameLogicTest PRIVATE Qt6::Core)

    qt_add_executable(FileManagerTest
        Tests/filemanager_test.cpp
        Storage/filemanager.cpp)
    target_link_libraries(FileManagerTest PRIVATE Qt6::Core)

    qt_add_executable(ProfileManagerTest
        Tests/profilemanager_test.cpp
        Storage/profilemanager.cpp
        Storage/filemanager.cpp)
    target_link_libraries(ProfileManagerTest PRIVATE Qt6::Core)
endif()
