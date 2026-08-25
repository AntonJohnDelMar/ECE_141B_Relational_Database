#ifndef DropDatabase_hpp
#define DropDatabase_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Database.hpp"

namespace ECE141 {

	struct DropDatabaseCommand : public CommandExecutableCRTP<DropDatabaseCommand> {
		DropDatabaseCommand(AppController& anAppController, Command* aCommand=nullptr) :
												CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			std::string thePath{Config::getDBPath(databaseName)};
			if (appController.usingDatabase.has_value() && appController.usingDatabase.value().name == databaseName) {
				appController.usingDatabase = std::nullopt;
			}
			if (!std::filesystem::exists(thePath) || !std::filesystem::is_regular_file(thePath)) {
				return Errors::unknownDatabase;
			}
			std::filesystem::remove(thePath);
			aView << "Query OK, 0 rows affected ";
			return Errors::noError;
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
						 .keyword(Keywords::drop_kw)
						 .keyword(Keywords::database_kw)
						 .identifier(databaseName)
						 .parse();
		}
	protected:
		std::string databaseName;
	};

}
#endif /* DropDatabase_hpp */