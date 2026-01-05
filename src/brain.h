#pragma once
#include <string>

// Just the promise that this function exists.
// No windows.h, no httplib.h, no namespace pollution.
std::string AskAI(std::string scannedText);