#pragma once

#include <iostream>
#include <mutex>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <cstdint>

#include "file_utils.hpp"

namespace stac {
struct Logger {
	enum class Level : uint8_t {
		error,
		warning,
		info,
		debug
	};

	static const std::string& level_to_string(const Level level) {
		switch (level) {
		case Level::error: {
			static const std::string str("ERROR");
			return str;
		}
		case Level::warning:{
			static const std::string str("WARNING");
			return str;
		}
		case Level::info: {
			static const std::string str("INFO");
			return str;
		}
		case Level::debug: {
			static const std::string str("DEBUG");
			return str;
		}
		default: {
			static const std::string str("UNKNOWN");
			return str;
		}
		}
	}

	template<typename ..._Args>
	static file_utils::WriteResult log(const Level level, _Args&&... args) {
		/*
		 * these don't need to be called if the output file isn't open, but
		 * I don't want to put them in the critical section so I'm putting
		 * them before the open check
		 */
		const auto now = std::chrono::system_clock::now();
		const auto local_time_ms = std::chrono::floor<std::chrono::milliseconds>(std::chrono::current_zone()->to_local(now));

		std::lock_guard<std::mutex> lock_guard(Logger::mutex);

		if (!Logger::output_file.is_open()) {
			return file_utils::WriteResult::OPEN_FAILED;
		}

		Logger::output_file << local_time_ms << " [" << Logger::level_to_string(level) << "] ";
		(Logger::output_file << ... << std::forward<_Args>(args));
		Logger::output_file << "\n";

		return (Logger::output_file.good()) ? file_utils::WriteResult::SUCCESS : file_utils::WriteResult::FLUSH_FAILED;
	}

	static bool set_and_open_file_path(const std::filesystem::path& file_path) {
		std::lock_guard<std::mutex> lock_guard(Logger::mutex);

		if (Logger::output_file.is_open()) {
			Logger::output_file.close();
		}

		Logger::output_file.open(file_path, std::ios_base::app | std::ios_base::out);

		return Logger::output_file.good();
	}

private:
	static inline std::mutex mutex;
	static inline std::ofstream output_file;
};
}
