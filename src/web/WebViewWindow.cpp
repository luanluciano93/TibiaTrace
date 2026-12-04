#ifdef _WIN32

#include "web/WebViewWindow.hpp"

#include <atomic>
#include <spdlog/spdlog.h>
#include <string>

// Headers do Windows
#include <windows.h>

#include <shellapi.h>

// WebView2 + WIL (a ordem importa: WebView2.h precisa vir depois de wrl.h)
// clang-format off
#include <wil/com.h>
#include <wrl.h>
#include <WebView2.h>
// clang-format on

namespace ttrace::web {

// ============================================================================
// Estado estatico do arquivo (acessivel pelo callback C WndProc)
// ============================================================================

namespace {

std::atomic<HWND> g_dashboardHwnd{nullptr};
wil::com_ptr<ICoreWebView2Controller> g_controller;
wil::com_ptr<ICoreWebView2> g_webview;
std::function<void()> g_onClose;
std::string g_url;
bool g_webviewReady = false;

constexpr wchar_t WINDOW_CLASS_NAME[] = L"TibiaTraceDashboard";

}  // namespace

// ============================================================================
// Procedimento da Janela
// ============================================================================

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg) {
	case WM_SIZE:
		if (g_controller) {
			RECT bounds;
			GetClientRect(hwnd, &bounds);
			g_controller->put_Bounds(bounds);
		}
		return 0;

	case WM_CLOSE:
		DestroyWindow(hwnd);
		return 0;

	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	}

	return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ============================================================================
// Inicializacao do WebView2
// ============================================================================

static bool initWebView2(HWND hwnd) {
	// Converte URL para wide string
	std::wstring wUrl(g_url.begin(), g_url.end());

	HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
	    nullptr, nullptr, nullptr,
	    Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
	        [hwnd, wUrl](HRESULT result, ICoreWebView2Environment* env) -> HRESULT {
		        if (FAILED(result) || !env) {
			        spdlog::error("[WebView2] Failed to create environment: 0x{:08X}", static_cast<unsigned>(result));
			        PostMessageW(hwnd, WM_CLOSE, 0, 0);
			        return result;
		        }

		        env->CreateCoreWebView2Controller(
		            hwnd, Microsoft::WRL::Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
		                      [hwnd, wUrl](HRESULT result, ICoreWebView2Controller* controller) -> HRESULT {
			                      if (FAILED(result) || !controller) {
				                      spdlog::error("[WebView2] Failed to create controller: 0x{:08X}",
				                                    static_cast<unsigned>(result));
				                      PostMessageW(hwnd, WM_CLOSE, 0, 0);
				                      return result;
			                      }

			                      g_controller = controller;
			                      g_controller->get_CoreWebView2(&g_webview);

			                      // Configura as definicoes
			                      wil::com_ptr<ICoreWebView2Settings> settings;
			                      g_webview->get_Settings(&settings);
			                      settings->put_IsScriptEnabled(TRUE);
			                      settings->put_AreDefaultScriptDialogsEnabled(TRUE);
			                      settings->put_IsWebMessageEnabled(TRUE);
			                      settings->put_AreDevToolsEnabled(FALSE);
			                      settings->put_IsStatusBarEnabled(FALSE);

			                      // Redimensiona o WebView para preencher a janela
			                      RECT bounds;
			                      GetClientRect(hwnd, &bounds);
			                      g_controller->put_Bounds(bounds);

			                      // Recarrega automaticamente em caso de falha de navegacao (o servidor pode nao estar pronto ainda)
			                      EventRegistrationToken navToken;
			                      g_webview->add_NavigationCompleted(
			                          Microsoft::WRL::Callback<ICoreWebView2NavigationCompletedEventHandler>(
			                              [wUrl](ICoreWebView2* /*sender*/,
			                                     ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
				                              BOOL success = FALSE;
				                              args->get_IsSuccess(&success);
				                              if (!success) {
					                              // Servidor ainda nao esta pronto — tentar novamente apos 500ms
					                              spdlog::debug("[WebView2] Navigation failed, retrying in 500ms...");
					                              HWND hw = g_dashboardHwnd.load();
					                              if (hw) {
						                              SetTimer(hw, 1, 500, [](HWND hwnd, UINT, UINT_PTR timerId, DWORD) {
							                              KillTimer(hwnd, timerId);
							                              if (g_webview) {
								                              std::wstring url(g_url.begin(), g_url.end());
								                              g_webview->Navigate(url.c_str());
							                              }
						                              });
					                              }
				                              }
				                              return S_OK;
			                              })
			                              .Get(),
			                          &navToken);

			                      // Navega para o dashboard
			                      g_webview->Navigate(wUrl.c_str());
			                      g_webviewReady = true;

			                      spdlog::info("[WebView2] Dashboard window ready");

			                      return S_OK;
		                      })
		                      .Get());

		        return S_OK;
	        })
	        .Get());

	if (FAILED(hr)) {
		spdlog::error("[WebView2] CreateCoreWebView2EnvironmentWithOptions failed: 0x{:08X}", static_cast<unsigned>(hr));
		return false;
	}

	return true;
}

