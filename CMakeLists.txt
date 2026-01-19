cmake_minimum_required(VERSION 3.20)
project(DicomViewerDX11 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(DCMTK CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)

add_executable(DicomViewerDX11 WIN32
    main.cpp
    dicom_loader.cpp
)

target_link_libraries(DicomViewerDX11
    PRIVATE
        DCMTK::dcmdata
        DCMTK::dcmimgle
	DCMTK::dcmjpeg
        imgui::imgui
        d3d11
        dxgi
)

target_include_directories(DicomViewerDX11 PRIVATE
    ${imgui_INCLUDE_DIRS}
    ${imgui_DIR}/../include
)

target_compile_definitions(DicomViewerDX11 PRIVATE NOMINMAX)