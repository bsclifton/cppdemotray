#include "main.h"
#include "resource.h"

#include <string>

HWND hTrayDialog;
NOTIFYICONDATA niData;
SC_HANDLE hServiceManager;
SERVICE_STATUS hServiceStatus;
HICON hRunningIcon, hStoppedIcon, hPendingIcon;

#define SERVICE_NAME L"CppWindowsService"
#define PROGRAM_NAME L"Cpp Tray Program"

int WINAPI wWinMain(HINSTANCE hInstance,
                    HINSTANCE hPrevInstance,
                    LPWSTR lpCmdLine,
                    int nShowCmd) {
  if (!InitInstance(hInstance, nShowCmd)) {
    return 0;
  }

  MSG msg;
  while (GetMessage(&msg, 0, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
    UpdateStatus(hTrayDialog);
  }

  return static_cast<int>(msg.wParam);
}

int WINAPI EventHandler(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
  switch (uMsg) {
    case SWM_TRAYMSG:
      switch (lParam) {
        case WM_LBUTTONDBLCLK:
          ShowWindow(hWnd, SW_RESTORE);
          break;
        case WM_RBUTTONDOWN:
        case WM_CONTEXTMENU:
          ShowContextMenu(hWnd);
          break;
      }
      break;

    case WM_SYSCOMMAND:
      if ((wParam & 0xFFF0) == SC_MINIMIZE) {
        ShowWindow(hWnd, SW_HIDE);
        return TRUE;
      }
      break;

    case WM_COMMAND: {
      int wmId = LOWORD(wParam);
      int wmEvent = HIWORD(wParam);

      switch (wmId) {
        case SWM_SHOW:
          ShowWindow(hWnd, SW_RESTORE);
          break;

        case SWM_HIDE:
        case IDOK:
          ShowWindow(hWnd, SW_HIDE);
          break;

        case SWM_EXIT:
          DestroyWindow(hWnd);
          break;

        case SWM_START:
        case BTN_START:
          ServiceStart(hWnd);
          break;

        case SWM_STOP:
        case BTN_STOP:
          ServiceStop(hWnd);
          break;
      }
      return TRUE;
    }

    case WM_CLOSE:
      DestroyWindow(hWnd);
      break;

    case WM_DESTROY:
      niData.uFlags = 0;
      Shell_NotifyIcon(NIM_DELETE, &niData);
      PostQuitMessage(0);
      break;
  }

  return FALSE;
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) {
  // Icons included are by Neurovit
  // Part of the Simplicio pack
  // https://icon-icons.com/pack/simplicio/1786
  // > "Player play"
  hRunningIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON2));
  // > "Player stop"
  hStoppedIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON1));
  // > "Notification warning"
  hPendingIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_ICON3));

  hTrayDialog = CreateDialog(hInstance, MAKEINTRESOURCE(IDD_DIALOG1),
                             HWND_DESKTOP, (DLGPROC)EventHandler);
  if (!hTrayDialog) {
    return FALSE;
  }

  hServiceManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);
  if (!hServiceManager) {
    int result =
        MessageBox(hTrayDialog,
                   L"Failed to connect to service. Continue launching program?",
                   L"Error", MB_YESNO | MB_ICONINFORMATION);
    if (result == IDNO) {
      return FALSE;
    }
  }

  UpdateStatus(hTrayDialog);

  memset(&niData, 0, sizeof(NOTIFYICONDATA));
  niData.cbSize = sizeof(NOTIFYICONDATA);
  wcscpy_s<128>(niData.szTip, PROGRAM_NAME);
  niData.uID = TRAYICONID;
  niData.uFlags = (NIF_ICON | NIF_MESSAGE | NIF_TIP);
  niData.hIcon = (hServiceStatus.dwCurrentState == SERVICE_RUNNING)
                     ? hRunningIcon
                     : hStoppedIcon;
  niData.hWnd = hTrayDialog;
  niData.uCallbackMessage = SWM_TRAYMSG;

  Shell_NotifyIcon(NIM_ADD, &niData);
  return TRUE;
}

