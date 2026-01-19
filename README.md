# DICOM Viewer DX11

## Descrição da Solução

Visualizador de imagens médicas no formato DICOM (Digital Imaging and Communications in Medicine) para Windows, com renderização via DirectX 11 e interface gráfica Dear ImGui.

### Funcionalidades

- **Carregamento de arquivos DICOM**: Suporte a arquivos `.dcm` com compressão JPEG
- **Ajuste de Window/Level (WW/WL)**: Controle de contraste e brilho em tempo real
  - Via sliders na interface
  - Via arrastar com o mouse (drag mode)
  - Botão para resetar aos valores originais
- **Exibição de metadados DICOM**:
  - Informações do paciente (nome, ID, data de nascimento, sexo)
  - Informações do estudo (data, descrição, UID)
  - Informações da série (data, descrição, número)
  - Parâmetros da imagem (modalidade, fabricante, modelo, dimensões, bits, espaçamento de pixels)
- **Suporte a imagens em escala de cinza e RGB**
- **Correção automática de orientação** baseada nas tags DICOM

## Bibliotecas Utilizadas

| Biblioteca | Versão | Descrição |
|------------|--------|-----------|
| **DCMTK** | - | Toolkit para manipulação de arquivos DICOM |
| - dcmdata | - | Leitura e escrita de dados DICOM |
| - dcmimgle | - | Processamento de imagens DICOM em escala de cinza |
| - dcmjpeg | - | Decodificação de imagens DICOM com compressão JPEG |
| **Dear ImGui** | - | Biblioteca para interface gráfica imediata |
| **DirectX 11** | - | API gráfica para renderização (d3d11, dxgi) |
| **vcpkg** | - | Gerenciador de pacotes C++ |

## Requisitos do Sistema

- Windows 10/11
- Visual Studio 2022 (com suporte a C++17)
- CMake 3.20 ou superior
- vcpkg

## Passos para Compilação e Execução

### 1. Instalar o vcpkg

```bash
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat
```

### 2. Instalar as dependências

```bash
.\vcpkg install dcmtk:x64-windows
.\vcpkg install imgui[core,win32-binding,dx11-binding]:x64-windows
```

### 3. Configurar o projeto com CMake

```bash
cd "E:\My Projects\2026 Projects\DICOM"
cmake -S . -B build ^
  -DCMAKE_TOOLCHAIN_FILE=[caminho-para-vcpkg]/scripts/buildsystems/vcpkg.cmake ^
  -DVCPKG_TARGET_TRIPLET=x64-windows
```

Substitua `[caminho-para-vcpkg]` pelo caminho completo da instalação do vcpkg.

### 4. Compilar o projeto

```bash
cmake --build ./build --config Release
```

### 5. Executar

O executável será gerado em `build/Release/DicomViewerDX11.exe`.

```bash
.build\Release\DicomViewerDX11.exe
```

## Uso

1. Execute o aplicativo
2. Clique em **"Load DICOM File"** para selecionar um arquivo `.dcm`
3. A imagem será exibida com seus metadados
4. Use os sliders ou ative o **"WW/WL - Drag Mode"** para ajustar contraste e brilho
5. Clique em **"Reset WW / WL"** para restaurar os valores originais

## Estrutura do Projeto

```
DICOM/
├── main.cpp           # Aplicação principal, janela e renderização
├── dicom_loader.cpp   # Carregamento e processamento de arquivos DICOM
├── dicom_loader.h     # Definições e estruturas de dados
├── CMakeLists.txt     # Configuração do CMake
└── README.md          # Este arquivo
```
