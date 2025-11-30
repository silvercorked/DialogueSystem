
#include "Builder.hpp"

#include "DialogueSequence.hpp"
#include "Parser.hpp"

#include <stdexcept>
#include <format>
#include <regex>
#include <stack>

DialogueSystem::Builder::Node::Node() : 
	type{NodeType::JUMPNODE},
	speakerName{},
	text{},
	img{},
	parent{nullptr},
	nextDest{nullptr},
	options{}
{}
DialogueSystem::Builder::Node::~Node() {}

DialogueSystem::Builder::LazyConnection::LazyConnection(LazyConnectType type, std::string node, std::string to) :
	connectionType{ type },
	currentNode{ node },
	connectTo{ to }
{}

auto DialogueSystem::Builder::nodeFactory(NodeType type, std::string id) -> Builder::Node* {
	Builder::Node* p = new Builder::Node();
	p->type = type;
	p->identifier = id;
	return p;
}
auto DialogueSystem::Builder::jumpNodeFactory(std::string id, Builder::Node* parent, Builder::Node* destination) -> Builder::Node* {
	auto* p = this->nodeFactory(NodeType::JUMPNODE, id);
	p->parent = parent;
	p->nextDest = destination;
	return p;
}
auto DialogueSystem::Builder::dataNodeFactory(
	std::string id,
	Builder::Node* parent,
	std::string speakerName,
	std::string text,
	ImageLocation img,
	VoiceLocation voice
) -> Builder::Node* {
	auto* p = this->nodeFactory(NodeType::LINEARNODE, id);
	p->parent = parent;
	p->speakerName = speakerName;
	p->text = text;
	p->img = img;
	p->voice = voice;
	return p;
}
auto DialogueSystem::Builder::linearNodeFactory(
	std::string id,
	Builder::Node* parent,
	Builder::Node* next,
	std::string speakerName,
	std::string text,
	ImageLocation img,
	VoiceLocation voice
) -> Builder::Node* {
	auto* p = this->dataNodeFactory(id, parent, speakerName, text, img, voice);
	p->nextDest = next;
	return p;
}

