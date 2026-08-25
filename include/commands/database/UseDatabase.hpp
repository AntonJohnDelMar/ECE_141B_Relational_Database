#ifndef UseDatabase_hpp
#define UseDatabase_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Database.hpp"

namespace ECE141 {

	struct UseDatabaseCommand : public CommandExecutableCRTP<UseDatabaseCommand> {
		UseDatabaseCommand(AppController& anAppController, Command* aCommand=nullptr) :
											 CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			std::string  thePath{Config::getDBPath(databaseName)};
			if (std::filesystem::exists(thePath) && std::filesystem::is_regular_file(thePath)) {
				appController.usingDatabase.emplace(databaseName, AccessMode{OpenFile{}});
				aView << "Database changed ";
			}
			else return Errors::unknownDatabase;
			return Errors::noError;
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
				     .keyword(Keywords::use_kw)
				     .identifier(databaseName)
				     .parse();
		}
	protected:
		std::string databaseName;
	};

}
#endif /* UseDatabase_hpp */