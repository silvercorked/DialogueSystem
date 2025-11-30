
#include "PrimitiveTypes.hpp"
//#include "StringUtils.hpp"

#include "DialogueSequence.hpp"
#include "Parser.hpp"
#include "Tests.hpp"

#include <iostream>
#include <fstream>
#include <format>
#include <print>
#include <random>
#include <filesystem>
#include <cassert>

int main() {
	Tests::testStringManipulation();
	Tests::testNodeNames();
	Tests::testArguments();
	Tests::testCreateLinearToken();
	Tests::testCreateJumpToken();
	Tests::testCreatePromptToken();
	Tests::testSimpleExample();
	Tests::testNormalExample();
	//assert(DialogueSequence::ParseTree::validNodeName("aDogAtMyHomework0501523fdsafasdasdDSADSA"));
	//assert(!DialogueSequence::ParseTree::validNodeName("_daskoiadsfkafskiaosfokiFSAFSAFSA4214521"));
	//assert(!DialogueSequence::ParseTree::validNodeName("0Dsadsa2CDSA"));
	//assert(!DialogueSequence::ParseTree::validNodeName("a!@#$%^&*()"));

	//assert(DialogueSequence::ParseTree::validArgument("\"asdQWE123\""));
	//assert(DialogueSequence::ParseTree::validArgument("\"dsaDSA321\" \n \"cxzDSA321421\""));
	//assert(DialogueSequence::ParseTree::validArgument("\"...?!@#$%^&*+-`~/.,\\';\\\"[]{}\\( \\)/<>:|asdASD123\" \n	\"cxzDsSAEWQ321>?!.\""));
	/*auto result = StringUtils::withoutWhiteSpaceNotBetween("a dog, \\\"chippy the dog\\\", ran quickly down \\\"the street\\\". Meanwhile \"Ted the barbarian\", ran inside \"The Fanciful Tavern\". The End.", '"');
	std::println("{}", result);
	std::string s = "someJunk(\"i ran a small sandwich \\\"Shop\\\" once.\", random sentence in the wrong spot \"It did good business.\")";
	std::string sCopy = s;
	auto result1On2 = StringUtils::findBetweensSame(s, '"');
	auto result2 = StringUtils::removeBetweensSame(s, '"');
	std::println("{}\n{}\ns after:{}", result1On2, result2, s);
	auto sCopy_1 = sCopy.substr(result1On2[0].first, result1On2[0].second + 1 - result1On2[0].first);
	auto sCopy_2 = sCopy.substr(result1On2[1].first, result1On2[1].second + 1 - result1On2[1].first);
	std::println("[{}, {}]", sCopy_1, sCopy_2);
	std::string s2 = "someJunk(\"some text with\\\" escapes \\\" and \\( \\) \\( \\( \\))(\"i ran a small sandwich \\\"Shop\\\" once.\", \\(random sentence\\(\\) in the wrong spot \"It did good business.\")";
	std::string sCopy2 = s2;
	auto result1On2_2 = StringUtils::findBetweens(s2, '(', ')');
	auto result2_2 = StringUtils::removeBetweens(s2, '(', ')');
	std::println("{}\n{}\ns2 after:{}", result1On2_2, result2_2, s2);
	auto sCopy2_1 = sCopy2.substr(result1On2_2[0].first, result1On2_2[0].second + 1 - result1On2_2[0].first);
	auto sCopy2_2 = sCopy2.substr(result1On2_2[1].first, result1On2_2[1].second + 1 - result1On2_2[1].first);
	std::println("[{}, {}]", sCopy2_1, sCopy2_2);
	*/
	// first api
	/*
	auto n = DialogueSystem::Builder()
		.addLinearNode("entry node", "speaker A", "text")
		.addLinearNode("second node", "speaker B", "other text")
		.addPromptNode("info section", "NPC", "What do you want to know?")
		.addLinearNode("info section question 1", "Player", "How much will it be worth?")
		.addLinearNode("info section question 2", "Player", "When does it start?")
		.addLinearNode("info section question end", "Player", "I know enough.")
		.setPromptNodeOptions("info section", { "info section question 1", "info section question 2", "info section question end" })
		.addLinearNode("info section response 1", "NPC", "$100")
		.addLinearNode("info section response 2", "NPC", "8am")
		.addLinearNode("info section response end", "NPC", "Alright, let's go")
		.setLinearNodeNext("info section question 2", "info section response 2")
		.setLinearNodeNext("info section question 1", "info section response 1")
		.addJumpNode("info section response 1 jumpback", "info section response 1", "info section")
		.addJumpNode("info section response 2 jumpback", "info section response 2", "info section")
		.setLinearNodeNext("entry node", "second node")
		.setLinearNodeNext("second node", "info section")
		.setStartNode("entry node")
		.build();
	*/
	// second api. categorizes stuff for ease. to avoid callback hell in prompt nodes (each successive prompt node = 1 more level of intension), can use unnecessary jumps to jump to a new string of nodes to keep things nice... or go down callback hell. to each their own.s
	/*
	auto n = DialogueSystem::Builder()
		.addLinearNode("entry node", "speaker A", "text")
		.andThen([](std::string s, DialogueSystem::Builder& b) {
			b.setStartNode(s)
			.addLinearNode("second node", "speaker B", "other text")
			.setLinearNodeNext(s, "second node");
		})
		.andThen([](std::string s, DialogueSystem::Builder& b) {
			std::string promptName = "info section";
			b.addPromptNode(promptName, "NPC", "What do you want to know?")
			.addLinearNode("info section question 1", "Player", "How much will it be worth?")
			.andThen([](std::string s, DialogueSystem::Builder& b) {
				b.addLinearNode("info section response 1", "NPC", "$100")
				.setLinearNodeNext(s, "info section response 1");
			})
			.addLinearNode("info section question 2", "Player", "When does it start?")
			.andThen([](std::string s, DialogueSystem::Builder& b) {
				b.addLinearNode("info section response 2", "NPC", "8am")
				.setLinearNodeNext(s, "info section response 2");
			})
			.addLinearNode("info section question end", "Player", "I know enough.")
			.andThen([](std::string s, DialogueSystem::Builder& b) {
				b.addLinearNode("info section response end", "NPC", "Alright, let's go")
				.setLinearNodeNext(s, "info section response end");
			})
			.setPromptNodeOptions(promptName, {
				"info section question 1",
				"info section question 2",
				"info section question end"
			});
		})
		.addJumpNode("info section response 1 jumpback", "info section response 1", "info section")
		.addJumpNode("info section response 2 jumpback", "info section response 2", "info section")
		.build();
	*/
	// third api
	std::cout << std::filesystem::current_path() << "\n";
	std::filesystem::path dialogue = std::filesystem::current_path() / "..\\..\\..\\..\\DialogueSystem\\DialogueSequenceExample.txt";
	std::cout << dialogue << "\n";
	std::string dialogueFromFile;
	if (std::ifstream file{ dialogue.c_str(), std::ios::binary | std::ios::ate }) {
		auto size = file.tellg();
		std::string str(size, '\0');
		file.seekg(0);
		if (file.read(&str[0], size)) {
			std::cout << "read from file successful\n" << str << "\n";
			dialogueFromFile = str;
		}
		else
			throw std::runtime_error("failed to read file.");
	}
	else
		throw std::runtime_error("failed to read file.");
	auto n = DialogueSystem::Builder().parse(dialogueFromFile).build();
	
	// second api feels more organized, but admittedly wordier. jump nodes and prompt nodes seem to be the main issue.
	// jump nodes need distant nodes to already be made, which makes it hard to pick a spot when to create them
	//		almost guarenteed will result in re-typing strings. safe to always do them at the end tho. could give reference to user to pass to avoid re-typing string.... maybe that's a better way to do it, w/ const refs
	// prompt nodes result in diverging pathways, which isn't easy to encode into a linearly executed environment like this
	//		can't do depth first, without callback hell. can't do breath first and keep references nice to avoid re-typing strings a lot
	std::println("is done. {}\n", (n.isDone() ? "true" : "false"));

	while (!n.isDone()) {
		std::println("{}, {}", n.getName().value(), n.getText().value());
		if (n.isChoice()) {
			auto expCount = n.choicesCount().value();
			std::println("choice detected: {} options", expCount);
			auto options = n.getChoices().value();
			for (auto [choice, optionDialogue] : options) {
				std::println("\tChoice: \n\t\tspeaker: {}\n\t\ttext: {}", optionDialogue.get()._name, optionDialogue.get()._text);
			}
			std::random_device rd;
			std::mt19937 gen(rd());
			std::uniform_int_distribution<size_t> dist(0, expCount - 1);
			DialogueSystem::Choice c{ dist(gen) };
			if (n.choose(c).has_value())
				std::println("moved to option from prompt");
		}
		else {
			n.next();
		}
	}
	std::println("dialogue tree finished");

	return 0;
}