auto DialogueSystem::Builder::promptNodeFactory(
	std::string id,
	Builder::Node* parent,
	std::string speakerName,
	std::string text,
	std::vector<Builder::Node*> options,
	ImageLocation img,
	VoiceLocation voice
) -> Builder::Node* {
	auto* p = this->dataNodeFactory(id, parent, speakerName, text, img, voice);
	p->type = NodeType::PROMPTNODE;
	p->options = options;
	return p;
}
auto DialogueSystem::Builder::constructNode(
	Builder::Node* node,
	std::shared_ptr<DialogueSystem::DataNode> parent,
	u64& id,
	std::unordered_map<std::string, u64>& mapping,
	std::unordered_map<std::string, std::string>& jumpList
) -> std::shared_ptr<DialogueSystem::Node> {
	std::shared_ptr<DialogueSystem::Node> res;
	u64 idToUse = id++;
	if (!node) { // child node was nullptr, so make end node and set parent and return end node without calling constructNode
		res = std::make_shared<DialogueSystem::EndNode>(idToUse, parent);
	}
	else {
		if (
			bool succ{false};
			std::tie(std::ignore, succ) = mapping.emplace(node->identifier, idToUse),
			!succ
		)
			throw std::runtime_error("failed to map node identifier: likely duplicate string node identifier");
		std::vector<std::shared_ptr<DialogueSystem::Node>> options{};
		switch (node->type) {
			case NodeType::JUMPNODE: // destination nodes can't be set now. graph is mid construction, so destination node may or may not be constructed yet, which means no ptr or u64 id
				res = std::make_shared<DialogueSystem::JumpNode>(idToUse, parent); // mapping var keeps move from string ids to u64 and jumpList lists jumpNodes to dest node names which can be used after full constructions to setup jump destinations quickly
				if (
					bool succ2{false};
					std::tie(std::ignore, succ2) = jumpList.emplace(node->identifier, node->nextDest->identifier),
					!succ2
				) // shouldn't ever happen. mapping should throw first, but might as well leave it here
					throw std::runtime_error("jump node failed in conversion: duplicate identifier");
				break;
			case NodeType::LINEARNODE:
				res = std::make_shared<DialogueSystem::LinearNode>(idToUse, node->text, node->speakerName, std::move(node->img), parent);
				dynamic_cast<DialogueSystem::LinearNode*>(res.get())->setNext(
					constructNode(node->nextDest, std::dynamic_pointer_cast<DataNode>(res), id, mapping, jumpList)
				);
				break;
			case NodeType::PROMPTNODE:
				res = std::make_shared<DialogueSystem::PromptNode>(idToUse, node->text, node->speakerName, std::move(node->img), parent);
				for (auto optionNodes : node->options) {
					options.push_back(
						constructNode(optionNodes, std::dynamic_pointer_cast<DataNode>(res), id, mapping, jumpList)
					);
				}
				dynamic_cast<DialogueSystem::PromptNode*>(res.get())->setOptions(options);
				break;
			default:
				throw std::runtime_error("invalid node type");
				break;
		}
	}
	return res;
}
auto DialogueSystem::Builder::setLazies() -> void {
	for (auto connection : this->_lazyConnect) {
		switch (connection.connectionType) {
			case LazyConnectType::PARENT:
				this->setNodeParent(connection.currentNode, connection.connectTo);
				break;
			case LazyConnectType::JUMPNODEDESTINATION:
				this->setJumpNodeDestination(connection.currentNode, connection.connectTo);
				break;
			case LazyConnectType::LINEARNODENEXT:
				this->setLinearNodeNext(connection.currentNode, connection.connectTo);
				break;
			case LazyConnectType::PROMPTNODEOPTION:
				this->addPromptNodeOption(connection.currentNode, connection.connectTo);
				break;
			case LazyConnectType::STARTNODE:
				this->setStartNode(connection.currentNode);
				break;
			default:
				std::unreachable();
		}
	}
}
DialogueSystem::Builder::Builder() : _nodes{} {}
DialogueSystem::Builder::~Builder() {
	for (auto [str, node_p] : this->_nodes)
		if (node_p)
			delete node_p;
}
auto DialogueSystem::Builder::addJumpNode(std::string s, std::string parent, std::string jumpTo) -> Builder& {
	auto parentIter = this->_nodes.find(parent);
	auto linkIter = this->_nodes.find(jumpTo);
	if (parentIter == this->_nodes.end())
		throw std::invalid_argument("parent node identifier does not exists.");
	if (linkIter == this->_nodes.end())
		throw std::invalid_argument("destination node identifier does not exist.");
	if (this->_nodes.contains(s))
		throw std::invalid_argument("node identifier already exists.");
	auto [nodeIter, succ] = this->_nodes.emplace(s, this->jumpNodeFactory(s, parentIter->second, linkIter->second));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding jump node!");
	}
	parentIter->second->nextDest = nodeIter->second;
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::addJumpNode(std::string s, std::string parent) -> Builder& {
	auto parentIter = this->_nodes.find(parent);
	if (parentIter == this->_nodes.end())
		throw std::invalid_argument("parent node identifier does not exists.");
	if (this->_nodes.contains(s))
		throw std::invalid_argument("node identifier already exists.");
	auto [nodeIter, succ] = this->_nodes.emplace(s, this->jumpNodeFactory(s, parentIter->second, nullptr));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding jump node!");
	}
	parentIter->second->nextDest = nodeIter->second;
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::addLinearNode(
	std::string s,
	std::string speakerName,
	std::string text,
	ImageLocation img,
	VoiceLocation voice
) -> Builder& {
	if (this->_nodes.contains(s))
		throw std::invalid_argument(std::format("string {} is already in use!\n", s));
	auto [_, succ] = this->_nodes.emplace(s, this->dataNodeFactory(s, nullptr, speakerName, text, img, voice));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding linear node!");
	}
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::addLinearNode(
	std::string s,
	std::string speakerName,
	std::string text,
	std::string parent,
	std::string next,
	ImageLocation img,
	VoiceLocation voice
) -> Builder& {
	auto parentIter = this->_nodes.find(parent);
	auto linkIter = this->_nodes.find(next);
	if (parentIter == this->_nodes.end())
		throw std::invalid_argument("parent node identifier does not exists.");
	if (linkIter == this->_nodes.end())
		throw std::invalid_argument("next node identifier does not exist.");
	if (this->_nodes.contains(s))
		throw std::invalid_argument("node identifier already exists.");
	auto [_, succ] = this->_nodes.emplace(s, this->linearNodeFactory(s, parentIter->second, linkIter->second, speakerName, text, img, voice));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding jump node!");
	}
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::addPromptNode(
	std::string s,
	std::string speakerName,
	std::string text,
	ImageLocation img,
	VoiceLocation voice
) -> Builder& {
	if (this->_nodes.contains(s))
		throw std::invalid_argument(std::format("string {} is already in use!\n", s));
	auto [_, succ] = this->_nodes.emplace(s, this->promptNodeFactory(s, nullptr, speakerName, text, {}, img, voice));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding linear node!");
	}
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::addPromptNode(
	std::string s,
	std::string speakerName,
	std::string text,
	std::string parent,
	const std::vector<std::string>& options,
	ImageLocation img,
	VoiceLocation voice
) -> Builder& {
	auto parentIter = this->_nodes.find(parent);
	std::vector<Builder::Node*> optPlist{};
	if (parentIter == this->_nodes.end())
		throw std::invalid_argument("parent node identifier does not exists.");
	if (this->_nodes.contains(s))
		throw std::invalid_argument("node identifier already exists.");
	for (const auto option : options) {
		if (auto linkIter = this->_nodes.find(option); linkIter == this->_nodes.end())
			throw std::invalid_argument("option node identifier does not exist.");
		else {
			optPlist.push_back(linkIter->second);
			linkIter->second->parent = parentIter->second;
		}
	}
	auto [_, succ] = this->_nodes.emplace(s, this->promptNodeFactory(s, parentIter->second, speakerName, text, optPlist, img, voice));
	if (!succ) {
		delete this->_nodes.at(s);
		this->_nodes.erase(s);
		throw std::runtime_error("emplace to unordered_map failed when adding jump node!");
	}
	this->_recentAddId = s;
	return *this;
}
auto DialogueSystem::Builder::setJumpNodeDestination(std::string s, std::string jumpTo) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	auto linkIter = this->_nodes.find(jumpTo);
	if (sourceIter == this->_nodes.end() || linkIter == this->_nodes.end())
		throw std::invalid_argument("identifiers must both exist in the dialogue builder!");
	sourceIter->second->nextDest = linkIter->second;
	return *this;
}
auto DialogueSystem::Builder::setJumpNodeDestinationLazy(std::string s, std::string jumpTo) -> Builder& {
	this->_lazyConnect.emplace_back(LazyConnectType::JUMPNODEDESTINATION, s, jumpTo);
	return *this;
}
auto DialogueSystem::Builder::setLinearNodeNext(std::string s, std::string next) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	auto linkIter = this->_nodes.find(next);
	if (sourceIter == this->_nodes.end() || linkIter == this->_nodes.end())
		throw std::invalid_argument("identifiers must both exist in the dialogue builder!");
	sourceIter->second->nextDest = linkIter->second;
	return *this;
}
auto DialogueSystem::Builder::setLinearNodeNextLazy(std::string s, std::string next) -> Builder& {
	this->_lazyConnect.emplace_back(LazyConnectType::LINEARNODENEXT, s, next);
	return *this;
}
auto DialogueSystem::Builder::addPromptNodeOption(std::string s, std::string option) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	auto linkIter = this->_nodes.find(option);
	if (sourceIter == this->_nodes.end())
		throw std::invalid_argument("source identifier does not exist!");
	if (linkIter == this->_nodes.end())
		throw std::invalid_argument("option node identifier does not exist.");
	linkIter->second->parent = sourceIter->second;
	sourceIter->second->options.push_back(linkIter->second);
	return *this;
}
auto DialogueSystem::Builder::addPromptNodeOptionLazy(std::string s, std::string option) -> Builder& {
	this->_lazyConnect.emplace_back(LazyConnectType::PROMPTNODEOPTION, s, option);
	return *this;
}
auto DialogueSystem::Builder::setPromptNodeOptions(std::string s, const std::vector<std::string>& options) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	if (sourceIter == this->_nodes.end())
		throw std::invalid_argument("source identifier does not exist!");
	std::vector<Builder::Node*> optPlist{};
	for (const auto option : options) {
		if (auto linkIter = this->_nodes.find(option); linkIter == this->_nodes.end())
			throw std::invalid_argument("option node identifier does not exist.");
		else {
			optPlist.push_back(linkIter->second);
			linkIter->second->parent = sourceIter->second;
		}
	}
	sourceIter->second->options = optPlist;
	return *this;
}
auto DialogueSystem::Builder::setPromptNodeOptionsLazy(std::string s, const std::vector<std::string>& options) -> Builder& {
	for (const auto option : options)
		this->addPromptNodeOptionLazy(s, option);
	return *this;
}
auto DialogueSystem::Builder::setNodeParent(std::string s, std::string parent) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	auto linkIter = this->_nodes.find(parent);
	if (sourceIter == this->_nodes.end() || linkIter == this->_nodes.end())
		throw std::invalid_argument("identifiers must both exist in the dialogue builder!");
	sourceIter->second->parent = linkIter->second;
	return *this;
}

