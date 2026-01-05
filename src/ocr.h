#pragma once

#include <string>
#include <iostream>
#include <vector>

// WinRT Headers
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Storage.h>

// --- FIX: NO GLOBAL NAMESPACES HERE ---
// We removed 'using namespace winrt;' from the global scope.

// Function: TextFromImageFile
std::string TextFromImageFile(std::wstring absolutePath)
{
    // We explicitly use the namespaces ONLY inside this function.
    // This prevents the "Ambiguous Symbol" crash in main.cpp.
    using namespace winrt;
    using namespace Windows::Foundation;
    using namespace Windows::Graphics::Imaging;
    using namespace Windows::Media::Ocr;
    using namespace Windows::Storage;

    try
    {
        // 1. Init WinRT
        init_apartment();

        // 2. Create OCR Engine
        OcrEngine engine = OcrEngine::TryCreateFromUserProfileLanguages();
        if (!engine)
            return "Error: OCR not supported. Check Windows Language settings.";

        // 3. Load the file from disk
        StorageFile file = StorageFile::GetFileFromPathAsync(absolutePath).get();
        auto stream = file.OpenAsync(FileAccessMode::Read).get();

        // 4. Decode image
        BitmapDecoder decoder = BitmapDecoder::CreateAsync(stream).get();
        SoftwareBitmap bitmap = decoder.GetSoftwareBitmapAsync().get();

        // 5. Run OCR
        OcrResult result = engine.RecognizeAsync(bitmap).get();

        // 6. Extract text
        std::string finalOutput = "";
        for (auto line : result.Lines())
        {
            finalOutput += to_string(line.Text()) + " ";
        }

        return finalOutput;
    }
    catch (hresult_error const &ex)
    {
        return "OCR Error: " + to_string(ex.message());
    }
}