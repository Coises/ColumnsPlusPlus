// This file is part of Columns++ for Notepad++.
// Copyright 2023, 2024 by Randall Joseph Fellmy <software@coises.com>, <http://www.coises.com/software/>

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// at your option any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#include <chrono>
#include "ColumnsPlusPlus.h"
using namespace NPP;

static ColumnsPlusPlusData data;

static bool bypassNotifications = false;
static bool fileIsOpening = false;
static bool startupOrShutdown = true;

static bool getScintillaPointers() {
    int currentEdit = 0;
    SendMessage(data.nppData._nppHandle, NPPM_GETCURRENTSCINTILLA, 0, reinterpret_cast<LPARAM>(&currentEdit));
    if (currentEdit != 0 && currentEdit != 1) return false;
    data.activeScintilla = currentEdit ? data.nppData._scintillaSecondHandle : data.nppData._scintillaMainHandle;
    if (!IsWindow(data.activeScintilla)) return false;
    data.pointerScintilla = SendMessage(data.activeScintilla, static_cast<UINT>(Scintilla::Message::GetDirectPointer), 0, 0);
    data.sci.SetFnPtr(data.directStatusScintilla, data.pointerScintilla);
    data.sci.SetStatus(Scintilla::Status::Ok);  // C-interface code can ignore an error status, which would cause the C++ interface to raise an exception 
    return true;
}

static void cmdWrap(void (ColumnsPlusPlusData::* cmdFunction)()) {
    bypassNotifications = true;
    getScintillaPointers();
    (data.*cmdFunction)();
    bypassNotifications = false;
}