auto DialogueSystem::Builder::setNodeParentLazy(std::string s, std::string parent) -> Builder& {
	this->_lazyConnect.emplace_back(LazyConnectType::PARENT, s, parent);
	return *this;
}

auto DialogueSystem::Builder::setStartNode(std::string s) -> Builder& {
	auto sourceIter = this->_nodes.find(s);
	if (sourceIter == this->_nodes.end())
		throw std::invalid_argument("identifier doesn't exist.");
	this->_rootId = s;
	return *this;
}

auto DialogueSystem::Builder::setStartNodeLazy(std::string s) -> Builder& {
	this->_lazyConnect.emplace_back(LazyConnectType::STARTNODE, s, "");
	return *this;
}

auto DialogueSystem::Builder::andThen(AndThenFunction func) -> Builder& {
	if (!this->_recentAddId.has_value())
		throw std::runtime_error("Cannot can and then without first adding a node");
	func(this->_recentAddId.value(), *this);
	return *this;
}
/*
-> means next node (or nodes if enclosed in {}) should be attached as child
, means don't set child yet
first node is assumed to be the start node
general format
{node type (Linear, Jump, Prompt)}({node name (unique)}, {speaker name}, {text}, {optional ImageLocation}, {optional VoiceLocation}) {-> or ,}{new line or curly (curly only if ->)}
*/
/*
Linear(\"entry node\", \"speaker A\", \"text\") ->
Linear(\"second node\", \"speaker B\", \"other text\") ->
Prompt(\"info section\", \"NPC\", \"What do you want to know?\") -> {
	Linear(\"info section question 1\", \"Player\", \"How much will it be worth?\") ->
	Linear(\"info section response 1\", \"NPC\", \"$100\") ->
	Jump(\"info section\"),
	Linear(\"info section question 2\", \"Player\", \"When does it start?\") ->
	Linear(\"info section response 2\", \"NPC\", \"8am\") ->
	Jump(\"info section\"),
	Linear(\"info section question end\", \"Player\", \"I know enough.\") ->
	Linear(\"info section response end\", \"NPC\", \"Alright, let's go.\") ->
	Jump(\"out of info section\")
},
Linear(\"out of info section\", \"Player\", \"Sounds good!\")
*/
auto DialogueSystem::Builder::parse(std::string p) -> Builder& {
	Parser::parse(p, *this);
	return *this;
}

