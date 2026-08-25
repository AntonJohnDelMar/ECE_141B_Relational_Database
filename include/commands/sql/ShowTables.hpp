#ifndef ShowTables_hpp
#define ShowTables_hpp

#include "parser/PhraseParser.hpp" 
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"

namespace ECE141 {

	struct ShowTablesCommand : public CommandExecutableCRTP<ShowTablesCommand> {
		ShowTablesCommand(AppController& anAppController, Command* aCommand=nullptr) :
											CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			return appController.usingDatabase.value().showTables(aView);
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command) 
						 .keyword(Keywords::show_kw)
						 .keyword(Keywords::tables_kw)
						 .parse();
		}
	};

}
#endif /* ShowTables_hpp */