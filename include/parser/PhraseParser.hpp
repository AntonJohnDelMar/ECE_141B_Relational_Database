#ifndef PhraseParser_hpp
#define PhraseParser_hpp

#include <string>
#include <vector>
#include <memory>
#include "misc/Helpers.hpp"
#include "parser/Command.hpp"
#include "parser/Phrasalizer.hpp" 
#include <functional>
#include "misc/Filters.hpp"
#include "database/Schema.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {

	struct PhraseParser {
		// Phrase Object 
		PhraseParser(Command* aCommand);
		void setCommand(Command* aCommand);
		PhraseParser& operator=(const PhraseParser& aRHS);
		static PhraseParser newPhrase(Command* aCommand);
    // Builder methods
		PhraseParser& expressionParser(std::function<void(Expression)> aCallback);
		PhraseParser& optionalMultiple();
		PhraseParser& callback(std::function<StatusResult()> aCallback);
		PhraseParser& keyword(Keywords aKeyword);
		PhraseParser& punctuation(Punctuations aPunctuation);
		PhraseParser& operator_(Operators aOP);
		PhraseParser& phraseMap(const PhraseMap& aPhraseMap, std::function<void(PhraseType)> aCallback);
		PhraseParser& optionalPhraseMap(const PhraseMap& aPhraseMap, std::function<void(PhraseType)> aCallback);
		PhraseParser& word(std::string& output);
		PhraseParser& identifier(std::string& output, bool isTable = false);
		PhraseParser& number(std::string& output);
		PhraseParser& commaSeparatedWords(std::vector<std::string>& output);
		PhraseParser& parserChain(std::vector<PhraseParser>& aParserList, const size_t aLimit = 0);
		PhraseParser& parser(PhraseParser& aPhraseParser);
		PhraseParser& commaSeparatedParsers(PhraseParser& aPhraseParser);
		PhraseParser& commaSeparatedSets(Set& aSet);
		PhraseParser& tableField(DataProvider& aDataProvider); 
		PhraseParser& commaSeparatedDataProviders(std::vector<DataProvider>& output);
		
		// End builder
		StatusResult parse();
	protected:
		struct Phrase {
			Phrase(std::function<StatusResult()> aCallback, bool aRequires = true) : callback(aCallback), requiresT(aRequires) {}
			StatusResult operator()() const {
				return callback();
			}
			bool requiresToken() const {
				return requiresT;
			}
		protected:
			std::function<StatusResult()> callback; 
			bool requiresT; 
		};
		DataProvider parseTableField();
		Expression parseExpression(StatusResult& theResult);
		PhraseType matchPhrase(const PhraseMap& aPhraseMap);
		Command* command;
		std::vector<Phrase> phrases;
		bool optionalMultipleFlag;
		bool optionalErrorFlag;
	};

}
#endif /* PhraseParser_hpp */