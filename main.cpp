
#include <windows.h>
#include <d3d11.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include "dicom_loader.h"

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#pragma comment(lib,"d3d11.lib")

ID3D11Device* device;
ID3D11DeviceContext* context;
IDXGISwapChain* swapchain;
ID3D11RenderTargetView* rtv;
ID3D11ShaderResourceView* dicomSRV = nullptr;

DicomData dicom;

ID3D11VertexShader* vertexShader = nullptr;
ID3D11PixelShader* pixelShader = nullptr;
ID3D11InputLayout* inputLayout = nullptr;
ID3D11Buffer* constantBuffer = nullptr;

std::string OpenFileDialog()
{
    char file[260] = {0};
    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.lpstrFilter = "DICOM\0*.dcm\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_EXPLORER | OFN_FILEMUSTEXIST;
    if (GetOpenFileNameA(&ofn))
        return file;
    return "";
}
#include <mutex>
std::mutex textureLock;

bool CreateTexture()
{
    auto oldSRV = dicomSRV;

    if (dicom.width == 0 || dicom.height == 0 || dicom.rgb8.empty())
        return false;

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = dicom.width;
    desc.Height = dicom.height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA data = {};

    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    data.pSysMem = dicom.rgb8.data();
    data.SysMemPitch = dicom.width * 4;

    ID3D11Texture2D* tex = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, &data, &tex);
    if (FAILED(hr) || !tex)
    {
        MessageBoxW(0, L"Failed to create texture.", L"Error", MB_OK | MB_ICONERROR);
        return false;
    }

    textureLock.lock();
    hr = device->CreateShaderResourceView(tex, nullptr, &dicomSRV);
    textureLock.unlock();
    tex->Release();
    
    if (FAILED(hr))
    {
        MessageBoxW(0, L"Failed to create shader resource view.", L"Error", MB_OK | MB_ICONERROR);
        return false;
    }
    if (oldSRV) oldSRV->Release();

    return true;
}

bool exitLoop = false;
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_CLOSE) exitLoop = true;

    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
        return true;
    
    // Prevent window resizing
    if (msg == WM_SIZING)
        return TRUE;
    
    return DefWindowProc(hWnd, msg, wParam, lParam);
}
#include <dcmtk/dcmjpeg/djdecode.h>
#pragma comment(lib,"dcmjpeg.lib")

