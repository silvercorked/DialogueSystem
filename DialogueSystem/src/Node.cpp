
#include "Node.hpp"

using namespace DialogueSystem;

Node::Node(u64 id) :
	_id{ id },
	_parent{} {
}
Node::Node(u64 id, std::shared_ptr<DataNode> parent) :
	_id{ id },
	_parent{ parent } {
}
auto Node::getId() const -> u64 {
	return this->_id;
}
auto Node::getParent() const -> std::shared_ptr<DataNode> {
	return this->_parent.lock();
}
auto Node::setParent(std::shared_ptr<DataNode> parent) -> void {
	this->_parent = parent;
}

EndNode::EndNode(u64 id) :
	Node{ id } {
}
EndNode::EndNode(u64 id, std::shared_ptr<DataNode> parent) :
	Node{ id, parent } {
}
auto EndNode::advance(Choice choice) const -> std::shared_ptr<Node> {
	return nullptr;
}
auto EndNode::isMetaNode() const -> bool {
	return true;
}

JumpNode::JumpNode(u64 id, std::shared_ptr<DataNode> dest) :
	Node{ id },
	_destination{ dest } {
}
JumpNode::JumpNode(u64 id, std::shared_ptr<DataNode> dest, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_destination{ dest } {
}
auto JumpNode::setDestination(std::shared_ptr<DataNode> destination) -> void {
	this->_destination = destination;
}
auto JumpNode::advance(Choice choice) const -> std::shared_ptr<Node> {
	return this->_destination.lock();
}
auto JumpNode::getDestination() const -> std::shared_ptr<DataNode> {
	return this->_destination.lock();
}
auto JumpNode::isMetaNode() const -> bool {
	return true;
}

DataNode::DataNode(u64 id, std::string_view text) :
	Node{ id },
	_dialogue{ text }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName) :
	Node{ id },
	_dialogue{ speakerName, text }
{}
DataNode::DataNode(u64 id, std::string_view text, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ text }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ speakerName, text }
{}
DataNode::DataNode(u64 id, std::string_view text, ImageLocation&& img) :
	Node{ id },
	_dialogue{ text, std::forward<ImageLocation>(img) }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img) :
	Node{ id },
	_dialogue{speakerName, text, std::forward<ImageLocation>(img) }
{}
DataNode::DataNode(u64 id, std::string_view text, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ text, std::forward<ImageLocation>(img) }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ speakerName, text, std::forward<ImageLocation>(img) }
{}
DataNode::DataNode(u64 id, std::string_view text, ImageLocation&& img, VoiceLocation&& voice) :
	Node{ id },
	_dialogue{ text, std::forward<ImageLocation>(img), std::forward<VoiceLocation>(voice) }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img, VoiceLocation&& voice) :
	Node{ id },
	_dialogue{ speakerName, text, std::forward<ImageLocation>(img), std::forward<VoiceLocation>(voice) }
{}
DataNode::DataNode(u64 id, std::string_view text, ImageLocation&& img, VoiceLocation&& voice, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ text, std::forward<ImageLocation>(img), std::forward<VoiceLocation>(voice) }
{}
DataNode::DataNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img, VoiceLocation&& voice, std::shared_ptr<DataNode> parent) :
	Node{ id, parent },
	_dialogue{ speakerName, text, std::forward<ImageLocation>(img), std::forward<VoiceLocation>(voice) }
{}
auto DataNode::getDialogue() const -> const SpeakerDialogue& {
	return this->_dialogue;
}
auto DataNode::getName() const -> std::string_view {
	return this->_dialogue._name;
}
auto DataNode::getText() const -> std::string_view {
	return this->_dialogue._text;
}
auto DialogueSystem::DataNode::getImage() const -> std::optional<ImageLocation> {
	return this->_dialogue._image;
}
auto DialogueSystem::DataNode::getVoice() const -> std::optional<VoiceLocation> {
	return this->_dialogue._voice;
}
auto DataNode::isMetaNode() const -> bool {
	return false;
}

