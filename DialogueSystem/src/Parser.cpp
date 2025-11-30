
#include "Parser.hpp"

#include "PrimitiveTypes.hpp"
#include "StringUtils.hpp"

#include <cassert>
#include <ranges>

namespace DialogueSystem::Parser {
	auto DialogueSystem::Parser::getAnonymousNodeName() -> std::string {
		static u64 anonymousNodeName = 0;
		return "__" + std::to_string(anonymousNodeName++);
	}
	auto deduceEnder(std::string_view sv) -> Ender {
		if (sv.empty())
			return Ender::NoNext;
		if (sv.starts_with(","))
			return Ender::NextIsUnrelated;
		if (sv.starts_with("->"))
			return Ender::NextIsChild;
		throw std::runtime_error("parse error: Cannot deduce ender.");
	}
	auto validNodeName(std::string_view sv) -> bool {
		if (sv.empty() || !StringUtils::isAlpha(sv[0])) // if first char is not alpha
			return false;
		for (auto i = 1; i < sv.size(); ++i) {
			if (!StringUtils::isAlphaNumeric(sv[i])) // if other char and not alphanumeric
				return false;
		}
		return true;
	}
	auto validArgument(std::string_view sv) -> bool {
		std::string unquotedParts{ sv }; // maybe worth adding a check to make sure the number of unescaped quotes is even to avoid unexpected parsing
		auto argInQuotes = StringUtils::removeBetweensSame(unquotedParts, '"');
		std::string justInQuotes = std::views::join(argInQuotes)
			| std::ranges::to<std::string>();
		for (const auto c : unquotedParts) {
			if (!StringUtils::isWhiteSpace(c) || c == ',') // don't really care what's between quoted bits so long as there's no , or () but can enforce whitespace only
				return false;
		}
		for (const auto c : justInQuotes) { // if removeBetweensSame works right, any quote must be escaped to exist in these strings
			if (!StringUtils::isAlphaNumeric(c) && !StringUtils::isPunctuation(c) && !StringUtils::isWhiteSpace(c))
				return false;
		}
		return true;
	}
	auto getParenSets(std::string_view sv) -> std::pair<std::optional<std::string_view>, std::vector<std::string>> {
		std::vector<std::string> args{};
		auto parenSet = StringUtils::findBetweensNotBetween(sv, '(', ')', '"', '"');
		size_t argsIndex = 1;
		if (parenSet.size() == 0)
			throw std::runtime_error("Argument error: 0 paren sets");
		if (parenSet.size() > 2)
			throw std::runtime_error("Argument error: invalid number of paren sets");
		if (parenSet.size() == 1) // parens are for args. anonymous node name
			argsIndex = 0;
		auto argsStrView = StringUtils::trimStartAndEnd(sv.substr(parenSet[argsIndex].first, parenSet[argsIndex].second));
		auto quoteSet = StringUtils::findBetweensSame(argsStrView, '"');
		bool emplace = false;
		size_t unaddedIndex = 0;
		for (auto i = 0; i != quoteSet.size(); ++i) {
			auto& end = quoteSet[i].second;
			if (i != quoteSet.size() - 1) {
				auto& nextStart = quoteSet[i + 1].first;
				emplace = std::ranges::contains(StringUtils::substrFromIndices(argsStrView, end, nextStart), ',');
			}
			else // if last, emplace no matter what
				emplace = true;
			if (emplace) {
				std::string combination{};
				for (auto j = unaddedIndex; j <= i; ++j)
					combination.append(StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(argsStrView, quoteSet[j].first, quoteSet[j].second)));
				args.emplace_back(combination);
				unaddedIndex = i + 1;
			}
		}
		if (argsIndex == 1)
			return std::make_pair(
				StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(sv, parenSet[0].first, parenSet[0].second)),
				args
			);
		return std::make_pair(
			std::nullopt,
			args
		);
	}
	auto getJumpNodeNames(std::string_view sv) -> std::pair<std::optional<std::string_view>, std::string_view> {
		auto parenSet = StringUtils::findBetweens(sv, '(', ')');
		if (parenSet.size() == 0)
			throw std::runtime_error("Jump Node Name error: 0 paren sets");
		if (parenSet.size() == 1) // parens are for args. anonymous node name
			return std::make_pair(
				std::nullopt,
				StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(sv, parenSet[0].first, parenSet[0].second))
			);
		if (parenSet.size() > 2)
			throw std::runtime_error("Jump Node Name error: invalid number of paren sets");
		return std::make_pair(
			StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(sv, parenSet[0].first, parenSet[0].second)),
				StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(sv, parenSet[1].first, parenSet[1].second))
		);
	}
	auto getInnerTextLocation(std::string_view sv) -> std::pair<size_t, size_t> {
		size_t openCloseCount = 0;
		size_t startLocation, endLocation;
		for (auto i = 0; i < sv.size(); ++i) {
			auto& c = sv[i];
			if (c == '{') {
				if (openCloseCount == 0)
					startLocation = i;
				++openCloseCount;
			}
			else if (c == '}') {
				--openCloseCount;
				if (openCloseCount == 0) {
					endLocation = i;
					return std::make_pair(startLocation, endLocation);
				}
			}

		}
		return std::make_pair(std::string_view::npos, std::string_view::npos);
	}
	auto getEnder(std::string_view sv) -> Ender {
		size_t i = sv.size() - 1;
		for (; i != std::string_view::npos; --i)
			if (sv[i] == ')' || sv[i] == '}') // ')' should trigger for linear and jump. '}' should trigger for prompt
				break;
		return deduceEnder(StringUtils::trimWhiteSpaceLeftRight(sv.substr(i + 1)));
	}
	auto createLinearToken(std::string_view sv) -> std::unique_ptr<Token> {
		auto token = std::make_unique<Linear>();
		token->type = TokenType::LINEAR;
		auto [nameOpt, argList] = getParenSets(sv);
		auto ender = getEnder(sv);
		if (nameOpt.has_value())
			token->nodeName = nameOpt.value();
		else
			token->nodeName = getAnonymousNodeName();
		if (argList.size() >= token->minArgs && argList.size() <= token->args.size()) {
			for (auto i = 0; i < argList.size(); ++i) // argList guarenteed to be smaller. only take max number of args available
				token->args[i] = argList[i];
		}
		else
			throw std::runtime_error("Linear Token error: invalid number of arguments for creating linear token");
		token->ender = ender; // all ender types valid, least from this pov
		return token;
	}
	auto createJumpToken(std::string_view sv) -> std::unique_ptr<Token> {
		auto token = std::make_unique<Jump>();
		token->type = TokenType::JUMP;
		auto [nameOpt, destination] = getJumpNodeNames(sv);
		auto ender = getEnder(sv);
		if (nameOpt.has_value()) {
			token->nodeName = nameOpt.value();
		}
		else {
			token->nodeName = getAnonymousNodeName();
		}
		token->arg = destination;
		if (ender == Ender::NextIsChild)
			throw std::runtime_error("Jump Token error: invalid ender for creating jump token");
		token->ender = ender;
		return token;
	}
	auto createPromptToken(std::string_view sv) -> std::unique_ptr<Token> {
		auto token = std::make_unique<Prompt>();
		token->type = TokenType::PROMPT;
		auto innerTextLoc = getInnerTextLocation(sv);
		if (innerTextLoc.first == std::string_view::npos || innerTextLoc.first + 1 > innerTextLoc.second - 1)
			throw std::runtime_error("Prompt Token error: failed to deduce prompt inner text region");
		auto [nameOpt, argList] = getParenSets(sv.substr(0, innerTextLoc.first));
		auto ender = getEnder(sv); // could substring but this goes from the back so basically no diff
		if (nameOpt.has_value())
			token->nodeName = nameOpt.value();
		else
			token->nodeName = getAnonymousNodeName();
		if (argList.size() >= token->minArgs && argList.size() <= token->args.size()) {
			for (auto i = 0; i < argList.size(); ++i) // argList guarenteed to be smaller. only take max number of args available
				token->args[i] = argList[i];
		}
		else
			throw std::runtime_error("Prompt Token error: invalid number of arguments for creating prompt token");
		if (ender == Ender::NextIsChild)
			throw std::runtime_error("Prompt Token error: invalid ender for creating jump token");
		token->ender = ender;
		token->innerNodeText = std::string(StringUtils::substrFromIndices(sv, innerTextLoc.first + 1, innerTextLoc.second - 1));
		return token;
	}
	auto createToken(TokenType type, std::string_view sv, size_t sF, size_t eF, size_t sS, size_t eS, size_t sE) -> std::unique_ptr<Token> {
		if (type == TokenType::LINEAR) { // try to make linear node
			return createLinearToken(sv); // don't need other vars for now but can improve these methods with them later
		}
		else if (type == TokenType::JUMP) { // try to make jump node
			return createJumpToken(sv);
		}
		else if (type == TokenType::PROMPT) { // try to make prompt node
			return createPromptToken(sv);
		}
		std::unreachable();
	}
	auto tokenize(std::string_view& sv) -> std::unique_ptr<Token> { // yeah this could prob be done better but works for now. probably
		sv = StringUtils::trimWhiteSpaceLeft(sv);
		TokenType type;
		if (sv.starts_with("L")) {
			type = TokenType::LINEAR;
		}
		else if (sv.starts_with("J")) {
			type = TokenType::JUMP;
		}
		else if (sv.starts_with("P")) {
			type = TokenType::PROMPT;
		}
		else if (sv.empty())
			return nullptr;
		else
			throw std::runtime_error("tokenizing error: invalid node type");
		auto firstParen = StringUtils::findFirstBetweensNotBetween(sv, '(', ')', '"', '"');
		if (firstParen.first == std::string_view::npos)
			throw std::runtime_error("tokenizing error: missing first set of parentheses");
		std::pair<size_t, size_t> secondParens = std::make_pair(std::string_view::npos, std::string_view::npos);
		bool inQuotes = false;
		bool escapeActive = false;
		bool isEnder = false;
		size_t secondLoc = 0;
		size_t enderLoc = 0;
		for (auto i = firstParen.second; i != sv.size(); ++i) {
			if (sv[i] == '(') {
				secondLoc = i;
				break;
			}
			if ((sv[i] == '-' && i != sv.size() - 1 && sv[i + 1] == '>')
				|| sv[i] == ',') {
				enderLoc = i;
				isEnder = true;
				break;
			}
			escapeActive = false;
			if (sv[i] == '\\' || inQuotes)
				escapeActive = true;
			if (sv[i] == '"')
				inQuotes = !inQuotes;
		}
		if (!isEnder && secondLoc != 0) { // wasn't ender but second parens
			secondParens = StringUtils::findFirstBetweensNotBetween(sv.substr(secondLoc), '(', ')', '"', '"');
			if (secondParens.first == std::string_view::npos)
				throw std::runtime_error("tokenizing error: should have been a second set of parentheses but didn't find it");
			secondParens.first += secondLoc;
			secondParens.second += secondLoc;
			for (auto i = secondParens.second; i != sv.size(); ++i) {
				if ((sv[i] == '-' && i != sv.size() - 1 && sv[i + 1] == '>')
					|| sv[i] == ',') {
					enderLoc = i;
					isEnder = true;
					break;
				}
			}
			secondLoc = 0; // if above didn't trigger, must be eof and isEnder = false still, so let next if work
		}
		size_t endOfEnder = 0;
		if (secondLoc == 0 && !isEnder) { // must be eof ender
			enderLoc = sv.size() - 1;
			endOfEnder = enderLoc;
		}
		else if (type == TokenType::PROMPT) {
			endOfEnder = getInnerTextLocation(sv.substr(enderLoc)).second + enderLoc + 1;
			if (endOfEnder == sv.size() || sv[endOfEnder] != ',')
				--endOfEnder; // is EOF on prompt
		}
		else if (sv[enderLoc] == '-') {
			endOfEnder = enderLoc + 1;
		}
		else if (sv[enderLoc] == ',')
			endOfEnder = enderLoc;
		auto ret = StringUtils::substrFromIndices(sv, 0, endOfEnder);
		if (endOfEnder == sv.size() - 1) // if empty ender
			sv = sv.substr(sv.size());
		else
			sv = StringUtils::substrFromIndices(sv, endOfEnder + 1); // update ref to remove all that gets used
		return createToken(type, ret, firstParen.first, firstParen.second, secondParens.first, secondParens.second, enderLoc);
	}
	auto parse(std::string_view sv, DialogueSystem::Builder& builder) -> void {
		auto roots = Internal::parseScope(sv, builder);
		assert(!roots.empty());
		builder.setStartNodeLazy(roots.front());
	}
};

