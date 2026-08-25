//
//  CommandProcessor.cpp
//  ECEDatabase
//
//  Created by rick gessner on 3/30/23.
//  Copyright © 2018-2023 rick gessner. All rights reserved.
//

#include <iostream>
#include <memory>
#include <vector>
#include "controller/AppController.hpp"
#include "tokenizer/Tokenizer.hpp"
#include "view/View.hpp"
#include "misc/Errors.hpp"
#include "parser/Command.hpp"
#include "commands/basic/BasicCommand.hpp"
#include "commands/database/CreateDatabase.hpp"
#include "commands/database/DropDatabase.hpp"
#include "commands/database/DumpDatabase.hpp"
#include "commands/database/ShowDatabases.hpp"
#include "commands/database/UseDatabase.hpp"
#include "commands/sql/CreateTable.hpp"
#include "commands/sql/DescribeTable.hpp"
#include "commands/sql/DropTable.hpp"
#include "commands/sql/InsertInto.hpp"
#include "commands/sql/ShowTables.hpp"
#include "commands/sql/Select.hpp"
#include "commands/sql/Update.hpp"
#include "commands/sql/Delete.hpp" 
#include "commands/sql/Backup.hpp" 

namespace ECE141 {
  // Making chain of command with executables,
  AppController::AppController(std::ostream& anOutput) :
      output{anOutput},
      running{true},
      usingDatabase{std::nullopt},
      executableChain{make_chain(
      std::make_shared<BasicCommand>(*this),
      std::make_shared<CreateDatabaseCommand>(*this),
      std::make_shared<DropDatabaseCommand>(*this),
      std::make_shared<DumpDatabaseCommand>(*this),
      std::make_shared<ShowDatabasesCommand>(*this),
      std::make_shared<UseDatabaseCommand>(*this),
      std::make_shared<CreateTableCommand>(*this),
      std::make_shared<DescribeTableCommand>(*this),
      std::make_shared<DropTableCommand>(*this),
      std::make_shared<InsertIntoCommand>(*this),
      std::make_shared<ShowTablesCommand>(*this),
      std::make_shared<SelectCommand>(*this),
      std::make_shared<UpdateCommand>(*this),
		  std::make_shared<DeleteCommand>(*this),
      std::make_shared<BackupCommand>(*this))
  } {}
  
  AppController::~AppController() {}
  
  // USE: -----------------------------------------------------
  
  //build a tokenizer, tokenize input, ask processors to handle...
  StatusResult AppController::handleInput(std::istream &anInput, ViewListener aViewer) {
    Tokenizer    theTokenizer{anInput};
    StatusResult theResult{theTokenizer.tokenize()};

    while (theResult && theTokenizer.more()) {
      PrepopulatedView theView;
      ErrorView        theErrorView;
      Command          theCommand;
      do {
        theCommand.push_back(theTokenizer.current());
        theTokenizer.next();
		    if (!theTokenizer.more()) theResult = Errors::punctuationExpected;
      } while (theTokenizer.more() && theTokenizer.current().pu != Punctuations::semicolon_pu);

      if (theResult) {
        Executable theExecutable;
        theResult = executableChain->parse(theCommand, theExecutable);
        if (theResult) theResult = theExecutable->execute(theView);
        if (theResult) aViewer(theView);
        else theErrorView.setError(theResult.error);
        theTokenizer.next();
      }

      if (!theResult) {
        theErrorView.setError(theResult.error);
        aViewer(theErrorView);
      }
      if (!running) theResult = Errors::userTerminated;
      // Note: if multiple view functionality needed use switch statement.
    }
    return theResult;
  }

}