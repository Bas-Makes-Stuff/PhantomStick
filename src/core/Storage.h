// =============================================================================
//  Storage.h  -  Tiny LittleFS wrapper for persistent logs & captures.
// =============================================================================
#pragma once
#include <Arduino.h>
#include <LittleFS.h>

namespace Storage {

inline bool begin() {
    return LittleFS.begin(true);   // format on first run / corruption
}

inline void appendLine(const char* path, const String& line) {
    File f = LittleFS.open(path, FILE_APPEND);
    if (!f) return;
    f.println(line);
    f.close();
}

// Count '\n'-terminated lines in a file.
inline int countLines(const char* path) {
    File f = LittleFS.open(path, FILE_READ);
    if (!f) return 0;
    int n = 0;
    while (f.available()) if (f.read() == '\n') ++n;
    f.close();
    return n;
}

// Read line index `idx` (0-based). Empty string if out of range.
inline String readLine(const char* path, int idx) {
    File f = LittleFS.open(path, FILE_READ);
    if (!f) return "";
    int n = 0; String out;
    while (f.available()) {
        String l = f.readStringUntil('\n');
        if (n == idx) { out = l; break; }
        ++n;
    }
    f.close();
    out.trim();
    return out;
}

inline void clear(const char* path) { LittleFS.remove(path); }

inline size_t usedBytes()  { return LittleFS.usedBytes(); }
inline size_t totalBytes() { return LittleFS.totalBytes(); }

} // namespace Storage