auto DialogueSystem::Builder::build() -> DialogueSystem::DialogueSequence {
	this->setLazies(); // should set parent on everything except root not and node exclusively connected through jumps. these all need to be constructed and held in memory long enough for jumpList to get set so references can be made
	std::vector<Builder::Node*> jumpedToOnlyNodesToConstruct{};
	auto rootIter = this->_nodes.find(this->_rootId);
	if (rootIter == this->_nodes.end())
		throw std::runtime_error("start node not found!");
	auto root = rootIter->second;
	for (auto [_, node] : this->_nodes)
		if (!node->parent && node->identifier != this->_rootId) // if no parent, need to construct it
			jumpedToOnlyNodesToConstruct.emplace_back(node);
	u64 id = 0;
	std::unordered_map<std::string, u64> mapping{};
	std::unordered_map<std::string, std::string> jumpList{};
	std::shared_ptr<DialogueSystem::Node> startNode = this->constructNode(root, { nullptr }, id, mapping, jumpList);
	std::vector<std::shared_ptr<DialogueSystem::Node>> jumpedToOnlyNodes{};
	for (auto* node : jumpedToOnlyNodesToConstruct)
		jumpedToOnlyNodes.emplace_back(this->constructNode(node, { nullptr }, id, mapping, jumpList));
	// need to search now constructed tree for each jump node and their respective destination using u64 ids, then set link
	constexpr auto findNodeWithId = [](
		this const auto& self,
		std::shared_ptr<DialogueSystem::Node>& p,
		u64 id
	) -> std::shared_ptr<DialogueSystem::Node> {
		if (p) {
			if (p->getId() == id)
				return p;
			else if (auto jNode = std::dynamic_pointer_cast<DialogueSystem::JumpNode>(p); jNode)
				return nullptr; // don't traverse jump nodes cause they shouldn't contain unique paths
			else if (auto promptNode = std::dynamic_pointer_cast<DialogueSystem::PromptNode>(p); promptNode) {
				auto options = promptNode->getOptions();
				for (auto& option : options) {
					if (auto c = self(option, id); c)
						return c;
				} // if all nullptr, fall out to bottom return
			}
			else {
				auto c = p->advance();
				return self(c, id);
			}
		}
		return nullptr;
	};
	// could try to remove jumped to only nodes but would mean disallowing multiple jumps to a jumped to only node, which is a really specific rule. instead, will just make dialogue sequence maintain their storage in another var
	for (const auto [jumpNodeName, destNodeName] : jumpList) {
		std::shared_ptr<DialogueSystem::Node> jNode = findNodeWithId(startNode, mapping.at(jumpNodeName));
		std::shared_ptr<DialogueSystem::Node> dNode = findNodeWithId(startNode, mapping.at(destNodeName));
		bool jNodeFound = static_cast<bool>(jNode);
		bool dNodeFound = static_cast<bool>(dNode);
		if (!jNodeFound || !dNodeFound) {
			for (auto root : jumpedToOnlyNodes) {
				if (!jNodeFound) {
					jNode = findNodeWithId(root, mapping.at(jumpNodeName));
					if (jNode)
						jNodeFound = true;
				}
				if (!dNodeFound) {
					dNode = findNodeWithId(root, mapping.at(destNodeName));
					if (dNode)
						dNodeFound = true;
				}
				if (jNodeFound && dNodeFound)
					break;
			}
		}
		if (!jNodeFound || !dNodeFound)
			throw std::runtime_error("jump node or destination node wasn't found!");
		DialogueSystem::JumpNode* jn = dynamic_cast<DialogueSystem::JumpNode*>(jNode.get());
		std::shared_ptr<DataNode> dn = std::dynamic_pointer_cast<DialogueSystem::DataNode>(dNode); // yooooo that's sick! dynamic cast across a shared ptr!!!!
		if (jn && dn) {
			jn->setDestination(dn);
			dn->setParent(jn->getParent()); // this is an interesting idea
		}
		else
			throw std::runtime_error("invalid lookup for jump list node ids. Something is wrong!");
	}
	return DialogueSystem::DialogueSequence{ startNode, std::move(jumpedToOnlyNodes) };
}

auto DialogueSystem::parseAndBuild(std::string s) -> DialogueSystem::DialogueSequence {
	return Builder{}.parse(s).build();
}
