#pragma once

#include "PrimitiveTypes.hpp"
#include "Node.hpp"

#include <vector>
#include <unordered_map>
#include <functional>

namespace DialogueSystem {
	class DialogueSequence;

	class Builder {
		enum struct NodeType {
			JUMPNODE,
			LINEARNODE,
			PROMPTNODE
		};
		enum struct LazyConnectType {
			JUMPNODEDESTINATION,
			LINEARNODENEXT,
			PROMPTNODEOPTION,
			PARENT,
			STARTNODE
		};
		struct Node {
			std::string identifier;
			std::string speakerName;
			std::string text;
			ImageLocation img;
			VoiceLocation voice;
			Builder::Node* parent;
			Builder::Node* nextDest;
			std::vector<Builder::Node*> options;

			NodeType type;

			Node();
			~Node(); // _nodes will handle deletion. kinda weirdly, when a * type gets deleted, in msvc it's address is replaced with 0xDDDDDD (https://stackoverflow.com/questions/127386/what-are-the-debug-memory-fill-patterns-in-visual-studio-c-and-windows)
			// which means i can't just check for a nullptr to see if it was been deleted. i suppose shared_ptr would fix that. prob woulda been better to just do that
		};
		struct LazyConnection {
			LazyConnectType connectionType;
			std::string currentNode;
			std::string connectTo;
			LazyConnection(LazyConnectType type, std::string node, std::string to);
			~LazyConnection() = default;
		};
		std::unordered_map<std::string, Builder::Node*> _nodes;
		std::vector<LazyConnection> _lazyConnect;
		std::string _rootId;
		std::optional<std::string> _recentAddId;

		auto nodeFactory(NodeType, std::string) -> Builder::Node*;
		auto jumpNodeFactory(std::string, Builder::Node*, Builder::Node*) -> Builder::Node*;
		auto dataNodeFactory(std::string, Builder::Node*, std::string, std::string, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder::Node*;
		auto linearNodeFactory(std::string, Builder::Node*, Builder::Node*, std::string, std::string, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder::Node*;
		auto promptNodeFactory(std::string, Builder::Node*, std::string, std::string, std::vector<Builder::Node*>, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder::Node*;

		auto constructNode(Builder::Node*, std::shared_ptr<DialogueSystem::DataNode>, u64&, std::unordered_map<std::string, u64>&, std::unordered_map<std::string, std::string>&) -> std::shared_ptr<DialogueSystem::Node>;

		// called at top of build. allows setting connections without checking that they are valid (that names exist) till building
		auto setLazies() -> void; // regardless of add{}Node and set{}Lazy order, all nodes get added then all connections
	public:
		using AndThenFunction = std::function<void(std::string, Builder&)>;

	public:
		Builder();
		~Builder();
		// don't need to add end nodes, can put end nodes at any point that should have a child but doesn't connect to anything

		// set _recentAddId and allow andThen to be called
		auto addLinearNode(std::string, std::string, std::string, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder&;
		auto addLinearNode(std::string, std::string, std::string, std::string, std::string, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder&;
		auto addPromptNode(std::string, std::string, std::string, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder&;
		auto addPromptNode(std::string, std::string, std::string, std::string, const std::vector<std::string>&, ImageLocation = ImageLocation{}, VoiceLocation = VoiceLocation{}) -> Builder&;
		auto addJumpNode(std::string, std::string, std::string) -> Builder&;
		auto addJumpNode(std::string, std::string) -> Builder&;
		
		// don't effect _recentAddId
		auto addPromptNodeOption(std::string, std::string) -> Builder&;
		auto addPromptNodeOptionLazy(std::string, std::string) -> Builder&;
		auto setJumpNodeDestination(std::string, std::string) -> Builder&;
		auto setJumpNodeDestinationLazy(std::string, std::string) -> Builder&;
		auto setLinearNodeNext(std::string, std::string) -> Builder&;
		auto setLinearNodeNextLazy(std::string, std::string) -> Builder&;
		auto setPromptNodeOptions(std::string, const std::vector<std::string>&) -> Builder&;
		auto setPromptNodeOptionsLazy(std::string, const std::vector<std::string>&) -> Builder&;
		auto setNodeParent(std::string, std::string) -> Builder&;
		auto setNodeParentLazy(std::string, std::string) -> Builder&;
		auto setStartNode(std::string) -> Builder&;
		auto setStartNodeLazy(std::string) -> Builder&;

		auto andThen(AndThenFunction) -> Builder&;
		auto parse(std::string) -> Builder&;

		auto build() -> DialogueSystem::DialogueSequence;
	};

	auto parseAndBuild(std::string) -> DialogueSystem::DialogueSequence;
};