bool dragMode = true;
bool updateTexture = false;
DWORD WINAPI mouseThread(LPVOID lParam)
{
    POINT lastPos = { 0 };
    bool isDragging = false;

    HWND hwnd = (HWND)lParam;
    POINT curPos;
    while (1)
    {
        Sleep(10);

        if (updateTexture) {
            CreateTexture();
            updateTexture = false;
        }

        if (!dragMode || GetForegroundWindow() != hwnd) continue;
        GetCursorPos(&curPos);
        POINT screnPos = curPos;
        ScreenToClient(hwnd, &screnPos);
        RECT rc; GetClientRect(hwnd, &rc);
        if (!PtInRect(&rc, screnPos)) continue;

        if (!updateTexture && !dicom.isRGB && dicom.dataset)
        {
            SHORT lmb = GetAsyncKeyState(VK_LBUTTON);


            if (lmb & 0x8000) // Button down
            {
                if (!isDragging)
                {
                    lastPos = curPos;
                    isDragging = true;
                }
            }
            else {
                isDragging = false;
            }

            if (isDragging) // Button released
            {
                char dbg[124];

                int dx = curPos.x - lastPos.x;
                int dy = curPos.y - lastPos.y;
 {

                    const float sensitivityWidth = 4.0f;
                    const float sensitivityLevel = 4.0f;

                    double widthOffset = dx * sensitivityWidth;
                    double levelOffset = -dy * sensitivityLevel;

                    if (fabs(widthOffset) > 0.1 || fabs(levelOffset) > 0.1)
                    {
                        double newWidth = dicom.windowWidth + widthOffset;
                        double newLevel = dicom.windowLevel + levelOffset;

                        if (newWidth < 1.0) newWidth = 1.0;
                        if (newWidth > 5000.0) newWidth = 5000.0;
                        if (newLevel < 1.0) newLevel = 1.0;
                        if (newLevel > 5000.0) newLevel = 5000.0;

                        DWORD t = GetTickCount();

                        if (UpdateWindowLevel(dicom, newWidth, newLevel))
                        {
                            updateTexture = true;
                            isDragging = false;
                        }
                    }
                }

            }
        }

    }
    return 0;
}
#include <Windows.h>
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int)
{
    DJDecoderRegistration::registerCodecs();
    
    // Register window class
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.lpszClassName = "DICOMViewer";
    wc.style = CS_CLASSDC;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    
    if (!RegisterClassA(&wc))
    {
        DWORD error = GetLastError();
        if (error != ERROR_CLASS_ALREADY_EXISTS)
        {
            MessageBoxW(0, L"Failed to register window class.", L"Error", MB_OK | MB_ICONERROR);
            return 1;
        }
    }
    
    // Create fixed-size window (no resize)
    HWND hwnd = CreateWindowA(wc.lpszClassName, "DICOM Viewer DX11",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX, 
        100, 100, 1280, 800, 0, 0, hInst, 0);
    
    if (!hwnd)
    {
        MessageBoxW(0, L"Failed to create window.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    DXGI_SWAP_CHAIN_DESC sd = {};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE,
        nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
        &sd, &swapchain, &device, nullptr, &context);
    
    if (FAILED(hr) || !device || !context || !swapchain)
    {
        MessageBoxW(0, L"Failed to create D3D11 device and swap chain.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    ID3D11Texture2D* backbuf = nullptr;
    hr = swapchain->GetBuffer(0, IID_PPV_ARGS(&backbuf));
    if (FAILED(hr) || !backbuf)
    {
        MessageBoxW(0, L"Failed to get swap chain buffer.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }
    
    hr = device->CreateRenderTargetView(backbuf, nullptr, &rtv);
    backbuf->Release();
    
    if (FAILED(hr) || !rtv)
    {
        MessageBoxW(0, L"Failed to create render target view.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    if (!ImGui_ImplWin32_Init(hwnd))
    {
        MessageBoxW(0, L"Failed to initialize ImGui Win32.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }
    
    if (!ImGui_ImplDX11_Init(device, context))
    {
        MessageBoxW(0, L"Failed to initialize ImGui DX11.", L"Error", MB_OK | MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    CreateThread(0, 0, mouseThread, hwnd, 0, 0);

    MSG msg{};
    while (!exitLoop && msg.message != WM_QUIT)
    {
        if (PeekMessage(&msg,0,0,0,PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            continue;
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        // Set fixed window size and prevent resizing
        // Main window width is limited to leave space for metadata window (480px) on the right
        ImGui::SetNextWindowPos(ImVec2(0, 0));
        ImGui::SetNextWindowSize(ImVec2(800, 800), ImGuiCond_Always);
        ImGui::Begin("DICOM Viewer", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove| ImGuiWindowFlags_NoCollapse);

        

        if (dicomSRV)
        {
            // Calculate display size maintaining aspect ratio
            float maxDisplaySize = 512.0f;
            float aspectRatio = (float)dicom.width / (float)dicom.height;
            ImVec2 displaySize;
            
            if (aspectRatio > 1.0f)
            {
                // Landscape: width is limiting factor
                displaySize = ImVec2(maxDisplaySize, maxDisplaySize / aspectRatio);
            }
            else
            {
                // Portrait: height is limiting factor
                displaySize = ImVec2(maxDisplaySize * aspectRatio, maxDisplaySize);
            }
            
            // Calculate UV coordinates for flipping
            // uv0 is top-left, uv1 is bottom-right
            ImVec2 uv0(0.0f, 0.0f);
            ImVec2 uv1(1.0f, 1.0f);
            
            // Apply horizontal flip by swapping X coordinates
            if (dicom.flipHorizontal)
            {
                uv0.x = 1.0f;
                uv1.x = 0.0f;
            }
            
            // Apply vertical flip by swapping Y coordinates
            if (dicom.flipVertical)
            {
                uv0.y = 1.0f;
                uv1.y = 0.0f;
            }
            
            ImGui::Text("W: %i L: %i", (int)dicom.windowWidth, (int)dicom.windowLevel);

            ImGui::SameLine();
            if (ImGui::Button("Reset WW / WL"))
            {
                dicom.windowWidth = dicom.originalWindowWidth;
                dicom.windowLevel = dicom.originalWindowLevel;

                if (UpdateWindowLevel(dicom, (double)dicom.originalWindowWidth, (double)dicom.originalWindowLevel)) {
                    updateTexture = true;
                }
            }

            ImGui::SameLine();
            ImGui::Checkbox("WW / WL - Drag Mode", &dragMode);

            int ww = (int)dicom.windowWidth;
            int wl = (int)dicom.windowLevel;

            bool wwChanged = ImGui::SliderInt("Window Width", &ww, 1, 5000);
            bool wlChanged = ImGui::SliderInt("Window Level", &wl, 1, 5000);

            if ((wwChanged || wlChanged) && UpdateWindowLevel(dicom, (double)ww, (double)wl)) {
                updateTexture = true;
            }
            if (textureLock.try_lock()) {
                ImGui::Image((ImTextureID)dicomSRV, displaySize, uv0, uv1);
                textureLock.unlock();
            }
        }

        ImGui::End();

        // Metadata window - draggable and positioned to the right
            // Position window to the right side of the main window
            ImGui::SetNextWindowPos(ImVec2(800, 0), ImGuiCond_FirstUseEver);
            ImGui::SetNextWindowSize(ImVec2(480, 800), ImGuiCond_FirstUseEver);
            
            ImGui::Begin("DICOM Metadata", nullptr, ImGuiWindowFlags_NoResize| ImGuiWindowFlags_NoMove| ImGuiWindowFlags_NoCollapse);

            if (ImGui::Button("Load DICOM File"))
            {
                std::string path = OpenFileDialog();
                if (!path.empty())
                {
                    // Reset offsets when loading new file
                    
                    if (LoadDicom(path, dicom, 0, 0))
                    {
                        if (!CreateTexture())
                        {
                            MessageBoxW(0, L"Failed to create texture from DICOM data.", L"Error", MB_OK | MB_ICONERROR);
                        }
                    }
                    else
                    {
                        MessageBoxW(0, L"Failed to load DICOM File.", L"Error", MB_OK | MB_ICONERROR);
                        ExitProcess(0);
                    }
                }
            }


            ImGui::Separator();
            if (dicom.dataset)
            {
                // Patient Information
                if (ImGui::TreeNodeEx("Patient Information", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    OFString patientName, patientID, patientBirthDate, patientSex;
                    if (dicom.dataset->findAndGetOFString(DCM_PatientName, patientName).good())
                        ImGui::Text("Patient Name: %s", patientName.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_PatientID, patientID).good())
                        ImGui::Text("Patient ID: %s", patientID.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_PatientBirthDate, patientBirthDate).good())
                        ImGui::Text("Birth Date: %s", patientBirthDate.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_PatientSex, patientSex).good())
                        ImGui::Text("Sex: %s", patientSex.c_str());
                    ImGui::TreePop();
                }

                // Study Information
                if (ImGui::TreeNodeEx("Study Information", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    OFString studyDate, studyTime, studyDescription, studyInstanceUID;
                    if (dicom.dataset->findAndGetOFString(DCM_StudyDate, studyDate).good())
                        ImGui::Text("Study Date: %s", studyDate.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_StudyTime, studyTime).good())
                        ImGui::Text("Study Time: %s", studyTime.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_StudyDescription, studyDescription).good())
                        ImGui::Text("Study Description: %s", studyDescription.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_StudyInstanceUID, studyInstanceUID).good())
                        ImGui::Text("Study UID: %s", studyInstanceUID.c_str());
                    ImGui::TreePop();
                }

                // Series Information
                if (ImGui::TreeNodeEx("Series Information", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    OFString seriesDate, seriesTime, seriesDescription, seriesNumber, seriesInstanceUID;
                    if (dicom.dataset->findAndGetOFString(DCM_SeriesDate, seriesDate).good())
                        ImGui::Text("Series Date: %s", seriesDate.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SeriesTime, seriesTime).good())
                        ImGui::Text("Series Time: %s", seriesTime.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SeriesDescription, seriesDescription).good())
                        ImGui::Text("Series Description: %s", seriesDescription.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SeriesNumber, seriesNumber).good())
                        ImGui::Text("Series Number: %s", seriesNumber.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SeriesInstanceUID, seriesInstanceUID).good())
                        ImGui::Text("Series UID: %s", seriesInstanceUID.c_str());
                    ImGui::TreePop();
                }

                // Image Information
                if (ImGui::TreeNodeEx("Image Information", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    OFString modality, manufacturer, modelName, acquisitionDate, acquisitionTime, instanceNumber;
                    if (dicom.dataset->findAndGetOFString(DCM_Modality, modality).good())
                        ImGui::Text("Modality: %s", modality.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_Manufacturer, manufacturer).good())
                        ImGui::Text("Manufacturer: %s", manufacturer.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_ManufacturerModelName, modelName).good())
                        ImGui::Text("Model: %s", modelName.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_AcquisitionDate, acquisitionDate).good())
                        ImGui::Text("Acquisition Date: %s", acquisitionDate.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_AcquisitionTime, acquisitionTime).good())
                        ImGui::Text("Acquisition Time: %s", acquisitionTime.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_InstanceNumber, instanceNumber).good())
                        ImGui::Text("Instance Number: %s", instanceNumber.c_str());
                    ImGui::TreePop();
                }

                // Image Parameters
                if (ImGui::TreeNodeEx("Image Parameters", ImGuiTreeNodeFlags_DefaultOpen))
                {
                    ImGui::Text("Image Size: %dx%d", dicom.width, dicom.height);
                    ImGui::Text("Color: %s", dicom.isRGB ? "RGB" : "Grayscale");

                    OFString bitsAllocated, bitsStored, samplesPerPixel, photometricInterpretation;
                    if (dicom.dataset->findAndGetOFString(DCM_BitsAllocated, bitsAllocated).good())
                        ImGui::Text("Bits Allocated: %s", bitsAllocated.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_BitsStored, bitsStored).good())
                        ImGui::Text("Bits Stored: %s", bitsStored.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SamplesPerPixel, samplesPerPixel).good())
                        ImGui::Text("Samples Per Pixel: %s", samplesPerPixel.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_PhotometricInterpretation, photometricInterpretation).good())
                        ImGui::Text("Photometric: %s", photometricInterpretation.c_str());


                    // Window/Level (if available)
                    double ww = 0, wl = 0;
                    if (dicom.dataset->findAndGetFloat64(DCM_WindowWidth, ww).good() && ww > 0)
                        ImGui::Text("Window Width: %.1f", ww);
                    if (dicom.dataset->findAndGetFloat64(DCM_WindowCenter, wl).good())
                        ImGui::Text("Window Center: %.1f", wl);

                    // Rescale parameters
                    double slope = 1.0, intercept = 0.0;
                    if (dicom.dataset->findAndGetFloat64(DCM_RescaleSlope, slope).good())
                        ImGui::Text("Rescale Slope: %.2f", slope);
                    if (dicom.dataset->findAndGetFloat64(DCM_RescaleIntercept, intercept).good())
                        ImGui::Text("Rescale Intercept: %.2f", intercept);

                    // Slice information (if CT/MR)
                    OFString sliceLocation, sliceThicknessStr;
                    if (dicom.dataset->findAndGetOFString(DCM_SliceLocation, sliceLocation).good())
                        ImGui::Text("Slice Location: %s", sliceLocation.c_str());
                    if (dicom.dataset->findAndGetOFString(DCM_SliceThickness, sliceThicknessStr).good())
                        ImGui::Text("Slice Thickness: %s", sliceThicknessStr.c_str());

                    // Pixel spacing
                    double pixelSpacingX = 0, pixelSpacingY = 0;
                    if (dicom.dataset->findAndGetFloat64(DCM_PixelSpacing, pixelSpacingX, 0).good() &&
                        dicom.dataset->findAndGetFloat64(DCM_PixelSpacing, pixelSpacingY, 1).good())
                        ImGui::Text("Pixel Spacing: %.4f x %.4f mm", pixelSpacingX, pixelSpacingY);

                    ImGui::TreePop();
                }
            }
            else {

                ImGui::Text("Please select a DICOM file.");
            }
            
            ImGui::End();

        ImGui::Render();
        
        if (context && rtv && swapchain)
        {
            const float clr[4]={0,0,0,1};
            context->OMSetRenderTargets(1,&rtv,nullptr);
            context->ClearRenderTargetView(rtv,clr);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            swapchain->Present(1,0);
        }
    }
    return 1;
}
