
#include "StringUtils.hpp"

#include <algorithm>
#include <ranges>
#include <vector>
#include <cassert>

namespace StringUtils {
	auto trimWhiteSpaceLeft(std::string_view sv) -> std::string_view {
		size_t i = 0;
		for (; i < sv.size(); ++i)
			if (!isWhiteSpace(sv[i]))
				break;
		return sv.substr(i, sv.size());
	}
	auto removeWhiteSpaceLeft(std::string_view sv) -> std::string {
		return std::string{ trimWhiteSpaceLeft(sv) };
	}
	auto trimWhiteSpaceRight(std::string_view sv) -> std::string_view {
		size_t i = sv.size() - 1;
		for (; i != -1; --i) {
			if (!isWhiteSpace(sv[i]))
				break;
		}
		return sv.substr(0, i + 1);
	}
	auto removeWhiteSpaceRight(std::string_view sv) -> std::string {
		return std::string{ trimWhiteSpaceLeft(sv) };
	}
	auto trimWhiteSpaceLeftRight(std::string_view sv) -> std::string_view {
		return trimWhiteSpaceRight(trimWhiteSpaceLeft(sv));
	}
	auto removeWhiteSpaceLeftRight(std::string_view sv) -> std::string {
		return std::string{ trimWhiteSpaceLeftRight(sv) };
	}
	auto removeWhiteSpace(std::string_view sv) -> std::string {
		std::string s{};
		std::ranges::copy_if(sv, std::back_inserter(s), [](char c) { return !isWhiteSpace(c); });
		return s;
	}
	auto removeWhiteSpaceNotBetween(std::string_view sv, const char startCharacter, const char endCharacter, const char escapeCharacter) -> std::string {
		std::string s;
		bool escapeActive = false;
		bool between = false;
		std::ranges::copy_if(sv, std::back_inserter(s),
			[startCharacter, endCharacter, escapeCharacter, &between, &escapeActive](char c) {
				if (c == startCharacter && !between && !escapeActive)
					between = true;
				if (c == endCharacter && between && !escapeActive)
					between = false;
				escapeActive = false;
				if (c == escapeCharacter)
					escapeActive = true;
				return between || !isWhiteSpace(c);
			}
		);
		return s;
	}
	auto removeWhiteSpaceNotBetweenSame(std::string_view sv, const char betweenCharacter, const char escapeCharacter) -> std::string {
		std::string s;
		bool escapeActive = false;
		bool between = false;
		std::ranges::copy_if(sv, std::back_inserter(s),
			[betweenCharacter, escapeCharacter, &between, &escapeActive](char c) {
				if (c == betweenCharacter && !escapeActive)
					between = !between;
				escapeActive = false;
				if (c == escapeCharacter)
					escapeActive = true;
				return between || !isWhiteSpace(c);
			}
		);
		return s;
	}
	auto findFirstBetween(std::string_view sv, const char startCharacter, const char endCharacter, const char escapeCharacter) -> std::pair<size_t, size_t> {
		size_t start = std::string::npos;
		bool escapeActive = false;
		for (auto iter = sv.begin(); iter != sv.end(); ++iter) {
			if (*iter == endCharacter && !escapeActive && start != std::string::npos) // failed on start cause start = npos, but doesn't block start from getting set
				return std::make_pair(start, std::distance(sv.begin(), iter));
			if (*iter == startCharacter && !escapeActive && start == std::string::npos)
				start = std::distance(sv.begin(), iter);
			escapeActive = false;
			if (*iter == escapeCharacter)
				escapeActive = true;
		}
		return std::make_pair(std::string::npos, std::string::npos);
	}
	auto findFirstBetweenSame(std::string_view sv, const char betweenCharacter, const char escapeCharacter) -> std::pair<size_t, size_t> {
		return findFirstBetween(sv, betweenCharacter, betweenCharacter, escapeCharacter);
	}
	auto removeFirstBetweenSame(std::string& s, const char betweenCharacter, const char escapeCharacter) -> std::string {
		auto [first, second] = findFirstBetweenSame(s, betweenCharacter, escapeCharacter);
		if (first == std::string::npos) // if couldn't find, then don't remove anything
			return "";
		std::string ret{ s.begin() + first + 1, s.begin() + second }; // + 1 to avoid brining between character in. (4th constructor is inclusive on begin iter)
		s.erase(s.begin() + first, s.begin() + second + 1); // +1 to include last betweenCharacter (.erase is exclusive on second iter)
		return ret;
	}
	auto removeFirstBetween(std::string& s, const char startCharacter, const char endCharacter, const char escapeCharacter) -> std::string {
		auto [first, second] = findFirstBetween(s, startCharacter, endCharacter, escapeCharacter);
		if (first == std::string::npos) // if couldn't find, then don't remove anything
			return "";
		std::string ret{ s.begin() + first + 1, s.begin() + second }; // + 1 to avoid brining between character in. (4th constructor is inclusive on begin iter)
		s.erase(s.begin() + first, s.begin() + second + 1); // +1 to include last betweenCharacter (.erase is exclusive on second iter)
		return ret;
	}
	auto findBetweensSame(std::string_view sv, const char betweenCharacter, const char escapeCharacter) -> std::vector<std::pair<size_t, size_t>> {
		std::vector<std::pair<size_t, size_t>> betweens{};
		auto indexPair = findFirstBetweenSame(sv, betweenCharacter, escapeCharacter);
		while (indexPair.first != std::string::npos) { // this while is notably gross (calling a func in the loop above the loop and condition that's only false predictably once) but not sure how to make it nicer
			sv = sv.substr(indexPair.second + 1); // scoot forward enough to avoid prev stuff.
			if (betweens.size() != 0) { // scooting messes up indices of next pair, so if not the first, add end point index
				indexPair.first += betweens.back().second + 1;
				indexPair.second += betweens.back().second + 1;
			}
			betweens.emplace_back(std::move(indexPair));
			indexPair = findFirstBetweenSame(sv, betweenCharacter, escapeCharacter);
		}
		return betweens;
	}
	auto findBetweens(std::string_view sv, const char startCharacter, const char endCharacter, const char escapeCharacter) -> std::vector<std::pair<size_t, size_t>> {
		std::vector<std::pair<size_t, size_t>> betweens{};
		auto indexPair = findFirstBetween(sv, startCharacter, endCharacter, escapeCharacter);
		while (indexPair.first != std::string::npos) { // this while is notably gross (calling a func in the loop above the loop and condition that's only false predictably once) but not sure how to make it nicer
			sv = sv.substr(indexPair.second + 1); // scoot forward enough to avoid prev stuff.
			if (betweens.size() != 0) { // scooting messes up indices of next pair, so if not the first, add end point index
				indexPair.first += betweens.back().second + 1;
				indexPair.second += betweens.back().second + 1;
			}
			betweens.emplace_back(std::move(indexPair));
			indexPair = findFirstBetween(sv, startCharacter, endCharacter, escapeCharacter);
		}
		return betweens;
	}
	auto removeBetweensSame(std::string& s, const char betweenCharacter, const char escapeCharacter) -> std::vector<std::string> {
		std::vector<std::string> betweens{};
		std::string subS = removeFirstBetweenSame(s, betweenCharacter, escapeCharacter);
		while (!subS.empty()) {
			betweens.emplace_back(std::move(subS));
			subS = removeFirstBetweenSame(s, betweenCharacter, escapeCharacter);
		}
		return betweens;
	}
	auto removeBetweens(std::string& s, const char startCharacter, const char endCharacter, const char escapeCharacter) -> std::vector<std::string> {
		std::vector<std::string> betweens{};
		std::string subS = removeFirstBetween(s, startCharacter, endCharacter, escapeCharacter);
		while (!subS.empty()) {
			betweens.emplace_back(std::move(subS));
			subS = removeFirstBetween(s, startCharacter, endCharacter, escapeCharacter);
		}
		return betweens;
	}
	auto findFirstBetweensNotBetween( // TODO test this, then fix getNodeName and getArguments
		std::string_view sv,
		const char sSearchCharacter,
		const char eSearchCharacter,
		const char sExclusiveCharacter,
		const char eExclusiveCharacter,
		const char escapeCharacter
	) -> std::pair<size_t, size_t> {
		size_t start = std::string::npos;
		bool exclusionActive = false;
		bool escapeActive = false;
		for (auto iter = sv.begin(); iter != sv.end(); ++iter) {
			if (exclusionActive && *iter == eExclusiveCharacter && !escapeActive)
				exclusionActive = false;
			else if (!exclusionActive && *iter == sExclusiveCharacter && !escapeActive)
				exclusionActive = true;
			if (*iter == eSearchCharacter && !exclusionActive && !escapeActive && start != std::string::npos) // failed on start cause start = npos, but doesn't block start from getting set
				return std::make_pair(start, std::distance(sv.begin(), iter));
			if (*iter == sSearchCharacter && !exclusionActive && !escapeActive && start == std::string::npos)
				start = std::distance(sv.begin(), iter);
			escapeActive = false;
			if (*iter == escapeCharacter)
				escapeActive = true;
		}
		return std::make_pair(std::string::npos, std::string::npos);
	}
	auto findBetweensNotBetween(
		std::string_view sv,
		const char sSearchCharacter,
		const char eSearchCharacter,
		const char sExclusionCharacter,
		const char eExclusionCharacter,
		const char escapeCharacter
	) -> std::vector<std::pair<size_t, size_t>> {
		std::vector<std::pair<size_t, size_t>> betweens{};
		auto indexPair = findFirstBetweensNotBetween(sv, sSearchCharacter, eSearchCharacter, sExclusionCharacter, eExclusionCharacter, escapeCharacter);
		while (indexPair.first != std::string::npos) { // this while is notably gross (calling a func in the loop above the loop and condition that's only false predictably once) but not sure how to make it nicer
			sv = sv.substr(indexPair.second + 1); // scoot forward enough to avoid prev stuff.
			if (betweens.size() != 0) { // scooting messes up indices of next pair, so if not the first, add end point index
				indexPair.first += betweens.back().second + 1;
				indexPair.second += betweens.back().second + 1;
			}
			betweens.emplace_back(std::move(indexPair));
			indexPair = findFirstBetweensNotBetween(sv, sSearchCharacter, eSearchCharacter, sExclusionCharacter, eExclusionCharacter, escapeCharacter);
		}
		return betweens;
	}
	auto substrFromIndices(std::string_view sv, const size_t start, const size_t end) -> std::string_view {
		return sv.substr(start, (end - start) + 1);
	}
	auto substrFromIndices(const std::string& s, const size_t start, const size_t end) -> std::string {
		return s.substr(start, (end - start) + 1);
	}
	auto split(std::string_view sv, std::string_view delim) -> std::vector<std::string_view> {
		return sv
			| std::views::split(delim)
			| std::views::transform([](auto s) { return static_cast<std::string_view>(s); })
			| std::ranges::to<std::vector>();
	}
	auto split(const std::string& s, std::string_view delim) -> std::vector<std::string> {
		return s
			| std::views::split(delim)
			| std::views::transform([](auto sv) { return std::string(static_cast<std::string_view>(sv)); })
			| std::ranges::to<std::vector>();
	}
	auto concatenateAdjacentStrings(std::string_view sv, const char escapeCharacter) -> std::string {
		bool in = false;
		bool escapeActive = false;
		std::string ret{};
		for (auto i = 0; i < sv.size(); ++i) {
			if (sv[i] == '"' && !escapeActive) // if unescaped quote
				in = !in;
			if (in && (sv[i] != '"' || escapeActive)) // if inside quotes & only a quote if it's escaped
				ret.push_back(sv[i]);
			escapeActive = false;
			if (sv[i] == escapeCharacter)
				escapeActive = true;
		}
		return ret;
	}
	auto trimStartAndEnd(std::string_view sv) -> std::string_view {
		if (sv.size() <= 1)
			return std::string_view{}; // first time default construcing a string view like this
		return sv.substr(1, sv.size() - 2); // -2 cause -1 for dropping last char, then -1 cause it's a char count, not index, and the front is shifting by 1
	}
	auto removeStartAndEnd(std::string& s) -> std::string {
		std::string ret{};
		if (s.size() <= 1) {
			ret = s;
			s = "";
			return ret;
		}
		ret.push_back(s[0]); ret.push_back(s[s.size() - 1]);
		s = s.substr(1, s.size() - 2);
		return ret;
	}
};