auto DialogueSystem::Parser::Internal::parseScope(std::string_view sv, DialogueSystem::Builder& builder) -> std::vector<std::string> {
	std::vector<std::string> roots{};
	// make into token strings
	
	std::string prevNodeName;
	bool childOfPrev = false;
	bool nextIsRoot = true;
	bool moreComing = true;
	// for each token string, create token
	while (moreComing) {
		auto token = tokenize(sv);
		if (token) {
			if (token->type == TokenType::LINEAR) {
				Linear lToken = static_cast<Linear&>(*token);
				if (nextIsRoot)
					roots.emplace_back(lToken.nodeName);
				builder.addLinearNode(lToken.nodeName, lToken.args[0], lToken.args[1]);
				if (childOfPrev) {
					builder.setNodeParentLazy(lToken.nodeName, prevNodeName);
					builder.setLinearNodeNextLazy(prevNodeName, lToken.nodeName);
				}

				childOfPrev = false;
				nextIsRoot = false;
				if (lToken.ender == Ender::NextIsChild) {
					childOfPrev = true;
					prevNodeName = lToken.nodeName;
				}
				else if (lToken.ender == Ender::NextIsUnrelated)
					nextIsRoot = true;
				else if (lToken.ender == Ender::NoNext)
					moreComing = false;
				else
					std::unreachable();
			}
			else if (token->type == TokenType::JUMP) {
				Jump jToken = static_cast<Jump&>(*token);
				if (nextIsRoot || !childOfPrev)
					throw std::runtime_error("invalid ender. Jump nodes must be a child node.");
				builder.addJumpNode(jToken.nodeName, prevNodeName);
				builder.setJumpNodeDestinationLazy(jToken.nodeName, jToken.arg);

				childOfPrev = false;
				nextIsRoot = false;
				if (jToken.ender == Ender::NextIsUnrelated)
					nextIsRoot = true;
				else if (jToken.ender == Ender::NoNext)
					moreComing = false;
				else
					std::unreachable();
			}
			else if (token->type == TokenType::PROMPT) {
				Prompt pToken = static_cast<Prompt&>(*token);
				if (nextIsRoot)
					roots.emplace_back(pToken.nodeName);
				builder.addPromptNode(pToken.nodeName, pToken.args[0], pToken.args[1]);
				auto options = parseScope(pToken.innerNodeText, builder);
				builder.setPromptNodeOptionsLazy(pToken.nodeName, options);
				if (childOfPrev) {
					builder.setNodeParentLazy(pToken.nodeName, prevNodeName);
					// childOfPrev only gets set true if the previous name was a linear one, so if this happens, it must be a linear
					// if it's a prompt, child of prev is false and the recursive call handles connection
					// so know prevNodeName is a linear
					builder.setLinearNodeNextLazy(prevNodeName, pToken.nodeName);
				}

				childOfPrev = false;
				nextIsRoot = false;
				if (pToken.ender == Ender::NextIsUnrelated)
					nextIsRoot = true;
				else if (pToken.ender == Ender::NoNext)
					moreComing = false;
				else
					std::unreachable();
			}
			else
				std::unreachable();
		}
		else
			break;
	}
	return roots;
}
