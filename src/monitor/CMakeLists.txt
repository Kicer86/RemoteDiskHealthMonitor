
find_package(Qt6 REQUIRED COMPONENTS Quick Gui Network QuickControls2 Widgets)

if(COMMAND qt_policy AND QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(monitor
    AgentsList.cpp
    AgentsList.hpp
    AgentInformation.cpp
    AgentInformation.hpp
    AgentsExplorer.cpp
    AgentsExplorer.hpp
    AgentsStatusProvider.cpp
    AgentsStatusProvider.hpp
    Configuration.cpp
    Configuration.hpp
    HealthEnumQml.hpp
    IAgentsStatusProvider.hpp
    main.cpp
    ManualAgentsValidator.cpp
    ManualAgentsValidator.hpp
    TrayIcon.cpp
    TrayIcon.hpp
)

set_target_properties(monitor PROPERTIES AUTOMOC TRUE)

qt_add_qml_module(monitor
    URI RDHM.Monitor
    VERSION 1.0
    QML_FILES
        Qml/Main.qml
        Qml/AgentCard.qml
        Qml/AgentDetailPanel.qml
        Qml/SmartDataTable.qml
        Qml/AddAgentDialog.qml
        Qml/StatusBadge.qml
    RESOURCES
        images/cancel.svg
        images/check.svg
        images/close.svg
        images/hard-disk.svg
        images/hard-disk2.svg
        images/ok.svg
        images/question-mark.svg
        images/rdhm-monitor.svg
        images/trash.svg
        images/warning.svg
    NO_RESOURCE_TARGET_PATH
)

target_link_libraries(monitor
    PRIVATE
        common
        cpp_restapi

        Qt::Network
        Qt::Quick
        Qt::Gui
        Qt::QuickControls2
        Qt::Widgets
        QtZeroConf
)

target_include_directories(monitor
    PRIVATE
        ${CMAKE_CURRENT_BINARY_DIR}
        ${PROJECT_SOURCE_DIR}/src
        ${PROJECT_SOURCE_DIR}/external/nlohmann-json/single_include
)

set_target_properties(monitor PROPERTIES OUTPUT_NAME rdhm-monitor)

if(WIN32)
    # icon of the .exe file, generated from svg to avoid binary files in the repository
    find_package(Qt6 REQUIRED COMPONENTS Svg)

    add_executable(svg2ico windows/svg2ico.cpp)
    target_link_libraries(svg2ico PRIVATE Qt::Gui Qt::Svg)

    set(app_icon_svg ${CMAKE_CURRENT_SOURCE_DIR}/images/rdhm-monitor.svg)
    set(app_icon_ico ${CMAKE_CURRENT_BINARY_DIR}/rdhm-monitor.ico)

    # let svg2ico find Qt libraries when they are not in PATH
    set(svg2ico_env)
    if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.25)
        set(svg2ico_env ${CMAKE_COMMAND} -E env
            --modify "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>" --
        )
    endif()

    add_custom_command(
        OUTPUT ${app_icon_ico}
        COMMAND ${svg2ico_env} $<TARGET_FILE:svg2ico> ${app_icon_svg} ${app_icon_ico}
        DEPENDS svg2ico ${app_icon_svg}
        COMMENT "Generating rdhm-monitor.ico"
        VERBATIM
    )

    target_sources(monitor PRIVATE windows/rdhm-monitor.rc ${app_icon_ico})
    set_source_files_properties(windows/rdhm-monitor.rc PROPERTIES OBJECT_DEPENDS ${app_icon_ico})
endif()

include(GNUInstallDirs)
install(TARGETS monitor RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

if(UNIX AND NOT APPLE)
    install(FILES ${PROJECT_SOURCE_DIR}/packaging/desktop/rdhm-monitor.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications
    )
    install(FILES images/rdhm-monitor.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    )
endif()
