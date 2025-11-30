#pragma once

#include "PrimitiveTypes.hpp"
#include "ChoicesEnum.hpp"

#include <string>
#include <memory>
#include <filesystem>
#include <optional>
#include <vector>
#include <span>

/*
	Base class for Dialogue nodes
	node types:
		PromptNode
			- optional name
			- speaker name
			- speaker image/portrait
			- 1 parent
			- multiple children
			- predicate check on out of tree (game) held values for whether certain options are allowed
			- path (child) pickable to advance descent of tree
		LinearNode
			- optional name
			- speaker name
			- speaker image/portrait
			- 1 parent
			- 1 child
			- no interaction besides the usual advancing and no conditions
		JumpNode
			- optional name
			- speaker name
			- speaker image/portrait
			- 1 parent
			- no children
			- has a one-way pointer to another node further up the tree
			- shouldn't be noticed in gameplay
			- also nice cause it make it obvious where to stop looking to avoid circular issues since these are actually graphs
		EndNode
			- optional name
			- not advancable
		commonaities:
		optional name,
		speaker name,
		speaker image (optional)
		1 parent
*/
namespace DialogueSystem {
	using ImageLocation = std::filesystem::path;
	using VoiceLocation = std::filesystem::path;

	class DataNode;

	class Node {
	protected:
		u64 _id;
		std::weak_ptr<DataNode> _parent;

	public:
		Node(u64);
		Node(u64, std::shared_ptr<DataNode>);
		virtual ~Node() = default;

		virtual auto getId() const -> u64 final;
		virtual auto getParent() const -> std::shared_ptr<DataNode> final;
		virtual auto setParent(std::shared_ptr<DataNode>) -> void final;

		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> = 0;
		virtual auto isMetaNode() const -> bool = 0;
	};

	class EndNode : public Node {
	public:
		EndNode(u64);
		EndNode(u64, std::shared_ptr<DataNode>);
		virtual ~EndNode() = default;

		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> override;
		virtual auto isMetaNode() const -> bool override;
	};

	class JumpNode : public Node {
	protected:
		std::weak_ptr<DataNode> _destination;

	public:
		JumpNode(u64, std::shared_ptr<DataNode>);
		JumpNode(u64, std::shared_ptr<DataNode>, std::shared_ptr<DataNode>);
		virtual ~JumpNode() = default;

		virtual auto setDestination(std::shared_ptr<DataNode>) -> void final;

		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> override;
		virtual auto getDestination() const -> std::shared_ptr<DataNode>;
		virtual auto isMetaNode() const -> bool override;
	};

	struct SpeakerDialogue {
		std::string _name;
		std::string _text;
		std::optional<ImageLocation> _image;
		std::optional<VoiceLocation> _voice;
		SpeakerDialogue(std::string_view);
		SpeakerDialogue(std::string_view, ImageLocation&&);
		SpeakerDialogue(std::string_view, ImageLocation&&, VoiceLocation&&);
		SpeakerDialogue(std::string_view, std::string_view);
		SpeakerDialogue(std::string_view, std::string_view, ImageLocation&&);
		SpeakerDialogue(std::string_view, std::string_view, ImageLocation&&, VoiceLocation&&);
		SpeakerDialogue(std::string);
		SpeakerDialogue(std::string, ImageLocation&&);
		SpeakerDialogue(std::string, ImageLocation&&, VoiceLocation&&);
		SpeakerDialogue(std::string, std::string);
		SpeakerDialogue(std::string, std::string, ImageLocation&&);
		SpeakerDialogue(std::string, std::string, ImageLocation&&, VoiceLocation&&);
		// starting to feel like maybe, just maybe, im making too many constructors. how many constructors does a man need?
	};

	class DataNode : public Node, public std::enable_shared_from_this<DataNode> {
	protected:
		SpeakerDialogue _dialogue;

	public:
		DataNode(u64, std::string_view);
		DataNode(u64, std::string_view, std::string_view);
		DataNode(u64, std::string_view, std::shared_ptr<DataNode>);
		DataNode(u64, std::string_view, std::string_view, std::shared_ptr<DataNode>);
		DataNode(u64, std::string_view, ImageLocation&&);
		DataNode(u64, std::string_view, std::string_view, ImageLocation&&);
		DataNode(u64, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);
		DataNode(u64, std::string_view, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);
		DataNode(u64, std::string_view, ImageLocation&&, VoiceLocation&&);
		DataNode(u64, std::string_view, std::string_view, ImageLocation&&, VoiceLocation&&);
		DataNode(u64, std::string_view, ImageLocation&&, VoiceLocation&&, std::shared_ptr<DataNode>);
		DataNode(u64, std::string_view, std::string_view, ImageLocation&&, VoiceLocation&&, std::shared_ptr<DataNode>);

		virtual auto getDialogue() const -> const SpeakerDialogue& final;
		virtual auto getName() const -> std::string_view final;
		virtual auto getText() const -> std::string_view final;
		virtual auto getImage() const -> std::optional<ImageLocation> final;
		virtual auto getVoice() const -> std::optional<VoiceLocation> final;

		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> override = 0;
		virtual auto isMetaNode() const -> bool final;
	};

	class LinearNode : public DataNode {
	protected:
		std::shared_ptr<Node> _next;

	public:
		LinearNode(u64, std::string_view);
		LinearNode(u64, std::string_view, std::string_view);
		LinearNode(u64, std::string_view, std::shared_ptr<DataNode>);
		LinearNode(u64, std::string_view, std::string_view, std::shared_ptr<DataNode>);
		LinearNode(u64, std::string_view, ImageLocation&&);
		LinearNode(u64, std::string_view, std::string_view, ImageLocation&&);
		LinearNode(u64, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);
		LinearNode(u64, std::string_view, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);

		virtual auto setNext(std::shared_ptr<Node>) -> void;

		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> override;
	};

	class PromptNode : public DataNode {
	protected:
		std::vector<std::shared_ptr<Node>> _options;

	public:
		PromptNode(u64, std::string_view);
		PromptNode(u64, std::string_view, std::string_view);
		PromptNode(u64, std::string_view, std::shared_ptr<DataNode>);
		PromptNode(u64, std::string_view, std::string_view, std::shared_ptr<DataNode>);
		PromptNode(u64, std::string_view, ImageLocation&&);
		PromptNode(u64, std::string_view, std::string_view, ImageLocation&&);
		PromptNode(u64, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);
		PromptNode(u64, std::string_view, std::string_view, ImageLocation&&, std::shared_ptr<DataNode>);

		virtual auto setOptions(const std::vector<std::shared_ptr<Node>>&) -> void;
		virtual auto getOptions() -> std::span<std::shared_ptr<Node>>; // TODO, const on the shared_ptr and const the func. friend a wrapper for the output shared ptr from the builder
																			 // friending allows this funcs goals to be achieved without exposing to outside access
																			 // but just non-const for now while the wrapper is being made
		virtual auto advance(Choice choice = Choice(Choices::NONE)) const -> std::shared_ptr<Node> override;
	};
};
