#pragma once

// Initialize the hook
void InitDaemon();

// Clean up the hook (New function)
void CleanupDaemon();

// The wake signal flag
extern bool wakeSignal;