LinearNode::LinearNode(u64 id, std::string_view text) :
	DataNode{ id, text },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, std::string_view speakerName) :
	DataNode{ id, text, speakerName },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, parent },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, std::string_view speakerName, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, speakerName, parent },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, ImageLocation&& img) :
	DataNode{ id, text, std::forward<ImageLocation>(img) },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img) :
	DataNode{ id, text, speakerName, std::forward<ImageLocation>(img) },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, std::forward<ImageLocation>(img), parent },
	_next{} {
}
LinearNode::LinearNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, speakerName, std::forward<ImageLocation>(img), parent },
	_next{} {
}
auto LinearNode::setNext(std::shared_ptr<Node> next) -> void {
	if (this->_next)
		this->_next->setParent(nullptr);
	this->_next = next;
	this->_next->setParent(shared_from_this());
}
auto LinearNode::advance(Choice choice) const -> std::shared_ptr<Node> {
	return this->_next;
}

PromptNode::PromptNode(u64 id, std::string_view text) :
	DataNode{ id, text },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, std::string_view speakerName) :
	DataNode{ id, text, speakerName },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, parent },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, std::string_view speakerName, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, speakerName, parent },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, ImageLocation&& img) :
	DataNode{ id, text, std::forward<ImageLocation>(img) },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img) :
	DataNode{ id, text, speakerName, std::forward<ImageLocation>(img) },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, std::forward<ImageLocation>(img), parent },
	_options{} {
}
PromptNode::PromptNode(u64 id, std::string_view text, std::string_view speakerName, ImageLocation&& img, std::shared_ptr<DataNode> parent) :
	DataNode{ id, text, speakerName, std::forward<ImageLocation>(img), parent },
	_options{} {
}
auto PromptNode::setOptions(const std::vector<std::shared_ptr<Node>>& options) -> void {
	for (auto option : this->_options)
		option->setParent(nullptr);
	this->_options = options;
	for (auto option : this->_options)
		option->setParent(shared_from_this());
}
auto DialogueSystem::PromptNode::getOptions() -> std::span<std::shared_ptr<Node>> {
	return this->_options;
}
auto PromptNode::advance(Choice choice) const -> std::shared_ptr<Node> {
	if (this->_options.empty())
		throw std::runtime_error("No options available for advancement");
	if (!choice.inRange(this->_options.size() - 1))
		throw std::out_of_range("choice doesn't select an available option");
	return this->_options.at(choice.getAsIndex().value());
}

SpeakerDialogue::SpeakerDialogue(std::string_view text) :
	_name{},
	_text{ text.data() },
	_image{},
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string_view text, ImageLocation&& iLoc) :
	_name{},
	_text{ text.data() },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{}
{}
DialogueSystem::SpeakerDialogue::SpeakerDialogue(std::string_view text, ImageLocation&& iLoc, VoiceLocation&& iVoice) :
	_name{},
	_text{ text.data() },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{ std::forward<VoiceLocation>(iVoice) }
{}
SpeakerDialogue::SpeakerDialogue(std::string_view name, std::string_view text) :
	_name{ name.data() },
	_text{ text.data() },
	_image{},
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string_view name, std::string_view text, ImageLocation&& iLoc) :
	_name{ name.data() },
	_text{ text.data() },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string_view name, std::string_view text, ImageLocation&& iLoc, VoiceLocation&& vLoc) :
	_name{ name.data() },
	_text{ text.data() },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{ std::forward<VoiceLocation>(vLoc) }
{}
SpeakerDialogue::SpeakerDialogue(std::string text) :
	_name{},
	_text{ text },
	_image{},
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string text, ImageLocation&& iLoc) :
	_name{},
	_text{ text },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{}
{}
DialogueSystem::SpeakerDialogue::SpeakerDialogue(std::string text, ImageLocation&& iLoc, VoiceLocation&& iVoice) :
	_name{},
	_text{ text.data() },
	_image{ std::forward<ImageLocation>(iLoc) },
	_voice{ std::forward<VoiceLocation>(iVoice) }
{}
SpeakerDialogue::SpeakerDialogue(std::string name, std::string text) :
	_name{ name },
	_text{ text },
	_image{},
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string name, std::string text, ImageLocation&& iLoc) :
	_name{ name },
	_text{ text },
	_image{ iLoc },
	_voice{}
{}
SpeakerDialogue::SpeakerDialogue(std::string name, std::string text, ImageLocation&& iLoc, VoiceLocation&& vLoc) :
	_name{ name },
	_text{ text },
	_image{ iLoc },
	_voice{ vLoc }
{}
