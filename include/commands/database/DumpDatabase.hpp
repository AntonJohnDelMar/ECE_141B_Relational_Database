#ifndef DumpDatabase_hpp
#define DumpDatabase_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Database.hpp"

namespace ECE141 {

	struct DumpDatabaseCommand : public CommandExecutableCRTP<DumpDatabaseCommand> {
		DumpDatabaseCommand(AppController& anAppController, Command* aCommand=nullptr) :
												CommandExecutableCRTP{anAppController, aCommand} {}
		
		StatusResult doExecute(View& aView) {
			StatusResult theResult = Errors::noError;
			std::string thePath{Config::getDBPath(databaseName)};
			if (std::filesystem::exists(thePath) && std::filesystem::is_regular_file(thePath)) {
				if (appController.usingDatabase.has_value() && appController.usingDatabase.value().name == databaseName) {
					theResult = appController.usingDatabase.value().dump(aView);
				} else {
					Database theDatabase(databaseName, AccessMode{OpenFile{}});
					theResult = theDatabase.dump(aView);
				} 
				return theResult;
			}
			return Errors::unknownDatabase;
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
				     .keyword(Keywords::dump_kw)
				     .keyword(Keywords::database_kw)
				     .identifier(databaseName)
				     .parse();
		}
	protected:
		std::string databaseName;
	};

}
#endif /* DumpDatabase_hpp */