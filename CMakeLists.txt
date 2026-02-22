cmake_minimum_required(VERSION 4.2)

set(application_display_name "Karton")
string(TOLOWER ${application_display_name} application_name)

project(${application_name}
    VERSION 0.1.0
    LANGUAGES CXX
)

set(src_files
    main.cpp
    main_window.cpp
    pixmap_cache.cpp
    post.cpp
    posts_search.cpp
    posts_view.cpp
    single_post_view.cpp
    tag.cpp
    tags_search.cpp
)

list(TRANSFORM src_files PREPEND "${CMAKE_SOURCE_DIR}/src/")

find_package(Qt6 REQUIRED COMPONENTS Network Widgets)

qt_standard_project_setup()

qt_add_executable(${application_name}
    ${src_files}
)

set_target_properties(${application_name} PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
)

target_compile_options(${application_name} PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow
    #-Wunused -Wunused-variable
    -Wuninitialized -Wconversion -Wsign-conversion -Wnull-dereference
    -Wmissing-declarations

    #-fsanitize=address -fsanitize=undefined -lubsan -fsanitize=thread

    -fno-exceptions
)

target_link_libraries(${application_name} PRIVATE
Qt6::Network
    Qt6::Widgets
)

target_compile_definitions(${application_name} PRIVATE
    QT_ENABLE_STRICT_MODE_UP_TO=0x060900
    PROJECT_DISPLAY_NAME="${application_display_name}"
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_VERSION="${PROJECT_VERSION}"
)
