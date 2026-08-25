#ifndef ShowDatabases_hpp
#define ShowDatabases_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Database.hpp"

namespace ECE141 {

	struct ShowDatabasesCommand : public CommandExecutableCRTP<ShowDatabasesCommand> {
		ShowDatabasesCommand(AppController& anAppController, Command* aCommand=nullptr) :
												 CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			aView << "+--------------------+" << "\n";
			aView << "| Database           | " << "\n";
			aView << "+--------------------+" << "\n";
			int theCount = 0;
			FolderReader theFolderReader{Config::getStoragePath().c_str()};
			theFolderReader.each(".db", [&](const std::string& aName) {
				theCount++;
				aView << "| " << std::setw(19) << std::left << Config::removeFileExtension(aName) << "|" << "\n";
				return true;
			});
			aView << "+--------------------+" << "\n";
			aView << "Query Ok, " << theCount << " rows affected ";
			return Errors::noError;
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
						 .keyword(Keywords::show_kw)
						 .keyword(Keywords::databases_kw)
						 .parse();
		}
	};

}
#endif /* ShowDatabases_hpp */