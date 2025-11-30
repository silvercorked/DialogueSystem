#pragma once

#include <cctype>
#include <cwctype>
#include <string_view>
#include <string>
#include <optional>
#include <vector>

namespace StringUtils::Concepts {
	template <typename T>
	concept IsCharType = std::same_as<wchar_t, T> || std::same_as<char, T> || std::same_as<unsigned char, T>;
};

namespace StringUtils {
	template <Concepts::IsCharType C>
	auto isAlpha(C) -> bool;
	template <Concepts::IsCharType C>
	auto isDigit(C) -> bool;
	template <Concepts::IsCharType C>
	auto isAlphaNumeric(C) -> bool;
	template <Concepts::IsCharType C>
	auto isBlank(C) -> bool;
	template <Concepts::IsCharType C>
	auto isWhiteSpace(C) -> bool;
	template <Concepts::IsCharType C>
	auto isPunctuation(C) -> bool;
	template <Concepts::IsCharType C>
	auto isPunctuationNotQuote(C) -> bool;

	auto trimWhiteSpaceLeft(std::string_view) -> std::string_view;
	auto removeWhiteSpaceLeft(std::string_view ) -> std::string;
	auto trimWhiteSpaceRight(std::string_view) -> std::string_view;
	auto removeWhiteSpaceRight(std::string_view) -> std::string;
	auto trimWhiteSpaceLeftRight(std::string_view) -> std::string_view;
	auto removeWhiteSpaceLeftRight(std::string_view) -> std::string;
	auto removeWhiteSpace(std::string_view) -> std::string;
	// remove whitespace only if not between chars
	auto removeWhiteSpaceNotBetween(std::string_view, const char, const char, const char = '\\') -> std::string;
	auto removeWhiteSpaceNotBetweenSame(std::string_view, const char, const char = '\\') -> std::string;
	auto findFirstBetween(std::string_view, const char, const char, const char = '\\') -> std::pair<size_t, size_t>; // return indices are where between characters are. on fail or empty, return are both string npos
	auto findFirstBetweenSame(std::string_view, const char, const char = '\\') -> std::pair<size_t, size_t>; // return indices are where between characters are. on fail or empty, return are both string npos
	auto removeFirstBetweenSame(std::string&, const char, const char = '\\') -> std::string;
	auto removeFirstBetween(std::string&, const char, const char, const char = '\\') -> std::string;
	auto findBetweensSame(std::string_view, const char, const char = '\\') -> std::vector<std::pair<size_t, size_t>>;
	auto findBetweens(std::string_view, const char, const char, const char = '\\') -> std::vector<std::pair<size_t, size_t>>;
	auto removeBetweensSame(std::string&, const char, const char = '\\') -> std::vector<std::string>;
	auto removeBetweens(std::string&, const char, const char, const char = '\\') -> std::vector<std::string>;
	auto findFirstBetweensNotBetween(std::string_view, const char, const char, const char, const char, const char = '\\') -> std::pair<size_t, size_t>;
	auto findBetweensNotBetween(std::string_view, const char, const char, const char, const char, const char = '\\') -> std::vector<std::pair<size_t, size_t>>;
	auto substrFromIndices(std::string_view, const size_t, const size_t = std::string_view::npos) -> std::string_view; // inclusive on both.
	auto substrFromIndices(const std::string&, const size_t, const size_t = std::string::npos) -> std::string; // inclusive on both.
	/*
		in c++23, one of string_view's constructors got made explicit, this prevents implicit conversion from whatever ranges outputs to string view, requiring a static cast to explicitly convert it
		this is kinda annoying so these obfuscate that silliness so i dont have to look at it anymore
	*/
	auto split(std::string_view, std::string_view) -> std::vector<std::string_view>;
	auto split(const std::string&, std::string_view) -> std::vector<std::string>;
	auto concatenateAdjacentStrings(std::string_view, const char = '//') -> std::string; // goal is to concatenate adjacent strings ie, "more " "stuff" -> "more stuff". what's in between em doesn't matter 
	auto trimStartAndEnd(std::string_view) -> std::string_view;
	auto removeStartAndEnd(std::string&) -> std::string;
};

namespace StringUtils {
	template <Concepts::IsCharType C>
	auto isAlpha(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswalpha(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::isalpha(c);
		return std::isalpha(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isDigit(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswdigit(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::isdigit(c);
		return std::isdigit(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isAlphaNumeric(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswalpha(c) || std::iswdigit(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::isalpha(c) || std::isdigit(c);
		return std::isalpha(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isBlank(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswblank(c) || std::iswblank(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::isblank(c) || std::isblank(c);
		return std::isblank(static_cast<unsigned char>(c)) || std::isblank(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isWhiteSpace(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswspace(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::isspace(c);
		return std::isspace(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isPunctuation(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswpunct(c);
		else if constexpr (std::same_as<unsigned char, C>)
			return std::ispunct(c);
		return std::ispunct(static_cast<unsigned char>(c));
	}
	template <Concepts::IsCharType C>
	auto isPunctuationNotQuote(C c) -> bool {
		if constexpr (std::same_as<wchar_t, C>)
			return std::iswpunct(c) && c != static_cast<wchar_t>('"');
		else if constexpr (std::same_as<unsigned char, C>)
			return std::ispunct(c) && c != static_cast<unsigned char>('"');
		return std::ispunct(static_cast<unsigned char>(c)) && c != '"';
	}
};
