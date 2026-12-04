#pragma once

#include <algorithm>
#include <cctype>
#include <string>

namespace ttrace::utils::strings {

inline void trim(std::string& value) {
	value.erase(value.begin(),
	            std::find_if(value.begin(), value.end(), [](unsigned char ch) { return !std::isspace(ch); }));
	value.erase(std::find_if(value.rbegin(), value.rend(), [](unsigned char ch) { return !std::isspace(ch); }).base(),
	            value.end());
}

inline void toLowerInPlace(std::string& value) {
	std::transform(value.begin(), value.end(), value.begin(),
	               [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
}

inline std::string toLower(std::string value) {
	toLowerInPlace(value);
	return value;
}

inline std::string xmlEscape(const std::string& value) {
	std::string escaped;
	escaped.reserve(value.size());

	for (char ch : value) {
		switch (ch) {
		case '&':
			escaped += "&amp;";
			break;
		case '"':
			escaped += "&quot;";
			break;
		case '<':
			escaped += "&lt;";
			break;
		case '>':
			escaped += "&gt;";
			break;
		// Nota: Aspas simples nao precisam de escape em atributos XML com aspas duplas
		default:
			escaped += ch;
			break;
		}
	}

	return escaped;
}

}  // namespace ttrace::utils::strings
