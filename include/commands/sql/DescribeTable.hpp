#ifndef DescribeTable_hpp
#define DescribeTable_hpp

#include "parser/PhraseParser.hpp" 
#include "commands/Executable.hpp"
#include "controller/AppController.hpp"

namespace ECE141 {

	struct DescribeTableCommand : public CommandExecutableCRTP<DescribeTableCommand> {
		DescribeTableCommand(AppController& anAppController, Command* aCommand=nullptr) :
												 CommandExecutableCRTP{anAppController, aCommand} {}

		StatusResult doExecute(View& aView) {
			if (!appController.usingDatabase.has_value()) return Errors::noDatabaseSelected;
			return appController.usingDatabase.value().describeTable(aView, tableName);
		}

		StatusResult doParse() {
			return PhraseParser::newPhrase(command)
				.keyword(Keywords::describe_kw)
				.identifier(tableName, true)
				.parse();
		}
	protected:
		std::string tableName;
	};

}
#endif /* DescribeTable_hpp */