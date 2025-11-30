
#include "DialogueSequence.hpp"

using namespace DialogueSystem;

auto DialogueSequence::isDone() const -> bool {
	return this->_current->isMetaNode() && this->_current->advance().get() == nullptr; // could try a cast and check for nullptr too to know its an end node for sure
} // but for now, only jump and end nodes are meta nodes. and jump nodes have to have something to point to (unless construction failed). so can rely on that to avoid a cast.
auto DialogueSequence::isChoice() const -> bool {
	return this->as<PromptNode>(this->_current).has_value();
}
auto DialogueSequence::choicesCount() const -> std::expected<size_t, std::logic_error> {
	if (auto n = this->as<PromptNode>(this->_current); n.has_value())
		return n.value()->getOptions().size();
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::reset() -> void {
	this->_current = this->_root;
}
auto DialogueSystem::DialogueSequence::getDialogue() const -> std::expected<std::reference_wrapper<const SpeakerDialogue>, std::logic_error> {
	if (auto n = this->as<DataNode>(this->_current); n.has_value())
		return std::cref(n.value()->getDialogue());
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::getName() const -> std::expected<std::string_view, std::logic_error> {
	if (auto n = this->as<DataNode>(this->_current); n.has_value())
		return n.value()->getName();
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::getText() const -> std::expected<std::string_view, std::logic_error> {
	if (auto n = this->as<DataNode>(this->_current); n.has_value())
		return n.value()->getText();
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::getImage() const -> std::expected<std::optional<ImageLocation>, std::logic_error> {
	if (auto n = this->as<DataNode>(this->_current); n.has_value())
		return n.value()->getImage();
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::getChoices() const -> std::expected<std::map<Choice, std::reference_wrapper<const SpeakerDialogue>>, std::logic_error> {
	if (auto n = this->as<PromptNode>(this->_current); n.has_value()) {
		std::map<Choice, std::reference_wrapper<const SpeakerDialogue>> choices{};
		Choice choice{0};
		for (const auto c : n.value()->getOptions()) { // getOptions returns a wrapper cause the nodes are in a vector
			if (auto cdn = this->as<DataNode>(c); cdn.has_value()) // i think i can't return a span from this func tho since there's space in-between
				choices.emplace(choice++, cdn.value()->getDialogue());
			else { // is meta node (end node or jump node)
				if (auto jumpNode = this->as<JumpNode>(c); jumpNode.has_value())
					choices.emplace(choice++, jumpNode.value()->getDestination()->getDialogue());
				else if (auto endNode = this->as<EndNode>(c); endNode.has_value())
					return std::unexpected(std::logic_error("end node as prompt option. This shouldn't be allowed to be generated!"));
				else
					return std::unexpected(std::logic_error("invalid node occurred as prompt option."));
			}
		}
		return choices;
	}
	else
		return std::unexpected(n.error());
}
auto DialogueSequence::choose(Choice choice) -> std::expected<void, std::exception> {
	if (auto n = this->as<PromptNode>(this->_current); n.has_value()) {
		try {
			auto next = n.value()->advance(choice);
			auto jNode = this->as<JumpNode>(next);
			if (jNode.has_value()) { // if jump node, take the jump. jumps can't chain so only need to check for one
				next = jNode->get()->advance();
			}
			this->_current = next;
		}
		catch (std::exception& ex) {
			return std::unexpected(ex);
		}
	}
	else
		return std::unexpected(n.error());
	return {};
}
auto DialogueSequence::next() -> std::expected<bool, std::logic_error> {
	if (this->isDone())
		return false;
	if (this->as<PromptNode>(this->_current).has_value())
		return std::unexpected(std::logic_error("prompt requires choice. call choose and check for prompt node with isChoice."));
	auto next = this->_current->advance();
	auto jNode = this->as<JumpNode>(next);
	if (jNode.has_value()) { // if jump node, take the jump. jumps can't chain so only need to check for one
		next = jNode->get()->advance();
	}
	this->_current = next;
	return !this->isDone();
}
