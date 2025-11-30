#pragma once

#include "Builder.hpp"

#include <string>
#include <array>
#include <memory>

namespace DialogueSystem {
namespace Parser {
	enum struct Ender {
		NextIsChild,
		NextIsUnrelated,
		NoNext,
	};
	enum struct TokenType {
		LINEAR,
		JUMP,
		PROMPT
	};
	struct Token {
		TokenType type;
		virtual ~Token() = default;
	};
	struct Linear : public Token {
		std::string nodeName;
		std::array<std::string, 4> args;
		Ender ender;

		static const size_t minArgs = 2;
	};
	struct Jump : public Token {
		std::string nodeName;
		std::string arg;
		Ender ender;
	};
	struct Prompt : public Token {
		std::string nodeName;
		std::array<std::string, 4> args;
		Ender ender;
		std::string innerNodeText;

		static const size_t minArgs = 2;
	};
	auto getAnonymousNodeName() -> std::string;
	auto deduceEnder(std::string_view) -> Ender;
	auto validNodeName(std::string_view) -> bool; // [a-zA-Z])([a-zA-Z0-9])*
	// for a single argument at a time. not for the whole list
	auto validArgument(std::string_view) -> bool; // ("((\(|\)|\\")|[\*\/\\\[\]\{\}]|[a-zA-Z0-9.?!',:;%$@#^&<>+ `~=-])+"(\s)*)+
	auto getParenSets(std::string_view) -> std::pair<std::optional<std::string_view>, std::vector<std::string>>;
	auto getJumpNodeNames(std::string_view) -> std::pair<std::optional<std::string_view>, std::string_view>;
	auto getEnder(std::string_view) -> Ender;
	auto createLinearToken(std::string_view) -> std::unique_ptr<Token>;
	auto createJumpToken(std::string_view) -> std::unique_ptr<Token>;
	auto createPromptToken(std::string_view) -> std::unique_ptr<Token>;
	auto createToken(TokenType, std::string_view, size_t, size_t, size_t, size_t, size_t) -> std::unique_ptr<Token>;
	auto tokenize(std::string_view&) -> std::unique_ptr<Token>; // assume string view only contains this token relavent info
	auto parse(std::string_view, DialogueSystem::Builder&) -> void;
	namespace Internal {
		auto parseScope(std::string_view, DialogueSystem::Builder&) -> std::vector<std::string>;
	};
};
};