// ============================================================================
// API Publica
// ============================================================================

int runWebViewWindow(const WebViewWindowConfig& config, std::function<void()> onClose) {
	// Inicializa COM (necessario para WebView2)
	HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	if (FAILED(hr)) {
		spdlog::error("[WebView2] CoInitializeEx failed: 0x{:08X}", static_cast<unsigned>(hr));
		return 1;
	}

	// Armazena configuracao no estado estatico do arquivo
	g_onClose = std::move(onClose);
	g_url = config.url;
	g_webviewReady = false;

	// Registra classe da janela
	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(WNDCLASSEXW);
	wc.lpfnWndProc = WndProc;
	wc.hInstance = GetModuleHandleW(nullptr);
	wc.lpszClassName = WINDOW_CLASS_NAME;
	HINSTANCE hInst = GetModuleHandleW(nullptr);
	wc.hIcon = static_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED));
	wc.hIconSm = static_cast<HICON>(LoadImageW(hInst, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_SHARED));
	wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW
	wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

	if (!RegisterClassExW(&wc)) {
		DWORD err = GetLastError();
		if (err != ERROR_CLASS_ALREADY_EXISTS) {
			spdlog::error("[WebView2] RegisterClassExW failed: {}", err);
			CoUninitialize();
			return 2;
		}
	}

	// Converte titulo para wide string
	std::wstring wTitle(config.title.begin(), config.title.end());

	// Cria a janela
	HWND hwnd = CreateWindowExW(0, WINDOW_CLASS_NAME, wTitle.c_str(), WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
	                            config.width, config.height, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);

	if (!hwnd) {
		spdlog::error("[WebView2] CreateWindowExW failed: {}", GetLastError());
		CoUninitialize();
		return 3;
	}

	g_dashboardHwnd.store(hwnd);

	// Define explicitamente o icone da janela (garante que apareca mesmo se a classe ja foi registrada)
	HINSTANCE hInstIcon = GetModuleHandleW(nullptr);
	HICON hIconBig = static_cast<HICON>(
	    LoadImageW(hInstIcon, MAKEINTRESOURCEW(101), IMAGE_ICON, 0, 0, LR_DEFAULTSIZE | LR_SHARED));
	HICON hIconSmall = static_cast<HICON>(LoadImageW(hInstIcon, MAKEINTRESOURCEW(101), IMAGE_ICON, 16, 16, LR_SHARED));
	if (hIconBig)
		SendMessageW(hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIconBig));
	if (hIconSmall)
		SendMessageW(hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIconSmall));

	ShowWindow(hwnd, SW_SHOW);
	UpdateWindow(hwnd);

	// Inicializa WebView2 (assincrono — callbacks serao disparados durante o message pump)
	if (!initWebView2(hwnd)) {
		spdlog::warn("[WebView2] WebView2 initialization failed. Edge WebView2 Runtime may not be installed.");
		g_dashboardHwnd.store(nullptr);
		DestroyWindow(hwnd);
		CoUninitialize();
		return 4;
	}

	// Executa o message pump do Windows (bloqueia ate WM_QUIT)
	MSG msg;
	while (GetMessageW(&msg, nullptr, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	// Janela foi fechada — invoca o callback onClose
	g_dashboardHwnd.store(nullptr);
	if (g_onClose) {
		g_onClose();
	}

	// Limpa recursos do WebView2
	g_webview = nullptr;
	g_controller = nullptr;
	g_onClose = nullptr;
	g_webviewReady = false;

	CoUninitialize();
	return 0;
}

void requestWebViewClose() {
	HWND hwnd = g_dashboardHwnd.load();
	if (hwnd) {
		PostMessageW(hwnd, WM_CLOSE, 0, 0);
	}
}

}  // namespace ttrace::web

#endif  // _WIN32
