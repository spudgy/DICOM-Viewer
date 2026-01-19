#pragma once
#include <dcmtk/dcmdata/dctk.h>
#include <dcmtk/dcmimgle/dcmimage.h>
#include <vector>
#include <string>
#include <memory>

struct DicomData
{
    int width = 0;
    int height = 0;
    bool isRGB = false;
    std::vector<uint8_t> rgb8;
    DcmDataset* dataset = nullptr;
    std::unique_ptr<DicomImage> image; // Keep DicomImage alive for window/level updates
    
    // Orientation flags
    bool flipHorizontal = false;
    bool flipVertical = false;

    //window width/level
    double windowWidth = 0;
    double windowLevel = 0;
    //window width/level
    double originalWindowWidth = 0;
    double originalWindowLevel = 0;
};

bool LoadDicom(const std::string& path, DicomData& out, double widthOffset = 0, double levelOffset = 0);
bool UpdateWindowLevel(DicomData& dicom, double windowWidth, double windowLevel);