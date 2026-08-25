#ifndef CreateDatabase_hpp
#define CreateDatabase_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Database.hpp"

namespace ECE141 {

	struct CreateDatabaseCommand : public CommandExecutableCRTP<CreateDatabaseCommand> {
		CreateDatabaseCommand(AppController& anAppController, Command* aCommand=nullptr) :
												  CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			std::string thePath{Config::getDBPath(databaseName)};
			if (std::filesystem::exists(thePath) && std::filesystem::is_regular_file(thePath)) {
				return Errors::databaseExists;
			}
			Storage theStorage(databaseName, CreateFile{});
			aView << "Query OK, 1 row affected ";
			return Errors::noError;
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
				     .keyword(Keywords::create_kw)
				     .keyword(Keywords::database_kw)
				     .identifier(databaseName)
				     .parse();
		}
	protected:
		std::string databaseName;
	};

}
#endif /* CreateDatabase_hpp */