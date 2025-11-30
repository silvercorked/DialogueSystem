#pragma once

#include "PrimitiveTypes.hpp"
#include "StringUtils.hpp"
#include "DialogueSequence.hpp"
#include "Parser.hpp"
#include "FileOperations.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <ranges>
#include <cassert>
#include <print>

namespace Tests {
	const std::filesystem::path nodeNameTestPath = "../../../../testCases/NodeNameTest.txt";
	const std::filesystem::path argumentTestPath = "../../../../testCases/ArgumentTest.txt";
	const std::filesystem::path dialogueSimpleExample = "../../../../testCases/DialogueSequenceSimpleExample.txt";
	const std::filesystem::path dialogueExample = "../../../../testCases/DialogueSequenceExample.txt";

	static auto testStringManipulation() -> void {
		std::string s0 = "abc(def)(\"something else, xzc\", \"hello\", \"xz#@!c\")";
		auto loc0 = StringUtils::findFirstBetween(s0, '(', ')');
		assert(StringUtils::substrFromIndices(s0, loc0.first, loc0.second) == "(def)");


		std::string s1 = "abc\"(def)\"(\"bvc()\", \"lp)c)zx(((\")cxzdsa\"(dsa)das";
		auto loc1 = StringUtils::findFirstBetweensNotBetween(s1, '(', ')', '"', '"');
		//std::println("locs {} {}, {}", locs.first, locs.second, StringUtils::substrFromIndices(s, locs.first, locs.second));
		assert(StringUtils::substrFromIndices(s1, loc1.first, loc1.second) == "(\"bvc()\", \"lp)c)zx(((\")");

		std::string s2 = "abc\"(zxc)czx\"[(])\"(\"(hello])cxz\"czx)";
		auto locs2 = StringUtils::findBetweensNotBetween(s2, '(', ')', '"', '"');
		assert(locs2.size() == 2);
		assert(StringUtils::substrFromIndices(s2, locs2[0].first, locs2[0].second) == "(])");
		assert(StringUtils::substrFromIndices(s2, locs2[1].first, locs2[1].second) == "(hello])");
		
		std::string s3 = "abc(def)()(\"\")(\"something (else), xzc\", \"hello\", \"xz#@!c\")";
		auto locs3 = StringUtils::findBetweensNotBetween(s3, '(', ')', '"', '"');
		assert(locs3.size() == 4);
		assert(StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(s3, locs3[0].first, locs3[0].second)) == "def");
		assert(StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(s3, locs3[1].first, locs3[1].second)) == "");
		assert(StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(s3, locs3[2].first, locs3[2].second)) == "\"\"");
		assert(StringUtils::trimStartAndEnd(StringUtils::substrFromIndices(s3, locs3[3].first, locs3[3].second))
			== "\"something (else), xzc\", \"hello\", \"xz#@!c\"");

		std::string s4 = "";
		assert(StringUtils::trimStartAndEnd(s4) == "");
	}
	static auto testNodeNames() -> void {
		static constexpr std::string_view delim = "\r\n";
		std::string all = FileOperations::readFromFile(nodeNameTestPath);//"dsaDSA321\r\nDsdsaCXZ321\r\na321FDSAVDXvdsgdsijn21345\r\naDogAtMyHomework0501523fdsafasdasdDSADSA";//;
		for (const auto testCase : std::string_view{ all } | std::views::split(delim)) {
			assert(DialogueSystem::Parser::validNodeName(static_cast<std::string_view>(testCase)));
		}
	}
	static auto testArguments() -> void {
		std::string all = FileOperations::readFromFile(argumentTestPath);
		std::vector<std::string_view> tests{};
		const auto validQuoteLocs = StringUtils::findBetweensSame(all, '\"');
		if (validQuoteLocs.size() <= 1) // 0 should mean it will fail but should let the validation handle causing failure
			tests.emplace_back(all);
		else {
			size_t last = 0;
			for (auto i = 0; i < validQuoteLocs.size() - 1; ++i) {
				auto start = validQuoteLocs[i].second; // anything inside quotes is safe, but comma outside quotes means new test case
				auto end = validQuoteLocs[i + 1].first;
				for (auto j = start; j <= end; ++j)
					if (all[j] == ',') {
						tests.emplace_back(std::string_view{ all }.substr(last, (j - last))); // exclude , in substr
						last = j + 1; // don't want the comma
						break; // if found comma, don't need to keep going. will need to validate arg list so it isn't like "cxz",,,,"cxzcxz",,,,
					}
			}
			// above method won't catch last one
			tests.emplace_back(std::string_view{ all }.substr(last));
		}
		for (const auto testCase : tests) {
			assert(DialogueSystem::Parser::validArgument(static_cast<std::string_view>(testCase)));
		}
	}
	static const std::string linearStr = "Linear\n(nodeNameExample)\n(\"first arg content()[]{}!@#$%^^&(*)+-=`~\\/.,';|?><\\\":\" \t\n \"end of first arg\", \t \n \\\"\"CXZDSAcxz,/.\")\n ->";
	static const std::string jumpStr = "Jump(nodeNameExample)(OtherNodeNameExample),";
	static const std::string promptStr = "Prompt(infoSection)(\"NPC\", \"What do you want to know ?\") -> {\nLinear(infoSectionQuestion1)(\"Player\",\n\"How much will it be worth?\") ->\nLinear(infoSectionResponse1)(\"NPC\", \"$100\") ->\nJump(infoSectionQuestion1Jump)(infoSection),\nLinear(infoSectionQuestion2)(\"Player\", \"When \ndoes it start?\") ->\nLinear(infoSectionResponse2)(\"NPC\", \"8am\") ->\nJump(infoSection),\nLinear(infoSectionQuestionEnd)(\"Player\",\n\"I know enough. \\\"a quote in (dialogue \"\n\"text\\\" with some) punctuation!\") ->\nLinear(infoSectionResponseEnd)(\"NPC\", \"Alright, let's go.\")\n},";
	static auto testCreateLinearToken() -> void {
		std::string_view s = linearStr;
		std::unique_ptr<DialogueSystem::Parser::Token> token = DialogueSystem::Parser::tokenize(s);
		assert(token->type == DialogueSystem::Parser::TokenType::LINEAR); // should prob put some more namespaces in there
		DialogueSystem::Parser::Linear& linToken = static_cast<DialogueSystem::Parser::Linear&>(*token); // could consider variant to avoid the quote weirdness
		assert(linToken.nodeName == "nodeNameExample"); // but these prob won't exist for too long, so maybe nbd cause will only have to do it just a little bit
		assert(linToken.args[0] == "first arg content()[]{}!@#$%^^&(*)+-=`~\\/.,';|?><\\\":end of first arg");
		assert(linToken.args[1] == "CXZDSAcxz,/.");
		assert(linToken.ender == DialogueSystem::Parser::Ender::NextIsChild);
	}
	static auto testCreateJumpToken() -> void {
		std::string_view s = jumpStr;
		std::unique_ptr<DialogueSystem::Parser::Token> token = DialogueSystem::Parser::tokenize(s);
		assert(token->type == DialogueSystem::Parser::TokenType::JUMP);
		DialogueSystem::Parser::Jump& jumpToken = static_cast<DialogueSystem::Parser::Jump&>(*token);
		assert(jumpToken.nodeName == "nodeNameExample");
		assert(jumpToken.arg == "OtherNodeNameExample");
		assert(jumpToken.ender == DialogueSystem::Parser::Ender::NextIsUnrelated);
	}
	static auto testCreatePromptToken() -> void {
		std::string_view s = promptStr;
		std::unique_ptr<DialogueSystem::Parser::Token> token = DialogueSystem::Parser::tokenize(s);
		assert(token->type == DialogueSystem::Parser::TokenType::PROMPT);
		DialogueSystem::Parser::Prompt& promptToken = static_cast<DialogueSystem::Parser::Prompt&>(*token);
		assert(promptToken.nodeName == "infoSection");
	}
	static auto testSimpleExample() -> void {
		std::string all = FileOperations::readFromFile(dialogueSimpleExample);
		DialogueSystem::Builder builder{};
		DialogueSystem::Parser::parse(all, builder);
		auto tree = builder.build();
		assert(!tree.isChoice());
		assert(tree.getName().has_value());
		assert(tree.getName().value() == "speaker A");
		assert(tree.getText().has_value());
		assert(tree.getText().value() == "text");
		auto nextResult = tree.next();
		assert(nextResult.has_value());
		assert(nextResult.value());
		assert(!tree.isChoice());
		assert(tree.getName().has_value());
		assert(tree.getName().value() == "speaker B");
		nextResult = tree.next();
		assert(nextResult.has_value());
		assert(nextResult.value());
		assert(!tree.isChoice());
		assert(tree.getName().has_value());
		assert(tree.getName().value() == "speaker A");
		nextResult = tree.next();
		assert(nextResult.has_value());
		assert(!nextResult.value());
		assert(tree.isDone());
		// auto dialogueTree = DialogueSystem::Builder{}::parse(all).build();
	}
	static auto testNormalExample() -> void {
		std::string all = FileOperations::readFromFile(dialogueExample);
		auto tree = DialogueSystem::parseAndBuild(all); // hmm, could make parse static. would make more sense to enforce not mixing parsing w/ normal API usage which sounds awful
		assert(!tree.isChoice());
		
	}
};
