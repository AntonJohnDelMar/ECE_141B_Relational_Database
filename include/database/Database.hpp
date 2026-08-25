//
//  Database.hpp
//  PA2
//
//  Created by rick gessner on 2/27/23.
//

#ifndef Database_hpp
#define Database_hpp

#include <stdio.h>
#include <fstream> 
#include "storage/Storage.hpp"
#include "misc/Helpers.hpp"
#include "view/View.hpp"
#include "misc/DBQuery.hpp"

namespace ECE141 {

  class Database {
  public:
    Database(const std::string aPath, AccessMode aMode);            
    ~Database();

    // Move Constructor
    //Database(const Database&& other) : name(std::move(other.name)), storage(std::move(other.storage)), changed(std::move(other.changed)) {};
 
    StatusResult createTable(View& aView, const std::string& aTableName, const Schema& aSchema);
    StatusResult dropTable(View& aView, const std::string& aTableName);
  	StatusResult describeTable(View& aView, const std::string& aTableName);
    StatusResult showTables(View& aView);
    StatusResult insertInto(const std::string& aTableName, const std::vector<std::string>& aCols, const std::vector<std::vector<std::string>>& aRows, View& aView); 
    StatusResult dump(View& aView); //debug... 
    StatusResult select(View& aView, const std::string& aTableName, DBQuery& aDBQuery); 
    StatusResult deleteRow(View& aView, const std::string& aTableName, DBQuery& aDBQuery);
    StatusResult updateRow(View& aView, const std::string& aTableName, DBQuery& aDBQuery); 
    StatusResult Backup(View& aView, const std::string& aTableName); 

    std::string name;
  protected:
    bool        changed;
    Storage     storage;
  };

}
#endif /* Database_hpp */
