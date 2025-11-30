#pragma once

#include "PrimitiveTypes.hpp"

#include <optional>
#include <compare>

namespace DialogueSystem {
	enum struct Choices : u8 {
		NONE = 0,
		A = 1,
		B = 2,
		C = 3,
		D = 4,
		E = 5,
		F = 6,
		G = 7,
		H = 8,
		I = 9,
		J = 10,
		K = 11,
		L = 12,
		M = 13,
		N = 14,
		O = 15,
		P = 16,
		Q = 17,
		R = 18,
		S = 19,
		T = 20,
		U = 21,
		V = 22,
		W = 23,
		X = 24,
		Y = 25,
		Z = 26
	};

	class Choice {
		size_t _index;
		bool _hasValue;

	public:
		explicit Choice(size_t);
		explicit Choice(Choices);

		auto set(size_t) -> void;
		auto set(Choices) -> void;
		auto getAsIndex() const -> std::optional<size_t>;
		auto inRange(size_t) const -> bool;
		auto inRange(size_t, size_t) const -> bool;

		auto operator<=>(Choice) const -> std::weak_ordering;
		auto operator==(Choice) -> bool;
		auto operator++() -> Choice&;
		auto operator++(int) -> Choice;
		auto operator--() -> Choice&;
		auto operator--(int) -> Choice;
		explicit operator bool() const { return this->_hasValue; };
	};

	inline Choice::Choice(size_t i) :
		_index{ i },
		_hasValue{ true } {
	}
	inline Choice::Choice(Choices choice) :
		_index{ static_cast<size_t>(std::to_underlying(choice)) - 1 },
		_hasValue{ choice != Choices::NONE } {
	}
	inline auto Choice::set(size_t i) -> void {
		this->_index = i;
		this->_hasValue = true;
	}
	inline auto Choice::set(Choices choice) -> void {
		this->_index = static_cast<size_t>(std::to_underlying(choice)) - 1;
		this->_hasValue = choice != Choices::NONE;
	}
	inline auto Choice::getAsIndex() const -> std::optional<size_t> {
		return this->_hasValue ? this->_index : std::optional<size_t>{ std::nullopt }; // i feel like there was a nicer way to do this optional without restating it, but this works so nbd
	}
	inline auto Choice::inRange(size_t max) const -> bool {
		return this->_hasValue ? this->_index <= max : false;
	}
	inline auto Choice::inRange(size_t min, size_t max) const -> bool {
		return this->_hasValue ? this->_index >= min && this->_index <= max : false;
	}
	inline auto Choice::operator<=>(Choice c) const -> std::weak_ordering {
		if (this->_hasValue && c._hasValue)
			return this->_index <=> c._index;
		if (this->_hasValue)
			return std::weak_ordering::greater;
		return std::weak_ordering::less; // those with no value should be considered greatest 
	}
	inline auto Choice::operator==(Choice c) -> bool {
		return this->_hasValue && c._hasValue // if both have value compare indexes
			? this->_index == c._index
			: !this->_hasValue && !c._hasValue; // if both don't have value, true, otherwise false
	}
	inline auto Choice::operator++() -> Choice& {
		if (this->_hasValue)
			++this->_index;
		return *this;
	}
	inline auto Choice::operator++(int) -> Choice {
		if (this->_hasValue)
			this->_index++;
		return *this;
	}
	inline auto Choice::operator--() -> Choice& {
		if (this->_hasValue)
			--this->_index;
		return *this;
	}
	inline auto Choice::operator--(int) -> Choice {
		if (this->_hasValue)
			this->_index--;
		return *this;
	}
};
