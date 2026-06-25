cmake_minimum_required(VERSION 3.21)
project(MoonAndStars VERSION 2.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Qt6 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Quick3D Network Sql Test)
qt_standard_project_setup(REQUIRES 6.5)
qt_add_executable(MoonAndStars
    main.cpp AppModel.cpp CatalogLoader.cpp CatalogProvider.cpp CatalogStore.cpp UniverseNode.cpp TravelController.cpp Cosmology.cpp OrbitMath.cpp Parsing.cpp SpatialIndex.cpp
)
qt_add_qml_module(MoonAndStars URI MoonStars VERSION 1.0 RESOURCE_PREFIX / QML_FILES Main.qml GlobeMode.qml TravelMode.qml InfoPanel.qml LabelValue.qml MetricChip.qml SideButton.qml StatusPill.qml StyledButton.qml TinyTag.qml)
target_link_libraries(MoonAndStars PRIVATE Qt6::Core Qt6::Gui Qt6::Quick Qt6::QuickControls2 Qt6::Quick3D Qt6::Network Qt6::Sql)

enable_testing()
qt_add_executable(CatalogCoreTests
    tests/catalog_core_tests.cpp
    CatalogStore.cpp Parsing.cpp TravelController.cpp Cosmology.cpp OrbitMath.cpp SpatialIndex.cpp
)
target_include_directories(CatalogCoreTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(CatalogCoreTests PRIVATE Qt6::Core Qt6::Gui Qt6::Network Qt6::Sql Qt6::Test)
add_test(NAME CatalogCoreTests COMMAND CatalogCoreTests)
set_tests_properties(CatalogCoreTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
