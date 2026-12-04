#pragma once

#include <functional>
#include <mutex>
#include <string>

#include <fmt/format.h>
#include <spdlog/details/log_msg.h>
#include <spdlog/sinks/base_sink.h>

namespace ttrace::web {

/// Sink customizado do spdlog que encaminha mensagens de log para um callback (para streaming SSE).
/// Segue o mesmo padrao do FileLoggerSink em utils/Common.hpp.
/// Usado durante a execucao de ferramentas para transmitir logs ao painel web em tempo real.
template<typename Mutex>
class ToolLogSink : public spdlog::sinks::base_sink<Mutex> {
public:
	using LogCallback = std::function<void(const std::string& level, const std::string& message)>;

	explicit ToolLogSink(LogCallback callback)
		: m_callback(std::move(callback)) {}

protected:
	void sink_it_(const spdlog::details::log_msg& msg) override {
		spdlog::memory_buf_t formatted;
		spdlog::sinks::base_sink<Mutex>::formatter_->format(msg, formatted);
		std::string formattedStr = fmt::to_string(formatted);

		// Remove quebra de linha final se presente
		if (!formattedStr.empty() && formattedStr.back() == '\n') {
			formattedStr.pop_back();
		}

		std::string level;
		switch (msg.level) {
			case spdlog::level::trace:    level = "trace"; break;
			case spdlog::level::debug:    level = "debug"; break;
			case spdlog::level::info:     level = "info"; break;
			case spdlog::level::warn:     level = "warn"; break;
			case spdlog::level::err:      level = "error"; break;
			case spdlog::level::critical: level = "error"; break;
			default:                      level = "info"; break;
		}

		if (m_callback) {
			m_callback(level, formattedStr);
		}
	}

	void flush_() override {}

private:
	LogCallback m_callback;
};

using ToolLogSinkMt = ToolLogSink<std::mutex>;

} // namespace ttrace::web
