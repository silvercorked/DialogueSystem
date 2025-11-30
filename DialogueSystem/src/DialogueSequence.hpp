#pragma once

#include "PrimitiveTypes.hpp"

#include "Node.hpp"
#include "Builder.hpp"

#include <string>
#include <expected>
#include <functional>
#include <map>

/*
	hmm, this is obv a oo design
	if data oriented,
	could just store nodes in an array, and index being current for lookup.
	then maybe map<node index, transistion construct> where transistion construct could be used to go from current node index to a new node index
*/

namespace DialogueSystem {
	class DialogueSequence {
		std::shared_ptr<Node> _root;
		std::shared_ptr<Node> _current;
		std::vector<std::shared_ptr<Node>> _jumpedToOnlyNodes;

	protected:
		DialogueSequence(std::shared_ptr<Node> r) : _root{ r }, _current{ r }, _jumpedToOnlyNodes{} {};
		DialogueSequence(std::shared_ptr<Node> r, std::vector<std::shared_ptr<Node>>&& j) : _root{ r }, _current{ r }, _jumpedToOnlyNodes{ j } {}

		template <std::derived_from<Node> NodeType>
		auto as(std::shared_ptr<Node>) const -> std::expected<std::shared_ptr<NodeType>, std::logic_error>;

	public:
		auto isDone() const -> bool;
		auto isChoice() const -> bool;

		auto choicesCount() const -> std::expected<size_t, std::logic_error>; // do expected for other methods if applicable
		auto reset() -> void;
		
		auto getDialogue() const -> std::expected<std::reference_wrapper<const SpeakerDialogue>, std::logic_error>;
		auto getName() const -> std::expected<std::string_view, std::logic_error>;
		auto getText() const -> std::expected<std::string_view, std::logic_error>;
		auto getImage() const -> std::expected<std::optional<ImageLocation>, std::logic_error>;
		auto getChoices() const -> std::expected<std::map<Choice, std::reference_wrapper<const SpeakerDialogue>>, std::logic_error>;
		
		auto choose(Choice choice) -> std::expected<void, std::exception>;
		auto next() -> std::expected<bool, std::logic_error>;

		friend auto Builder::build() -> DialogueSequence;
	};

	template <std::derived_from<Node> NodeType>
	inline auto DialogueSequence::as(std::shared_ptr<Node> node) const -> std::expected<std::shared_ptr<NodeType>, std::logic_error> {
		if (auto n = std::dynamic_pointer_cast<NodeType>(node); n.get() == nullptr)
			return std::unexpected(
				std::logic_error(std::string("failed cast of dialogue node to node typeid: ") + std::string(typeid(NodeType).name()))
			);
		else
			return n;
	}
};
