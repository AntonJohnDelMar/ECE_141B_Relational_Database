#ifndef Command_hpp
#define Command_hpp

#include "tokenizer/Tokenizer.hpp"
#include "view/View.hpp"
#include "misc/Errors.hpp"
#include "storage/Storage.hpp"
#include "misc/Config.hpp"
#include "misc/FolderReader.hpp" 
#include "tokenizer/keywords.hpp"
#include "parser/Command.hpp"

namespace ECE141 { 
	struct Command {
		Command(std::vector<Token> aTokenVector);
		Command();
		Command(const Command& aRHS);
		Command& operator=(const Command& aRHS);
		const Token& operator[](std::size_t anIndex) const;
		size_t size() const;
		size_t pos() const;
		Command& setPos(size_t anIndex);
		void push_back(Token& aToken);
		std::vector<Token>::iterator begin();
		std::vector<Token>::iterator end();
		void clear();
		bool next(int anOffset=1);
		bool more() const;
		Token& front();
		Token& peek(int anOffset=1);
		Token& current();
	protected:
		std::vector<Token> tokens;
		size_t index;
	};

}
#endif /* Command_hpp */