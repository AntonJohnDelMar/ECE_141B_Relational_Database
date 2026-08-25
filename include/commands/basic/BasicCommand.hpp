#ifndef BasicCommand_hpp
#define BasicCommand_hpp

#include "commands/Executable.hpp"
#include "controller/AppController.hpp"
#include <functional>

namespace ECE141 {

  struct BasicCommand : public CommandExecutableCRTP<BasicCommand> {
	  BasicCommand(AppController& anAppController, Command* aCommand=nullptr) :
                 CommandExecutableCRTP{anAppController, aCommand} {};

	  StatusResult doExecute(View& aView) {
		  return functor(aView);
	  };

    StatusResult doParse() {
      auto theItr = theBasicCalls.find((*command)[0].keyword);
      if (command->size() > 1 || theItr == theBasicCalls.end()) return Errors::unexpectedKeyword;
      functor = theItr->second;
		  return Errors::noError;
    }
  protected:
	  std::function<StatusResult(View&)> functor;
    std::map<Keywords, const std::function<StatusResult(View& aView)>> theBasicCalls{
		  {Keywords::about_kw,   [&](View& aView) {return doAbout(aView);}},
		  {Keywords::help_kw,    [&](View& aView) {return doHelp(aView);}},
		  {Keywords::quit_kw,    [&](View& aView) {return doQuit(aView);}},
		  {Keywords::version_kw, [&](View& aView) {return doVersion(aView);}}
		};

    StatusResult doAbout(View& aView) {
      aView << "Authors: " + Config::getMembers() << "\n";
      return Errors::noError;
    };

    StatusResult doHelp(View& aView) {
      aView << "Available commands:" << "\n";
      aView << "  select {target} from {tablename} {optional arguments}: returns a query of requested data from given table" << "\n";
      aView << "  delete {target} from {tablename} {optional arguments}: deletes a query of requested data from given table" << "\n";
      aView << "  update {target} from {tablename} {optional arguments}: updates a query of requested data from given table" << "\n";
      aView << "  insert into {table-name} (col1, col2, ...) values ('val1', 'val2', ...): inserts one or more record into given table" << "\n";
      aView << "  create table {table-name} ([identifier] [datatype] [optional args], ...): make a new table in selected database" << "\n";
      aView << "  drop table {table-name}: delete a known table from selected database" << "\n";
      aView << "  describe table: print contextual information about a table" << "\n"; // Not entireley accurate: describe {table-name} is more correct
      aView << "  show tables: list tables in a selected database" << "\n";
      aView << "  create database {name}: make a new database in storage folder" << "\n";
      aView << "  drop database {name}: delete a known database from storage folder" << "\n";
      aView << "  dump database {name}: dump a table describing all blocks in that databases" << "\n";
      aView << "  show databases: list databases in storage folder" << "\n";
      aView << "  use database {name}: load a known database for use" << "\n";
      aView << "  about: show members" << "\n";
      aView << "  quit: stop app" << "\n";
      aView << "  version: show app version" << "\n";
      aView << "  help: show help" << "\n";
      return Errors::noError;
    }

    StatusResult doQuit(View& aView) {
      aView << "DB::141 is shutting down" << "\n";
      appController.running = false;
      return Errors::noError;
    }

    StatusResult doVersion(View& aView) {
      aView << "Version: " + Config::getVersion() << "\n";
      return Errors::noError;
    }
  };

}
#endif /* BasicCommand_hpp */