static LRESULT __stdcall nppSubclassProcedure(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR) {
    if (uMsg == WM_NCDESTROY) /* in case NPPN_SHUTDOWN was never received */
        RemoveWindowSubclass(hWnd, nppSubclassProcedure, uIdSubclass);
    else if (uMsg == WM_COMMAND && lParam == 0) switch (LOWORD(wParam)) {
    case IDM_EDIT_PASTE:
        bypassNotifications = true;
        if (getScintillaPointers()) data.beforePaste();
        bypassNotifications = false;
        break;
    }
    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

void __stdcall catchSelectionMouseUp(HWND hwnd, UINT, UINT_PTR uIDEvent, DWORD) {
    if (GetKeyState(VK_LBUTTON) & 0x8000) return;
    KillTimer(hwnd, uIDEvent);
    bypassNotifications = true;
    if (getScintillaPointers()) data.afterSelectionMouseUp();
    bypassNotifications = false;
}

static NPP::ShortcutKey SKUp      { true, true, false, VK_UP    };
static NPP::ShortcutKey SKLeft    { true, true, false, VK_LEFT  };
static NPP::ShortcutKey SKEnclose { true, true, false, VK_HOME  };
static NPP::ShortcutKey SKExtend  { true, true, false, VK_END   };
static NPP::ShortcutKey SKRight   { true, true, false, VK_RIGHT };
static NPP::ShortcutKey SKDown    { true, true, false, VK_DOWN  };

static struct MenuDefinition {
    FuncItem elasticEnabled          = {TEXT("Elastic tabstops"                   ), []() {cmdWrap(&ColumnsPlusPlusData::toggleElasticEnabled  );}, 0, false, 0};
    FuncItem elasticProfile          = {TEXT("Profile..."                         ), []() {cmdWrap(&ColumnsPlusPlusData::showElasticProfile    );}, 0, false, 0};
    FuncItem separatorElastic        = {TEXT("---"                                ), 0                                                            , 0, false, 0};
    FuncItem search                  = {TEXT("Search..."                          ), []() {cmdWrap(&ColumnsPlusPlusData::showSearchDialog      );}, 0, false, 0};
    FuncItem addNumbers              = {TEXT("Add numbers..."                     ), []() {cmdWrap(&ColumnsPlusPlusData::addNumbers            );}, 0, false, 0};
    FuncItem averageNumbers          = {TEXT("Average numbers..."                 ), []() {cmdWrap(&ColumnsPlusPlusData::averageNumbers        );}, 0, false, 0};
    FuncItem calculate               = {TEXT("Calculate..."                       ), []() {cmdWrap(&ColumnsPlusPlusData::calculate             );}, 0, false, 0};
    FuncItem timestamps              = {TEXT("Timestamps..."                      ), []() {cmdWrap(&ColumnsPlusPlusData::convertTimestamps     );}, 0, false, 0};
    FuncItem separatorAlign          = {TEXT("---"                                ), 0                                                            , 0, false, 0};
    FuncItem alignLeft               = {TEXT("Align left"                         ), []() {cmdWrap(&ColumnsPlusPlusData::alignLeft             );}, 0, false, 0};
    FuncItem alignRight              = {TEXT("Align right"                        ), []() {cmdWrap(&ColumnsPlusPlusData::alignRight            );}, 0, false, 0};
    FuncItem alignNumeric            = {TEXT("Align numeric"                      ), []() {cmdWrap(&ColumnsPlusPlusData::alignNumeric          );}, 0, false, 0};
    FuncItem alignCustom             = {TEXT("Align..."                           ), []() {cmdWrap(&ColumnsPlusPlusData::alignCustom           );}, 0, false, 0};
    FuncItem separatorSort           = {TEXT("---"                                ), 0                                                            , 0, false, 0};
    FuncItem sortAscendingBinary     = {TEXT("Sort ascending (binary)"            ), []() {cmdWrap(&ColumnsPlusPlusData::sortAscendingBinary   );}, 0, false, 0};
    FuncItem sortDescendingBinary    = {TEXT("Sort descending (binary)"           ), []() {cmdWrap(&ColumnsPlusPlusData::sortDescendingBinary  );}, 0, false, 0};
    FuncItem sortAscendingLocale     = {TEXT("Sort ascending (locale)"            ), []() {cmdWrap(&ColumnsPlusPlusData::sortAscendingLocale   );}, 0, false, 0};
    FuncItem sortDescendingLocale    = {TEXT("Sort descending (locale)"           ), []() {cmdWrap(&ColumnsPlusPlusData::sortDescendingLocale  );}, 0, false, 0};
    FuncItem sortAscendingNumeric    = {TEXT("Sort ascending (numeric)"           ), []() {cmdWrap(&ColumnsPlusPlusData::sortAscendingNumeric  );}, 0, false, 0};
    FuncItem sortDescendingNumeric   = {TEXT("Sort descending (numeric)"          ), []() {cmdWrap(&ColumnsPlusPlusData::sortDescendingNumeric );}, 0, false, 0};
    FuncItem sortCustom              = {TEXT("Sort..."                            ), []() {cmdWrap(&ColumnsPlusPlusData::sortCustom            );}, 0, false, 0};
    FuncItem separatorConvert        = {TEXT("---"                                ), 0                                                            , 0, false, 0};
    FuncItem convertTabsToSpaces     = {TEXT("Convert tabs to spaces"             ), []() {cmdWrap(&ColumnsPlusPlusData::tabsToSpaces          );}, 0, false, 0};
    FuncItem separatedValuesToTabs   = {TEXT("Convert separated values to tabs..."), []() {cmdWrap(&ColumnsPlusPlusData::separatedValuesToTabs );}, 0, false, 0};
    FuncItem tabsToSeparatedValues   = {TEXT("Convert tabs to separated values..."), []() {cmdWrap(&ColumnsPlusPlusData::tabsToSeparatedValues );}, 0, false, 0};
    FuncItem separatorSettings       = {TEXT("---"                                ), 0                                                            , 0, false, 0};
    FuncItem decimalSeparatorIsComma = {TEXT("Decimal separator is comma"         ), []() {cmdWrap(&ColumnsPlusPlusData::toggleDecimalSeparator);}, 0, false, 0};
    FuncItem timeFormats             = {TEXT("Time formats..."                    ), []() {cmdWrap(&ColumnsPlusPlusData::showTimeFormatsDialog );}, 0, false, 0};
    FuncItem options                 = {TEXT("Options..."                         ), []() {cmdWrap(&ColumnsPlusPlusData::showOptionsDialog     );}, 0, false, 0};
    FuncItem about                   = {TEXT("Help/About..."                      ), []() {cmdWrap(&ColumnsPlusPlusData::showAboutDialog       );}, 0, false, 0};
    FuncItem selectUp                = {TEXT("Select Up"        ), []() {cmdWrap(&ColumnsPlusPlusData::selectUp     );}, 0, false, &SKUp     };
    FuncItem selectLeft              = {TEXT("Select Left"      ), []() {cmdWrap(&ColumnsPlusPlusData::selectLeft   );}, 0, false, &SKLeft   };
    FuncItem selectRight             = {TEXT("Select Right"     ), []() {cmdWrap(&ColumnsPlusPlusData::selectRight  );}, 0, false, &SKRight  };
    FuncItem selectDown              = {TEXT("Select Down"      ), []() {cmdWrap(&ColumnsPlusPlusData::selectDown   );}, 0, false, &SKDown   };
    FuncItem selectEnclose           = {TEXT("Enclose Selection"), []() {cmdWrap(&ColumnsPlusPlusData::selectEnclose);}, 0, false, &SKEnclose};
    FuncItem selectExtend            = {TEXT("Extend Selection" ), []() {cmdWrap(&ColumnsPlusPlusData::selectExtend );}, 0, false, &SKExtend };
} menuDefinition;

BOOL APIENTRY DllMain(HINSTANCE instance, DWORD reasonForCall, LPVOID) {
    try {
        switch (reasonForCall) {
            case DLL_PROCESS_ATTACH:
                data.dllInstance = instance;
                bypassNotifications = false;
                startupOrShutdown = true;
                break;

            case DLL_PROCESS_DETACH:
                break;

            case DLL_THREAD_ATTACH:
                break;

            case DLL_THREAD_DETACH:
                break;
        }
    }
    catch (...) { return FALSE; }
    return TRUE;
}

extern "C" __declspec(dllexport) void setInfo(NppData nppData) {
    data.nppData = nppData;
    data.directStatusScintilla = reinterpret_cast<Scintilla::FunctionDirect>
        (SendMessage(data.nppData._scintillaMainHandle, static_cast<UINT>(Scintilla::Message::GetDirectStatusFunction), 0, 0));
    data.initializeBuiltinElasticTabstopsProfiles();
    data.loadConfiguration();
}

extern "C" __declspec(dllexport) const TCHAR * getName() {
    return TEXT("Columns++");
}

extern "C" __declspec(dllexport) FuncItem * getFuncsArray(int *n) {
    *n = sizeof(MenuDefinition) / sizeof(FuncItem);
    return &menuDefinition.elasticEnabled;
}


extern "C" __declspec(dllexport) void beNotified(SCNotification *np) {

    if (bypassNotifications) return;

    bypassNotifications = true;

    auto*& scnp = reinterpret_cast<Scintilla::NotificationData*&>(np);
    auto*& nmhdr = reinterpret_cast<NMHDR*&>(np);

    switch (scnp->nmhdr.code) {
        
    case Scintilla::Notification::Modified:
        data.scnModified(scnp);
        break;

    case Scintilla::Notification::UpdateUI:
        data.scnUpdateUI(scnp);
        break;

    case Scintilla::Notification::Zoom:
        data.scnZoom(scnp);
        break;

    default:
      
        switch (nmhdr->code) {

        case NPPN_BEFORESHUTDOWN:
            startupOrShutdown = true;
            break;

        case NPPN_BUFFERACTIVATED:
            if (!startupOrShutdown && !fileIsOpening) {
                if (getScintillaPointers()) data.bufferActivated();
            }
            break;

        case NPPN_CANCELSHUTDOWN:
            startupOrShutdown = false;
            break;

        case NPPN_FILEBEFOREOPEN:
            fileIsOpening = true;
            break;

        case NPPN_FILECLOSED:
            data.fileClosed(nmhdr);
            break;

        case NPPN_FILEOPENED:
            fileIsOpening = false;
            data.fileOpened(nmhdr);
            break;

        case NPPN_GLOBALMODIFIED:
            data.modifyAll(nmhdr);
            break;

        case NPPN_READY:
            data.aboutMenuItem            = menuDefinition.about                  ._cmdID;
            data.decimalSeparatorMenuItem = menuDefinition.decimalSeparatorIsComma._cmdID;
            data.elasticEnabledMenuItem   = menuDefinition.elasticEnabled         ._cmdID;
            data.clipFormatRectangular    = static_cast<CLIPFORMAT>(RegisterClipboardFormat(L"MSDEVColumnSelect"));
            data.buildSelectionMenu(static_cast<int>((&menuDefinition.about - &menuDefinition.elasticEnabled) + 1),
                                    static_cast<int>((&menuDefinition.search - &menuDefinition.elasticEnabled)));
            try { (void) std::format(L"{0:%F} {0:%T}", std::chrono::utc_clock::time_point(std::chrono::utc_clock::duration(0))); }
            catch (...) /* Remove Timestamps command on older systems where it doesn't work */ {
                RemoveMenu(reinterpret_cast<HMENU>(SendMessage(data.nppData._nppHandle, NPPM_GETMENUHANDLE, 0, 0)),
                           menuDefinition.timestamps._cmdID, MF_BYCOMMAND);
            }
            data.getReleases();
            if (data.showOnMenuBar) data.moveMenuToMenuBar();
            startupOrShutdown = false;
            if (!SendMessage(data.nppData._nppHandle, NPPM_ALLOCATEINDICATOR, 1, reinterpret_cast<LPARAM>(&data.searchData.allocatedIndicator)))
                data.searchData.allocatedIndicator = 0;
            data.searchData.customIndicator = data.searchData.forceUserIndicator || !data.searchData.allocatedIndicator ? data.searchData.userIndicator
                                                                                                                        : data.searchData.allocatedIndicator;
            if (data.searchData.indicator < 21) data.searchData.indicator = data.searchData.customIndicator;
            HMODULE thisModule;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, 
                               reinterpret_cast<LPCWSTR>(data.dllInstance), &thisModule);
            SetWindowSubclass(data.nppData._nppHandle, nppSubclassProcedure, 0, 0);
            {
                // Delaying the initial bufferActivated call by using PostMessage to trigger it
                // avoids a rare but fatal crash in Scintilla rendering. The cause appears to be
                // "too many" layout changes at once. It only happens with DirectWrite rendering.
                static WNDCLASS wc = { 0 };
                wc.hInstance       = data.dllInstance;
                wc.lpszClassName   = L"Coises.ColumnsPlusPlus.ReadyMessage";
                wc.lpfnWndProc     = [](HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) -> LRESULT {
                    if (uMsg == WM_USER + 1) {
                        bypassNotifications = true;
                        if (getScintillaPointers()) data.bufferActivated();
                        bypassNotifications = false;
                        DestroyWindow(hWnd);
                        UnregisterClass(wc.lpszClassName, wc.hInstance);
                        return 0;
                    }
                    return DefWindowProc(hWnd, uMsg, wParam, lParam);
                };
                RegisterClass(&wc);
                HWND hWndMsg = CreateWindowEx(0, wc.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, 0, data.dllInstance, 0);
                if (hWndMsg) PostMessage(hWndMsg, WM_USER + 1, 0, 0);
            }
            break;

        case NPPN_SHUTDOWN:
            RemoveWindowSubclass(data.nppData._nppHandle, nppSubclassProcedure, 0);
            data.saveConfiguration();
            break;

        }

    }

    bypassNotifications = false;

}

extern "C" __declspec(dllexport) LRESULT messageProc(UINT, WPARAM, LPARAM) {return TRUE;}
extern "C" __declspec(dllexport) BOOL isUnicode() {return TRUE;}
