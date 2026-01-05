#include "brain.h"
#include <iostream>
#include <fstream>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// --- SILENT LOGGER (RELEASE MODE) ---
// The function exists to satisfy the compiler, but it does nothing.
void Log(std::string msg)
{
    // Do nothing. No file I/O.
}

std::string LoadFileStr(std::string path)
{
    std::ifstream t(path);
    std::stringstream buffer;
    buffer << t.rdbuf();
    return buffer.str();
}

std::string AskAI(std::string scannedText)
{
    // These calls will now do nothing (zero cost)
    Log("--- NEW REQUEST ---");

    // 1. Clean query
    std::string query = "";
    int spaces = 0;
    for (char c : scannedText)
    {
        if (c == '\n')
            c = ' ';
        if (c == ' ')
            spaces++;
        if (spaces > 3)
            break;
        if (isalnum(c) || c == ' ')
            query += c;
    }

    if (query.length() < 2)
        return "STATUS: Selection too short.";

    // 2. PowerShell Command
    std::string tempFile = "intel_cache.json";
    if (std::filesystem::exists(tempFile))
        std::filesystem::remove(tempFile);

    std::string url = "https://en.wikipedia.org/w/api.php?format=json&action=query&prop=extracts&exintro&explaintext&redirects=1&titles=" + query;

    // Command
    std::string cmd = "powershell -Command \"[Console]::OutputEncoding = [System.Text.Encoding]::UTF8; Invoke-RestMethod -Uri '" + url + "' -OutFile " + tempFile + "\"";

    int result = system(cmd.c_str());

    if (result != 0)
        return "ERROR: PowerShell Bridge Failed.";

    // 3. Read Result
    if (!std::filesystem::exists(tempFile))
        return "ERROR: No data received.";

    try
    {
        std::string jsonStr = LoadFileStr(tempFile);
        json responseJson = json::parse(jsonStr);
        auto pages = responseJson["query"]["pages"];

        if (pages.empty())
            return "INTEL: No database records found.";

        auto firstPage = pages.begin().value();

        if (firstPage.contains("missing"))
            return "INTEL: Term not found in global archive.";

        std::string extract = firstPage["extract"];

        if (extract.length() > 200)
            extract = extract.substr(0, 200) + "...";

        return "WIKI INTEL: " + extract;
    }
    catch (const std::exception &e)
    {
        return "ERROR: Parsing Failed.";
    }
}