#ifndef Update_hpp
#define Update_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Schema.hpp"
#include "database/Attribute.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {

  struct UpdateCommand : public CommandExecutableCRTP<UpdateCommand> {

		UpdateCommand(AppController& anAppController, Command* aCommand=nullptr) :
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
			return PhraseParser::newPhrase(command)
				.keyword(Keywords::update_kw)
				.identifier(tablename, true)
				.keyword(Keywords::set_kw)
				.commaSeparatedSets(dbQuery.set)
				.optionalMultiple()
				.parser(theWhereParser)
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
			theResult = appController.usingDatabase.value().updateRow(aView, tablename, dbQuery);
			return theResult;
		};
		
	protected:
		DBQuery dbQuery;
		PhraseParser theWhereParser;
		std::string tablename;
	};
}
#endif /* Update_hpp */