void ServiceStart(HWND hWnd) {
  SC_HANDLE hService =
      OpenService(hServiceManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
  BOOL success = StartService(hService, 0, NULL);
  if (!success) {
    std::wstring error_message;
    DWORD dwError = GetLastError();

    switch (dwError) {
      case ERROR_ACCESS_DENIED:
        error_message =
            L"The handle does not have the SERVICE_START access right";
        break;
      case ERROR_INVALID_HANDLE:
        error_message = L"The handle is invalid";
        break;
      case ERROR_FILE_NOT_FOUND:
        error_message = L"The service binary file could not be found";
        break;
      case ERROR_PATH_NOT_FOUND:
        error_message = L"The service binary file could not be found";
        break;
      case ERROR_SERVICE_ALREADY_RUNNING:
        error_message = L"An instance of the service is already running";
        break;
      case ERROR_SERVICE_DATABASE_LOCKED:
        error_message = L"The database is locked";
        break;
      default:
        error_message = L"Unknown error: " + std::to_wstring(dwError);
        break;
    }

    MessageBox(hWnd, error_message.c_str(), L"Error Starting Service",
               MB_ICONERROR);
  }

  CloseServiceHandle(hService);
}

void ServiceStop(HWND hWnd) {
  SC_HANDLE hService =
      OpenService(hServiceManager, SERVICE_NAME, SERVICE_ALL_ACCESS);
  SERVICE_STATUS service_status;
  BOOL success =
      ControlService(hService, SERVICE_CONTROL_STOP, &service_status);

  if (!success) {
    std::wstring error_message;
    DWORD dwError = GetLastError();

    switch (dwError) {
      case ERROR_ACCESS_DENIED:
        error_message = L"The handle does not have the required access";
        break;
      case ERROR_DEPENDENT_SERVICES_RUNNING:
        error_message =
            L"The service cannot be stopped because other running services are "
            L"dependent on it";
        break;
      case ERROR_INVALID_HANDLE:
        error_message =
            L"The specified handle was not obtained using CreateService or "
            L"OpenService, or the handle is no longer valid";
        break;
      case ERROR_INVALID_PARAMETER:
        error_message = L"The requested control code is undefined";
        break;
      case ERROR_INVALID_SERVICE_CONTROL:
        error_message =
            L"The requested control code is not valid, or it is unacceptable "
            L"to the service";
        break;
      case ERROR_SERVICE_CANNOT_ACCEPT_CTRL:
        error_message =
            L"The requested control code cannot be sent to the service "
            L"because the state of the service is SERVICE_STOPPED, "
            L"SERVICE_START_PENDING, or SERVICE_STOP_PENDING";
        break;
      case ERROR_SERVICE_NOT_ACTIVE:
        error_message = L"The service has not been started";
        break;
      case ERROR_SERVICE_REQUEST_TIMEOUT:
        error_message =
            L"The process for the service was started, but it did not call "
            L"StartServiceCtrlDispatcher, or the thread that called "
            L"StartServiceCtrlDispatcher may be blocked in a control handler "
            L"function";
        break;
      case ERROR_SHUTDOWN_IN_PROGRESS:
        error_message = L"The system is shutting down";
        break;
      default:
        error_message = L"Unknown error: " + std::to_wstring(dwError);
        break;
    }
    MessageBox(hWnd, error_message.c_str(), L"Error Stopping Service",
               MB_ICONERROR);
  }
  CloseServiceHandle(hService);
}

void ShowContextMenu(HWND hWnd) {
  POINT pt;
  GetCursorPos(&pt);

  HMENU hMenu = CreatePopupMenu();
  if (hMenu) {
    UpdateStatus(hWnd);

    if (IsWindowVisible(hWnd)) {
      InsertMenu(hMenu, -1, MF_BYPOSITION, SWM_HIDE, L"Hide Control Panel");
    } else {
      InsertMenu(hMenu, -1, MF_BYPOSITION, SWM_SHOW, L"Open Control Panel");
    }

    if (hServiceStatus.dwCurrentState == SERVICE_RUNNING) {
      InsertMenu(hMenu, -1, MF_BYPOSITION, SWM_STOP, L"Stop Service");
    } else if (hServiceStatus.dwCurrentState == SERVICE_STOPPED) {
      InsertMenu(hMenu, -1, MF_BYPOSITION, SWM_START, L"Start Service");
    }

    InsertMenu(hMenu, -1, MF_BYPOSITION, SWM_EXIT, L"Exit");

    // Important to make this foreground
    SetForegroundWindow(hWnd);
    TrackPopupMenu(hMenu, TPM_BOTTOMALIGN, pt.x, pt.y, 0, hWnd, NULL);
    DestroyMenu(hMenu);
  }
}

void UpdateStatus(HWND hWnd) {
  HWND hStartButton = GetDlgItem(hWnd, BTN_START);
  HWND hStopButton = GetDlgItem(hWnd, BTN_STOP);
  SC_HANDLE hService =
      OpenService(hServiceManager, SERVICE_NAME, SERVICE_QUERY_STATUS);
  BOOL success = QueryServiceStatus(hService, &hServiceStatus);
  CloseServiceHandle(hService);
  if (!success) {
    DWORD dwError = GetLastError();
    switch (dwError) {
      case ERROR_ACCESS_DENIED:
        break;
      case ERROR_INVALID_HANDLE:
        break;
    }

    // TODO: handle error here (optional)
    return;
  }

  // Set icon based on status
  // For more info, see https://learn.microsoft.com/en-us/windows/win32/api/winsvc/ns-winsvc-service_status
  switch (hServiceStatus.dwCurrentState) {
    case SERVICE_START_PENDING:
      EnableWindow(hStartButton, FALSE);
      EnableWindow(hStopButton, FALSE);
      SetWindowText(hWnd, L"Starting...");

      if (niData.hIcon != hPendingIcon) {
        niData.hIcon = hPendingIcon;
        Shell_NotifyIcon(NIM_MODIFY, &niData);
        SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hPendingIcon);
        SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hPendingIcon);
      }
      break;

    case SERVICE_RUNNING:
      EnableWindow(hStartButton, FALSE);
      EnableWindow(hStopButton, TRUE);
      SetWindowText(hWnd, L"Running");

      if (niData.hIcon != hRunningIcon) {
        niData.hIcon = hRunningIcon;
        Shell_NotifyIcon(NIM_MODIFY, &niData);
        SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hRunningIcon);
        SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hRunningIcon);
      }
      break;

    case SERVICE_STOP_PENDING:
      EnableWindow(hStartButton, FALSE);
      EnableWindow(hStopButton, FALSE);
      SetWindowText(hWnd, L"Stopping...");

      if (niData.hIcon != hPendingIcon) {
        niData.hIcon = hPendingIcon;
        Shell_NotifyIcon(NIM_MODIFY, &niData);
        SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hPendingIcon);
        SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hPendingIcon);
      }
      break;

    case SERVICE_STOPPED:
    default:
      EnableWindow(hStartButton, TRUE);
      EnableWindow(hStopButton, FALSE);
      SetWindowText(hWnd, L"Stopped");

      if (niData.hIcon != hStoppedIcon) {
        niData.hIcon = hStoppedIcon;
        Shell_NotifyIcon(NIM_MODIFY, &niData);
        SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hStoppedIcon);
        SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hStoppedIcon);
      }
      break;
  }
}
