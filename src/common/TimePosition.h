#pragma once
#include <windows.h>
#include <cstdint>
#include <cwchar>
#include <cwctype>

// Time positions shown to the user as hh:mm:ss.mmm, and typed back in a
// shortened form: "5.35" is 5.35 s, "2:5.45" is 2 min 5.45 s and
// "1:02:05.450" is the full form. Only the last field may have a fraction.
namespace winsap {

// Truncates to whole milliseconds so a position never reads later than it is.
inline void FormatTimePosition(int64_t samples, DWORD samplingRate,
                               wchar_t* buffer, size_t bufferLength)
{
    if (samplingRate == 0) samplingRate = 8000;
    if (samples < 0) samples = 0;
    const int64_t totalMs = samples * 1000 / static_cast<int64_t>(samplingRate);
    swprintf_s(buffer, bufferLength, L"%02lld:%02lld:%02lld.%03lld",
               totalMs / 3600000, (totalMs / 60000) % 60,
               (totalMs / 1000) % 60, totalMs % 1000);
}

inline bool ParseTimePosition(const wchar_t* text, double& seconds)
{
    if (!text) return false;
    while (iswspace(*text)) ++text;

    double fields[3] = {};
    int count = 0;
    bool hasFraction = false;
    const wchar_t* p = text;
    for (;;) {
        if (count == 3) return false;
        double value = 0.0;
        bool digits = false;
        while (iswdigit(*p)) {
            value = value * 10.0 + (*p - L'0');
            digits = true;
            ++p;
        }
        if (*p == L'.') {
            ++p;
            double scale = 0.1;
            while (iswdigit(*p)) {
                value += (*p - L'0') * scale;
                scale *= 0.1;
                digits = true;
                ++p;
            }
            hasFraction = true;
        }
        if (!digits) return false;
        fields[count++] = value;
        if (*p != L':') break;
        if (hasFraction) return false;
        ++p;
    }
    while (iswspace(*p)) ++p;
    if (*p != L'\0') return false;

    // Leading fields are hours/minutes; anything past them must stay below 60
    // so a mistyped field is reported instead of silently carried over.
    double total = 0.0;
    for (int i = 0; i < count; i++) {
        if (i > 0 && fields[i] >= 60.0) return false;
        total = total * 60.0 + fields[i];
    }
    seconds = total;
    return true;
}

}  // namespace winsap
