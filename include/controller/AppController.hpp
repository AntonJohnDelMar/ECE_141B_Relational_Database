//
//  AppProcessor.hpp
//  Database5
//
//  Created by rick gessner on 3/30/23.
//  Copyright © 2018-2023 rick gessner. All rights reserved.
//

#ifndef AppController_hpp
#define AppController_hpp

#include <stdio.h>
#include "database/Database.hpp" 
#include "misc/Config.hpp"
#include "misc/Errors.hpp"
#include "view/View.hpp"
#include "tokenizer/Tokenizer.hpp"
#include "commands/Executable.hpp"

namespace ECE141 {

  class AppController {
  public:
    AppController(std::ostream& anOutput);
    ~AppController();

    virtual StatusResult  handleInput(std::istream& anInput, ViewListener aViewer);
    bool                  isRunning() const {return running;}
    OptString             getError(StatusResult& aResult) const;
    bool running;
    std::optional<Database> usingDatabase;
  protected:
    Executable executableChain;
    std::ostream& output;
  };

}
#endif /* AppController_hpp */
