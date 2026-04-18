#include <Windows.h>
#include <string>
#include <dwmapi.h>
#include <Uxtheme.h>
#include <CommCtrl.h>
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "Uxtheme.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(linker, "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")
using namespace std;
int style_ = 0, havehandle = 0, lastanswer = 0, isDarkThemeEnabled = false, True = true;
wstring message_, title_;
WNDPROC originalProc, originalbtnProc;
HHOOK g_hHook;
HWND hwnd,hwnd_;
WNDCLASSEXW wc;
MSG msg;
//未公开函数定义。
typedef int(__stdcall* SetPreferredAppModeProc)(int);
SetPreferredAppModeProc SetPreferredAppMode = (SetPreferredAppModeProc)GetProcAddress(LoadLibraryExW(L"uxtheme.dll", 0, 2048), MAKEINTRESOURCEA(135));
typedef NTSTATUS(WINAPI* PRtlGetVersion)(PRTL_OSVERSIONINFOEXW);
PRtlGetVersion RtlGetVersion = (PRtlGetVersion)GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion");
RTL_OSVERSIONINFOEXW os = { sizeof(RTL_OSVERSIONINFOEXW) };
int ShowMessageBoxThread(HWND hwnd, LPCWSTR message, LPCWSTR title, int style, LPCWSTR checkbox=L"") {
	RtlGetVersion(&os);
	lastanswer = -1;
	message_ = (message == NULL ? L"错误" : message);
	title_ = title; style_ = style; hwnd_ = hwnd;
	havehandle = 0;
	CreateThread(0, 0, [](LPVOID lpParam) -> unsigned long {
		g_hHook = SetWindowsHookExW(5, [](int nCode, WPARAM wParam, LPARAM lParam) {
			if (nCode == HCBT_CREATEWND || nCode == HCBT_ACTIVATE) {
				havehandle = (int)wParam;
				ShowWindow(HWND(wParam), SW_HIDE);
				UnhookWindowsHookEx(g_hHook);
			}
			return CallNextHookEx(g_hHook, nCode, wParam, lParam); }, 0, GetCurrentThreadId());
		lastanswer = MessageBoxExW(hwnd_, message_.c_str(), title_.c_str(), style_|MB_SETFOREGROUND, MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED));
		return true; }, 0, 0, 0);
	while (!havehandle) {
		//不稳定的消息循环，等钩子函数把havehandle设为非0。
		if (hwnd) {
			GetMessageW(&msg, 0, 0, 0);
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {
			Sleep(1);
		}
	}
	HWND hmsg = HWND(havehandle);
	havehandle = 0;
	SetWindowLongPtrW(hmsg, -20, GetWindowLongPtrW(hmsg, -20) | WS_EX_APPWINDOW);
	SetFocus(0);
	RECT rect;
	GetWindowRect(hmsg, &rect);
	originalProc = WNDPROC(SetWindowLongPtrW(hmsg, -4, LONG_PTR(WNDPROC([](HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) -> LRESULT {
		int DarkColor = 0x000000; //当背景颜色设为0时，DwmExtendFrameIntoClientArea才会生效，否则Mica效果不会应用。
		switch (msg) {
		case WM_PAINT: {
			return DefWindowProcW(hwnd, msg, wParam, lParam);
		}
		case WM_COMMAND: {
			if (wParam == IDHELP) { //为下文做铺垫。
				//对了，这个按钮虽然叫IDHELP，但它根本不是帮助按钮，它是一个伪装成帮助按钮的复选框，除非你选中它，否则你连确定按钮都点不了。
				EnableWindow(GetDlgItem(hwnd,IDOK), SendMessageW(GetDlgItem(hwnd,IDHELP), BM_GETCHECK, 0, 0)== BST_CHECKED);
				SetFocus(GetDlgItem(hwnd, IDOK));
				return 1;
			}
			break;
		}
		case WM_RBUTTONUP: {
			POINT point;
			GetCursorPos(&point);
			int cmd = TrackPopupMenu(GetSystemMenu(hwnd, false), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, point.x, point.y, 0, hwnd, 0);
			if (cmd) {
				SendMessageW(hwnd, WM_SYSCOMMAND, cmd, 0);
			}
			break;
		}
		case WM_LBUTTONDOWN: {
			ReleaseCapture();
			SendMessageW(hwnd, WM_SYSCOMMAND, SC_MOVE | HTCAPTION, 0);
			break;
		}
		case WM_CTLCOLORSTATIC:
		case WM_CTLCOLORBTN: {
			SetTextColor((HDC)wParam, isDarkThemeEnabled ? RGB(240, 240, 240) : RGB(0,0,0));
			SetBkColor((HDC)wParam, isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240));
			return (INT_PTR)CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240));
		}
		case WM_ERASEBKGND: {
			RECT rect;
			GetClientRect(hwnd, &rect);
			FillRect(HDC(wParam), &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			return 1;
		}
		case WM_SETTINGCHANGE: {
			HKEY hKey;
			DWORD valueSize = sizeof(DWORD);
			RegOpenKeyExW(HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey);
			LONG result = RegGetValueW(hKey, 0, L"AppsUseLightTheme", RRF_RT_REG_DWORD, 0, &isDarkThemeEnabled, &valueSize);
			RegCloseKey(hKey);
			if (result == ERROR_SUCCESS) {
				isDarkThemeEnabled = (!isDarkThemeEnabled);
			}
			EnumChildWindows(hwnd, WNDENUMPROC([](HWND hWnd, LPARAM lparam) -> BOOL {
				if (GetDlgCtrlID(hWnd) == IDHELP) { //救命按钮特殊对待。
					SetWindowTheme(hWnd, L"\0", L"\0");
				}
				else {
					if (isDarkThemeEnabled) {
						SetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
					}
					else {
						SetWindowTheme(hWnd, L"Explorer", NULL);
					}
				}
				return true; }), 0);
			RECT rect;
			GetClientRect(hwnd, &rect);
			MARGINS margins = { -1 };
			if (isDarkThemeEnabled) {
				if ((os.dwBuildNumber < 18362) && (os.dwBuildNumber >= 17763)) {
					SetPropW(hwnd, L"UseImmersiveDarkModeColors", HANDLE(isDarkThemeEnabled));
				}
				else if ((os.dwBuildNumber >= 18362) && (os.dwBuildNumber < 19041)) {
					DwmSetWindowAttribute(hwnd, 19, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				}
				else if (os.dwBuildNumber >= 19041) {
					DwmSetWindowAttribute(hwnd, 20, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				}
				FillRect(GetDC(hwnd), &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			}
			else {
				margins = { 0 };
				DwmSetWindowAttribute(hwnd, 20, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				FillRect(GetDC(hwnd), &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			}
			DwmExtendFrameIntoClientArea(hwnd, &margins);
			DwmSetWindowAttribute(hwnd, 1029, &True, sizeof(True));
			enum class SystemBackdropType { Auto, None, Mica, Acrylic, Tabbed } value = SystemBackdropType::Mica;
			DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &value, sizeof value);
			break;
		}
		}
		return CallWindowProcW(originalProc, hwnd, msg, wParam, lParam);
		}))));
	SendMessageW(hmsg, WM_SETTINGCHANGE, 0, 0);
	HWND tmph = FindWindowExW(hmsg, FindWindowExW(hmsg, 0, L"Static", 0), L"Static", 0);
	RECT rc;
	if (!tmph) {
		tmph = FindWindowExW(hmsg, 0, L"Static", 0);
	}
	GetWindowRect(tmph, &rc);
	HDC hdc = GetDC(hmsg);
	HFONT of = (HFONT)SelectObject(hdc, CreateFontA(22, 0, 0, 0, FW_NORMAL, 0, 0, 0, 1, 0, 0, 0, 0, "微软雅黑"));
	RECT rctext = { 0, 0, rc.right - rc.left, 1 };
	DrawTextW(hdc, message_.c_str(), -1, &rctext, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_LEFT);
	SelectObject(hdc, of);
	int h = rctext.bottom - rctext.top, pixels = h - (rc.bottom - rc.top), yoffset = 8,by=0;
	ScreenToClient(hmsg, (LPPOINT)&rc);
	ScreenToClient(hmsg, ((LPPOINT)&rc) + 1);
	SetWindowPos(tmph, 0, rc.left, rc.top - 2, rc.right - rc.left, h, SWP_NOZORDER);
	SendMessageW(tmph, WM_SETFONT, WPARAM(CreateFontA(22, 0, 0, 0, FW_NORMAL, 0, 0, 0, 1, 0, 0, 0, 0, "微软雅黑")), 1);
	tmph = FindWindowExW(hmsg, 0, L"Button", 0);
	GetWindowRect(tmph, &rc);
	by = rc.top + pixels - yoffset;
	while (tmph) {
		GetWindowRect(tmph, &rc);
		ScreenToClient(hmsg, (LPPOINT)&rc);
		ScreenToClient(hmsg, ((LPPOINT)&rc) + 1);
		if (GetDlgCtrlID(tmph) == IDHELP) { //救命按钮，直接制裁。
			SetWindowPos(tmph, 0, 16, rc.top + pixels - yoffset, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
			SetWindowLongPtrW(tmph, -16, GetWindowLongPtrW(tmph, -16) | BS_AUTOCHECKBOX);
			SendMessageW(tmph, WM_SETFONT, WPARAM(CreateFontA(20, 0, 0, 0, FW_NORMAL, 0, 0, 0, 1, 0, 0, 0, 0, "微软雅黑")), 1);
			//让它绑定一个复选框的样式，虽然它不是复选框，但至少看起来像了。
			//6赞不绝口。
			EnableWindow(GetDlgItem(hmsg, IDOK), false); //默认不启用确定按钮，除非救命按钮被选中。
			RECT rctext = { 0, 0, rect.right-rect.left, 1 },rc;
			GetWindowRect(tmph, &rc);
			
			DrawTextW(hdc, wstring(checkbox, wcslen(checkbox) - 1).c_str(), -1, &rctext, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_LEFT);
			SelectObject(hdc, of);
			SetWindowPos(tmph, 0, 0, 0, rctext.right - rctext.left + 30, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOZORDER);
			SetWindowTextW(tmph, checkbox); //改名。 
		} else { //不是救命按钮，向右移动。
			if (style & MB_HELP) { //如果有救命按钮，就往右移，给救命按钮腾位置。
				SetWindowPos(tmph, 0, rc.left + (rc.right - rc.left + 10), rc.top + pixels - yoffset, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
			} else { //没有救命按钮，就往下移，给文本腾位置。
				SetWindowPos(tmph, 0, rc.left, rc.top + pixels - yoffset, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
			}
		}
		tmph = FindWindowExW(hmsg, tmph, L"Button", 0);
	}
	//满级小学数学题
	//原本高度：rect.bottom-rect.top，原本y：rect.top;
	//现在高度：h，求现在的y。
	//答案：原本的y-原本高度+现在高度：rect.top-(rect.bottom-rect.top)+h
	SetWindowPos(hmsg, (style & MB_TOPMOST ? HWND_TOPMOST : HWND_TOP), rect.left, rect.top -pixels, rect.right - rect.left, rect.bottom - rect.top + pixels - yoffset, SWP_SHOWWINDOW);
	DwmFlush();
	SendMessageW(hmsg, WM_SETTINGCHANGE, 0, 0);
	InvalidateRect(hmsg, &rect, true);
	ShowWindow(hmsg, SW_SHOW);
	SwitchToThisWindow(hmsg, true);
	SetFocus(hmsg);
	SendMessageW(hmsg, WM_DEVMODECHANGE, 0, 0);
	while (IsWindow(hmsg)) {
		if (hwnd) {
			GetMessageW(&msg, 0, 0, 0);
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		else {
			Sleep(10);
		}
	}
	return lastanswer;
}
int main() {
	RtlGetVersion(&os);
	if (os.dwBuildNumber >= 17763) {
		SetPreferredAppMode(1);
	}
	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.lpfnWndProc = [](HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) -> LRESULT {
		int DarkColor = 0x000000;
		switch (msg) {
		case WM_RBUTTONUP: {
			POINT point;
			GetCursorPos(&point);
			int cmd = TrackPopupMenu(GetSystemMenu(hwnd, false), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, point.x, point.y, 0, hwnd, 0);
			if (cmd) {
				SendMessageW(hwnd, WM_SYSCOMMAND, cmd, 0);
			}
			break;
		}
		case WM_LBUTTONDOWN: {
			ReleaseCapture();
			SendMessageW(hwnd, WM_SYSCOMMAND, SC_MOVE | HTCAPTION, 0);
			break;
		}
		case WM_ERASEBKGND: {
			RECT rect;
			GetClientRect(hwnd, &rect);
			FillRect((HDC)wparam, &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			return 1;
		}
		case WM_CTLCOLORSTATIC:
		case WM_CTLCOLORBTN:
		case WM_CTLCOLOREDIT:
		case WM_CTLCOLORSCROLLBAR:
		case WM_CTLCOLORLISTBOX: {
			SetTextColor((HDC)wparam, isDarkThemeEnabled ? RGB(240, 240, 240) : DarkColor);
			SetBkColor((HDC)wparam, isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240));
			return (INT_PTR)CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240));
		}
		case WM_SYSCOMMAND: {
			if (wparam == IDHELP) {
				int ans = ShowMessageBoxThread(hwnd, L"这是一个关于对话框的示例程序。\n野生坤坤没头像制作。\n这个对话框的“帮助”按钮其实是一个伪装成帮助按钮的复选框，选中它就能启用确定按钮了。\n这个程序的窗口你关不掉的，除非你先点击保存按钮（如果有的话），然后再关闭它。\n\n是否打开我的个人网站？", L"关于", MB_OKCANCEL | MB_ICONINFORMATION);
				if (ans == IDOK) {
					ShellExecuteW(hwnd, L"open", L"http://www.yeskunkun.cn/", 0, 0, SW_SHOWMAXIMIZED);
				}
			} else if (wparam == IDCONTINUE+1) {
				ExitProcess(0);
			}
			break;
		}
		case WM_SETTINGCHANGE: {
			HKEY hKey;
			DWORD valueSize = sizeof(DWORD);
			RegOpenKeyExW(HKEY_CURRENT_USER, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", 0, KEY_READ, &hKey);
			LONG result = RegGetValueW(hKey, 0, L"AppsUseLightTheme", RRF_RT_REG_DWORD, 0, &isDarkThemeEnabled, &valueSize);
			RegCloseKey(hKey);
			if (result == ERROR_SUCCESS) {
				isDarkThemeEnabled = (!isDarkThemeEnabled);
			}
			EnumChildWindows(hwnd, WNDENUMPROC([](HWND hWnd, LPARAM lparam) -> BOOL {
				if (GetDlgCtrlID(hWnd) == IDHELP) { //救命按钮特殊对待。
					SetWindowTheme(hWnd, L"\0", L"\0");
				}
				else {
					if (isDarkThemeEnabled) {
						SetWindowTheme(hWnd, L"DarkMode_Explorer", NULL);
					}
					else {
						SetWindowTheme(hWnd, L"Explorer", NULL);
					}
				}
				return true; }), 0);
			RECT rect;
			GetClientRect(hwnd, &rect);
			MARGINS margins = { -1 };
			if (isDarkThemeEnabled) {
				DwmExtendFrameIntoClientArea(hwnd, &margins);
				if ((os.dwBuildNumber < 18362) && (os.dwBuildNumber >= 17763)) {
					SetPropW(hwnd, L"UseImmersiveDarkModeColors", HANDLE(isDarkThemeEnabled));
				}
				else if ((os.dwBuildNumber >= 18362) && (os.dwBuildNumber < 19041)) {
					DwmSetWindowAttribute(hwnd, 19, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				}
				else if (os.dwBuildNumber >= 19041) {
					DwmSetWindowAttribute(hwnd, 20, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				}
				FillRect(GetDC(hwnd), &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			}
			else {
				MARGINS margins = { 0 };
				DwmExtendFrameIntoClientArea(hwnd, &margins);
				DwmSetWindowAttribute(hwnd, 20, &isDarkThemeEnabled, sizeof(isDarkThemeEnabled));
				FillRect(GetDC(hwnd), &rect, CreateSolidBrush(isDarkThemeEnabled ? DarkColor : RGB(240, 240, 240)));
			}
			DwmExtendFrameIntoClientArea(hwnd, &margins);
			DwmSetWindowAttribute(hwnd, 1029, &True, sizeof(True));
			enum class SystemBackdropType { Auto, None, Mica, Acrylic, Tabbed } value = SystemBackdropType::Mica;
			DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &value, sizeof value);
			break;
		}
		case WM_CLOSE: {
			int ans = ShowMessageBoxThread(hwnd, L"你确定要关闭这个程序吗？\n注意：任何未保存的数据都将丢失！\n如果你想安全退出，请返回并点击“保存”按钮，然后再关闭程序。           ", L"关闭程序", MB_OKCANCEL | MB_ICONWARNING | MB_HELP, L"放弃未保存的数据并关闭。(&D)");
			if (ans == IDOK) {
				ExitProcess(0);
				return 0;
			}
			else {
				return 1;
			}
			break;
		}
		case WM_DESTROY: {
			PostQuitMessage(0);
			return 0;
		}
		}
		return DefWindowProcW(hwnd, msg, wparam, lparam); };
	wc.hInstance = GetModuleHandleW(0);
	wc.hCursor = LoadCursorW(0, IDC_ARROW);
	wc.lpszClassName = L"WindowClass";
	RegisterClassExW(&wc);
	hwnd = CreateWindowExW(1, L"WindowClass", L"这个窗口你关不掉的！！！", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 416, 339, 0, 0, 0, 0);
	//添加关于菜单项。
	HMENU hmenu = GetSystemMenu(hwnd, false);
	AppendMenuW(hmenu, MF_SEPARATOR, 0, 0);
	AppendMenuW(hmenu, MF_STRING, IDCONTINUE+1, L"强制关闭(&F)\tCtrl+Alt+F4");
	AppendMenuW(hmenu, MF_STRING, IDHELP, L"关于(&A)\tF1");
	SendMessageW(hwnd, WM_SETTINGCHANGE, 0, 0);
	ShowWindow(hwnd, SW_SHOW);
	SendMessageW(hwnd, WM_SETTINGCHANGE, 0, 0);
	while (GetMessageW(&msg, 0, 0, 0)) {
		if (msg.message == WM_KEYDOWN) {
			if ((GetAsyncKeyState(VK_CONTROL) & 0x8000)&&(GetAsyncKeyState(VK_MENU) & 0x8000)&&(GetAsyncKeyState(VK_F4) & 0x8000)) {
				if (msg.hwnd == hwnd || IsChild(hwnd, msg.hwnd)) {
					SendMessageW(hwnd, WM_SYSCOMMAND, IDCONTINUE+1, 0);
				}
			}
			if (msg.wParam == VK_ESCAPE || msg.wParam == VK_RETURN) {
				if (msg.hwnd == hwnd || IsChild(hwnd, msg.hwnd)) {
					SendMessageW(hwnd, WM_CLOSE, 0, 0);
				}
			}
			else if (msg.wParam == VK_F1) {
				if (msg.hwnd == hwnd || IsChild(hwnd, msg.hwnd)) {
					SendMessageW(hwnd, WM_SYSCOMMAND, IDHELP, 0);
				}
			}
		}
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return msg.wParam;
}
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nShowCmd) {
	return main();
}