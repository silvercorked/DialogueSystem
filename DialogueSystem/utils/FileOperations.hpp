#pragma once

#include <fstream>
#include <string>
#include <string_view>
#include <filesystem>

namespace FileOperations {
	auto saveToFile(const std::filesystem::path& filename, std::string_view data) -> bool {
		std::ofstream out(filename, std::ios::out | std::ios::binary);
		if (!out)
			return false;
		out << data;
		out.close();
		return true;
	}
	auto readFromFile(const std::filesystem::path& filename) -> std::string {
		std::ifstream in(filename, std::ios::in | std::ios::binary);
		const auto size = std::filesystem::file_size(filename);
		std::string result(size, '\0');
		in.read(result.data(), size);
		return result;
	}
};