#include "dicom_loader.h"
#include <memory>

static DcmFileFormat g_file; // keep dataset alive

bool LoadDicom(const std::string& path, DicomData& out, double widthOffset, double levelOffset)
{
    if (g_file.loadFile(path.c_str()).bad())
        return false;

    out.dataset = g_file.getDataset();

    // Create and store DicomImage object
    out.image = std::make_unique<DicomImage>(path.c_str());
    if (out.image->getStatus() != EIS_Normal)
        return false;

    out.width = out.image->getWidth();
    out.height = out.image->getHeight();
    out.isRGB = (out.image->isMonochrome() == OFFalse);

    out.dataset->findAndGetFloat64(DCM_WindowWidth, out.originalWindowWidth);
    out.dataset->findAndGetFloat64(DCM_WindowCenter, out.originalWindowLevel);

    out.windowWidth = out.originalWindowWidth + widthOffset;
    out.windowLevel = out.originalWindowLevel + levelOffset;

    out.image->setWindow(out.windowLevel, out.windowWidth);
    
    // Reset orientation flags
    out.flipHorizontal = false;
    out.flipVertical = false;
    
    // Check DICOM orientation tags
    if (out.dataset)
    {
        // Check ImageOrientationPatient (0020,0037) - direction cosines
        // This tells us how the image rows/columns map to patient space
        double rowX, rowY, rowZ, colX, colY, colZ;
        if (out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, rowX, 0).good() &&
            out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, rowY, 1).good() &&
            out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, rowZ, 2).good() &&
            out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, colX, 3).good() &&
            out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, colY, 4).good() &&
            out.dataset->findAndGetFloat64(DCM_ImageOrientationPatient, colZ, 5).good())
        {
            // Determine if we need to flip based on direction cosines
            // If row direction is negative in X or Y, we may need to flip
            if (rowX < 0 || rowY < 0)
                out.flipHorizontal = true;
            if (colX < 0 || colY < 0)
                out.flipVertical = true;
        }
    }

    out.rgb8.resize(out.width * out.height * 4);
    if (out.isRGB)
    {
        out.image->getOutputData(out.rgb8.data(), out.rgb8.size(), 8);
    }
    else
    {
        std::vector<uint16_t> gray16(out.width * out.height);
        out.image->getOutputData(gray16.data(), gray16.size() * 2, 16);

        // Normalize 16-bit values to 8-bit and replicate to RGBA channels
        for (int i = 0; i < out.width * out.height; i++)
        {
            // Normalize from 16-bit (0-65535) to 8-bit (0-255)
            uint8_t gray8 = (uint8_t)((gray16[i] * 255) / 65535);
            out.rgb8[i * 4] = gray8;     // R
            out.rgb8[i * 4 + 1] = gray8; // G
            out.rgb8[i * 4 + 2] = gray8; // B
            out.rgb8[i * 4 + 3] = 255;   // A
        }
    }

    return true;
}

bool UpdateWindowLevel(DicomData& dicom, double windowWidth, double windowLevel)
{
    if (!dicom.image || dicom.image->getStatus() != EIS_Normal)
        return false;

    dicom.windowWidth = windowWidth;
    dicom.windowLevel = windowLevel;
    
    // Update window/level on the DicomImage
    dicom.image->setWindow(dicom.windowLevel, dicom.windowWidth);
    
    // Regenerate image data
    dicom.rgb8.resize(dicom.width * dicom.height * 4);
    if (dicom.isRGB)
    {
        dicom.image->getOutputData(dicom.rgb8.data(), dicom.rgb8.size(), 8);
    }
    else
    {
        std::vector<uint16_t> gray16(dicom.width * dicom.height);
        dicom.image->getOutputData(gray16.data(), gray16.size() * 2, 16);

        // Normalize 16-bit values to 8-bit and replicate to RGBA channels
        for (int i = 0; i < dicom.width * dicom.height; i++)
        {
            uint8_t gray8 = (uint8_t)((gray16[i] * 255) / 65535);
            dicom.rgb8[i * 4] = gray8;     // R
            dicom.rgb8[i * 4 + 1] = gray8; // G
            dicom.rgb8[i * 4 + 2] = gray8; // B
            dicom.rgb8[i * 4 + 3] = 255;   // A
        }
    }
    
    return true;
}
