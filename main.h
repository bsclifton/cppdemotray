#ifndef CPPDEMOTRAY_MAIN_H_
#define CPPDEMOTRAY_MAIN_H_

#include <windows.h>
#include <Shellapi.h>
#include <memory.h>

#define TRAYICONID 1          // ID number for the Notify Icon
#define SWM_TRAYMSG	WM_APP    // the message ID sent to our window
#define SWM_SHOW (WM_APP + 1)   // show the window
#define SWM_HIDE (WM_APP + 2)   // hide the window
#define SWM_EXIT (WM_APP + 3)   // close the window
#define SWM_START (WM_APP + 4)  // start service
#define SWM_STOP (WM_APP + 5)   // stop service
#define SWM_SERVERLIST (WM_APP + 6)
#define SWM_LOCATIONS (WM_APP + 7)

extern BOOL InitInstance(HINSTANCE hInstance,int nCmdShow);
extern void ServiceStart(HWND hWnd);
extern void ServiceStop(HWND hWnd);
extern void ShowContextMenu(HWND hWnd);
extern void UpdateStatus(HWND hWnd);
extern void ShowContextMenu(HWND hWnd);
extern void GetServerList(HWND hWnd);
extern void HandleCityClicked(HWND hWnd,int city_id);

#endif  // CPPDEMOTRAY_MAIN_H_
