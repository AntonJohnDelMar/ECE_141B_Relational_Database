#ifndef Backup_hpp
#define Backup_hpp

#include "parser/PhraseParser.hpp"
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include "database/Schema.hpp"
#include "database/Attribute.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {


	struct BackupCommand : public CommandExecutableCRTP<BackupCommand> {


		BackupCommand(AppController& anAppController, Command* aCommand = nullptr) :
			CommandExecutableCRTP{ anAppController, aCommand } {}
	

		StatusResult doParse() { 
			return PhraseParser::newPhrase(command)
				.keyword(Keywords::backup_kw)
				.identifier(databaseBU, true)
				.parse(); // Ends the builder
		}

		void reset() override {
			databaseBU = "";
		}

		StatusResult doExecute(View& aView) {
			StatusResult theResult{ Errors::noError };
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			theResult = appController.usingDatabase.value().Backup(aView, databaseBU);
			return theResult;
		};

	protected:
		std::string databaseBU;
	}; //createtable bracket

}
#endif 