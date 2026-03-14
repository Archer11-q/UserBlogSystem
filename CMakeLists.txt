cmake_minimum_required(VERSION 3.10)
project(BlogSystem)

set(CMAKE_CXX_STANDARD 17)

# 检测操作系统
if(WIN32)
    message(STATUS "Building for Windows")
    add_definitions(-D_WIN32_WINNT=0x0601)
elseif(UNIX)
    message(STATUS "Building for Linux/Unix")
endif()

# 查找MySQL客户端库
find_package(PkgConfig REQUIRED)
pkg_check_modules(MYSQLCPPCONN REQUIRED mysqlclient)

# 包含目录
include_directories(${MYSQLCPPCONN_INCLUDE_DIRS})
link_directories(${MYSQLCPPCONN_LIBRARY_DIRS})

# 源文件
set(SOURCES
        src/main.cpp
        src/server/HttpServer.cpp
        src/server/HttpConnection.cpp
        src/server/HttpRequest.cpp
        src/server/HttpResponse.cpp
        src/server/Router.cpp
        src/handler/UserHandler.cpp
        src/handler/ArticleHandler.cpp
        src/database/ConnectionPool.cpp
        src/database/UserDB.cpp
        src/database/ArticleDB.cpp
        src/utils/Logger.cpp
        src/utils/JsonParser.cpp
)

# 头文件目录
include_directories(
        src
        src/server
        src/handler
        src/database
        src/utils
)

# 可执行文件
add_executable(blogserver ${SOURCES})

# 链接库
if(WIN32)
    target_link_libraries(blogserver
            ${MYSQLCPPCONN_LIBRARIES}
            ws2_32
    )
elseif(UNIX)
    target_link_libraries(blogserver
            ${MYSQLCPPCONN_LIBRARIES}
            pthread
    )
endif()

# 复制web目录到构建目录
add_custom_command(TARGET blogserver POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/web
        ${CMAKE_BINARY_DIR}/web
)

# 安装
install(TARGETS blogserver DESTINATION bin)
install(DIRECTORY web/ DESTINATION web)

# 编译选项
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_definitions(-DDEBUG)
endif()