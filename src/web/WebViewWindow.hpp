#pragma once

#ifdef _WIN32

#include <cstdint>
#include <functional>
#include <string>

namespace ttrace::web {

/// Configuracao para a janela do dashboard WebView2
struct WebViewWindowConfig {
	std::string title = "TibiaTrace - Dashboard";
	std::string url   = "http://localhost:8080";
	int width  = 1400;
	int height = 900;
};

/// Cria uma janela Win32 com WebView2 embutido, executa o message pump do Windows,
/// e retorna quando a janela e fechada.
/// @param config  Configuracao da janela (titulo, URL, tamanho)
/// @param onClose Callback invocado quando a janela e fechada.
///                Use para parar o io_context do ASIO.
/// @return 0 em caso de sucesso, diferente de zero se a inicializacao do WebView2 falhou
int runWebViewWindow(const WebViewWindowConfig& config,
					 std::function<void()> onClose);

/// Solicita o fechamento da janela WebView2 de qualquer thread.
/// Thread-safe (usa PostMessage). Seguro chamar mesmo se nenhuma janela estiver aberta (no-op).
void requestWebViewClose();

} // namespace ttrace::web

#endif // _WIN32
