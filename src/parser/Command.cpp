#include "parser/Command.hpp"

namespace ECE141 {
	//Command::

	Command::Command(std::vector<Token> aTokenVector) : tokens(aTokenVector.begin(), aTokenVector.end()), index{0} {}

	Command::Command() : index{0} {}

	Command::Command(const Command& aRHS) : tokens(aRHS.tokens), index(aRHS.index) {}

	Command& Command::operator=(const Command& aRHS) {
    if (this != &aRHS) {
			this->tokens = aRHS.tokens;
      this->index = aRHS.index;
    }
    return *this;
  }

	void Command::clear() {
		tokens.clear();
	}

	bool Command::next(int anOffset) {
		index += anOffset;
		return index < tokens.size();
	}

	void Command::push_back(Token& aToken) {
		tokens.push_back(aToken);
	}

	Token& Command::current() {
		return tokens[index];
	}

	Token& Command::peek(int anOffset) {
		return tokens.at(index + anOffset);
	}

	Token& Command::front() {
		return tokens.front();
	}

	size_t Command::size() const {
		return tokens.size();
	}

	bool Command::more() const {
		return index < tokens.size();
	}
	std::vector<Token>::iterator Command::begin() {
		return tokens.begin();
	}

	std::vector<Token>::iterator Command::end() {
		return tokens.end();
	}

	size_t Command::pos() const {
		return index;
	}

	Command& Command::setPos(size_t aPos) {
		index = aPos;
		return *this;
	}
	/*
	Token& Command::operator[](int anIndex)  {
		return tokens[anIndex];
	}
	*/
	const Token& Command::operator[](std::size_t anIndex) const {
		return tokens[anIndex];
	}

}