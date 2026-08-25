#ifndef Delete_hpp
#define Delete_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Schema.hpp"
#include "database/Attribute.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {

  // PA 6 where needs to match tablenames . column 
  struct DeleteCommand : public CommandExecutableCRTP<DeleteCommand> {
  
    //enum class whereState { // Unused ??? // Validation edge case: is it okay to see multiple where statements??? No it isn't!!! But it's not tested so far!!!    
    //  noWhere, startedWhere, stoppedWhere
    //  };

		DeleteCommand(AppController& anAppController, Command* aCommand=nullptr) :
                  CommandExecutableCRTP{anAppController, aCommand},
                  theWhereParser{PhraseParser::newPhrase(aCommand)}
          {
			theWhereParser
			.keyword(Keywords::where_kw) 
		  .expressionParser([&](Expression anExpression) {
				dbQuery.where = anExpression;
		  });
	
    }

		StatusResult doParse() { 
			std::vector<PhraseParser> thePhraseParsers {
					theWhereParser, 
			};
			return PhraseParser::newPhrase(command)
				.keyword(Keywords::delete_kw)
				.keyword(Keywords::from_kw)
				.identifier(tablename, true)
				.parserChain(thePhraseParsers, 1)
				.parse(); // Ends the builder
 		}

		void reset() override {
			dbQuery = DBQuery{};
			theWhereParser.setCommand(command);
			tablename = "";
		}

		StatusResult doExecute(View& aView) {
			StatusResult theResult{ Errors::noError };
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			theResult = appController.usingDatabase.value().deleteRow(aView, tablename, dbQuery);
			return theResult;
		};

	protected:
		DBQuery dbQuery;
		PhraseParser theWhereParser;
		std::string tablename;
	}; //createtable bracket

}
#endif /* Delete_hpp */