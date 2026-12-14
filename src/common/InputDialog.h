#pragma once
#include <windows.h>
#include <string>

class InputDialog {
public:
    // Show input dialog and return entered value
    static bool Show(HWND hwndParent, const wchar_t* title,
                    const wchar_t* prompt, int& value);

    static bool Show(HWND hwndParent, const wchar_t* title,
                    const wchar_t* prompt, float& value);

    // Free-form text; the dialog stays open until validate accepts the entry
    using Validator = bool (*)(const wchar_t* text);
    static bool Show(HWND hwndParent, const wchar_t* title,
                    const wchar_t* prompt, std::wstring& value,
                    Validator validate, const wchar_t* invalidMessage);

private:
    static INT_PTR CALLBACK DialogProc(HWND hwnd, UINT msg,
                                      WPARAM wParam, LPARAM lParam);

    struct DialogData {
        const wchar_t* prompt;
        std::wstring value;
        bool isFloat;
        Validator validate = nullptr;
        const wchar_t* invalidMessage = nullptr;
    };
};
