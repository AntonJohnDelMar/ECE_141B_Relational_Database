#ifndef InsertInto_hpp
#define InsertInto_hpp

#include "parser/PhraseParser.hpp" 
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"

namespace ECE141 {

	struct InsertIntoCommand : public CommandExecutableCRTP<InsertIntoCommand> {																																	
		InsertIntoCommand(AppController& anAppController, Command* aCommand=nullptr) :
											CommandExecutableCRTP{anAppController, aCommand},
											theValueParser{PhraseParser::newPhrase(command)} {
			theValueParser
			.punctuation(Punctuations::leftparentheses_pu) 
			.commaSeparatedWords(theTemp)
			.callback([&]() {
				theRows.push_back(theTemp);
				theTemp.clear();
				return Errors::noError;
			})
			.punctuation(Punctuations::rightparentheses_pu);
		}

		void reset() override {
			theCols.clear();
			theRows.clear();
			theTemp.clear();
			theValueParser.setCommand(command);
		}

		StatusResult doExecute(View& aView) {
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			return appController.usingDatabase.value().insertInto(tablename, theCols, theRows, aView);
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
						 .keyword(Keywords::insert_kw)
						 .keyword(Keywords::into_kw)
						 .identifier(tablename, true)
						 .punctuation(Punctuations::leftparentheses_pu)
						 .commaSeparatedWords(theCols)
						 .punctuation(Punctuations::rightparentheses_pu)
						 .keyword(Keywords::values_kw)
						 .commaSeparatedParsers(theValueParser)
						 .parse();
		}
	protected:
		std::vector<std::string> theTemp;
		std::vector<std::vector<std::string>> theRows;
		std::vector<std::string> theCols;
		PhraseParser theValueParser;
		std::string tablename;
	};

}
#endif /* InsertInto_hpp */