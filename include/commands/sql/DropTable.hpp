#ifndef DropTable_hpp
#define DropTable_hpp

#include "parser/PhraseParser.hpp" 
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"

namespace ECE141 {

	struct DropTableCommand : public CommandExecutableCRTP<DropTableCommand> {
		DropTableCommand(AppController& anAppController, Command* aCommand=nullptr) :
										 CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			return appController.usingDatabase.value().dropTable(aView, tableName);
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
						 .keyword(Keywords::drop_kw)
						 .keyword(Keywords::table_kw)
						 .identifier(tableName, true)
						 .parse();
		}
	protected:
		std::string tableName;
	};

}
#endif /* DropTable_hpp */